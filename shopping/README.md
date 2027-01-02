# Shop32 Rev F final • parts for two 32-channel carriers

[Open the interactive parts list](https://github.com/chiamaslab/Shop32/releases/download/rev-f/Shop32-Parts.html) in a browser after downloading the HTML or extracting the [shopping ZIP](https://github.com/chiamaslab/Shop32/releases/download/rev-f/Shop32-RevF-Shopping.zip). It starts with **two complete carrier builds plus spares** using unmodified PWM module headers. The 34 selected DigiKey lines cover the parts soldered to both PCBs, shunts, module hardware and control ribbons. The bare boards, plug-in modules, cables to the fixtures and cabinet parts are separate.

**The default selection is $204.23 at archived US prices**, including $18.61 in spares. Actual availability, pricing, order multiples, tax, tariffs and shipping must be checked with each supplier.

## Choose one ordering method

1. Use the local page to remove anything on hand and add optional items. The cart button adds the selection to the existing DigiKey cart. Review once before checkout. Repeated clicks can duplicate lines.
2. Alternatively import [DigiKey-Two.csv](DigiKey-Two.csv) into [DigiKey MyLists](https://www.digikey.com/en/mylists/). Map the three columns to DigiKey part number, quantity and customer reference. Use **Save CSV** on the page for a customized selection, or [DigiKey-One.csv](DigiKey-One.csv) for one board plus spares.

The [full parts table](Part-crosswalk.csv) includes assembly notes, historical prices and quantities. [Separate purchases](Separate-purchases.csv) lists supplier options for the modules and cabinet. The cart URLs and downloads were tested offline. No cart was submitted. [DigiKey FastAdd documentation](https://forum.digikey.com/t/digikey-fastadd-bulk-add-parts-into-a-digikey-cart-via-third-party-tooling-and-urls/61356/1)

## Optional comparison optocouplers

For bench measurements, the unchecked **Optional bench comparison** group adds ten [Lite-On LTV-817-A (LTV-817A)](https://www.digikey.com/en/products/detail/liteon/LTV-817-A/3199509) parts for the entire order. The distributor SKU is 160-2037-5-ND, rated 80–160% CTR at 5 mA. Its archived ten-piece price is $2.82. Keep the stock Renesas PS2501-1-L-A on OC1–OC32. Selecting the samples leaves the 71 stock parts in the two-board order. [DigiKey-Comparison.csv](DigiKey-Comparison.csv) orders only these ten samples. Skip that import if already selected on the page.

## What to fit

- **R1–R32 are 110 Ω, 1%, 0805**. Retain each stock PWM board’s 220 Ω output resistor for 330 Ω nominal per channel. The Renesas optocoupler and the assembled carrier still need a one-channel check.
- R33 and R36 are 1 kΩ, R34 is 2.2 kΩ, R35 is 10 kΩ, and R37 and R38 are 4.7 kΩ. All are 1%, 0805.
- Each carrier takes eight [Phoenix 1727078 blocks](https://www.digikey.com/en/products/detail/phoenix-contact/1727078/348702) and one [1727010](https://www.digikey.com/en/products/detail/phoenix-contact/1727010/348696) for X9. Pitch is **3.81 mm (0.150 in)**. The first and last pins of the [eight-way block](https://docs.rs-online.com/3ef4/0900766b813f83d4.pdf) are 26.67 mm apart.
- D1–D32 are unidirectional, with the cathode band at DIM+. If sourcing the same part from [LCSC C131084](https://www.lcsc.com/product-detail/C131084.html), deselect the TVS row at DigiKey. Buy 80 if sold in tens for the 71-part target.
- Each board uses one [Pololu 4572 ribbon](https://www.pololu.com/product/4572), separated into two groups of five and terminated in four [1904 housings](https://www.pololu.com/product/1904). DigiKey lists packs of five, so buy two. Pololu offers a ten-pack, so one direct pack covers both builds. Remove the corresponding rows if buying direct. Fit J12 and J13, leave J9 and J10 empty and keep V+ disconnected.

## Host orientation and jumpers

With all power disconnected, put X8–X5 at the top. Match the host to the alignment artwork inside J11 before seating the module over it. **Before buying a pre-soldered host, check that the long pins enter J11 with pin 40 VBUS upper right and pin 39 VSYS just below it.** The two rows fit either way. Check the VBUS label and confirm continuity at grounds 38, 33, 28 and 23.

- On the [narrow S3](https://docs.waveshare.com/ESP32-S3-ETH), Ethernet is visible from above. USB-C sits underneath. Both connectors face the DOCS QR at the top. Align the antenna with S3 ANT. The six printed squares locate the S3 PoE contacts. Leave them bare. Verify the USB plug, boot, antenna and PoE board clearances. If header orientation is uncertain, choose 28771 with loose headers.
- On the [narrow P4](https://docs.waveshare.com/ESP32-P4-ETH), USB-C faces the top edge and Ethernet faces the bottom.
- Use one source at a time. Remove all power before changing shunts. With J11 in use, keep J14 empty and JP2 open. For host PoE or supported USB power use JP3 pins 1–2 with JP1 open. For X9 alone use JP3 pins 2–3 with JP1 fitted. Keep mains outside this carrier enclosure.
- **Fit the JP4 shunt for normal operation.** The two-board kit includes eight shunts. Each board gets one on JP3, one on JP4, one in reserve for JP1 and one spare for a powered alternate host. For the optional full-bright panel control, replace the JP4 shunt with a short, insulated loop and a maintained dry contact rated for at least 0.5 A DC at 3.3 V. No external voltage. Meter the contact closed in NORMAL and open in FULL. Verify operation on CH01. Consider the effect of any panel cutout on the enclosure rating.

## Separate purchases

Quantities assume two installations. Reuse matching modules and subtract hardware already on hand. For one live controller plus a spare PCB, one set of cabinet hardware is enough. For PoE, provide a compatible IEEE 802.3af source and Ethernet lead per active controller. Allow one dedicated twisted pair per fixture, seven four-pair cables for 28 lights or eight for 32. Choose cable, entries, restraints, anchors and rail fasteners for the actual installation.

| Use | Two boards | Supplier | Purchase notes |
|---|---:|---|---|
| Primary host | 2 kits | [Waveshare ESP32-S3-POE-ETH-M 34884](https://www.waveshare.com/product/esp32-s3-eth.htm) | One narrow kit per board. Check the long pins project from the USB side. Choose 28771 instead for loose headers. |
| Alternate host | 2 instead | [Waveshare ESP32-P4-POE-ETH 32088](https://www.waveshare.com/product/arduino/boards-kits/esp32-p4/esp32-p4-eth.htm) | Narrow wired-only alternative to S3. The P4-NANO and P4-WIFI6 do not fit. |
| Required PWM | 4 | [Lonely Binary PCA9685 USB-C v1.0](https://lonelybinary.com/collections/adc-drivers/products/pca9685-16-channel-servo-driver-board-usb-c-power) | Two per board. Check exact header spacing, capacitor clearance and 220 Ω output resistors. |
| Optional screen | 1 four-pack | [MakerFocus 0.96-inch SSD1306](https://www.makerfocus.com/collections/oled/products/4pcs-i2c-oled-0-96-inch-display-module-with-du-pont-wire-40-pin-for-arduino-uno-r3-stm) | Check 27 mm square, 3.3 V, 0x3C and GND, VCC, SCL, SDA in that order. Allow for a nonconductive support. |
| Optional JP4 | 2 | [C&K 7101SYZQE maintained switch](https://www.digikey.com/en/products/detail/c-k/7101SYZQE/25966) | Candidate for a suitable indoor panel. Use COM and one throw. Check fit and required cabinet rating first. |
| Optional JP4 | 1 pack | [Pololu 1901](https://www.pololu.com/product/1901) | Use one insulated two-position housing per board in place of the JP4 shunt. |
| Optional JP4 | 1 pack | [Pololu 1840](https://www.pololu.com/product/1840) | Two leads per panel switch. Use one female crimp per lead and trim to length at the switch. Insulate lugs and restrain leads. |
| Optional DIN | 2 | [QILIPSU QL-413118PTH](https://qilipsu.com/product-237.html) | One per installed carrier. Check 410 × 310 × 180 mm shell and 268 × 367 mm mounting panel. |
| Optional DIN | 2 | [Winford DINR135-025](https://www.winford.com/products/dinr135.php) | 250 mm TH35 rail. Allow three M5 fixing sets per rail. |
| Optional DIN | 2 | [Winford DINP05-8060A-1](https://www.winford.com/products/dinp05-8060a.php) | Plate with clips. Add optional M3 mounting hardware in the parts page. |
| Alternate J14 | 2 | [JST XHP-6](https://www.digikey.com/en/products/detail/jst-sales-america-inc/XHP-6/1651016) | J14 harness for an external controller only. Leave J11 empty. |
| Alternate J14 | 12 | [JST ASXHSXH22K152](https://www.digikey.com/en/products/detail/jst-sales-america-inc/ASXHSXH22K152/6684931) | Up to six leads per board, depending on configuration. Confirm the controller end, lead length and pinout first. |

## Parts by reference

The first five groups are the default cart. The last two groups are optional. The two boards use 143 soldered parts each, consolidated into 27 manufacturer part numbers. The seven default accessory lines include the two cable products sold in order units. Spares add at least 10% on inexpensive lines, rounded up, with at least two spare resistors and capacitors of each value and an extra shunt per board. The eight-way blocks, J11 sockets, SW2 buttons, cable packs, ribbons and optional power supplies stay at their base quantities.

### Screw terminals

| Location | Part | Order link | Base | Extra | Buy |
|---|---|---|---:|---:|---:|
| X1-X8 | 8-way screw block · 3.81 mm | [1727078](https://www.digikey.com/en/products/detail/phoenix-contact/1727078/348702) | 16 | 0 | **16** |
| X9 | 2-way screw block · 3.81 mm | [1727010](https://www.digikey.com/en/products/detail/phoenix-contact/1727010/348696) | 2 | 1 | **3** |

### Dimming channels

| Location | Part | Order link | Base | Extra | Buy |
|---|---|---|---:|---:|---:|
| OC1-OC32 | Renesas optocoupler · DIP-4 | [PS2501-1-L-A](https://www.digikey.com/en/products/detail/renesas-electronics-corporation/PS2501-1-L-A/9564695) | 64 | 7 | **71** |
| D1-D32 | 12 V unidirectional TVS · SOD-323 | [PESD12VS1UA,115](https://www.digikey.com/en/products/detail/nexperia-usa-inc/PESD12VS1UA-115/2531746) | 64 | 7 | **71** |
| R1-R32 | 110 Ω · 0805 · 1% | [RC0805FR-07110RL](https://www.digikey.com/en/products/detail/yageo/RC0805FR-07110RL/727559) | 64 | 7 | **71** |

### Module headers and controls

| Location | Part | Order link | Base | Extra | Buy |
|---|---|---|---:|---:|---:|
| J1-J8 | Samtec elevated 1×4 socket | [ESQ-104-12-T-S](https://www.digikey.com/en/products/detail/samtec-inc/ESQ-104-12-T-S/2640946) | 16 | 2 | **18** |
| J12 J13 | Samtec 1×5 pin header | [TSW-105-07-T-S](https://www.digikey.com/en/products/detail/samtec-inc/TSW-105-07-T-S/1101619) | 4 | 1 | **5** |
| J11 | Samtec 1×20 host socket | [SSW-120-01-G-S](https://www.digikey.com/en/products/detail/samtec-inc/SSW-120-01-G-S/1112087) | 4 | 0 | **4** |
| JP1 JP2 JP4 | 2-pin jumper header | [TSW-102-07-T-S](https://www.digikey.com/en/products/detail/samtec-inc/TSW-102-07-T-S/1101622) | 6 | 1 | **7** |
| JP3 | 3-pin source selector | [TSW-103-07-T-S](https://www.digikey.com/en/products/detail/samtec-inc/TSW-103-07-T-S/1101621) | 2 | 1 | **3** |
| J14 | JST XH 6-pin alternate host | [B6B-XH-A(LF)(SN)](https://www.digikey.com/en/products/detail/jst-sales-america-inc/B6B-XH-A/1000381) | 2 | 1 | **3** |
| J15 | Samtec 1×4 OLED socket | [SSW-104-01-T-S](https://www.digikey.com/en/products/detail/samtec-inc/SSW-104-01-T-S/1112301) | 2 | 1 | **3** |
| SW1 | Full-bright slide switch | [JS202011CQN](https://www.digikey.com/en/products/detail/littelfuse-c-k/JS202011CQN/1640097) | 2 | 1 | **3** |
| SW2 | Momentary status button | [B3F-1002-G](https://www.digikey.com/en/products/detail/aratas-formerly-omron-components/B3F-1002-G/664748) | 2 | 0 | **2** |

### Power and logic

| Location | Part | Order link | Base | Extra | Buy |
|---|---|---|---:|---:|---:|
| U1 | 3.3 V linear regulator · TO-220-3 | [MCP1826S-3302E/AB](https://www.digikey.com/en/products/detail/microchip-technology/MCP1826S-3302E-AB/1635996) | 2 | 1 | **3** |
| U2 | I²C buffer · SOIC-8 | [TCA9517DR](https://www.digikey.com/en/products/detail/texas-instruments/TCA9517DR/5143218) | 2 | 1 | **3** |
| F1 | 1.1 A resettable fuse · 1812 | [1812L110/16DR](https://www.digikey.com/en/products/detail/littelfuse-inc/1812L110-16DR/2023965) | 2 | 1 | **3** |
| F2 | 750 mA resettable fuse · 1812 | [1812L075/24DR](https://www.digikey.com/en/products/detail/littelfuse-inc/1812L075-24DR/2023963) | 2 | 1 | **3** |
| D33 | 2 A Schottky · SMB | [STPS2L25U](https://www.digikey.com/en/products/detail/stmicroelectronics/STPS2L25U/1039649) | 2 | 1 | **3** |
| Q1 | N-channel MOSFET · SOT-23 | [AO3400A](https://www.digikey.com/en/products/detail/alpha-omega-semiconductor-inc/AO3400A/1855772) | 2 | 1 | **3** |
| C1 | 4.7 µF · X5R · 0805 | [CL21A475KPFNNNE](https://www.digikey.com/en/products/detail/samsung-electro-mechanics/CL21A475KPFNNNE/3886917) | 2 | 2 | **4** |
| C3 C4 | 10 µF · X5R · 0805 | [CL21A106KPFNNWE](https://www.digikey.com/en/products/detail/samsung-electro-mechanics/CL21A106KPFNNWE/3890983) | 4 | 2 | **6** |
| C2 C5 C6 | 100 nF · X7R · 0805 | [CL21B104KBCNNNC](https://www.digikey.com/en/products/detail/samsung-electro-mechanics/CL21B104KBCNNNC/3886661) | 6 | 2 | **8** |
| R33 R36 | 1 kΩ · 0805 · 1% | [RC0805FR-071KL](https://www.digikey.com/en/products/detail/yageo/RC0805FR-071KL/730391) | 4 | 2 | **6** |
| R34 | 2.2 kΩ · 0805 · 1% | [RC0805FR-072K2L](https://www.digikey.com/en/products/detail/yageo/RC0805FR-072K2L/727676) | 2 | 2 | **4** |
| R35 | 10 kΩ · 0805 · 1% | [RC0805FR-0710KL](https://www.digikey.com/en/products/detail/yageo/RC0805FR-0710KL/727535) | 2 | 2 | **4** |
| R37 R38 | 4.7 kΩ · 0805 · 1% | [RC0805FR-074K7L](https://www.digikey.com/en/products/detail/yageo/RC0805FR-074K7L/727929) | 4 | 2 | **6** |

### Mounting and cable parts

| Location | Part | Order link | Base | Extra | Buy |
|---|---|---|---:|---:|---:|
| Spacer | 15 mm round nylon spacer | [960150042](https://www.digikey.com/en/products/detail/w%C3%BCrth-elektronik/960150042/9488420) | 16 | 2 | **18** |
| M3x25 | M3 × 25 nylon screw | [29348](https://www.digikey.com/en/products/detail/keystone-electronics/29348/1532219) | 16 | 2 | **18** |
| Washer | M3 insulating washer | [MFW030A](https://www.digikey.com/en/products/detail/essentra-components/MFW030A/4105389) | 16 | 2 | **18** |
| Nut | M3 nylon nut | [04M030050HNDIN34814](https://www.digikey.com/en/products/detail/essentra-components/04M030050HNDIN34814/10243229) | 16 | 2 | **18** |
| Ribbon | Pololu F–F ribbon · 3 in | [4572](https://www.digikey.com/en/products/detail/pololu/4572/18092595) | 2 | 0 | **2** |
| Housing | Pololu 1×5 housing packs | [1904](https://www.digikey.com/en/products/detail/pololu-corporation/1904/10450381) | 2 | 0 | **2** |
| Shunts | 2.54 mm shunts · JP3, JP4, JP1 | [SNT-100-BK-G](https://www.digikey.com/en/products/detail/samtec-inc/SNT-100-BK-G/1756763) | 6 | 2 | **8** |

### Optional DIN hardware and DC supply

| Location | Part | Order link | Base | Extra | Buy |
|---|---|---|---:|---:|---:|
| H1-H4 | 12 mm tapped M3 standoff | [970120365](https://www.digikey.com/en/products/detail/w%C3%BCrth-elektronik/970120365/9488704) | 8 | 1 | **9** |
| M3x6 | M3 × 6 nylon screw | [97790603111](https://www.digikey.com/en/products/detail/w%C3%BCrth-elektronik/97790603111/10056387) | 8 | 1 | **9** |
| M3x8 | M3 × 8 nylon screw | [97790803111](https://www.digikey.com/en/products/detail/w%C3%BCrth-elektronik/97790803111/10056388) | 8 | 1 | **9** |
| 5VDC | Mean Well 5 V · 3 A | [MDR-20-5](https://www.digikey.com/en/products/detail/mean-well-usa-inc/MDR-20-5/7705067) | 2 | 0 | **2** |

### Optional bench comparison

| Use | Part | Order link | Qty per order |
|---|---|---|---:|
| Bench only | Lite-On rank A, DIP-4 | [LTV-817-A](https://www.digikey.com/en/products/detail/liteon/LTV-817-A/3199509) | 10 |
