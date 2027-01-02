# Test 2 · Optocoupler output at 1,221 Hz

**2 January 2027** · With short leads, a 50% command produced a 376.1 µs high pulse at the optocoupler output. That’s 35.8 µs shorter than the 411.9 µs measured on GPIO4. No fixture was connected.

[Back to Shop32](../../../README.md) · [Test 1 on GPIO4](../01-gpio4/) · [Measurement CSV](measurements.csv)

## What changed at the collector

| Wiring | Command | Peak | Time above 5.13 V | 10–90% rise | Complete pulses |
| --- | ---: | ---: | ---: | ---: | ---: |
| [Short leads](short-pwm-80.png) | 80% | 10.05 V | 619.3 µs | 54.2 µs | 14 |
| [Short leads](short-pwm-50.png) | 50% | 10.05 V | 376.1 µs | 54.3 µs | 14 |

I captured the GPIO4 and collector waveforms separately. The width difference includes both edges. We can’t infer an input-to-output delay from these separate records.

## Rigol captures

### 50% command

![Collector waveform on short leads at 50%](short-pwm-50.png)

### 80% command

![Collector waveform on short leads at 80%](short-pwm-80.png)

## How I measured it

I used channel 1 of the ShopFour test rig, driven by GPIO4. The controller ran Tasmota with a temporary 0–100% range, gamma and fade off. This test used the existing optocoupler and input resistor on ShopFour. The PCA9685 and the proposed Rev E components still need their own test.

For this test I used independent CH2 of a Siglent SPD3303X at about 10 V in constant-voltage mode. A 100 kΩ resistor connected positive to the collector (pin 4). The emitter (pin 3) returned to supply negative. The first run used short leads. The cable comparison is pending.

The only probe was the Rigol’s yellow 10× CH1, tip on the collector and ground clip on the emitter. The scope used DC coupling, 2 V/div, 500 µs/div and a rising trigger at 4 V. Each 12 ms record contained 120,000 samples at 10 MS/s. The screenshots show the center 6 ms. The table uses the downloaded records.

The short-wire DC medians were **0.21 V at OFF** and **10.05 V at 100%**. Their midpoint was 5.13 V.

- Time above midpoint is the median width of complete high pulses at the fixed short-wire threshold. Rise time uses 10% and 90% of the same static swing.
- Peak is the median of the per-pulse maxima after a five-sample median filter. Crossings use interpolation and a 1% guard band. The CSV also includes the raw extremes. Voltage resolution was about 0.105 V per sample code.
- I restored the 1,000 Hz PWM setting and 43–100% range. All four channels read OFF and the recorded scope settings matched their initial values.

## What this means for the board

At 50% the short leads narrowed the pulse by about 36 µs. This leaves the earlier 42% fixture start threshold unexplained. A 10 V source through 100 kΩ supplies about 100 µA when pulled low. That current decreases as the voltage rises. An actual driver could charge the pair differently, and its input threshold is unknown. I use the time above 5.13 V only to compare pulse shapes. Brightness still needs a fixture test.

Next, repeat this test over one long pair before moving to a fixture. Rev E remains on hold.

> **Before any fixture test**, turn off the bench output, unplug USB and remove the supply leads, resistor, scope probe and ground clip. Never put the grounded probe on a powered fixture’s DIM pair. [Rigol grounding guidance](https://supportbr.rigol.com/Public/Uploads/uploadfile/files/ftp/DS/%E6%89%8B%E5%86%8C/DS1000Z/EN/DS1000Z_UserGuide_EN.pdf#page=4) · [Siglent channel settings](https://siglentna.com/wp-content/uploads/dlm_uploads/2017/10/SPD3303X_QuickStart_QS0503X-E01B-1.pdf#page=20)
