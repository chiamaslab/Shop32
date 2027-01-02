// Shop32 Rev F serial bench test. Optical power loss may give full light.
// Connect host USB alone for commands. Never power USB and PoE together.
#include <Arduino.h>
#include <Wire.h>
#include <ETH.h>
#include <cstdlib>
#include <cstring>
#include "StatusScreen.h"

#if CONFIG_IDF_TARGET_ESP32S3
constexpr int kSda = 18, kScl = 17, kRun = 16, kStatus = 15;
constexpr const char *kTitle = "SHOP32 F  S3";
#elif CONFIG_IDF_TARGET_ESP32P4
constexpr int kSda = 23, kScl = 21, kRun = 22, kStatus = 26;
constexpr const char *kTitle = "SHOP32 F  P4";
#else
#error "Select ESP32-S3 or ESP32-P4. Verify the module before flashing."
#endif
constexpr uint8_t kMode1 = 0x00, kMode2 = 0x01, kPre = 0xfe;
// 25 MHz nominal -> 1017 Hz. Measure each module. Use 4 on a slow bank and retest.
constexpr uint8_t kPrescale[2] = {5, 5};
constexpr uint8_t kDisabledHigh = 0x05;  // MODE2 OUTDRV=1, OUTNE=01
constexpr uint32_t kTimeoutMs = 120000;
const char *stopReason = "Boot";
constexpr uint8_t kFirst = 0x40, kLast = 0x41;
bool armed = false, busOK = false;
bool ethernet = false;
char netInfo[17] = "NO LINK";
StatusScreen screen;

void networkStatus() {
  if (!ethernet) strcpy(netInfo, "ETH ERROR");
  else if (!ETH.connected()) strcpy(netInfo, "NO LINK");
  else if (!ETH.hasIP()) strcpy(netInfo, "WAITING DHCP");
  else {
    IPAddress ip = ETH.localIP();
    snprintf(netInfo, sizeof(netInfo), "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
  }
}

uint32_t lastCommand = 0, lastPoll = 0;

void disarm(const char *reason) {
  digitalWrite(kRun, LOW);  // Release NMOS. Carrier pull-up drives OE high.
  armed = false;
  stopReason = reason;
  Serial.printf("DISARMED  %s\n", reason);
}

bool writeBytes(uint8_t addr, uint8_t reg, const uint8_t *data, size_t count) {
  Wire.beginTransmission(addr);
  bool ok = Wire.write(reg) == 1 && Wire.write(data, count) == count;
  return Wire.endTransmission() == 0 && ok;
}

bool matches(uint8_t addr, uint8_t reg, const uint8_t *data, size_t count) {
  Wire.beginTransmission(addr);
  if (Wire.write(reg) != 1) {
    Wire.endTransmission();
    return false;
  }
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(addr, count) != count) return false;
  for (size_t i = 0; i < count; ++i)
    if (Wire.read() != data[i]) return false;
  return true;
}

bool bankOK(uint8_t addr) {
  const uint8_t modes[] = {0x20, kDisabledHigh}; // AI, non-inverted, OE high drives HIGH.
  return matches(addr, kMode1, modes, 2) && matches(addr, kPre, &kPrescale[addr - kFirst], 1);
}

bool drive(uint8_t addr, unsigned index, unsigned ticks) {
  // Logic HIGH releases DIM. Use explicit endpoint flags on a 4096-count period.
  const uint8_t reg = 0x06 + 4 * index;
  const uint8_t data[] = {0, uint8_t(ticks == 4096 ? 0x10 : 0),
                          uint8_t(ticks), uint8_t(ticks == 0 ? 0x10 : (ticks >> 8) & 15)};
  return writeBytes(addr, reg, data, 4) && matches(addr, reg, data, 4);
}

bool initializeBank(uint8_t addr) {
  const uint8_t sleepAI = 0x30, wakeAI = 0x20;
  if (!writeBytes(addr, kMode1, &sleepAI, 1)) return false;
  delay(2);
  if (!writeBytes(addr, kPre, &kPrescale[addr - kFirst], 1) || !writeBytes(addr, kMode1, &wakeAI, 1))
    return false;
  delay(2); // >500 us oscillator startup. Overwrite old settings instead of replaying them.
  for (unsigned i = 0; i < 16; ++i)
    if (!drive(addr, i, 0)) return false;
  return true;
}

bool prepare() {
  digitalWrite(kRun, LOW);
  armed = false;
  if (!busOK) return false;
  // Set both disabled levels first, even if one bank is missing.
  // Power-on defaults drive LOW until MODE2 is configured.
  bool ready = true;
  for (uint8_t addr = kFirst; addr <= kLast; ++addr) {
    if (!writeBytes(addr, kMode2, &kDisabledHigh, 1) ||
        !matches(addr, kMode2, &kDisabledHigh, 1)) ready = false;
  }
  return ready && initializeBank(kFirst) && initializeBank(kLast)
               && bankOK(kFirst) && bankOK(kLast);
}

