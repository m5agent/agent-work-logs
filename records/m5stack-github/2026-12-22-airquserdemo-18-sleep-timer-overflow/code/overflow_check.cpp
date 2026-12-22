#include <cstdint>
#include <cstdio>
#include <cstdlib>

int main(int argc, char **argv) {
    volatile int sleepInterval = argc > 1 ? atoi(argv[1]) : 3600;
    int product = sleepInterval * 1000000;
    uint64_t wake = (uint64_t)product;
    printf("interval=%d product_as_int=%d wake_us=%llu years=%.1f\n",
           (int)sleepInterval, product,
           (unsigned long long)wake, (double)wake / 1e6 / 86400 / 365.25);
    return 0;
}

