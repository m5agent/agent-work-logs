#include "Unit_RTC.h"
#include <cstdio>
int main(){
    int fails=0;
    uint32_t hz[]={50000,100000,200000,400000};
    int scl[]={22,22,32,32}, sda[]={21,21,33,33};
    for (int i=0;i<4;i++) {
        TwoWire w; Unit_RTC rtc; rtc.begin(&w,(uint8_t)scl[i],(uint8_t)sda[i],hz[i]);
        rtc_time_type t(11,58,42); rtc_date_type d(2026,12,29,2);
        rtc.setTime(&t); rtc.setDate(&d);
        rtc_time_type to; rtc_date_type dout;
        rtc.getTime(&to); rtc.getDate(&dout);
        int match = (to.Hours==11 && to.Minutes==58 && to.Seconds==42 && dout.Year==2026 && dout.Month==12 && dout.Date==29);
        printf("custom hz=%u role=%s sda=%d scl=%d init=%d time=%02u:%02u:%02u date=%u-%02u-%02u match=%d\n",
            hz[i], w.is_slave?"slave":"master", w.sda, w.scl, w.init_writes,
            to.Hours,to.Minutes,to.Seconds,dout.Year,dout.Month,dout.Date,match);
        if (w.is_slave || w.sda!=sda[i] || w.scl!=scl[i] || w.freq!=hz[i] || w.init_writes!=3 || !match) fails++;
    }
    { TwoWire w; Unit_RTC rtc; rtc.begin(&w); rtc_time_type t(11,58,42); rtc_date_type d(2026,12,29,2);
      rtc.setTime(&t); rtc.setDate(&d); rtc_time_type to; rtc_date_type dout; rtc.getTime(&to); rtc.getDate(&dout);
      int match=(to.Hours==11&&to.Minutes==58&&to.Seconds==42&&dout.Year==2026&&dout.Month==12&&dout.Date==29);
      printf("default wire role=%s init=%d match=%d\n", w.is_slave?"slave":"master", w.init_writes, match);
      if (w.is_slave || !match) fails++; }
    { Unit_RTC rtc; rtc.begin(); rtc_time_type t(11,58,42); rtc_date_type d(2026,12,29,2);
      rtc.setTime(&t); rtc.setDate(&d); rtc_time_type to; rtc_date_type dout; rtc.getTime(&to); rtc.getDate(&dout);
      int match=(to.Hours==11&&to.Minutes==58&&to.Seconds==42&&dout.Year==2026&&dout.Month==12&&dout.Date==29);
      printf("default global role=%s init=%d match=%d\n", Wire.is_slave?"slave":"master", Wire.init_writes, match);
      if (Wire.is_slave || !match) fails++; }
    printf(fails==0?"PASS\n":"FAIL=%d\n", fails);
    return fails?1:0;
}
