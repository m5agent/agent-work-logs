#include <cstdio>
#include <type_traits>
#include "M5GFX.h"

extern "C" void app_main(void)
{
    std::printf("M5GFX463 file_wrapper=%d\n",
        (int)std::is_base_of<lgfx::v1::DataWrapperT<FILE>, lgfx::v1::DataWrapperT<void> >::value);
    lgfx::v1::DataWrapperT<void> dw;
    bool opened = dw.open("/no_such_dir/missing_font.bin");
    std::printf("M5GFX463 open_missing=%d\n", (int)opened);
    std::printf("M5GFX463 done\n");
}
