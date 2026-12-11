#include <cstdint>
#include <cstdio>
#include <cstring>

static int g_read_calls = 0;
static int g_last_len = -1;
static int g_read_result = 0;   // 0 = ESP_CODEC_DEV_OK, nonzero = driver error
static int g_error_checks = 0;

#define ESP_CODEC_DEV_OK 0
#define ESP_CODEC_DEV_READ_FAIL 0x10E

static int esp_codec_dev_read(void* dev, void* data, int len) {
    (void)dev;
    ++g_read_calls;
    g_last_len = len;
    if (g_read_result == 0) {
        auto* p = static_cast<int16_t*>(data);
        for (int i = 0; i < len / 2; ++i) p[i] = 0x1234;
    }
    return g_read_result;
}

#define ESP_ERROR_CHECK_WITHOUT_ABORT(expr) \
    do { if ((expr) != 0) ++g_error_checks; } while (0)

class CoreS3AudioCodec {
public:
    bool input_enabled_ = false;
    void* input_dev_ = reinterpret_cast<void*>(0x1);
    int Read(int16_t* dest, int samples);
};
