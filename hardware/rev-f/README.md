# Shop32 Rev F • carrier and assembly notes

One narrow Waveshare Ethernet host drives two 16-channel PWM modules. Each output has its own isolated transistor and dedicated DIM pair. X1–X7 serve 28 fixtures and X8 reserves four more. This is the final design for a hand-built pilot. Keep mains, LED output wiring and passive PoE out of the controller.

[Assembly guide](../../docs/Shop32-RevF-guide.pdf) · [Schematic](../../docs/Schematic.pdf) · [J11 fit sheets](../../docs/J11-fit-check.pdf) · [Hand assembly](assembly/Hand-assembly.csv) · [Purchasing](../../shopping/README.md)

![Rev F carrier on DIN plate. Narrow P4 example with optional display and without the PoE daughterboard.](../../docs/shop32.png)

The render illustrates placement using the narrow P4, modeled ribbons and a generic display. Use the physical stack for final clearances. The J11 footprint retains its original library name P4_2x20_SSW. The QR codes point to [the project repository](https://github.com/chiamaslab/shop32). See the [empty carrier and J11 details](../../docs/Shop32-J11-Outline.pdf). Align the jack, six printed PoE contacts and antenna before the S3 covers them. The six marks are ink only.

## Build files

Open [Shop32.kicad_pro](Shop32.kicad_pro) in KiCad 10 with the standard libraries and keep the included library tables, symbols and footprints alongside it. The assembly images include illustrative plug-in models. Third-party model libraries are separate. The [Rev F release](https://github.com/chiamaslab/Shop32/releases/tag/rev-f) includes the generic bare-board ZIP and checksums.

[ERC](checks/erc.rpt) · [DRC](checks/drc.rpt) · [Drilling](checks/drill.rpt) · [Copper audit](checks/Copper-check.txt) · [First-board plan](Bench-plan.md)

## Host and orientation

**Start with all power disconnected.** Face the component side with X8–X5 across the top. The square pin at the upper left of J11 is 1. Check VBUS at upper right pin 40, VSYS immediately below at 39 and GND at 38, 33, 28 and 23. Never rely on row alignment alone. A reversed host can put the backup supply on a GPIO.

| Choice | What faces you | Top edge at pins 1 and 40 | Opposite end |
|---|---|---|---|
| [ESP32-S3-ETH](https://docs.waveshare.com/ESP32-S3-ETH) with matched PoE option, primary | RJ45 face. USB-C, BOOT and RESET face the carrier | Both RJ45 and USB-C | Antenna |
| [ESP32-P4-ETH](https://docs.waveshare.com/ESP32-P4-ETH), narrow wired alternative | RJ45 and USB-C face | USB-C | RJ45 |

The S3 vendor signal diagram looks at the USB side and shows VBUS on the left. Turn the board over left-to-right to get the installed view. Only use headers whose long pins enter the sockets in this orientation. Check the actual board against [both host fit sheets](../../docs/J11-fit-check.pdf) before committing. No P4-NANO or P4-WIFI6 on J11. Check the radio with the lid closed. Use the S3 for Wi-Fi fallback and arrange a separate manual power choice if PoE fails.

| Contact | Function | S3 GPIO | P4 GPIO |
|---|---|---:|---:|
| 31 | SDA | 18 | 23 |
| 34 | SCL | 17 | 21 |
| 32 | RUN, high enables banks | 16 | 22 |
| 29 | SW2, active low | 15 | 26 |

J11.36 supplies the host I²C pull-ups, U2 B side and button circuit only. Keep the onboard host 3.3 V rail separate from U1 output. Avoid competing peripherals on these pins, including the S3 camera. For service with inaccessible buttons, disconnect power and remove the module to flash it separately.

## Power selection

Change links only with every source disconnected. Fit **one shunt on JP3**. Fit JP4 for normal operation. Leave J14 empty when using J11.

| Power mode | JP1 | JP2 | JP3 | Connection |
|---|---|---|---|---|
| J11 PoE | Open | Open | 1–2 | Matched PoE receiver fitted. No USB or X9 |
| J11 USB-C | Open | Open | 1–2 | USB supply only. Disconnect powered Ethernet and X9 |
| J11 manual backup | Closed | Open | 2–3 | Regulated 5 V DC at X9 only. No USB or PoE |
| J14 self-powered | Open | Open | 2–3 | J11 vacant. X9 for carrier. J14.1 disconnected |
| J14 powered from X9 | Closed | Closed | 2–3 | J11 vacant. Only for a verified compatible 5 V input on J14.1 |

X9 upper 1 = GND, lower 2 = +5 V. D33 band faces down at K. Start at 5.0 V. Verify actual TP7 and TP8 under load. No automatic switchover. JP1 supplies the host from X9 and JP2 connects VSYS to J14. Never put raw PoE or a second source on a power pin. See [power review](Power-design.md).

J14 is an optional JST XH 2.50 mm interface. Reading from marked contact 1, the order is VSYS through JP2, GND, host 3V3 output, SDA, SCL and RUN. The alternate host must supply the 3.3 V signal reference and use 3.3 V logic. J14 lacks a key signal for SW2. A custom controller requires its own firmware and pin checks.

## Build the stock version

1. Use [BOM rows Both and Stock](assembly/BOM.csv), the [off-board list](assembly/Off-board.csv) and the [hand-placement list](assembly/Hand-assembly.csv). J11 needs two 20-way sockets. The SMD positions and paste artwork are reference data only. The final board has 143 fitted pieces excluding plug-ins, links and hardware.
2. Populate common parts and **R1, OC1, D1, X1** first. U1 uses three leads, tab at ground. Follow the U2 pin 1 mark. The band on each D1–D32 goes to the positive DIM terminal. X1–X8 use Phoenix 1727078, X9 uses 1727010. Wire entry faces out. All have 3.81 mm pitch and 1.20 mm plated holes. Use the [pitch gauge](../../docs/Shop32-RevF-terminal-gauge.pdf).
3. Seat the yellow signal rows in J1–J8, components toward the carrier. A uses 0x40 below with address bridges open. Rotate B 180° above and close A0 only for 0x41. Use **15 mm** insulating spacers. The measured 13.2 mm capacitor leaves 1.8 mm nominal. Check tilt, solder tails, mounting screws and unused pins. Contact insertion equals 11.05 mm socket height plus module-face-to-tip projection minus 15 mm. Compare actual parts with the [ESQ drawing](https://suddendocs.samtec.com/catalog_english/esq_th.pdf).
4. Fit J12 and J13. Leave J9 and J10 unpopulated. Follow [Harness.csv](assembly/Harness.csv) for two short five-wire leads. Mark the GND ends. Keep module USB, servo power V+ and V+ selectors disconnected. For the reworked alternative only, replace the two module control headers with vertical ones at GND through OE and use elevated J9/J10 instead of the two cable headers. This needs a separate fit check and is excluded from the default cart.
5. The optional J15 display is a 3.3 V SSD1306, 128 × 64, 0x3C. Pins left to right must be GND, VCC, SCL, SDA. Check polarity, pull-ups to local 3.3 V and the size against the 28 × 28.5 mm silkscreen outline. Brace the free edge with an insulator. SW2 wakes the screen for 15 seconds. An OLED-only error disables display updates. A fault on the shared bus can still affect PWM control.
6. [Install on the DIN plate](mechanical/Install.md) using four 12 mm insulating supports. Route the seven dedicated four-pair cables by [Channels.csv](assembly/Channels.csv). Each odd pin is solid DIM+, its even mate striped DIM−. Read the terminal printing from the corresponding cable edge. Identify terminals using the actual driver markings. Leave X8 open. Confirm cable and circuit classification before permanent installation.

## Optical drive and full-bright override

Local 3V3 goes through JP4 and then SW1 to each LED bank. For CH01 the path continues via R1 to OC1 pin 1, then pin 2 to J1.1 and the module series resistor to PWM0. The isolated collector on pin 4 goes to X1.1 DIM+, emitter 3 to X1.2 DIM−. Each pair is separate from logic, earth and every other pair. High PWM releases DIM. A greater high fraction requests more light.

| Ref | Final value, 1% 0805 | Role |
|---|---:|---|
| R1–R32 | 110 Ω | Plus 220 Ω on the module, 330 Ω total |
| R33 | 1 kΩ | OE pull-up |
| R34 | 2.2 kΩ | RUN pull-down |
| R35 | 10 kΩ | SW2 pull-up |
| R36 | 1 kΩ | SW2 series protection |
| R37, R38 | 4.7 kΩ | Host I²C pull-ups |

Set SW1 NORMAL by unpowered continuity, 1–2 and 6–5 both closed. Label it after measurement. JP4 takes a shunt or isolated normally closed panel contact. An open contact or SW1 FULL cuts optical LED power. A compatible, powered driver should return to full brightness. Closing both immediately restores active commands.

**Darkness can occur on power-up or a hang.** The PCA reset defaults can drive low until configuration. After both banks are awake with MODE2 = 0x05, OE high requests full light. A stuck RUN can leave the last command active. No control state disconnects fixture power. Keep independent lighting available. Follow the [first-board plan](Bench-plan.md) and [firmware setup](../../firmware/README.md).

## Reproduce the fabrication checks

Download [the generic bare-board ZIP](https://github.com/chiamaslab/Shop32/releases/download/rev-f/Shop32-RevF-Generic-Bare-PCB.zip) into this directory. Use KiCad 10.0.9, Python 3.9+ and GEOS C 3.11+. From `hardware/rev-f`, run the following commands. The XML export uses local paths, so keep the generated file out of commits.

```sh
out="$(mktemp -d)"
kicad-cli sch erc --exit-code-violations -o "$out/erc.rpt" Shop32.kicad_sch
kicad-cli pcb drc --refill-zones --schematic-parity --all-track-errors --exit-code-violations -o "$out/drc.rpt" Shop32.kicad_pcb
kicad-cli sch export netlist --format kicadxml -o checks/Shop32.xml Shop32.kicad_sch
python3 checks/RevF-audit.py Shop32-RevF-Generic-Bare-PCB.zip
```

The audit is specific to these KiCad plots. It checks connectivity and nominal copper spacing. It cannot certify isolation, fit or operation.
