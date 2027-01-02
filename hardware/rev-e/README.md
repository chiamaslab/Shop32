# Rev E · Hardware review

> [!CAUTION]
> **Do not order or power this board.** This directory is a review copy. The public drawings correct port labels and replace installation-specific markings with channel numbers. The copper, holes and component locations still match the held revision. Rev E is archived. See [Rev F](../rev-f/README.md) for the pilot.

[Open the schematic PDF](https://github.com/chiamaslab/Shop32/blob/fb822218ba4714ad3efcacb5afb75574231d86ac/docs/Schematic.pdf) · [Top view](https://github.com/chiamaslab/Shop32/blob/fb822218ba4714ad3efcacb5afb75574231d86ac/docs/top.png) · [J11 fit check](https://github.com/chiamaslab/Shop32/blob/fb822218ba4714ad3efcacb5afb75574231d86ac/docs/J11-fit-check.pdf)

Open [Shop32.kicad_pro](Shop32.kicad_pro) in KiCad 10 with the standard libraries installed. Keep the project library tables, [local symbols](Shop32Parts.kicad_sym) and [custom footprints](Shop32DIN.pretty/) together. The assembled render includes separate models of the plug-in modules, harnesses and mounting hardware. Those models and vendor CAD downloads are outside this repository.

## Two boards fit the same holes

With the component side facing you and X8 through X5 along the upper edge, pin 1 is upper left. **J11-40 is VBUS at upper right. J11-39 is VSYS just below it.** Reversing the S3 puts the X9 feed through JP1 onto GPIO34, which can destroy the module. The rectangular outline on the board is for the P4. Use the separate S3 paper outline.

| Module | Upper edge | Lower edge |
| --- | --- | --- |
| [Waveshare S3-ETH](https://docs.waveshare.com/ESP32-S3-ETH) | RJ45 on top and USB-C underneath | Antenna |
| [Waveshare narrow P4-ETH](https://docs.waveshare.com/ESP32-P4-ETH) | USB-C | RJ45 |

The P4-NANO does not fit. Print the [fit sheets](https://github.com/chiamaslab/Shop32/blob/fb822218ba4714ad3efcacb5afb75574231d86ac/docs/J11-fit-check.pdf) at actual size and measure both 100 mm bars. The S3 extends about 15 mm beyond the P4 outline at the top. Check the clearance over F1 and D33, the plug body, the latch and the antenna in an unpowered mock-up. The QR codes lead to [this project](https://github.com/chiamaslab/shop32).

## Power and failure modes

The 200 × 150 mm carrier uses a dedicated MCP1826S regulator and a TCA9517 I²C buffer. JP3 selects the input for the carrier regulator. JP1 separately routes protected X9 power to the host. The design uses **one source at a time**. Keep PoE, USB and X9 mutually exclusive. There is no automatic failover. The 5 V current available from each host, startup behavior, regulator temperature and power sequencing still need measurement.

Opening SW1 interrupts the two LED feeds. A driver that goes to full brightness on an open DIM pair should then go bright. Test both poles of the actual switch by continuity before relying on the printed direction. The intended NORMAL connections are 1–2 and 6–5. The FULL throws lead to unused pads 3 and 4.

A reset with optical power present can have the opposite effect. The [PCA9685 MODE2 table](https://www.nxp.com/docs/en/data-sheet/PCA9685.pdf#page=16) gives low outputs at OE high with the reset setting of `0x04`. That can turn every optocoupler on. Configuring `0x05` helps after initialization. A frozen processor may keep the last command active. I’m considering a watchdog that releases both LED feeds, a panel switch and separate handling of display faults.

## Design references

| Files | What to check |
| --- | --- |
| [Schematic](Shop32.kicad_sch) · [PCB](Shop32.kicad_pcb) · [Clearance rules](Shop32.kicad_dru) | Logic-to-field separation, orientation and startup states. The 6 mm layout target is not an electrical safety rating. |
| [Carrier parts](parts/BOM.csv) · [Plug-in parts](parts/Off-board.csv) | Candidate footprints, socket engagement and the two possible control connections. These lists are for review. |
| [PWM control ribbons](parts/Harness.csv) · [Channel map](parts/Channels.csv) | Stock modules use J12/J13. The optional direct J9/J10 connection needs module rework. The two banks face opposite directions. |
| [One-channel experiment](../../bench/) | Compare two DIP-4 optocouplers against a DIP-6 part before fixing the footprint and LED current. |

The measured module capacitor projects 13.2 mm. With 15 mm spacers that leaves 1.8 mm nominal clearance. Verify header engagement, tolerances and both modules in person. Leave both V+ links on each module open. The [Lonely Binary V+ guide](https://learn.lonelybinary.com/manuals/pca9685/v-plus-and-vcc) explains the separate power rails.

Check each installed driver for PWM support, permitted levels and behavior with the DIM pair shorted or open. Drivers sold as 1–10 V may stay lit with the pair shorted. A dark fixture can still be live. Keep independent work lighting available. The controller provides no emergency lighting or mains disconnect function.

## Reproduce the KiCad checks

Run in this folder with KiCad 10 and its standard libraries. Reports go to a temporary directory.

```sh
out="$(mktemp -d)"
kicad-cli sch erc --exit-code-violations -o "$out/erc.txt" Shop32.kicad_sch
kicad-cli pcb drc --refill-zones --schematic-parity --all-track-errors --exit-code-violations -o "$out/drc.txt" Shop32.kicad_pcb
```

KiCad 10.0.9 reported no ERC errors or warnings, no DRC violations, no unconnected pads and no schematic parity issues under the configured rules. These checks cannot detect a reversed plug-in module or predict optical timing.
