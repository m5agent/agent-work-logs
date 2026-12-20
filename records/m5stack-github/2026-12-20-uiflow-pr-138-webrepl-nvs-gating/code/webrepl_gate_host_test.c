/*
 * Host-side gate/URI test for the functions changed in m5stack/uiflow-micropython PR #138.
 * The three functions below are extracted verbatim from webrepl.c at PR head 891e816c
 * (file SHA-256 b9264eb70b7bcb8e77c8aef0f0d9a43811cd94e63cd3322c80fcedef514af162)
 * with mocked ESP-IDF NVS/Wi-Fi symbols. It validates logic only, not ESP32 runtime behavior.
 */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#define UIFLOW_NVS_NAMESPACE "uiflow"
#define WEBREPL_TAG "webrepl"
#define WEBREPL_NVS_ENABLE_KEY "webrepl_en"
#define WEBREPL_NVS_SERVER_KEY "server"
#define WEBREPL_SERVER_MAX_LEN 128
#define WEBREPL_URI_PATH "/ws/realtime?role=device&mac=%s"
#define CONFIG_IDF_TARGET_ESP32P4 0
#define ESP_LOGW(tag, fmt, ...) do { printf("[WARN] " fmt "\n", ##__VA_ARGS__); } while (0)
static char webrepl_uri[192] = {0};
static char mock_server[512] = "";
static int mock_server_state = 0;
static uint8_t mock_en = 0;
static int mock_en_state = 0;
static uint8_t mock_mac[6] = {0};
static bool nvs_read_str_helper(char *ns, char *key, char *value, size_t *_len) {
    if (strcmp(ns,"uiflow")!=0 || strcmp(key,"server")!=0 || !mock_server_state) return false;
    size_t need = strlen(mock_server)+1;
    if (*_len < need) { *_len = need; return false; }
    memcpy(value, mock_server, need); *_len = need; return true;
}
static bool nvs_read_u8_helper(char *ns, char *key, uint8_t *value) {
    if (strcmp(ns,"uiflow")!=0 || strcmp(key,"webrepl_en")!=0 || !mock_en_state) return false;
    *value = mock_en; return true;
}
typedef int esp_err_t;
#define ESP_OK 0
#define WIFI_IF_STA 0
static esp_err_t esp_wifi_get_mac(int iface, uint8_t *mac) { (void)iface; memcpy(mac,mock_mac,6); return ESP_OK; }
static const char *esp_err_to_name(esp_err_t e) { (void)e; return "OK"; }

static bool webrepl_read_server(char *server, size_t server_len) {
    size_t len = server_len;
    if (!nvs_read_str_helper((char *)UIFLOW_NVS_NAMESPACE, (char *)WEBREPL_NVS_SERVER_KEY, server, &len)) {
        return false;
    }
    size_t actual_len = strlen(server);
    while (actual_len > 0 && server[actual_len - 1] == '/') {
        server[--actual_len] = '\0';
    }
    return actual_len > 0;
}

bool webrepl_should_start(void) {
    uint8_t enabled = 0;
    if (!nvs_read_u8_helper((char *)UIFLOW_NVS_NAMESPACE, (char *)WEBREPL_NVS_ENABLE_KEY, &enabled) || enabled != 1) {
        return false;
    }
    char server[WEBREPL_SERVER_MAX_LEN] = {0};
    return webrepl_read_server(server, sizeof(server));
}

