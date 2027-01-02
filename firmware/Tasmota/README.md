# Shop32 Rev F • Tasmota bench test

**Read the [Rev F setup and state table](../README.md) first.** Keep fixtures disconnected for initial testing. STOP and the 120 s inactivity timeout may produce full brightness. ARM requests darkness on every channel. Leave JP4 closed in NORMAL. Never attach USB and powered Ethernet together.

**Start with the narrow Waveshare ESP32-S3-ETH and its PoE option.** The S3 can run Tasmota's network stack and a small Berry program while the PCA9685 chips generate all 32 PWM waveforms in hardware. [Tasmota's S3 Ethernet notes](https://tasmota.github.io/docs/ESP32-Devices/#esp32-s3-eth-and-esp32-s3-poe-eth-by-spotpear) and [Waveshare's W5500 pin assignments](https://docs.waveshare.com/ESP32-S3-ETH/Development-Environment-Setup-Arduino) support this approach.

**Review prototype only.** The [extension](shop32.be) runs in the host Berry interpreter with mocked I/O. No physical controller has been flashed, no complete Tasmota firmware image was built here, and no real power, I²C, optical or network behavior has been verified. Use the Arduino test or Tasmota on a given host, one firmware at a time. Keep independent lighting available. Never deploy this bench test for occupied-shop operation.

## Hardware and firmware choices

| Connection | Narrow S3 | Narrow P4 |
|---|---:|---:|
| SDA, bus 1 | GPIO18 | GPIO23 |
| SCL, bus 1 | GPIO17 | GPIO21 |
| RUN, active high | GPIO16 | GPIO22 |
| Status key, active low | GPIO15 | GPIO26 |
| Ethernet | W5500 SPI | Native EMAC with onboard PHY |
| Wi-Fi | 2.4 GHz | No onboard radio |

The program selects GPIOs from the processor architecture. It cannot distinguish boards using the same chip. **Use only the specified Rev F modules.** Align VBUS with J11 pin 40. Both S3 ports are at the top. The narrow P4 has USB at the top and LAN at the bottom. Leave the camera disconnected. Keep RUN and the key set to None in Tasmota so Berry owns them. [S3 schematic](https://files.waveshare.com/wiki/ESP32-S3-ETH/ESP32-S3-ETH-Schematic.pdf) · [P4 schematic](https://files.waveshare.com/wiki/ESP32-P4-ETH/ESP32-P4-ETH-datasheet.pdf)

The P4 pin map is for future qualification. [Tasmota includes P4 and P4R3 targets](https://github.com/arendst/Tasmota/blob/development/platformio_tasmota_env32.ini). Confirm the silicon revision, Ethernet PHY pins, clock, PHY address and wired-only commissioning on the actual narrow module before trying the program. Verify that GPIO26 is available with the selected USB configuration. Do not apply the S3 console file to any P4. The P4-NANO is outside this profile. A J14 adapter requires its own review and has no separate status-key signal.

## Commission a dedicated S3

1. **Start with the controller alone, off the carrier.** Preserve any existing firmware settings and files before repurposing a module. Use an isolated bench network. Use only one power source. For USB programming, disconnect PoE, open the X9 enable jumper and use the host USB-C port. Verify the PoE module's reverse-feed behavior before connecting a computer. Remove the daughterboard with power off if uncertain.
2. Use a Tasmota ESP32-S3 build compatible with the actual flash and PSRAM configuration, with Berry, file storage, I²C, hardware SPI and W5500 Ethernet support. A custom build needs the Ethernet SPI W5500 option in the SDK and the corresponding Tasmota features. Check the [Tasmota installation guide](https://tasmota.github.io/docs/Getting-Started/) for your exact build. Keep native PCA9685 drivers, display descriptors, address-scanning sensor extensions and unrelated automation off this dedicated bus.
3. Provision network access using Tasmota's setup flow. Use the ordinary Tasmota command console for [S3-console.txt](S3-console.txt). **Send one line at a time.** Wait for each requested reboot and reconnect. The first line reserves the bus by disabling overlapping sensor drivers. The second replaces the template with the dedicated 38-entry S3 mapping. The third selects W5500 and enables wired Ethernet. The fourth reports network status. Verify all assignments below before installing the host. [Tasmota command reference](https://tasmota.github.io/docs/Commands/)
4. Check Wi-Fi on USB alone. For the separate PoE test, remove USB first, fit the PoE hardware unpowered, then use an appropriate PoE source. Confirm a wired IPv4 address with status reporting. PoE loss removes power until another source is selected manually. For Wi-Fi backup, unplug PoE before selecting host USB or X9. Test each source on its own. Do not install jumpers or exchange boards while energized.
5. With all sources removed, install the controller, both PWM modules and optionally the display. Leave fixture wiring disconnected. Use the correct VCC/GND order for your actual OLED and keep the I²C pull-ups at 3.3 V. Verify the electrical and mechanical checks in the main package. After powering up, run `I2CScan` in the regular console. Expect 0x40 and 0x41, plus 0x3C with the OLED. The PCA chips may also answer at 0x70 until loading the extension disables ALLCALL on each reachable chip. An address response alone does not prove device identity.
6. Upload only [shop32.be](shop32.be) to the root of the Tasmota filesystem. From the **Berry console** run `load("/shop32.be")` once. Confirm the `STOP Both banks awake` message, then run `ShopStatus` from the **ordinary command console**. If any guard fails, resolve the reported issue on the standalone module. The [optional startup line](autoexec.example.be) can be added to `autoexec.be` after manual verification. Do not replace another project's startup file. Restart the host after installation or updates. Do not reload the driver in a running session or upload the host test to a device.

| S3 GPIO | Tasmota component | Role |
|---|---|---|
| 9, 10 | ETH POWER, ETH MDIO | W5500 reset and interrupt |
| 11, 12, 13 | SPI MOSI, SPI MISO, SPI CLK | W5500 bus |
| 14 | ETH MDC | W5500 chip select |
| 15, 16 | None, None | Status key and RUN |
| 17, 18 | I²C SCL 1, I²C SDA 1 | Both PWM banks and display |

**Why the first console line matters.** Standard sensor detection can write to attached devices before the Berry startup file runs. The command disables driver IDs 1, 2, 5, 9, 14, 15, 35, 45, 47, 55, 63, 64, 72 and 88. These overlap 0x40, 0x41, 0x3C or the default ALLCALL address in the reviewed [Tasmota driver table](https://github.com/arendst/Tasmota/blob/v16.0.0/I2CDEVICES.md). The script checks those settings even if some drivers are absent from the binary. Recheck the table for the chosen firmware. After any settings reset or firmware change repeat commissioning with the PWM boards detached.

## Cold start

At power-up both PCA9685 chips default to SLEEP with low outputs. Darkness can persist throughout host boot or indefinitely if the extension never loads. During loading, Berry holds RUN low and sets MODE2 = 0x05 on each bank. After checking MODE2, it writes MODE1 = 0x20 to enable auto-increment and clear SLEEP and ALLCALL. It waits 1 ms per chip, then reads back both registers as 0x2005. The oscillator can take up to 500 µs to start. [NXP PCA9685, Tables 5 and 6](https://www.nxp.com/docs/en/data-sheet/PCA9685.pdf#page=14)

`STOP Both banks awake` means the register checks passed. Verify both outputs high before arming with the [logic-side cold-start check](../README.md#cold-start-check-before-the-first-arm). On a failed mode write or readback, `ShopStatus` reports `STOP Check PCA modes` followed by the affected address or addresses. Berry still attempts the other bank. Keep fixtures disconnected, correct the fault and repeat a cold start. Only `ShopArm ARM` programs the prescales and levels and enables PWM.

## Exercise the carrier

Use one command at a time in the regular console, initially without fixtures. Measure on the logic side. Repeat after qualification with one isolated fixture and the long lead.

| Command | Expected behavior with SW1 in NORMAL and JP4 closed |
|---|---|
| `ShopStatus` | Software RUN or STOP, last stop reason when stopped, plus display state. It does not read fixture state or override position. |
| `ShopArm ARM` | Drops RUN, initializes both chips and writes and reads back all channels at zero before asserting RUN. |
| `ShopSet 1,0` | Channel 1 output held low. The optocoupler requests darkness. |
| `ShopSet 1,1761` | Optional 43% high time for comparison with ShopFour on Fixture A. |
| `ShopSet 1,2048` | 50% high time. Measure frequency at TP6 with fixtures disconnected. |
| `ShopSet 1,4096` | Steady high. Releases the DIM pair and can produce full brightness. |
| `ShopSet 17,2048` | Exercises output zero of bank B independently. |
| `ShopStop` | RUN low. Verify OE high and outputs high on both configured, powered banks. |

- Channels 1–16 use A at 0x40. Channels 17–32 use B at 0x41. Use integer counts 0–4096 without spaces around the comma. The two endpoint values use dedicated hardware bits. When armed, both banks use prescale 5 for about 1,017 Hz nominal. [Measure and adjust separately](../README.md#minimum-check-after-assembly). Brightness is fixture dependent. [PCA9685 datasheet](https://www.nxp.com/docs/en/data-sheet/PCA9685.pdf)
- Press the status key for at least 0.2 seconds. The optional **128 × 64 SSD1306 at 0x3C** shows a snapshot of both IPv4 addresses, or a dash for unavailable interfaces. Release and press again to update it. The panel receives display-off about 15 seconds after the last press. The module remains electrically powered. A full screen transfer at 100 kHz takes roughly 0.1 seconds plus processing. Check response and bus rise times on the prototype. [SSD1306 command reference](https://cdn-shop.adafruit.com/datasheets/SSD1306.pdf)
- RUN drops on invalid arm or level data, detected PCA bus errors, mode mismatch or 120 seconds since the last successful arm or level command. Status queries and button presses never extend that timer. Mode and prescaler checks run about every 300 ms while armed. An absent OLED or display-only failure leaves PWM running. An OLED failure disables display updates and causes an immediate check of both banks while armed. A shared bus failure can still drop RUN. No software timer protects against a stalled processor, stuck GPIO or broken OE connection.
- SW1 FULL or an open JP4 panel loop interrupts optical drive independently of software. Confirm actual driver behavior. Returning to NORMAL can immediately restore the currently commanded levels, including darkness. Test that transition with other light available. Controller power loss can also produce full brightness. A dark fixture can remain energized. Isolate and verify all affected sources before wiring work.
- This is a commissioning tool. Production needs an agreed startup scene, network-loss behavior, local control, bounded transitions and a separately reviewed policy replacing the bench timeout. No Home Assistant discovery, persistent scenes or unattended recovery is enabled here.

## Reproduce the host checks

From this directory, run `berry test_host.be` with the host Berry interpreter from Tasmota. [Recorded output](host-results.txt) includes intentional failure cases. The harness compiles and loads the actual extension, supplies fake GPIO, clocks, I²C register storage, display and network data, then checks 32 channels at 17 values on each architecture, fault responses, key presses, frame writes, inactivity and restart. The mock starts both banks asleep and rejects early mode reads. It checks the wake sequence, absence of RUN pulses, individual bank failures, independent peer wake and deliberate recovery. It does not simulate real oscillator startup, Tasmota's console parser, physical timing or electrical behavior.

The reviewed Tasmota source was a local checkout based on v16.0.0. The [wire bindings](https://github.com/arendst/Tasmota/blob/v16.0.0/tasmota/tasmota_xdrv_driver/xdrv_52_3_berry_wire.ino), [I²C helpers](https://github.com/arendst/Tasmota/blob/v16.0.0/tasmota/tasmota_support/support_a_i2c.ino) and [GPIO module](https://github.com/arendst/Tasmota/blob/v16.0.0/lib/libesp32/berry_tasmota/src/be_gpio_lib.c) match that tag. This code relies on the actual implementation's integer ACK status from `_end_transmission()`, byte-array writes, four-byte MSB-first transfers and GPIO type/index helpers. Some details differ from the abbreviated [Berry API reference](https://tasmota.github.io/docs/Berry/). Verify those functions on the selected image.
