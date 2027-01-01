#pragma once
struct WireType {
 bool initial=false,fail=false;
 uint8_t ptr=0,regs[256]={};
 bool begin(int s,int c,int h){assert(s==18&&c==17&&h==100000);return true;}
 void setTimeOut(int){}
 void beginTransmission(uint8_t addr){assert(addr==0x40);initial=true;}
 size_t write(uint8_t val){if(initial){initial=false;ptr=val;}else regs[ptr++]=val;return 1;}
 size_t write(const uint8_t *data, size_t count){for(size_t i=0;i<count;i++)write(data[i]);return count;}
 int endTransmission(bool=true){return fail?1:0;}
 size_t requestFrom(uint8_t,size_t n){return n;}
 int read(){return regs[ptr++];}
} Wire;
