# Test 2 · How much pulse width does the cable cost?

**2 January 2027** · With the measured 99.5 kΩ pull-up and a 50% command, 47 ft of Cat6 reduced the time at or above 5.025 V from 213.6 to 165.4 µs. The test used the ShopFour optocoupler rig at 1,221 Hz. No fixture was connected.

[Shop32](../../../README.md) · [Test 1 on GPIO4](../01-gpio4/) · [99.5 kΩ measurements](target/measurements.csv) · [9.933 kΩ measurements](measurements.csv)

## Measured 99.5 kΩ load

| Wiring | Command | Peak | At or above 5.025 V | 10–90% rise | Complete pulses |
| --- | ---: | ---: | ---: | ---: | ---: |
| [Short leads](target/short-pwm-80.png) | 80% | 9.32 V | 456.5 µs | 486.1 µs | 14 |
| [Short leads](target/short-pwm-50.png) | 50% | 8.17 V | 213.6 µs | Not reached | 15 |
| [47 ft Cat6](target/long-pwm-80.png) | 80% | 8.79 V | 408.1 µs | Not reached | 14 |
| [47 ft Cat6](target/long-pwm-50.png) | 50% | 7.22 V | 165.4 µs | Not reached | 15 |

The long pair shortened the time at or above midpoint by **48.2 µs at 50%** and **48.4 µs at 80%**. The threshold is halfway between the short-lead OFF and 100% voltages. The DC readings were 0.10 V and 9.95 V at both lengths.

![Comparison of both cable lengths at 50% and 80% with a 99.5 kΩ load](target/pulse-comparison.png)

Each curve shows the median of complete cycles aligned at their falling midpoint. The lower panels enlarge the shaded regions. Dots mark the rising midpoint crossings. The [GPIO4 baseline](../01-gpio4/) was recorded separately, so we can compare widths but cannot isolate the propagation delay.

On the 47 ft pair, the output peaked at **7.22 V at 50%** and **8.79 V at 80%**. Neither reached the 90% level of 8.96 V. The 10–90% rise time is therefore undefined for these pulses. A blank rise-time field in the CSV means the waveform never reached that level.

## What it means for the next board

At a 50% command the GPIO4 pulse measured 411.9 µs. By the time we measured the collector on short leads, the pulse was already about **198 µs narrower**. The 47 ft pair added about **48 µs** of narrowing. Testing the output circuit on short leads is worth doing even for nearby fixtures.

The 10 V supply can deliver about 101 µA through 99.5 kΩ with the collector near zero. That current falls as the voltage rises. An actual driver may charge the pair differently, and we don’t yet know its switching threshold. The midpoint is a comparison threshold we chose. It cannot predict brightness or explain the earlier 42% start point by itself.

The next test compares the lowest reliable start and hold settings of one real fixture with both cable lengths. We still need a separate run with the PCA9685 and the proposed optical components. **Rev E remains on hold.**

> **Before any fixture test**, turn off the bench output, unplug USB and remove the supply leads, resistor, probe tip and ground clip. Never connect a grounded probe to a powered fixture’s DIM pair. [Rigol grounding guidance](https://supportbr.rigol.com/Public/Uploads/uploadfile/files/ftp/DS/%E6%89%8B%E5%86%8C/DS1000Z/EN/DS1000Z_UserGuide_EN.pdf#page=4)

## Rigol captures with 99.5 kΩ

### 50% command

| Short leads | 47 ft Cat6 |
| --- | --- |
| [![Short leads, 50%](target/short-pwm-50.png)](target/short-pwm-50.png) | [![47 ft of Cat6, 50%](target/long-pwm-50.png)](target/long-pwm-50.png) |

### 80% command

| Short leads | 47 ft Cat6 |
| --- | --- |
| [![Short leads, 80%](target/short-pwm-80.png)](target/short-pwm-80.png) | [![47 ft of Cat6, 80%](target/long-pwm-80.png)](target/long-pwm-80.png) |

## Earlier trial with 9.933 kΩ

**Correction** · I originally labeled the first captures 100 kΩ. The same part was used on short leads and the 47 ft cable. It measured 9.933 kΩ off the circuit. This made about 1 mA available when pulled low, roughly ten times our intended current. I retained these traces because they show how the pull-up changes the result.

| Wiring | Command | Peak | At or above 5.13 V | 10–90% rise | Complete pulses |
| --- | ---: | ---: | ---: | ---: | ---: |
| [Short leads](short-pwm-80.png) | 80% | 10.05 V | 619.3 µs | 54.2 µs | 14 |
| [Short leads](short-pwm-50.png) | 50% | 10.05 V | 376.1 µs | 54.3 µs | 14 |
| [47 ft Cat6](long-pwm-80.png) | 80% | 10.05 V | 613.4 µs | 70.6 µs | 14 |
| [47 ft Cat6](long-pwm-50.png) | 50% | 10.05 V | 370.2 µs | 70.7 µs | 14 |

[Compare the 9.933 kΩ rising edges](pulse-comparison.png)

### 50% command

| Short leads | 47 ft Cat6 |
| --- | --- |
| [![Short leads, 50%](short-pwm-50.png)](short-pwm-50.png) | [![47 ft of Cat6, 50%](long-pwm-50.png)](long-pwm-50.png) |

### 80% command

| Short leads | 47 ft Cat6 |
| --- | --- |
| [![Short leads, 80%](short-pwm-80.png)](short-pwm-80.png) | [![47 ft of Cat6, 80%](long-pwm-80.png)](long-pwm-80.png) |

## Setup and measurement

- **Input** · ShopFour channel 1 on GPIO4, original optocoupler and LED resistor. Tasmota range temporarily set to 0–100%, gamma and fade off.
- **Load** · Siglent SPD3303X CH2 in independent mode, about 10 V in CV. Supply positive through the resistor to the collector (pin 4), emitter (pin 3) to negative. For the long run I used the solid green and white/green pair of about 47 ft of Cat6. The supply and resistor stayed at the far end.
- **Probe** · Rigol yellow CH1 only, 10×, tip on the collector and ground clip on the emitter. DC coupling, 2 V/div, 500 µs/div and a 4 V rising trigger. Each screenshot shows 6 ms. Each downloaded record spans 12 ms at 10 MS/s.
- **Timing** · For each resistor I used the short-lead DC medians as endpoints for both lengths, with interpolated crossings at 10%, 50% and 90%. Time above midpoint and 10–90% rise are medians of complete pulses and rises. Peak is the median of pulse maxima after a five-sample median filter. The analysis uses a 1% guard band to avoid counting noise as additional pulses. The CSV includes raw extremes.
- **Precision** · The measured midpoint of 5.025 V falls on one of the Rigol’s voltage steps, spaced about 0.105 V apart. We included samples equal to the threshold. Excluding those samples gives widths around 4 µs shorter on short leads and 6 µs shorter on the long pair. Treat the cable effect as about 48–50 µs. The scope’s automatic width readout uses its own thresholds. The tables use the same threshold across both cable lengths for each resistor.
- **Files** · The Rigol exported invalid checksums for four PNG text fields. I corrected those checksums in the web copies for compatibility. The image data are unchanged.
- **Restoration** · After each capture sequence I verified the original 1,000 Hz and 43–100% range, all four channels off and the recorded scope settings restored.
