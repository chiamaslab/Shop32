# Shop32 Rev F bench guide

Use **one** test program on a dedicated controller. The [Arduino sketch](Shop32Test/README.md) uses USB serial and can show Ethernet status. The [Tasmota extension](Tasmota/README.md) accepts console commands on a provisioned host. Both require a deliberate arm. Keep independent lighting and power isolation available throughout. These programs are for attended prototype checks.

**STOP can produce full brightness. ARM commands darkness on all 32 channels.** Neither action isolates power. First run with the fixtures disconnected. Disable and verify all sources before changing connections or jumpers.

## Setup

- Match VBUS to contact 40 on J11. Both S3 ports are at that end, on opposite faces. The **narrow P4-ETH** has USB at 40 and LAN at the other end. Leave J14 empty. Do not fit the P4-NANO.
- Follow the [carrier power instructions](../hardware/rev-f/README.md) with one source only. For USB **or** PoE on J11, leave JP1 and JP2 open, fit JP3 on 1–2 and disconnect X9. Never connect USB to a PoE-powered host. X9 is a separate manual configuration.
- Use both PWM modules, 0x40 on A and 0x41 on B, with V+ bridges open and no servo supply. Populate CH01 first. The carrier adds **110 Ω** in series with the verified **220 Ω** on each module output. That totals **330 Ω**. Confirm the fitted module version before applying power.
- Fit **JP4 closed** for SW1 operation. For a panel override, replace the shunt with a normally closed, voltage-free contact. Never inject external voltage. Confirm SW1 continuity and mark NORMAL and FULL only after checking actual contact positions.
- For timing, use only the low-voltage logic side with fixtures detached. TP1 is logic ground. TP5 shows OE. TP6 shows CH01 **after** the module's 220 Ω resistor, so the loaded low can be above ground. Use a threshold between the measured levels. Measure bank B separately at J5 pin 1 (PWM17). Keep earth-referenced probe grounds away from floating DIM pairs. Never bridge the isolation barrier with test equipment.

## What to expect

| State | Expected behavior with healthy hardware |
|---|---|
| PCA power-up or reset | MODE1 defaults to 0x11 (asleep) and MODE2 to 0x04 (outputs low). Darkness is possible until the program loads and wakes both chips. If it never loads or the bus fails, darkness may persist. |
| Program initialized, disarmed | RUN low lets OE go high. Both programs write MODE2 = 0x05, wake each bank with MODE1 = 0x20 and check both mode registers. Awake, configured outputs drive high, releasing DIM and normally giving full brightness. |
| Explicit arm or re-arm | RUN drops while both banks are initialized. A bright interval is possible. RUN then goes high only after all 32 zeros, modes and prescales read back correctly. At zero all fitted optos draw current in NORMAL. |
| Armed and responsive | Only a successful arm or set renews the 120 s inactivity timer. Status requests, the OLED key and network traffic do not renew it. STOP or timeout drops RUN. |
| OLED absent or transfer fails | The display may be blank or stale. A display-only failure leaves RUN and levels intact. Further display updates stop until restart. A fault that also breaks PCA communication drops RUN when detected. |
| Controller reset, PCAs still configured | As RUN returns low, healthy OE and retained MODE2 = 0x05 should release the outputs. Check actual boot transients. A simultaneous PCA reset restores the initial low default. |
| CPU hang or GPIO stuck high | PWM can continue indefinitely at its last setting, including darkness. A stalled processor cannot enforce the timeout. Network loss alone does not stop PWM immediately. |
| Loss of optical drive power, SW1 FULL or JP4 open | Optical inputs lose current. The fixture normally goes full bright. Software cannot see either switch. Restoring both contacts resumes any active command immediately. |
| Bad bus, lost bank configuration or partial power | RUN low is the software response to a detected PCA fault. The actual light level is uncertain. Check both banks and power before rearming. |

See [NXP PCA9685, Tables 5 and 6](https://www.nxp.com/docs/en/data-sheet/PCA9685.pdf#page=14) for SLEEP, OUTDRV = 1 and OUTNE = 01. The status readout reports software state only.

## Cold-start check before the first arm

Keep all fixture pairs disconnected. With power off, connect logic-side probes to TP6 (bank A, CH01) and J5 pin 1 (bank B, CH17), referenced only to TP1. Cold-start the whole carrier so both PCA9685 chips reset. For Tasmota, allow the Berry startup file to load or load it manually. Keep RUN low. Confirm OE high at TP5 and both PWM signals settling high near local 3.3 V **before** issuing an arm command. A low interval during boot is possible. Record its length. If either bank stays low, investigate startup, addresses and rails before proceeding.

## Minimum check after assembly

1. Confirm rails and OE. Arm and check CH01 at **0**, **2048**, then **4096**. At 2048 measure each bank at 50% high time, including CH17. A low command turns the optocoupler on. A steady high releases DIM.
2. With a controlled test load, check SW1 FULL and the optional panel override separately while commanding zero. Confirm recovery, STOP and a 120 s timeout. Verify the hardware override still works with the host disconnected from the network.
3. After electrical checks, confirm one compatible fixture at the longest planned run responds to dark, mid-command and full. Observe the fixture with test probes removed. Reserve exact low-end tuning for later.

Arming sets both banks to PRE_SCALE = 5, nominally 25 MHz / (4096 × 6) ≈ **1,017 Hz**. The oscillators are independent. If either bank measures below 1 kHz, change just its entry to **4** in the Arduino `kPrescale` array or Berry `self.prescale` list. Order is A then B. Rebuild or reload after restart, measure again and confirm the fixture's permitted frequency range. At 25 MHz, 4 gives about **1,221 Hz**. See [NXP section 7.3.5](https://www.nxp.com/docs/en/data-sheet/PCA9685.pdf#page=25).

### Optional calibration

The separate ShopFour test with one fixture and 47 ft of Cat6 started three times at 43% and failed at 42% at a requested 1,000 Hz. It held at 39% from above. At 1,221 Hz it lit at 48% and failed at 47%. Those readings are reference points for a different optocoupler and controller. Rev F uses PS2501-1-L-A parts. No brightness curve or minimum output is assumed here.

Use [Measurements.csv](Measurements.csv) for optional later tuning. Each from-dark trial starts with a fresh zero command. For hold checks begin at full and step down. Percentages mean high time, not light output. [Power.csv](Power.csv) is a blank qualification matrix for the selected host and supply. Use only the combinations actually under review. Neither worksheet contains Rev F measurements.

| Approximate high time | 39% | 42% | 43% | 45% | 48% | 50% | 55% | 75% | 100% |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Raw count | 1597 | 1720 | 1761 | 1843 | 1966 | 2048 | 2253 | 3072 | 4096 |