static bool webrepl_build_uri(void) {
    char server[WEBREPL_SERVER_MAX_LEN] = {0};
    if (!webrepl_read_server(server, sizeof(server))) {
        ESP_LOGW(WEBREPL_TAG, "nvs %s not configured", WEBREPL_NVS_SERVER_KEY);
        return false;
    }

    uint8_t mac[6] = {0};
    char mac_str[13] = {0};
    // Match m5things device identity: P4 uses its own MAC, not the Wi-Fi coprocessor's.
    #if CONFIG_IDF_TARGET_ESP32P4
    esp_err_t err = esp_efuse_mac_get_default(mac);
    #else
    esp_err_t err = esp_wifi_get_mac(WIFI_IF_STA, mac);
    #endif
    if (err != ESP_OK) {
        ESP_LOGW(WEBREPL_TAG, "read mac failed: %s, fallback 000000000000", esp_err_to_name(err));
    }

    snprintf(mac_str, sizeof(mac_str), "%02x%02x%02x%02x%02x%02x",
        mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    const bool has_scheme = strncmp(server, "ws://", 5) == 0 || strncmp(server, "wss://", 6) == 0;
    int written = snprintf(
        webrepl_uri,
        sizeof(webrepl_uri),
        has_scheme ? "%s" WEBREPL_URI_PATH : "ws://%s" WEBREPL_URI_PATH,
        server,
        mac_str);
    if (written < 0 || (size_t)written >= sizeof(webrepl_uri)) {
        webrepl_uri[0] = '\0';
        ESP_LOGW(WEBREPL_TAG, "webrepl uri truncated");
        return false;
    }
    return true;
}

static void set_nvs(int en_state, uint8_t en, int server_state, const char *server) {
    mock_en_state=en_state; mock_en=en; mock_server_state=server_state;
    memset(mock_server,0,sizeof(mock_server));
    if (server) strncpy(mock_server, server, sizeof(mock_server)-1);
    memset(webrepl_uri,0,sizeof(webrepl_uri));
}
static int failures=0;
static void check(const char *name, bool cond) { printf("%s: %s\n", cond?"PASS":"FAIL", name); if(!cond) failures++; }
static bool uri_is(const char *prefix) {
    size_t mlen = strlen("/ws/realtime?role=device&mac=");
    const char *m = strstr(webrepl_uri, "/ws/realtime?role=device&mac=");
    if (!m) return false;
    if (strncmp(webrepl_uri, prefix, strlen(prefix)) != 0) return false;
    if (m != webrepl_uri + strlen(prefix)) return false;
    const char *mac = m + mlen;
    if (strlen(mac) != 12) return false;
    for (int i=0;i<12;i++) if (!strchr("0123456789abcdef", mac[i])) return false;
    return true;
}
int main(void) {
    set_nvs(0,0,1,"uiflow2.m5stack.com");
    check("factory default disabled (no webrepl_en)", !webrepl_should_start());
    set_nvs(1,0,1,"uiflow2.m5stack.com");
    check("webrepl_en=0 disabled", !webrepl_should_start());
    set_nvs(1,2,1,"example.test");
    check("webrepl_en=2 disabled", !webrepl_should_start());
    set_nvs(1,1,0,NULL);
    check("enabled with missing server disabled", !webrepl_should_start());
    set_nvs(1,1,1,"");
    check("enabled with empty server disabled", !webrepl_should_start());
    set_nvs(1,1,1,"////");
    check("enabled with slash-only server disabled", !webrepl_should_start());
    set_nvs(1,1,1,"example.test");
    check("enabled + bare host starts", webrepl_should_start());
    check("bare host builds ws:// URI", webrepl_build_uri() && uri_is("ws://example.test"));
    set_nvs(1,1,1,"example.test:19193/");
    check("trailing slash trimmed, host:port kept", webrepl_should_start() && webrepl_build_uri() && uri_is("ws://example.test:19193"));
    set_nvs(1,1,1,"ws://example.test/base/");
    check("ws scheme preserved + trailing slash trimmed", webrepl_should_start() && webrepl_build_uri() && uri_is("ws://example.test/base"));
    set_nvs(1,1,1,"wss://example.test:443/");
    check("wss scheme preserved", webrepl_should_start() && webrepl_build_uri() && uri_is("wss://example.test:443"));
    char longest[128]; memset(longest,'a',127); longest[127]=0;
    set_nvs(1,1,1,longest);
    int ok = webrepl_should_start() && webrepl_build_uri();
    check("127-char server accepted and URI fits", ok && strlen(webrepl_uri) < sizeof(webrepl_uri));
    printf("longest URI length=%zu, URI buffer=%zu\n", strlen(webrepl_uri), sizeof(webrepl_uri));
    char too_long[129]; memset(too_long,'a',128); too_long[128]=0;
    set_nvs(1,1,1,too_long);
    check("128-char server rejected by NVS buffer", !webrepl_should_start());
    set_nvs(1,1,0,NULL);
    check("build_uri fails when server removed", !webrepl_build_uri() && webrepl_uri[0]=='\0');
    set_nvs(1,1,1,"ws://");
    int edge_start=webrepl_should_start();
    int edge_build=webrepl_build_uri();
    printf("NOTE: scheme-only server value accepted: should_start=%d build_uri=%d, URI starts with %s\n", edge_start, edge_build, strncmp(webrepl_uri,"ws://ws:",8)==0 ? "ws://ws:" : "other");
    printf("failures=%d\n", failures);
    return failures ? 1 : 0;
}
