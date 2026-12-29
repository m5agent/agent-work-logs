#include <M5HAL_v2.hpp>
#include <lhal/v2/boards/m5stack/candidates.hpp>
#include <cstdio>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

extern "C" void app_main(void)
{
    auto& hal = m5::hal::v2::getDefaultHal();
    lhal::v2::boards::m5stack::AutoBoard board;
    const auto status = board.begin(hal);
    std::printf("M5HAL_PROBE_BEGIN status=%d name=%s board=%u panel=%u touch=%u err=%s\n",
                static_cast<int>(status), board.name(), static_cast<unsigned>(board.boardId()),
                static_cast<unsigned>(board.panelKind()), static_cast<unsigned>(board.touchState()),
                board.lastError());
    std::fflush(stdout);
    if (status != lhal::v2::boards::AutoDetectStatus::Ok || board.displayCount() == 0) {
        std::printf("M5HAL_PROBE_FAIL display=%u\n", static_cast<unsigned>(board.displayCount()));
        std::fflush(stdout);
        while (true) vTaskDelay(pdMS_TO_TICKS(1000));
    }
    auto display = board.display(0);
    const lhal_if_v2_status_t clear = display.fillRect(lhal_if_v2_image_rect_t{0, 0, 320, 240}, 0x001Fu);
    const lhal_if_v2_status_t rect  = display.fillRect(lhal_if_v2_image_rect_t{60, 50, 200, 140}, 0xF800u);
    lhal_if_v2_status_t backlight = board.backlightCount() ? board.backlight(0).setLevel(65535u) : LHAL_IF_V2_CLOSED;
    std::printf("M5HAL_PROBE_DRAW clear=%d rect=%d backlight=%d display=%u backlight_count=%u\n",
                static_cast<int>(clear), static_cast<int>(rect), static_cast<int>(backlight),
                static_cast<unsigned>(board.displayCount()), static_cast<unsigned>(board.backlightCount()));
    std::fflush(stdout);
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
