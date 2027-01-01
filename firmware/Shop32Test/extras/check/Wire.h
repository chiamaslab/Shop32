#pragma once
// Byte store for PCA transfers, plus the subset of SSD1306 writes used by this sketch.
struct FakeWire {
  int sda = 0, scl = 0, addr = 0, reg = 0;
  bool available[2] = {true, true};
  bool corrupt = false, oled = true, on = false;
  uint8_t banks[2][256] = {}, pixels[1024] = {};
  size_t nextByte = 0;
  std::vector<uint8_t> tx;
  bool begin(int d, int c, unsigned hz) { sda=d; scl=c; assert(hz==100000); return true; }
  void setTimeOut(int ms) { assert(ms==25); }
  void beginTransmission(uint8_t dst) {
    addr=dst;
    assert(addr==0x40 || addr==0x41 || addr==0x3c);
    tx.clear();
  }
  size_t write(uint8_t x) { tx.push_back(x); return 1; }
  size_t write(const uint8_t *p, size_t n) { tx.insert(tx.end(), p, p+n); return n; }
  int endTransmission(bool stop=true) {
    if (addr==0x3c) {
      if (!oled) return 2;
      if (tx.empty()) return 0;
      if (tx[0]==0x40) {
        assert(tx.size()==17);
        for (size_t n=1; n<tx.size(); n++) {
          assert(nextByte<sizeof(pixels));
          pixels[nextByte++]=tx[n];
        }
      } else {
        assert(tx[0]==0);
        if (tx[1]==0x21) nextByte = 0;
        if (tx[1]==0xae) on=false;
        if (tx[1]==0xaf) { assert(nextByte==1024); on=true; }
      }
      return 0;
    }
    if (!available[addr-0x40]) return 2;
    reg=tx.at(0);
    assert(stop || tx.size()==1);
    for (size_t n=1; n<tx.size(); n++) banks[addr-0x40][reg++]=tx[n];
    return 0;
  }
  size_t requestFrom(uint8_t a, size_t n) { assert(a==addr); return n; }
  int read() { return banks[addr-0x40][reg++] ^ (corrupt ? 1 : 0); }
} Wire;
