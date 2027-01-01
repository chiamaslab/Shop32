// Host execution of the actual sketch with deterministic substitutes for Arduino I/O.
#include "../../Shop32Test.ino"
#include <algorithm>

void send(const std::string &line) {
  Serial.input = line + "\r\n";
  while (!Serial.input.empty()) loop();
}
void advance(unsigned ms) {
  for (unsigned n=0; n<ms; n++) loop();
}
void checkRun(bool running) {
  assert(armed == running && runOut == (running ? HIGH : LOW));
}
void checkChannel(unsigned n, unsigned duty) {
  uint8_t *r = Wire.banks[(n-1)/16] + 6 + ((n-1)%16)*4;
  unsigned on = r[0] + 256 * r[1], off = r[2] + 256 * r[3];
  assert(on==(duty==4096 ? 4096 : 0));
  assert(off==(duty==0 ? 4096 : duty%4096));
}
int main(int argc, char **) {
  Wire.oled = (argc==1);
  setup();
  checkRun(false);
  assert(!Wire.on);
#if CONFIG_IDF_TARGET_ESP32S3
  assert(runPin==16 && buttonPin==15 && Wire.sda==18 && Wire.scl==17);
#else
  assert(runPin==22 && buttonPin==26 && Wire.sda==23 && Wire.scl==21);
#endif
  send("set 1 0"); checkRun(false);
  send("arm"); checkRun(true);
  for (unsigned n=1; n<=32; n++) checkChannel(n,0);
  for (unsigned duty : {1,1792,2048,4095,4096,0}) {
    for (unsigned n=1; n<=32; n++) {
      send("set " + std::to_string(n) + " " + std::to_string(duty));
      checkRun(true);
      checkChannel(n,duty);
    }
  }
  send("set 17 1234"); checkChannel(17,1234);
  send("stop"); checkRun(false);
  send("arm"); checkChannel(17,0);
  for (auto cmd: {"set 0 0", "set 33 0", "set 1 4097", "set 1 -1", "set 1 2 extra",
                  "set 1 2\t", "set 12x34", "arm now", "abc123456789012345678901234567890"}) {
    send("arm"); checkRun(true);
    send(cmd); checkRun(false);
  }
  for (unsigned n : {0,1}) {
    Wire.available[n] = false;
    send("arm"); checkRun(false);
    Wire.available[n] = true;
  }
  send("arm"); Wire.corrupt=true;
  send("set 32 190"); checkRun(false);
  Wire.corrupt=false;
  send("arm"); Wire.banks[1][1] ^= 1;
  advance(252); checkRun(false);
  send("arm"); Wire.available[0]=false;
  advance(252); checkRun(false);
  Wire.available[0]=true;

  tick = 0xfffffc00u;
  send("arm"); checkRun(true);
  send("status"); assert(!strcmp(netInfo,"NO LINK"));
  ETH.link=true;
  send("status"); assert(!strcmp(netInfo,"WAITING DHCP"));
  ETH.ip=true;
  send("status"); assert(!strcmp(netInfo,"192.0.2.254"));
  buttonLevel=LOW; advance(10); buttonLevel=HIGH; advance(120); assert(!Wire.on);
  buttonLevel=LOW; advance(140); checkRun(true);
  if (Wire.oled) {
    assert(Wire.on);
    assert(std::count(Wire.pixels,Wire.pixels+1024,0)<900);
    uint8_t before[1024]; memcpy(before,Wire.pixels,1024);
    ETH.link=false; advance(900);
    assert(Wire.on && !strcmp(netInfo,"NO LINK"));
    assert(memcmp(before,Wire.pixels,1024));
    // A repeat press extends the timer, holding the switch alone does not.
    advance(12000); buttonLevel=HIGH; advance(80); buttonLevel=LOW; advance(3000);
    assert(Wire.on);
  }
  advance(16000);
  assert(!Wire.on);
  checkRun(true);
  tick = lastCommand + 119999u;
  send("status"); checkRun(true);
  tick++; loop(); checkRun(false);
  if (Wire.oled) {
    buttonLevel=HIGH; advance(100);
    send("arm");
    Wire.oled=false; buttonLevel=LOW; advance(100);
    checkRun(false);
  }
  printf("%s / %s / PASS\n",kTitle,argc==1 ? "OLED" : "no OLED");
}
