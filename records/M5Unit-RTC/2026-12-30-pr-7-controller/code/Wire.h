#pragma once
#include <cstdint>
class TwoWire {
public:
    bool is_slave=false; int sda=-1,scl=-1; uint32_t freq=0; int init_writes=0;
    uint8_t regs[0x20]={0};
    uint8_t rd_idx=0, rd_buf[8]={0}; int rd_len=0, rd_pos=0;
    uint8_t tx[8]; int tx_len=0;
    bool begin() { is_slave=false; sda=-1; scl=-1; freq=0; return true; }
        bool begin(int sda_, int scl_, uint32_t freq_=0) { is_slave=false; sda=sda_; scl=scl_; freq=freq_; return true; }
    bool begin(uint8_t slaveAddr, int sda_, int scl_, uint32_t freq_) { (void)slaveAddr; is_slave=true; sda=sda_; scl=scl_; freq=freq_; return true; }
    void beginTransmission(uint8_t) { tx_len=0; }
    void write(uint8_t v) { if(tx_len<8) tx[tx_len++]=v; }
    uint8_t endTransmission(bool stop=true) {
        (void)stop;
        if (is_slave) return 2; // no controller -> writes have no effect
        if (tx_len>=2) { regs[tx[0]]=tx[1]; if (tx[0]==0x00||tx[0]==0x01||tx[0]==0x0D) init_writes++; }
        if (tx_len==1) { rd_idx=tx[0]; }
        if (tx_len>=3 && tx[0]==0x02) { regs[2]=tx[1]; regs[3]=tx[2]; regs[4]=tx[3]; }
        if (tx_len>=5 && tx[0]==0x05) { regs[5]=tx[1]; regs[6]=tx[2]; regs[7]=tx[3]; regs[8]=tx[4]; }
        tx_len=0; return 0;
    }
    int requestFrom(uint8_t, int n) {
        if (is_slave) { rd_len=0; return 0; }
        uint8_t start = rd_idx;
        rd_len = n;
        for (int i=0;i<n;i++) rd_buf[i]= (i<12)?regs[start+i] : 0;
        rd_pos=0; return n;
    }
    int available() { return rd_len-rd_pos; }
    int read() { return rd_pos<rd_len ? rd_buf[rd_pos++] : 0; }
};
inline TwoWire Wire;
