#include "MODULE_4_20MA.h"
static void put(const char* str) {
    unsigned n=0;
    while (str[n]) ++n;
    register long fd asm("x0")=1;
    register const char* data asm("x1")=str;
    register long len asm("x2")=n;
    register long syscall asm("x8")=64;
    asm volatile("svc #0" : "+r"(fd) : "r"(data),"r"(len),"r"(syscall) : "memory", "cc");
}
static void printNum(unsigned num) {
    char text[12];
    char* start=text+11;
    *start=0;
    do { *--start=char('0'+num%10); num/=10; } while (num);
    put(start);
}
static int test() {
    MODULE_4_20MA meter;
    unsigned mismatches=0;
    const unsigned rates[]={100000,400000,1000000,0,255,256,100000};
    for(unsigned i=0;i<7;++i) {
        unsigned rate=rates[i];
        Wire.forwarded_hz=~rate;
        bool result=i==6 ? meter.begin() : meter.begin(&Wire, MODULE_4_20MA_ADDR, 12, 11, rate);
        if(!result)return 2;
        const unsigned got=Wire.forwarded_hz;
        put(rate==got?"PASS ":"FAIL ");put(i==6?"default=":"requested=");printNum(rate);
        put(" forwarded=");printNum(got);put("\n");
        mismatches += (got!=rate);
    }
    return mismatches?1:0;
}
extern "C" [[noreturn]] void _start() {
    const int result=test();
    register long code asm("x0")=result;
    register long syscall asm("x8")=93;
    asm volatile("svc #0" : "+r"(code) : "r"(syscall) : "memory","cc");
    __builtin_unreachable();
}
