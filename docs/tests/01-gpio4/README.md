# Test 1 · PWM at the ESP32 pin

**2 January 2027 · Passed the logic timing check.** With a 50% command, GPIO4 ran at all three requested frequencies. The measured duty stayed between 50.28% and 50.30%. That gives us a baseline for the next test, where we’ll look at the pulse after the optocoupler.

[Back to Shop32](../../../README.md) · [Measurements as CSV](measurements.csv) · [Bench experiment](../../../bench/README.md)

| Requested | Measured | High time | Duty | Low / high | Complete high pulses |
| ---: | ---: | ---: | ---: | ---: | ---: |
| [1,000 Hz](gpio4-1000Hz.png) | 1,000.04 Hz | 502.9 µs | 50.29% | 0.26 / 3.30 V | 12 |
| [1,221 Hz](gpio4-1221Hz.png) | 1,221.05 Hz | 411.9 µs | 50.29% | 0.26 / 3.30 V | 14 |
| [2,000 Hz](gpio4-2000Hz.png) | 2,000.07 Hz | 251.4 µs | 50.28% | 0.26 / 3.30 V | 24 |

## What was connected

I used my four-channel ShopFour rig with an ESP32-S3 running Tasmota 16.1.0. Its optocoupler inputs remained connected through their resistors. All fixture leads and the dummy battery were disconnected. The Rigol identified itself as a DS1104Z. The yellow CH1 probe was set to 10×, with the tip on GPIO4 and ground at ESP32 GND.

- **Controller** · PWM1 on GPIO4, range temporarily set to 0–100%, gamma and fade off. I requested 50% at each frequency.
- **Acquisition** · DC coupling, 1 V/div, 1 ms/div, rising trigger at 1.6 V. Each stopped record contains 120,000 samples at 10 MS/s, spanning 12 ms.
- **Analysis** · Low and high are median plateau voltages. Timing uses interpolated crossings halfway between them. Frequency comes from the mean interval between like edges. High time is the median complete positive pulse width. Duty is that width divided by the mean period.

The Rigol’s bottom bar and the downloaded samples have different timing resolution. For instance, the 1,221 Hz screen shows 400 µs, while the full record gives 411.9 µs. The table uses the full records. The displayed decimal places describe these captures, without a separate clock calibration.

## Oscilloscope captures

### 1,000 Hz

![Yellow GPIO4 waveform showing 12 cycles across a 12 ms Rigol display at the 1000 Hz setting](gpio4-1000Hz.png)

### 1,221 Hz

![GPIO4 waveform at 1221 Hz, the closest whole-Hz setting to the planned PCA9685 operating point](gpio4-1221Hz.png)

### 2,000 Hz

![GPIO4 waveform showing 24 cycles across the same 12 ms time span at the 2000 Hz setting](gpio4-2000Hz.png)

## What this tells us

The tested pin produced a regular PWM waveform in all three records. The 50% command ran about 0.29 percentage points high. The traces include narrow edge excursions. The 1,221 and 2,000 Hz records each have one sample above 3.6 V, so the table reports steady levels separately from the peaks. These records do not resolve the cause of those excursions.

The 2 kHz point is a diagnostic on the ESP32. The stock PCA9685 does not reach 2 kHz with its nominal internal clock. [NXP frequency limits](https://www.nxp.com/docs/en/data-sheet/PCA9685.pdf)

This measurement covers GPIO4 only. It does not establish the optocoupler’s release time, the cable’s effect, the light’s dimming threshold or the suitability of Rev E for fabrication. Next comes the isolated battery-load comparison on short and long pairs. Keep a grounded scope away from a fixture’s DIM pair. [Rigol probe grounding](https://intsso.rigol.com/Public/Uploads/uploadfile/files/ftp/DS/%E6%89%8B%E5%86%8C/DS1000Z/EN/DS1000Z_UserGuide_EN.pdf#page=4)

The original 1,000 Hz and 43–100% slider range were restored. All four controller outputs were off and the saved scope settings matched after the test.

The text metadata checksums in the original Rigol PNG files were invalid. This copy corrects those checksums for compatibility with strict PNG readers. The instrument metadata, compressed pixels and measurements are unchanged.
