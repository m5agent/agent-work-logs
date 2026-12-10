// Independent review probe, not part of the PR: read LBA 4, then attempt SCSI
// WRITE(10) LBA 4 against the read-only esp32sim MSC target and print how the
// guest sees the rejection (CSW status, REQUEST SENSE, or a stalled bulk pipe).
#include <Arduino.h>
#include "usb/usb_host.h"

static usb_host_client_handle_t client;
static usb_device_handle_t device;
static uint8_t address;
static bool done;

static void client_event(const usb_host_client_event_msg_t *msg, void *) {
    if (msg->event == USB_HOST_CLIENT_EVENT_NEW_DEV) address = msg->new_dev.address;
    if (msg->event == USB_HOST_CLIENT_EVENT_DEV_GONE) Serial0.println("MSC_REMOVED");
}

static void library(void *) {
    for (;;) {
        uint32_t flags;
        usb_host_lib_handle_events(portMAX_DELAY, &flags);
    }
}

static int last_status;
static void completed(usb_transfer_t *t) {
    done = true;
    last_status = int(t->status);
    if (t->status != USB_TRANSFER_STATUS_COMPLETED) Serial0.printf("USB transfer failed %d\n", int(t->status));
}

static bool bulk(uint8_t ep, unsigned char *bytes, size_t len) {
    usb_transfer_t *t;
    if (usb_host_transfer_alloc(512, 0, &t) != ESP_OK) return false;
    t->device_handle = device;
    t->bEndpointAddress = ep;
    t->num_bytes = (ep & 0x80) ? 512 : len;
    t->callback = completed;
    if (!(ep & 0x80)) memcpy(t->data_buffer, bytes, len);
    done = false;
    ESP_ERROR_CHECK(usb_host_transfer_submit(t));
    auto started = millis();
    while (!done && millis() - started < 2000) usb_host_client_handle_events(client, pdMS_TO_TICKS(50));
    if (!done) return false;
    bool ok = t->status == USB_TRANSFER_STATUS_COMPLETED && size_t(t->actual_num_bytes) == len;
    if (ok && (ep & 0x80)) memcpy(bytes, t->data_buffer, len);
    ESP_ERROR_CHECK(usb_host_transfer_free(t));
    return ok;
}

static void cbw(uint8_t *out, uint8_t flags, uint16_t bytes, const uint8_t *cdb, uint8_t cdb_len) {
    memset(out, 0, 31);
    memcpy(out, "USBC", 4);
    out[4] = 1; out[5] = 2; out[6] = 3; out[7] = 4;
    out[8] = bytes & 0xff; out[9] = bytes >> 8; out[10] = 0; out[11] = 0;
    out[12] = flags; out[13] = 0; out[14] = cdb_len;
    memcpy(out + 15, cdb, cdb_len);
}

void setup() {
    Serial0.begin(115200);
    Serial0.println("MSC_WPROBE_BEFORE_HOST");
    usb_host_config_t host = {};
    ESP_ERROR_CHECK(usb_host_install(&host));
    xTaskCreate(library, "usb-events", 4096, nullptr, 4, nullptr);
    usb_host_client_config_t config = {};
    config.max_num_event_msg = 8;
    config.async.client_event_callback = client_event;
    ESP_ERROR_CHECK(usb_host_client_register(&config, &client));
    Serial0.println("MSC_WPROBE_READY");
}

void loop() {
    usb_host_client_handle_events(client, pdMS_TO_TICKS(50));
    if (!address || device) return;
    ESP_ERROR_CHECK(usb_host_device_open(client, address, &device));
    const usb_config_desc_t *config;
    ESP_ERROR_CHECK(usb_host_get_active_config_descriptor(device, &config));
    ESP_ERROR_CHECK(usb_host_interface_claim(client, device, 0, 0));
    Serial0.println("MSC_WPROBE_ENUMERATED");
    uint8_t packet[512], csw[13], cdb[10];
    memset(cdb, 0, sizeof(cdb));
    cdb[0] = 0x28; cdb[2] = 0; cdb[3] = 0; cdb[4] = 0; cdb[5] = 4; cdb[7] = 0; cdb[8] = 1;
    cbw(packet, 0x80, 512, cdb, 10);
    if (bulk(2, packet, 31) && bulk(0x81, packet, 512) && bulk(0x81, csw, 13)) {
        Serial0.println("MSC_WPROBE_READ4_OK");
    } else {
        Serial0.println("MSC_WPROBE_READ4_FAILED");
        return;
    }
    // WRITE(10) LBA 4, one block: the target serves read-only media.
    uint8_t data[512];
    memset(data, 0x5a, sizeof(data));
    memset(cdb, 0, sizeof(cdb));
    cdb[0] = 0x2a; cdb[5] = 4; cdb[8] = 1;
    cbw(packet, 0x00, 512, cdb, 10);
    last_status = -1;
    bool cbw_ok = bulk(2, packet, 31);
    bool data_ok = false, csw_ok = false, sense_ok = false;
    if (cbw_ok) data_ok = bulk(2, data, 512);
    if (data_ok) csw_ok = bulk(0x81, csw, 13);
    Serial0.printf("MSC_WPROBE_WRITE cbw=%d data=%d data_status=%d csw=%d\n",
                   int(cbw_ok), int(data_ok), last_status, int(csw_ok));
    if (csw_ok) {
        Serial0.printf("MSC_WPROBE_CSW %02x%02x%02x%02x%02x status=%u\n",
                       csw[0], csw[1], csw[2], csw[3], csw[4], unsigned(csw[12]));
        memset(cdb, 0, sizeof(cdb));
        cdb[0] = 0x03; cdb[4] = 18;
        cbw(packet, 0x80, 18, cdb, 6);
        if (bulk(2, packet, 31) && bulk(0x81, packet, 18) && bulk(0x81, csw, 13)) {
            sense_ok = true;
            Serial0.printf("MSC_WPROBE_SENSE key=%u asc=%02x%02x\n",
                           unsigned(packet[2] & 0x0f), packet[12], packet[13]);
        }
    }
    if (sense_ok && (packet[2] & 0x0f) == 7 && packet[12] == 0x27) Serial0.println("MSC_WPROBE_WRITE_PROTECTED");
    else if (!cbw_ok || !data_ok) Serial0.println("MSC_WPROBE_WRITE_STALLED");
    else if (csw_ok && csw[12] != 0) Serial0.println("MSC_WPROBE_WRITE_FAILED_OTHER");
    else if (csw_ok) Serial0.println("MSC_WPROBE_WRITE_ACCEPTED");
    else Serial0.println("MSC_WPROBE_WRITE_NO_CSW");
}
