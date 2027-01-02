# Shop32 Rev F bench firmware

**Read the [Rev F setup and state table](../README.md) first.** Keep fixtures disconnected for initial testing. STOP and the 120 s inactivity timeout may produce full brightness. ARM requests darkness on every channel. Leave JP4 closed in NORMAL. Never attach USB and powered Ethernet together.

This Arduino sketch checks both PWM banks, Ethernet and the optional display. It accepts commands through the controller's serial port only. It makes a DHCP request on the wired network and runs no network command server. There are no Wi-Fi credentials. Uploading it replaces any Tasmota installation on that controller. Use a spare host or save the existing firmware and settings first.

**Start with the fixtures disconnected.** The hardware FULL switch or loss of optical drive can let a powered fixture reach full brightness, even when the sketch says RUN LOW. A dark fixture can still be energized. Isolate fixture power before wiring. Screen readings show software state only. SW1 and JP4 are mechanical. Restoring both to NORMAL can resume the active PWM command immediately.

## Before connecting a computer

1. Match the narrow Waveshare controller and its actual silicon revision to the build. Use one host at J11 and leave J14 empty. Match VBUS to pin 40. The S3 has USB and LAN together at the top. The narrow P4 has USB at the top and LAN at the bottom. The ESP32-P4-NANO requires a different adapter and firmware pin map.
2. With power off, fit JP3 1–2 and leave JP1 and JP2 open for USB or PoE. Disconnect X9. Use one supply at a time. Unplug PoE before connecting the host's USB-C. For Ethernet during a serial test, use a verified non-PoE data port. The [S3 schematic](https://files.waveshare.com/wiki/ESP32-S3-ETH/ESP32-S3-ETH-Schematic.pdf) joins USB VBUS to the PoE module output before the onboard diode. Changing JP1 cannot separate those sources.
3. Check supply capacity, reverse feed, the actual S3 diode and temperature rise under the proposed load before powering from a computer. Start with one optical channel populated and an independently qualified USB supply. All populated channels can draw their highest optical current at power-up or while armed at zero. Follow the package bench plan before scaling up.
4. Confirm PCA9685 A at 0x40 with all address straps open and B at 0x41 with A0 closed. Keep [V+ bridges](https://learn.lonelybinary.com/manuals/pca9685/v-plus-and-vcc) open. Leave both PWM module USB and screw power inputs empty. Use 3.3 V logic throughout.
5. If fitted, J15 takes a 128 × 64 I²C [SSD1306](https://cdn-shop.adafruit.com/datasheets/SSD1306.pdf) module with internal charge pump at 7-bit address 0x3C. Check pin order 1 GND, 2 3V3, 3 SCL, 4 SDA before inserting. Some modules swap GND and VCC. Confirm all bus pull-ups go to 3.3 V. Check the combined pull-up resistance and bus waveform with the OLED mounted.

## Target selection

The sketch chooses pins at compile time. The numbers below are GPIO numbers. J11 uses the same physical contacts for either controller.

| Signal | J11 | S3-ETH | P4-ETH |
|---|---:|---:|---:|
| SDA | 31 | 18 | 23 |
| SCL | 34 | 17 | 21 |
| RUN high enables PWM | 32 | 16 | 22 |
| SW2 status button, active low | 29 | 15 | 26 |

- **S3** uses hardware USB CDC and the [onboard W5500](https://docs.waveshare.com/ESP32-S3-ETH/Development-Environment-Setup-Arduino) on SPI2. The pins are SCLK 13, MISO 12, MOSI 11, CS 14, INT 10 and RST 9. Leave the camera disconnected and reserve GPIO15 / 16 for the carrier. Check the bus at cold start and reset. The [S3 datasheet](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf#page=18) documents power-up pulses on these GPIOs.
- **Narrow P4** uses the USB-to-UART bridge with USB CDC on boot disabled. The [P4 board schematic](https://files.waveshare.com/wiki/ESP32-P4-ETH/ESP32-P4-ETH-datasheet.pdf#page=1) shows an IP101GRI with MDC 31, MDIO 52, reset 51 and external clock 50. The sketch requests PHY address detection. The generic P4 variant supplies the RMII pin mapping. Keep GPIO26 as an input and leave [full-speed USB OTG](https://documentation.espressif.com/esp32-p4_datasheet_en.pdf#page=77) unused.
- **Both** use Wire at 100 kHz. The hardware pulls RUN low by default. Both banks must initialize, all 32 channels must read back at zero, and the mode and prescale checks must pass before the sketch drives RUN high. The S3 and P4 binaries are different.

## Test procedure

Use a serial monitor at 115200 baud with newline enabled. Send commands one at a time. If the first messages were missed, send `status`.

| Command or action | Check |
|---|---|
| Power up | RUN should settle low and OE high. Check both banks for a low default before MODE2 configuration, followed by high outputs. The optional screen stays dark. |
| Tap SW2 | The display shows the target, Ethernet address or link diagnostic, and RUN state. It goes dark 15 seconds after the last press. Holding the button down does not renew the timer. |
| `status` | The serial port reports the host, wired IPv4 address or diagnostic, and RUN, with time remaining or the last stop reason. Compare the IP against the DHCP lease. |
| `arm` | Reinitialize and check both banks, then enable at zero. Measure RUN high and OE low. |
| `set 1 0` | The PCA output for channel 1 stays low. In NORMAL its optocoupler should pull the DIM pair low. |
| `set 1 1761` | Optional 43% high time for comparison with ShopFour on Fixture A. |
| `set 1 2048` | 50% high, nominal 1,017 Hz. Measure at TP6 with fixtures detached. Repeat with `set 17 2048` on B. [Frequency adjustment](../README.md#minimum-check-after-assembly) |
| Move SW1 to FULL | On a controlled bench load confirm both optical anode feeds open. Also test the panel override separately if fitted. The Ethernet connection and PWM logic should stay active. The display does not report SW1. |
| Return SW1 to NORMAL | Verify the commanded PWM resumes. |
| `set 1 4096` | Steady high should release the DIM pair. |
| `stop` | RUN should immediately go low on command processing, OE high and configured PWM outputs high. Check this with SW1 in NORMAL. |

The command `set CH RAW` uses channels 1–16 on A and 17–32 on B. Each setting is a high-time count from 0 through 4096. Endpoints use the [PCA9685 full-off and full-on flags](https://www.nxp.com/docs/en/data-sheet/PCA9685.pdf#page=21). Only the addressed channel changes. Populate and verify channel 17 before testing the second bank's optical path.

Check a PoE-only cold boot separately with USB and X9 removed, JP1 and JP2 open and JP3 on 1–2. SW2 can show the address while RUN stays low. Network status alternates between ETH ERROR, NO LINK, WAITING DHCP and the assigned address according to the observed interface state. The sketch never arms itself. Check X9 and PoE supply limits separately before using either configuration at full load.

## Failure and timeout behavior

The sketch drops RUN on invalid commands, failed PCA operations, failed readback or 120 seconds without a successful `arm` or `set`. Neither `status` nor SW2 renews that timer. Mode and prescale are checked every 250 ms while armed. Ethernet loss does not immediately change RUN. The display is optional. A missing display at boot permits headless operation. A display-only failure disables display updates until reboot and immediately checks both banks while armed. A shared bus failure can still drop RUN.

None of these software checks guarantees the state at a fixture. A CPU hang, wiring fault, controller power loss or SW1 movement can override the expected behavior. Keep independent control of fixture power.

## Reproduce the checks

These commands were compiled from the sketch directory with Arduino CLI 1.6.1 and Arduino-ESP32 3.3.4. Wire and ETH come with that core. The display driver is in [StatusScreen.h](StatusScreen.h).

```sh
arduino-cli compile --warnings all -b esp32:esp32:esp32s3:FlashSize=16M,USBMode=hwcdc,CDCOnBoot=cdc .
arduino-cli compile --warnings all -b esp32:esp32:esp32p4:FlashSize=32M,CDCOnBoot=default .
```

| Build | Program bytes | Global data bytes |
|---|---:|---:|
| ESP32-S3 | 582,107 | 27,072 |
| ESP32-P4, older target | 581,894 | 27,748 |

The compiler emitted warnings from the installed framework headers. **The local P4 package has CONFIG_ESP32P4_REV_MAX_FULL set to 199.** This check excludes v3.x silicon. Check [Waveshare's revision guidance](https://docs.waveshare.com/ESP32-P4-ETH/FAQ), use a matching core, revision and flash size and rebuild. Never force a mismatched upload.

The included [desktop check](extras/check/check.cpp) uses stand-ins for serial, Wire, Ethernet and timing. From the sketch folder, run with a C++17 compiler on macOS or Linux.

```sh
cd extras/check
build_dir="$(mktemp -d)"
for cpu in ESP32S3 ESP32P4
do
  c++ -std=c++17 -Wall -Wextra -Werror -I. -DCONFIG_IDF_TARGET_"${cpu}"=1 check.cpp -o "$build_dir/$cpu" || exit 1
  "$build_dir/$cpu" || exit 1
  "$build_dir/$cpu" without-oled || exit 1
done
```

[Build and desktop results](test-results.txt) include four simulated runs. They exercise the profile pins, 17 duty settings across all channels, invalid commands, missing banks, readback faults, polling, rollover, inactivity, switch debounce, display transfer and timeout, simulated DHCP/link transitions and the optional display. The simulated devices only implement operations used in this sketch. They cannot validate actual Ethernet, boot behavior, display orientation, lighting, timing, power or isolation. No hardware has been flashed or tested.