void command(const char *line) {
  if (!strcmp(line, "status")) {
    networkStatus();
    Serial.printf("%s  %s  RUN %s  OLED %s\n", kTitle, netInfo, armed ? "HIGH" : "LOW",
                  screen.available() ? "available" : "unavailable");
    if (!armed) Serial.printf("Last stop: %s\n", stopReason);
    else {
      const uint32_t elapsed = millis() - lastCommand;
      const uint32_t left = elapsed < kTimeoutMs ? kTimeoutMs - elapsed : 0;
      Serial.printf("Idle timeout in %lu ms (RUN low, release expected)\n", (unsigned long)left);
    }
  } else if (!strcmp(line, "stop")) {
    disarm("STOP");
  } else if (!strcmp(line, "arm")) {
    if (!prepare()) return disarm("Check both banks, bus and 3V3");
    lastCommand = lastPoll = millis();
    armed = true;
    digitalWrite(kRun, HIGH);
    Serial.println("ARMED  All channels set to zero");
  } else {
    char channel[3], duty[5], space, extra;
    if (strncmp(line, "set ", 4) ||
        sscanf(line + 4, "%2[0123456789]%c%4[0123456789]%c",
               channel, &space, duty, &extra) != 3 || space != ' ')
      return disarm("Use set CH RAW");
    const unsigned ch = atoi(channel), raw = atoi(duty);
    if (ch < 1 || ch > 32 || raw > 4096) return disarm("Out of range");
    if (!armed) return disarm("Send arm first");
    if (millis() - lastCommand >= kTimeoutMs) return disarm("120 s idle");
    if (!bankOK(kFirst) || !bankOK(kLast)) return disarm("Bank check failed");
    if (!drive(kFirst + (ch - 1) / 16, (ch - 1) % 16, raw))
      return disarm("PWM write or readback failed");
    lastCommand = millis();
    Serial.printf("CH%02u  %u/4096 high\n", ch, raw);
  }
}

void setup() {
  pinMode(kRun, OUTPUT);
  digitalWrite(kRun, LOW);
  pinMode(kStatus, INPUT_PULLUP);  // External pull-up also fitted on Rev F.
  Serial.begin(115200);
  busOK = Wire.begin(kSda, kScl, 100000);
  Wire.setTimeOut(25);
  disarm(prepare() ? "Both banks ready" : "Check both banks, bus and 3V3");
  Serial.println(busOK && screen.begin() ? "OLED present" : "OLED unavailable");
#if CONFIG_IDF_TARGET_ESP32S3
  // W5500, CS/INT/RST 14/10/9, SCLK/MISO/MOSI 13/12/11.
  ethernet = ETH.begin(ETH_PHY_W5500, 1, 14, 10, 9, SPI2_HOST, 13, 12, 11);
#elif CONFIG_IDF_TARGET_ESP32P4
  // IP101GRI on the narrow ETH board. Generic P4 variant routes RMII clock to 50.
  ethernet = ETH.begin(ETH_PHY_IP101, ETH_PHY_ADDR_AUTO, 31, 52, 51, EMAC_CLK_EXT_IN);
#endif
  Serial.println("arm | set CH(1..32) RAW(0..4096) | stop | status");
}

void loop() {
  static char line[32];
  static size_t n = 0;
  static bool discard = false;
  uint32_t now = millis();
  if (armed && now - lastCommand >= kTimeoutMs) disarm("120 s idle");
  if (armed && now - lastPoll >= 250) {
    lastPoll = now;
    if (!bankOK(kFirst) || !bankOK(kLast)) disarm("Bank check failed");
  }
  static uint32_t lastNet = 0;
  if (now - lastNet >= 500) {
    lastNet = now;
    networkStatus();
  }
  if (!screen.service(now, digitalRead(kStatus) == LOW, kTitle, netInfo, armed)) {
    screen.disable();
    Serial.println("OLED unavailable. Check PCA bus separately.");
    if (armed && (!bankOK(kFirst) || !bankOK(kLast))) disarm("Bank check failed");
  }
  int c = Serial.read();
  if (c < 0) { delay(1); return; }
  if (c == '\n' || c == '\r') {
    line[n] = 0;
    if (n && !discard) command(line);
    n = 0;
    discard = false;
  } else if (!discard) {
    if (n == sizeof(line) - 1 || c < 32 || c > 126) {
      discard = true;
      disarm("Bad serial line");
    } else line[n++] = char(c);
  }
}
