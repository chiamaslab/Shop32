# One-channel optical timing test

**Loose components only. Keep the S3 off the carrier.** GPIO15 is the PWM output here and GPIO16 directly drives OE in the PCA test. The Shop32 carrier uses those pins for different functions. Use a spare USB-powered ESP32-S3, without a camera, external crystal on GPIO15/16 or any peripherals on GPIO15–18. Check the actual [S3-ETH pinout](https://docs.waveshare.com/ESP32-S3-ETH) or the pinout of your own board. No PoE or secondary logic supply.

**Start disconnected from fixtures.** Use the battery load below for the first test. Arming, changing modes, reset, timeout and a wiring fault can all change brightness. Use independent work lighting. Isolate and verify fixture power before changing any wiring. Keep mains and any circuit of unknown isolation off the breadboard. A dark fixture may still be energized.

[Print the first wiring card](Wiring-card.pdf) for the two four-pin candidates. The [bench parts list](parts.md) covers the passive components and trial devices.

## Choose one setup with power removed

Use the S3's own regulated 3.3 V and ground for this single channel only after confirming the board has enough spare current. Keep all field-side wires separate from logic ground. Use the [PS2501-1-L-A drawing](https://www.renesas.com/en/document/dst/ps2501-1-4-ps2501l-1-4-datasheet) to find the anode, cathode, emitter and collector. Check other packages against their own datasheets.

**A • Direct frequency comparison.** No PCA module attached. Wire the S3's 3V3 through the trial resistor (110 Ω or 820 Ω) to the optocoupler LED anode. Connect the LED cathode through a separate 220 Ω resistor to GPIO15. The extra resistor emulates the module's series resistor. Keep GPIO16–18 free. Use the same cable, resistor, driver and optocoupler for the 1 kHz and 2 kHz runs. GPIO15 uses push-pull PWM as the stock PCA does while enabled.

**B • Actual module check.** Disconnect the direct circuit. Use one Lonely Binary PCA9685 with address straps open (0x40), [both V+ bridges open](https://learn.lonelybinary.com/manuals/pca9685/v-plus-and-vcc), no module USB or screw-terminal supply, and all other channel pins empty. Connect S3 3V3 to VCC, GND to GND, GPIO18 to SDA, GPIO17 to SCL and GPIO16 directly to OE. Fit a 1 kΩ pull-up between OE and 3V3 to overcome the onboard pull-down. Check SDA and SCL pull up only to 3V3. From S3 3V3 wire the trial resistor to the opto LED anode and the cathode to CH0's yellow signal pin. Verify 220 Ω onboard before testing. Do not add a second 220 Ω. GPIO15 stays free.

**Field side for either setup.** Collector to DIM+, emitter to DIM−. Add the specified PESD12VS1UA,115 across the pair with its band at DIM+. For the first measurement use an isolated 9 V battery with a 91 kΩ resistor from battery positive to the collector and battery negative to the emitter. This gives roughly 99 µA when pulled low. Compare directly at the opto and then with the load at the far end of the longest cable. This resistor model has different charging behavior from a current source. **Remove both battery and resistor before connecting any fixture.** Use just one confirmed, suitably isolated, PWM-compatible driver for the final check, following the manufacturer's specifications. Never inject an external voltage into a fixture DIM pair.

Keep protective earth intact. Have a qualified person measure DIM with a [rated isolated or differential probe](https://www.tek.com/en/documents/application-note/make-safe-and-accurate-measurements-with-high-voltage-probes). Ordinary oscilloscope channels can share their ground clips. Do not bond DIM− to USB, controller ground or the logic-side probe return.

## Load and run

[Shop32PulseTest.ino](Shop32PulseTest/Shop32PulseTest.ino) uses only the Arduino ESP32 core and Wire. Match the board, memory and USB configuration before flashing. Uploading replaces the installed application. The following build was checked for ESP32-S3 with Arduino-ESP32 3.3.4 and Arduino CLI 1.6.1.

```sh
arduino-cli compile -b esp32:esp32:esp32s3:FlashSize=16M,USBMode=hwcdc,CDCOnBoot=cdc Shop32PulseTest
```

Use a 115200-baud terminal with newline termination. Send one command at a time, with the correct circuit already wired.

| Command | Intended behavior |
|---|---|
| `arm d1` or `arm d2` | Circuit A only. Request 1000 or 2000 Hz via the [S3 hardware LEDC timer](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/ledc.html). Start at 4096, opto released. |
| `arm p5`, `arm p4`, `arm p3` | Circuit B only. Set PCA prescale 5, 4 or 3. Nominal 1017.25, 1220.70 or 1525.88 Hz. Start at 4096. |
| `set 0` | Continuous low. Opto conducts, requesting dark on a compatible driver. |
| `set 2188` | High for 2188/4096 of each cycle. Higher counts mean more time released. |
| `set 4096` | Continuous high. Opto releases, requesting full brightness. |
| `mark 1220.7 437.6` | Example only. Supply the measured logic frequency in Hz and measured logic high time in µs at a non-DC setting. Copies the values and calculated equivalent count into a serial CSV line. |
| `status`, `help` | Show command status or help. Neither extends the timer. |
| `stop` | Request release. Use before selecting a new mode. Power down to change wiring. |

After 120 seconds without an arm, successful set or valid measurement entry, or on a detected output fault, the sketch requests release and disarms. A disconnected or reset PCA may still drive low. The [NXP MODE2 table](https://www.nxp.com/docs/en/data-sheet/PCA9685.pdf#page=16) shows why 0x05 drives high at OE high only after configuration. It cannot ensure brightness at boot or during a crash. These commands do not disconnect fixture power.

## Find the threshold

Copy [Measurements.csv](Measurements.csv) for each combination of mode, device, load and cable. The first three columns are commands. Leave unavailable measurements blank. Use the same reference levels throughout, such as 10% and 90% of the DIM swing measured at the DC endpoints of each load. If a pulse falls short of 90%, note that instead of recording a rise time. [Predictions.csv](Predictions.csv) contains only calculated values.

For both four-pin candidates use 1 anode, 2 cathode, 3 emitter and 4 collector. The [4N35](https://www.vishay.com/docs/81181/4n35.pdf) has 1 anode, 2 cathode, 3 unused, 4 emitter, 5 collector and 6 base. Compare base open with 200 kΩ from pin 6 to pin 4. Disconnect power before each change.

1. Verify both DC endpoints. Measure the LED current from the voltage across the known trial resistor at `set 0`. At `set 2048` measure actual frequency. The [PCA9685 prescaler](https://www.nxp.com/docs/en/data-sheet/PCA9685.pdf#page=25) bottoms out at 3, so the 25 MHz stock oscillator cannot deliver 2 kHz. Respect the actual driver's allowed frequency range. Check boundary frequencies before attaching the fixture.
2. Enter successive `set` commands manually. A useful starting sequence is **0, 256, 512, 1024, 1536, 1792, 1823, 2048, 2185, 2188, 2304, 2560, 2734, 2816, 3072, 3328, 3584, 3712, 3840, 3968, 4032, 4095, 4096**. Record the first stable light after a fixed dwell, then work down from 4096. Bracket each boundary with smaller steps. Repeat from the same starting state for comparison.
3. On each run note the optocoupler and grade, resistor, cable length, driver or battery load, commanded count, actual logic frequency and pulse width, LED current, DIM peak and trough, release delay to a consistent voltage, rise time, flicker, measured light and direction. Scope the logic command at GPIO15 or CH0 relative to logic GND. Capture DIM separately. The sketch prints nominal values and operator-entered measurements. It has no built-in oscilloscope.
4. Compare the first-light **high time** rather than the count alone. A fixed 437.5 µs delay predicts 1792 counts at 1 kHz, 2187.5 at nominal 1220.70 Hz and 3584 at 2 kHz. Use actual frequency × high time in µs × 4096 / 1,000,000 for the measured count. Similar high times suggest a timing limit somewhere in the chain. Similar fractions suggest a different mechanism. Neither observation by itself identifies the cause.
5. Compare the opto on the short battery load with the long run and actual driver, then repeat on the PCA output. Test both resistor values separately. Repeating this with a lower-CTR part or a base-access part on its own verified wiring can distinguish candidates. Hold the PCB footprint decision until the signal levels and usable dimming range are demonstrated.

The sketch was compiled and its command logic simulated. The [first scope captures](../docs/tests/01-gpio4/) used the separate ShopFour Tasmota rig on GPIO4. Hardware testing of this standalone sketch and its optical path remains open.
