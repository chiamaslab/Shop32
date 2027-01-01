// Shop32 optical bench test. Loose components only. Never use on a carrier.
// Only one optocoupler and one fixture. Shutdown may produce full brightness.
#include <Arduino.h>
#include <Wire.h>
#include <cstdlib>
#include <cstring>
#include <cmath>

#if !CONFIG_IDF_TARGET_ESP32S3
#error "Select ESP32-S3 and verify GPIO 15, 16, 17 and 18 on the actual board."
#endif

// Direct push-pull matches the normal PCA output. Test circuit uses the
// S3's own 3V3, no other logic source. GPIO16 is wired DIRECTLY to OE in PCA mode.
constexpr uint8_t kPwm = 15, kOE = 16, kSCL = 17, kSDA = 18;
constexpr uint8_t kAddr = 0x40, kMode1 = 0x00, kMode2 = 0x01;
constexpr uint8_t kPre = 0xfe, kPWM0 = 0x06, kMode2Value = 0x05;
constexpr uint32_t kIdleMs = 120000;
enum Source { IDLE, DIRECT, PCA };
Source active = IDLE;
bool attached = false, i2cReady = false;
uint8_t prescale = 0;
uint32_t directHz = 0, lastCommand = 0, lastPoll = 0;
unsigned ticks = 4096;

bool writeBlock(uint8_t reg, const uint8_t *data, size_t n) {
  Wire.beginTransmission(kAddr);
  bool ok = Wire.write(reg) == 1 && Wire.write(data, n) == n;
  return Wire.endTransmission() == 0 && ok;
}

bool checkBlock(uint8_t reg, const uint8_t *data, size_t n) {
  Wire.beginTransmission(kAddr);
  if (Wire.write(reg) != 1) {
    Wire.endTransmission();
    return false;
  }
  if (Wire.endTransmission(false) || Wire.requestFrom(kAddr, n) != n) return false;
  for (size_t i = 0; i < n; ++i) if (Wire.read() != data[i]) return false;
  return true;
}

bool pcaConfigOK() {
  const uint8_t modes[] = {0x20, kMode2Value};
  return checkBlock(kMode1, modes, 2) && checkBlock(kPre, &prescale, 1);
}

bool pcaDuty(unsigned value, bool write) {
  // Full-on and full-off bits implement the two DC endpoints.
  const uint8_t data[] = {0, uint8_t(value == 4096 ? 0x10 : 0),
                         uint8_t(value), uint8_t(value == 0 ? 0x10 : (value >> 8) & 15)};
  return (!write || writeBlock(kPWM0, data, sizeof data)) &&
         checkBlock(kPWM0, data, sizeof data);
}

bool initPCA() {
  if (!i2cReady) {
    i2cReady = Wire.begin(kSDA, kSCL, 100000);
    if (!i2cReady) return false;
    Wire.setTimeOut(25);
  }
  // Set disabled output HIGH before programming the oscillator.
  const uint8_t sleep = 0x30, wake = 0x20;
  if (!writeBlock(kMode2, &kMode2Value, 1) || !writeBlock(kMode1, &sleep, 1)) return false;
  delay(2);
  if (!writeBlock(kPre, &prescale, 1) || !writeBlock(kMode1, &wake, 1)) return false;
  delay(2);
  // A complete LED0 write with OCH=0 clears any retained restart flag.
  if (!pcaDuty(4096, true) || !pcaConfigOK()) return false;
  digitalWrite(kOE, LOW);
  return true;
}

void stopTest(const char *why) {
  digitalWrite(kOE, HIGH);
  if (attached) {
    ledcDetach(kPwm);
    attached = false;
  }
  pinMode(kPwm, OUTPUT);
  digitalWrite(kPwm, HIGH);
  active = IDLE;
  Serial.printf("STOP %s. Request release only. Verify actual light state.\n", why);
}

bool directDuty(unsigned value) {
  // Arduino maps the all-ones code to full on. At 13 bits, 4095/4096
  // is 8190 and 4096/4096 is 8191, mapped to 8192 by the core.
  const unsigned count = value == 4096 ? 8191 : 2 * value;
  if (!ledcWrite(kPwm, count)) return false;
  delay(3);
  return ledcRead(kPwm) == 2 * value && (!value || ledcReadFreq(kPwm) == directHz);
}

double nominalHz() {
  return active == PCA ? 25000000.0 / (4096.0 * (prescale + 1)) : double(directHz);
}

const char *sourceName() {
  return active == PCA ? "PCA0" : "DIRECT";
}

