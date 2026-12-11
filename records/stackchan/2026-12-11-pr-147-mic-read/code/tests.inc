
struct Result { int ret; int calls; int len; int err_checks; };

static Result call(bool enabled, int samples, int driver_result) {
    int16_t buf[160];
    for (int i = 0; i < 160; ++i) buf[i] = 0x5A5A;
    CoreS3AudioCodec codec;
    codec.input_enabled_ = enabled;
    g_read_calls = 0; g_last_len = -1; g_read_result = driver_result; g_error_checks = 0;
    int ret = codec.Read(buf, samples);
    return Result{ret, g_read_calls, g_last_len, g_error_checks};
}

int main() {
    int passed = 0, total = 0;

    auto check = [&](const char* name, Result r, int want_ret, int want_calls, int want_len) {
        ++total;
        bool ok = r.ret == want_ret && r.calls == want_calls
                  && (want_len < 0 || r.len == want_len);
        if (ok) ++passed;
        std::printf("%-22s ret=%-4d calls=%d len=%-3d err_checks=%d  %s\n",
                    name, r.ret, r.calls, r.len, r.err_checks, ok ? "PASS" : "FAIL");
    };

    check("disabled", call(false, 160, ESP_CODEC_DEV_OK), 0, 0, -1);
    check("zero-length", call(true, 0, ESP_CODEC_DEV_OK), 0, 0, -1);
    check("negative-length", call(true, -5, ESP_CODEC_DEV_OK), 0, 0, -1);
    check("driver-error", call(true, 160, ESP_CODEC_DEV_READ_FAIL), 0, 1, 320);
    check("success-160", call(true, 160, ESP_CODEC_DEV_OK), 160, 1, 320);

    // Sequential: a failing read must be followed by a good 160-sample read.
    {
        int16_t buf[160];
        CoreS3AudioCodec codec;
        codec.input_enabled_ = true;
        g_read_calls = 0; g_last_len = -1; g_read_result = ESP_CODEC_DEV_READ_FAIL;
        int first = codec.Read(buf, 160);
        g_read_result = ESP_CODEC_DEV_OK;
        int second = codec.Read(buf, 160);
        ++total;
        bool ok = first == 0 && second == 160 && g_read_calls == 2;
        if (ok) ++passed;
        std::printf("%-22s first=%d second=%d calls=%d  %s\n",
                    "error-then-success", first, second, g_read_calls, ok ? "PASS" : "FAIL");
        // The successful read must have written 160 samples into the buffer.
        if (buf[0] != 0x1234 || buf[159] != 0x1234) {
            std::printf("  note: success read did not fill the buffer\n");
            --passed;
        }
    }

    std::printf("RESULT %d/%d\n", passed, total);
    return passed == total ? 0 : 1;
}
