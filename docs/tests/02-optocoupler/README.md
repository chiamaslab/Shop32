# Test 2 · Optocoupler output at 1,221 Hz

**2 January 2027** · At a 50% command, adding 47 ft of Cat6 shortened the time above 5.13 V from 376.1 µs to 370.2 µs. No fixture was connected.

> **Load correction** · I originally labeled the short-lead captures 100 kΩ. The resistor measured **9.933 kΩ** out of circuit. Both runs used that same part. These traces show the response at approximately 1 mA of available pull-up current. The planned fixture model supplies only about 100 µA.

[Back to Shop32](../../../README.md) · [Test 1 on GPIO4](../01-gpio4/) · [Measurement CSV](measurements.csv)

## What changed at the collector

| Wiring | Command | Peak | Time above 5.13 V | 10–90% rise | Complete pulses |
| --- | ---: | ---: | ---: | ---: | ---: |
| [Short leads](short-pwm-80.png) | 80% | 10.05 V | 619.3 µs | 54.2 µs | 14 |
| [Short leads](short-pwm-50.png) | 50% | 10.05 V | 376.1 µs | 54.3 µs | 14 |
| [47 ft Cat6](long-pwm-80.png) | 80% | 10.05 V | 613.4 µs | 70.6 µs | 14 |
| [47 ft Cat6](long-pwm-50.png) | 50% | 10.05 V | 370.2 µs | 70.7 µs | 14 |

I captured the GPIO4 and collector waveforms separately. The width difference includes both edges. We can’t infer an input-to-output delay from these separate records.

At both settings, the long pair reduced time above the same threshold by **5.9 µs**. The 50% rise changed from 54.3 µs to 70.7 µs. These are measurements of the complete test circuit, including the probe.

![Short and long pulses at both commands, aligned at the falling midpoint](pulse-comparison.png)

Each plot shows the median of complete cycles aligned at the falling edge. The shaded regions are enlarged below. Dots mark the rising midpoint crossings.

## Rigol captures

The web copies correct invalid checksums on four Rigol PNG text fields for compatibility with strict image readers. The captured image data are unchanged.

### 50% command

| Short leads | 47 ft Cat6 |
| --- | --- |
| [![Collector at 50% on short leads](short-pwm-50.png)](short-pwm-50.png) | [![Collector at 50% through 47 ft of Cat6](long-pwm-50.png)](long-pwm-50.png) |

### 80% command

| Short leads | 47 ft Cat6 |
| --- | --- |
| [![Collector at 80% on short leads](short-pwm-80.png)](short-pwm-80.png) | [![Collector at 80% through 47 ft of Cat6](long-pwm-80.png)](long-pwm-80.png) |

## How I measured it

I used channel 1 of the ShopFour test rig, driven by GPIO4. The controller ran Tasmota with a temporary 0–100% range, gamma and fade off. This test used the existing optocoupler and input resistor on ShopFour. The PCA9685 and the proposed Rev E components still need their own test.

For this test I used independent CH2 of a Siglent SPD3303X at about 10 V in constant-voltage mode. The 9.933 kΩ resistor connected supply positive to the collector (pin 4). The emitter (pin 3) returned to supply negative. The green and white/green twisted pair ran about 47 ft one way, with the supply and resistor together at the far end. The probe stayed at the optocoupler.

The only probe was the Rigol’s yellow 10× CH1, tip on the collector and ground clip on the emitter. The scope used DC coupling, 2 V/div, 500 µs/div and a rising trigger at 4 V. Each 12 ms record contained 120,000 samples at 10 MS/s. The screenshots show the center 6 ms. The table uses the downloaded records.

The short-wire DC medians were **0.21 V at OFF** and **10.05 V at 100%**. Their midpoint was 5.13 V. The long-wire DC readings were the same.

- Time above midpoint is the median width of complete high pulses at the fixed short-wire threshold. Rise time uses 10% and 90% of the same static swing.
- Peak is the median of the per-pulse maxima after a five-sample median filter. Crossings use interpolation and a 1% guard band. The long 80% trace had two extra raw midpoint crossings on one edge. Filtering suppressed the extra crossings. Rechecking with an 11-sample average changed the cable comparison by less than 0.2 µs. The CSV includes the raw extremes. Voltage resolution was about 0.105 V per sample code.
- I restored the 1,000 Hz PWM setting and 43–100% range. All four channels read OFF and the recorded scope settings matched their initial values.

## What this means for the board

The cable added 16.4 µs to the 10–90% rise time at each setting. A meter check explained the unexpectedly fast rise. The resistor was about one tenth of the intended value. With the output pulled near zero, the supply could deliver about 1.0 mA through the resistor. That current decreases as the collector voltage rises. The result cannot predict the effect of 47 ft of Cat6 on a real fixture.

At 50%, GPIO4 was high for 411.9 µs in Test 1. With short leads the collector stayed above its midpoint for 376.1 µs, a difference of 35.8 µs. This leaves the earlier 42% fixture start threshold unexplained. A real driver could charge the pair differently, and its input threshold is unknown.

Repeat with a measured 100 kΩ load before comparing the start and hold thresholds of a fixture. Rev E remains on hold.

> **Before any fixture test**, turn off the bench output, unplug USB and remove the supply leads, resistor, scope probe and ground clip. Never put the grounded probe on a powered fixture’s DIM pair. [Rigol grounding guidance](https://supportbr.rigol.com/Public/Uploads/uploadfile/files/ftp/DS/%E6%89%8B%E5%86%8C/DS1000Z/EN/DS1000Z_UserGuide_EN.pdf#page=4) · [Siglent channel settings](https://siglentna.com/wp-content/uploads/dlm_uploads/2017/10/SPD3303X_QuickStart_QS0503X-E01B-1.pdf#page=20)