void status() {
  if (active == IDLE) {
    Serial.println("STOPPED. Choose a bench mode only after checking wiring.");
    return;
  }
  Serial.printf("%s, pre=%u (0=direct), nominal %.3f Hz, HIGH %u/4096 (%.3f%%), %.3f us per nominal period%s\n",
                sourceName(), unsigned(prescale), nominalHz(), ticks, ticks * 100.0 / 4096,
                ticks * 1e6 / (4096 * nominalHz()), (ticks == 0 || ticks == 4096) ? " DC" : "");
}

void arm(const char *mode) {
  if (active != IDLE) return stopTest("Stop before switching modes. Re-arm explicitly");
  ticks = 4096;
  prescale = 0;
  if (!strcmp(mode, "d1") || !strcmp(mode, "d2")) {
    directHz = mode[1] == '1' ? 1000 : 2000;
    if (!ledcSetClockSource(LEDC_USE_XTAL_CLK)) return stopTest("LEDC clock");
    attached = ledcAttach(kPwm, directHz, 13);
    if (!attached || !directDuty(ticks)) return stopTest("LEDC setup");
    active = DIRECT;
  } else if (!strcmp(mode, "p5") || !strcmp(mode, "p4") || !strcmp(mode, "p3")) {
    prescale = uint8_t(mode[1] - '0');
    if (!initPCA()) return stopTest("PCA setup, supply, address or wiring");
    active = PCA;
  } else return stopTest("Unknown mode");
  lastPoll = lastCommand = millis();
  status();
}

void markMeasured(const char *line) {
  // These numbers must come from external instrumentation.
  char *second = nullptr, *end = nullptr;
  const double hz = strtod(line, &second);
  if (second == line || *second != ' ') return stopTest("Use mark Hz high_us");
  const double us = strtod(second + 1, &end);
  const double measured = 4096 * hz * us * 1e-6;
  if (active == IDLE || ticks == 0 || ticks == 4096 || end == second + 1 || *end ||
      !std::isfinite(hz) || !std::isfinite(us) || hz < 100 || hz > 3000 ||
      us <= 0 || measured >= 4096) return stopTest("Need valid non-DC logic measurement");
  Serial.printf("MEASURE,%s,%u,%.3f,%u,%.3f,%.3f,%.2f\n", sourceName(), unsigned(prescale),
                nominalHz(), ticks, hz, us, measured);
  lastCommand = millis();
}

void help() {
  Serial.println("LOOSE ONE-CHANNEL BENCH ONLY. stop/timeout may give FULL light.");
  Serial.println("arm d1 | arm d2 | arm p5 | arm p4 | arm p3 | set 0..4096 | status | mark Hz high_us | stop");
  Serial.println("MEASURE,source,prescale,nominal_Hz,command_ticks,measured_Hz,logic_high_us,measured_ticks");
}

void handle(const char *line) {
  if (!strcmp(line, "stop")) return stopTest("Operator");
  if (!strcmp(line, "status")) return status();
  if (!strcmp(line, "help")) return help();
  if (!strncmp(line, "arm ", 4)) return arm(line + 4);
  if (!strncmp(line, "mark ", 5)) return markMeasured(line + 5);
  if (active == IDLE || strncmp(line, "set ", 4)) return stopTest("Need arm then set");
  const char *s = line + 4;
  const size_t n = strlen(s);
  if (n < 1 || n > 4 || strspn(s, "0123456789") != n) return stopTest("Invalid count");
  unsigned value = unsigned(atoi(s));
  if (value > 4096) return stopTest("Count outside 0..4096");
  if (active == PCA ? !(pcaConfigOK() && pcaDuty(value, true)) : !directDuty(value))
    return stopTest("Output write or readback");
  ticks = value;
  lastCommand = millis();
  status();
}

void setup() {
  pinMode(kOE, OUTPUT);
  digitalWrite(kOE, HIGH);
  pinMode(kPwm, OUTPUT);
  digitalWrite(kPwm, HIGH);
  Serial.begin(115200);
  help();
}

void loop() {
  const uint32_t now = millis();
  if (active != IDLE && now - lastCommand >= kIdleMs) stopTest("120 s idle");
  if (active == PCA && now - lastPoll >= 500) {
    lastPoll = now;
    if (!pcaConfigOK() || !pcaDuty(ticks, false)) stopTest("PCA lost configuration");
  }
  static char line[56];
  static size_t n = 0;
  static bool bad = false;
  if (Serial.available()) {
    int c = Serial.read();
    if (c == '\r' || c == '\n') {
      if (bad) stopTest("Invalid input");
      else if (n) {
        line[n] = 0;
        handle(line);
      }
      n = 0;
      bad = false;
    } else if (c < 32 || c > 126 || n == sizeof(line) - 1) bad = true;
    else if (!bad) line[n++] = char(c);
  }
}
