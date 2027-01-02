#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <cstring>

// Four 16-character lines, double-size 3x5 glyphs. Each octal digit holds
// one row from the top down, with its most significant bit at the left.
class StatusScreen {
  static constexpr uint8_t addr = 0x3c;
  uint8_t frame[1024] = {};
  size_t pending = sizeof(frame);
  bool found = false, active = false, lit = false;
  bool turnOn = false, rawDown = false, down = false;
  uint32_t debounceStart = 0, pressedAt = 0, checkedAt = 0;
  char previous[17] = {};
  bool previousRun = false;

  static uint16_t glyph(char c) {
    static constexpr uint16_t nums[] = {
      075557, 026227, 071747, 071717, 055711,
      074717, 074757, 071222, 075757, 075717
    };
    static constexpr uint16_t letters[] = {
      025755, 065656, 034443, 065556, 074647, 074644, 034553,
      055755, 072227, 011152, 055655, 044447, 057755, 065555,
      025552, 065644, 025573, 065655, 034217, 072222, 055557,
      055552, 055775, 055255, 055222, 071247
    };
    if (c >= '0' && c <= '9') return nums[c - '0'];
    if (c >= 'A' && c <= 'Z') return letters[c - 'A'];
    return c == '.' ? 000002 : 0;
  }

  void center(int row, const char *s) {
    unsigned len = strlen(s);
    if (len > 16) len = 16;
    for (unsigned n = 0; n < len; n++) {
      uint16_t bits = glyph(s[n]);
      for (int y = 0; y < 10; y++) {
        int yy = row * 16 + y + 3;
        for (int x = 0; x < 6; x++) {
          int xx = (16 - len) * 4 + n * 8 + x + 1;
          if ((bits >> (14 - (y / 2) * 3 - (x / 2))) & 1)
            frame[(yy >> 3) * 128 + xx] |= 1u << (yy & 7);
        }
      }
    }
  }

  bool packet(uint8_t prefix, const uint8_t *bytes, size_t n) {
    Wire.beginTransmission(addr);
    bool ok = Wire.write(prefix) == 1 && Wire.write(bytes, n) == n;
    return Wire.endTransmission() == 0 && ok;
  }

  bool oledPower(bool show) {
    uint8_t cmd = show ? 0xaf : 0xae;
    return packet(0, &cmd, 1);
  }

public:
  bool begin() {
    // Probe only at startup. The optional display may be absent.
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() != 0) return false;
    // SSD1306, 128x64, internal charge pump, horizontal addressing, off.
    const uint8_t init[] = {0xae,0xd5,0x80,0xa8,63,0xd3,0,0x40,0x8d,0x14,
                            0x20,0,0xa1,0xc8,0xda,0x12,0x81,0x5f,0xd9,0xf1,
                            0xdb,0x40,0xa4,0xa6,0x2e};
    found = packet(0, init, sizeof(init));
    return found;
  }

  // A single small transfer per call keeps serial and PCA checks responsive.
  // 'status' is the Ethernet address or a short uppercase diagnostic.
  bool service(uint32_t now, bool pressed, const char *title, const char *status, bool run) {
    if (!found) return true;
    if (pressed != rawDown) {
      rawDown = pressed;
      debounceStart = now;
    }
    if (rawDown != down && now - debounceStart >= 30) {
      down = rawDown;
      if (down) {
        active = true;
        pressedAt = now;
      }
    }
    if (!active) return true;
    if (now - pressedAt >= 15000) {
      active = lit = turnOn = false;
      pending = sizeof(frame);
      return oledPower(false);
    }
    if (pending < sizeof(frame)) {
      if (!packet(0x40, frame + pending, 16)) return false;
      pending += 16;
      return true;
    }
    if (turnOn) {
      turnOn = false;
      lit = true;
      return oledPower(true);
    }
    if (!lit || now - checkedAt >= 250) {
      checkedAt = now;
      if (!lit || previousRun != run || strcmp(previous, status)) {
        previousRun = run;
        snprintf(previous, sizeof(previous), "%s", status);
        memset(frame, 0, sizeof(frame));
        center(0, title);
        center(1, "ETHERNET");
        center(2, previous);
        center(3, run ? "RUN HIGH" : "RUN LOW");
        const uint8_t window[] = {0x21,0,127,0x22,0,7};
        pending = 0;
        // On the first wake, load the fresh image before lighting the panel.
        turnOn = !lit;
        return packet(0, window, sizeof(window));
      }
    }
    return true;
  }

  bool available() const { return found; }

  void disable() {
    active = found = false;
    // Stop sending. The panel may retain its last image.
  }
};
