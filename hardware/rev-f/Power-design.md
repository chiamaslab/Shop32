# Rev F power and I²C review

**Review status — prototype only.** The purpose of this change is to keep the optical load off the controller's onboard 3.3 V converter and its upstream diode. The shared 5 V supply still sees the combined current. Check [the schematic](../../docs/Schematic.pdf), especially sections 01, 04, 05, 08 and 09, against the [exact order copper](checks/Copper-check.txt). Use the [jumper table](README.md#power-selection) and [test plan](Bench-plan.md).

## Follow each positive path

```text
Matched PoE receiver / USB (one only)
   +5 V on host ─┬─ host diode → VSYS → host converter → H3V3
                 └─ J11.40 → F2 → JP3.1 ┐
                                         ├─ JP3.2 → TP8 → U1 → TP2 local 3V3
X9.2 → F1 → D33 ─┬─ X9_SAFE → JP3.3 ────┘
                 └─ JP1 → VSYS (TP7) → J11.39
                                   └─ JP2 → J14.1, alternate controller only

JP3 connects the center contact to exactly one outer contact.
All logic grounds are common. Every fixture DIM pair remains separate.
```

The [S3 drawing](https://files.waveshare.com/wiki/ESP32-S3-ETH/ESP32-S3-ETH-Schematic.pdf) places H1.1 on the same node as PoE output and USB VBUS. Its D1 is labeled 1N4148. The [narrow P4 drawing](https://files.waveshare.com/wiki/ESP32-P4-ETH/ESP32-P4-ETH-datasheet.pdf#page=1) shows P1.40 at the receiver output H7.5 before D2. The carrier maps both to J11.40. Confirm the actual pin numbering, module, diode, header current and supply limits. Check the specific P4 port and USB power switching before relying on pin 40 during USB-only service.

The installed source must support host demand plus the branch through F2. Check the budget for startup, radio transients, OLED refresh and all 32 installed LEDs on. Confirm source capability before connecting a computer. Never connect USB and powered Ethernet simultaneously, even with the carrier jumpers removed. No configuration here accepts raw PoE, passively injected voltage or 5 V on a logic signal.

- **F2** is a 0.75 A hold PPTC at 20 °C on the regulator branch only. It does not limit current to 0.75 A or protect the host diode. At 60 °C the manufacturer lists 0.50 A hold.
- **F1** is a 1.10 A hold PPTC at 20 °C, 0.77 A at 60 °C. On backup it carries both loads if JP1 is fitted. Check ambient derating, post-trip resistance, inrush and time to trip. [Littelfuse 1812L tables, pages 2–3](https://www.littelfuse.com/assetdocs/resettable-ptcs-1812l-datasheet?assetguid=ca5c80cb-504e-4a8a-8e74-0107520a1717)
- **D33** is only in the X9 path. Verify low voltage at VSYS and regulator headroom at worst load. There is no automatic switchover, source detection, hard overvoltage cutoff or active reverse-blocking switch. JP1 open still leaves X9 connected to JP3 pin 3 through F1 and D33. Never hot-swap the links.
- **J14** shares host power sense and bus contacts with J11. For a self-powered external host, X9 is still required for the carrier. Keep JP1 and JP2 open, connect the external host's regulated 3.3 V to J14.3, and verify common ground and startup states. If X9 also supplies the alternate host, validate J14.1 voltage and use JP1, JP2, JP3 on 2–3 and JP4 closed for normal operation. No alternate adapter has been qualified.

## Regulator checks

U1 is the [Microchip MCP1826S-3302E/AB](https://www.digikey.com/en/products/detail/microchip-technology/MCP1826S-3302E-AB/1635996), a fixed 3.3 V device. The three-lead package simplifies manual assembly. It has no enable or power-good output. The tab is connected to ground. Check 2.54 mm centers, 1.35 mm finished holes and actual molded body. Use the three-lead AB package only.

| Item | Review and acceptance evidence |
|---|---|
| Capacitors | C4 at VIN is 10 µF nominal. C1 at OUT is 4.7 µF. Include C2, C6, both module VCC networks and the OLED when calculating output capacitance. Verify ≥1 µF effective at the output, assess the 22 µF recommended maximum, and check input capacitance at least as large as output for good transient response. Use biased values, tolerances and actual BOMs. The electrolytics on V+ must stay isolated from VCC. |
| Thermal | For 300 mA local load at 5.0 V, (5.0 − 3.3) × 0.300 ≈ 0.51 W plus ground current. Check actual current, hot starts and closed-cabinet temperatures. The 1 A device rating alone does not qualify the assembly. Derive junction margin from measured temperatures and applicable package data. |
| Dynamic | With current-limited X9 and the host disconnected first, measure TP8, TP2 and output ripple during load steps. Check startup and discharge with each module combination. Check input removal with output capacitors still charged. Do not drive TP2 from another supply. |
| Faults | Verify unplugged host, absent local supply, rapid power cycling and a stalled bus. Confirm no sustained phantom powering, excessive reverse current or thermal shutdown. STOP if an unpowered node remains driven, a supply oscillates or a part exceeds its limits. |

See [Microchip DS20002057C, application sections 4.3–4.4 and AB package drawing](https://ww1.microchip.com/downloads/aemDocuments/documents/APID/ProductDocuments/DataSheets/MCP1826-MCP1826S-1000-mA%2C-Low-Voltage%2C-Low-Quiescent-Current-LDO-Regulator-20002057C.pdf). The module and OLED capacitances are unverified. Change capacitors or the regulator design if measurements do not establish adequate margin.

## Bus and reset checks

| Domain | H3V3 • controller | 3V3 • local |
|---|---|---|
| Supply | TP9 via J11.36 or J14.3 | TP2 from U1 |
| U2 | VCCB 8 and EN 5. B side faces host | VCCA 1. A side faces modules |
| SDA / SCL | TP10 / TP11, pins 6 / 7 | TP3 / TP4, pins 3 / 2 |
| Pull-ups | R37 and R38, 4.7 kΩ to H3V3 | Module resistors to local VCC. Check parallel OLED pull-ups |
| Bypass | C5, 100 nF | C6, 100 nF |

U2 is the [TI TCA9517, non-A SOIC-8](https://www.ti.com/lit/ds/symlink/tca9517.pdf). Its two supplies may rise in either order. It provides an I²C buffer with high-impedance bus pins when unpowered. It does not isolate the grounds. Section 11 describes the supply thresholds. Do not assume the first transaction is valid until both supplies are stable.

1. Verify idle-high voltage and actual pull-ups on each side. Check rise times at the configured clock with and without the display. A local bus with no module pull-ups will float.
2. Observe both directions. Check the ESP-driven low at the B inputs is below 0.4 V during contention with margin, and confirm the ESP reads U2's offset B-side low, which can reach 0.6 V under the datasheet conditions. Check the A-side device lows against the VCCA threshold. Recheck any J14 controller.
3. R35 is on H3V3. RUN drives Q1 with a pull-down to ground. R33 pulls OE up to the local supply. The two 10 kΩ pull-downs in parallel give approximately 2.75 V at OE with RUN low. Measure it with both modules installed. OE high initially produces low outputs. The bench programs set MODE2 to 0x05 and wake each bank so a healthy, configured bank releases its DIM outputs when OE goes high. See [NXP PCA9685 Tables 5 and 6](https://www.nxp.com/docs/en/data-sheet/PCA9685.pdf#page=16) and [Lonely Binary OE](https://learn.lonelybinary.com/manuals/pca9685/oe-stops-everything).
4. If U1 restarts while the host keeps RUN high, or a PCA loses configuration, a channel can go dark. A processor hang can hold the last command. The design has no separate watchdog or rail supervisor. Neither software nor the mechanical override provides a means to de-energize a fixture.
5. TP2 → JP4.1 → closed link → JP4.2 → SW1.1 and SW1.6. SW1 joins 1–2 for B and 6–5 for A in normal operation. Either switch can interrupt optical drive independently. The PCAs and the display stay powered. Validate under all-dark command. The host cannot sense a physical override.

## Optical load

The [module guide](https://learn.lonelybinary.com/downloads/pca9685-quick-reference.pdf#page=2) specifies 220 Ω in each signal line. Rev F fits **110 Ω** on the carrier. At a representative 1.2 V LED drop and 0.1 V driver low, (3.3 − 1.2 − 0.1) / 330 gives 6.06 mA. That is about 97 mA per bank, 194 mA on JP4 and 4 mW per 110 Ω part when all channels are commanded dark. These estimates exclude quiescent, pull-up and display loads. The measured current on the real boards governs. Check package sink limits at temperature. The [Renesas rank L](https://www.renesas.com/en/document/dst/ps2501-1-4-ps2501l-1-4-datasheet#page=5) is a high-CTR bin. Its switching time into the driver and cable remains an open hardware question. See the [evidence](../../docs/tests/03-fixture/).
