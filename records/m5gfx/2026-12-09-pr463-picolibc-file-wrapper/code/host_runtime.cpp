// Host-level runtime check that the selected wrapper still opens, reads,
// seeks and reports failure on a missing path (glibc defines __FILE_defined).
#include <cstdio>
#include <cstdint>
#include <type_traits>
#include "lgfx/v1/misc/DataWrapper.hpp"

int main()
{
    FILE* f = fopen("/tmp/host_probe.txt", "wb");
    fwrite("ABCDEFGH", 1, 8, f);
    fclose(f);

    printf("file_wrapper_selected=%d\n",
        (int)std::is_base_of<lgfx::v1::DataWrapperT<FILE>, lgfx::v1::DataWrapperT<void> >::value);
    lgfx::v1::DataWrapperT<void> dw;
    printf("open_existing=%d\n", (int)dw.open("/tmp/host_probe.txt"));
    uint8_t buf[8] = {0};
    int n = dw.read(buf, 4);
    printf("read1=%d data=%.4s\n", n, (char*)buf);
    printf("tell=%d\n", (int)dw.tell());
    printf("seek2=%d\n", (int)dw.seek(2));
    n = dw.read(buf, 2);
    printf("read2=%d data=%.2s\n", n, (char*)buf);
    dw.close();
    printf("open_missing=%d\n", (int)dw.open("/tmp/definitely_missing_463.bin"));
    return 0;
}
