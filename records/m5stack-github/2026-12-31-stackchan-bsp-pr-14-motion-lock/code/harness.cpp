#include <atomic>
#include <chrono>
#include <cstdio>
#include <memory>
#include <thread>
#include <mutex>
#define private public
#include "src/utils/motion/motion.h"
#undef private

static std::atomic<uint32_t> fake_ms{1};
uint32_t millis() { return fake_ms.fetch_add(25); }
extern "C" void vTaskDelay(uint32_t) {}
extern "C" BaseType_t xTaskCreate(void (*)(void*), const char*, uint32_t, void*, int, TaskHandle_t*) { return pdPASS; }
extern "C" void vTaskDelete(void*) {}

using namespace stackchan::motion;

class FakeServo : public Servo {
public:
    FakeServo() { set_angle_limit({-1000, 1000}); }
    int angle = 0;
    void set_angle_impl(int a) override { angle = a; }
    bool is_moving_impl() override { return false; }
    void rotate(int) override {}
};

int main() {
    Motion m;
    m.init(std::make_unique<FakeServo>(), std::make_unique<FakeServo>());
    std::atomic<bool> stop{false};
    std::thread reader([&] {
        while (!stop.load()) { (void)m.isYawMoving(); (void)m.isPitchMoving(); }
    });
    std::thread writer([&] {
        while (!stop.load()) { m.move(45, -45, 500); }
    });
    auto start = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - start < std::chrono::seconds(2)) {
        m.update();
    }
    stop = true;
    reader.join();
    writer.join();
    std::puts("done");
    return 0;
}
