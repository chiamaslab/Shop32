# Test 3 · Starting and holding one fixture over 47 ft

The decision is to match the nominal 330 Ω optical input path already exercised at the shop. Each [Lonely Binary output](https://learn.lonelybinary.com/downloads/pca9685-quick-reference.pdf#page=2) contributes 220 Ω. Fit 110 Ω on the carrier, Yageo RC0805FR-07110RL. Confirm the purchased module revision has those resistors. The current estimate and source margins are in [Power-design.md](../../../hardware/rev-f/Power-design.md). Keep 110 Ω fixed. The optional ten LTV-817-A parts compare optocoupler response.

## Evidence from ShopFour

These observations are from GPIO4 through the existing PC817-style rig. The reported series resistor is 330 Ω. No Shop32 board has been tested. Matching total resistance is a starting point, since the PCA output, optocoupler bin, added TVS and wiring can all change current and timing.

1. The [GPIO log](../01-gpio4/measurements.csv) and [Rigol capture](../01-gpio4/gpio4-1221Hz.png) show 411.9 µs positive width at 1,221 Hz and 50%. That is the logic input.
2. A 10 V source and measured 99.5 kΩ resistor were used as a dummy load with no fixture. At 50% and 1,221 Hz the measured pulse above 5.025 V shrank from 213.6 µs on short wires to 165.4 µs on the 47 ft pair. Peaks were 8.17 and 7.22 V. See [short](../02-optocoupler/target/short-pwm-50.png), [long](../02-optocoupler/target/long-pwm-50.png) and [data](../02-optocoupler/target/measurements.csv). The earlier 9.933 kΩ runs used a different load and are excluded. The resistor model cannot establish the fixture waveform.
3. At the shop a single powered fixture used a 47 ft green pair, solid DIM+ and white/green DIM−. ShopFour ran on a USB battery. The operator observed the light and read the AC clamp. The following combines the worksheet with the final reported repeats, including the 1,221 Hz run. Command percentages are unscaled high fractions. Current is AC input, with no conversion to light output or watts.

| Requested | Observed from dark | Observed coming down from full |
|---|---|---|
| 1,000 Hz | 42% dark, 43% started 3/3 at about 0.19 A. 45, 47, 50 and 55% also lit | 40% held. 39% held 12 s at 0.19–0.20 A. 38 and 37% failed |
| 1,221 Hz | 47 and 43% dark. 48% started once at 0.19–0.20 A. 49% started 3/3 at 0.20–0.21 A. 50, 52 and 55% lit | 45% held. The observer could not distinguish the 44 and 43% steps, so their status is unknown |

Full output was 2.22–2.23 A. Off was dark at 0.00 A. No visible flicker was reported. The 2 kHz GPIO test did not include a live fixture.

![Comparison of the two cable lengths on the measured high-resistance dummy load](../02-optocoupler/target/pulse-comparison.png)

## Decision boundary

The field trial supports prototyping and deferring precise calibration. The 47 ft pair reduced time above the dummy-load midpoint by 48.2 µs at 50% and 48.4 µs at 80%. A nearly fixed timing loss plus a driver threshold fits the observations. This does not establish each contribution on an installed driver. Do not use 43% as a universal minimum or promise linear output. The Becky BQ-250B2-260-D driver sheet lists PWM as optional, 1–2 kHz and 9.8–10.2 V high. Verify the installed option and DIM-to-off behavior. The 1–10 V variant may stay lit. Fixture-side voltage compliance remains unmeasured.

The default clock setting of 5 gives 25 MHz / (4096 × 6) ≈ 1,017 Hz nominal. A slightly slow oscillator puts a bank below 1 kHz. Measure each bank and use 4 if necessary, nominally 1,221 Hz. Leave exact thresholds and a brightness curve for commissioning.
