#pragma once
#include <array>
using IPAddress = std::array<uint8_t,4>;
constexpr int ETH_PHY_W5500=1, ETH_PHY_IP101=2, ETH_PHY_ADDR_AUTO=-1, EMAC_CLK_EXT_IN=100, SPI2_HOST=10;
struct FakeEth {
  bool link=false, ip=false;
  bool begin(int phy, int a, int cs, int irq, int rst, int spi, int sck, int miso, int mosi) {
    assert(phy==ETH_PHY_W5500 && a==1 && cs==14 && irq==10 && rst==9 &&
           spi==SPI2_HOST && sck==13 && miso==12 && mosi==11);
    return true;
  }
  bool begin(int phy, int a, int mdc, int mdio, int rst, int clock) {
    assert(phy==ETH_PHY_IP101 && a==-1 && mdc==31 && mdio==52 && rst==51 && clock==EMAC_CLK_EXT_IN);
    return true;
  }
  bool connected() const { return link; }
  bool hasIP() const { return ip; }
  IPAddress localIP() const { return {192,0,2,254}; }
} ETH;
