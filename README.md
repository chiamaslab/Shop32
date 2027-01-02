# Shop32 · An ESP32 dimmer for 32 shop lights

I have 28 lights in my shop. I want to dim just the lights I need, all the way down to a single fixture. Two 16-channel PWM boards give each fixture its own control and leave four channels spare.

**Rev F · Final pilot design** &nbsp; [Release files](https://github.com/chiamaslab/Shop32/releases/tag/rev-f) · [Illustrated assembly guide](docs/Shop32-RevF-guide.pdf) · [Interactive shopping list](https://github.com/chiamaslab/Shop32/releases/download/rev-f/Shop32-Parts.html) · [Two-board CSV with spares](shopping/DigiKey-Two.csv)

The public board uses generic channel labels. This is a hand-assembly project. One fixture worked on the ShopFour test rig over 47 ft of Cat6. The Rev F hardware, PoE budget and full 32-channel load still need physical testing. [Rev E](hardware/rev-e/) remains on hold.

<p align="center">
  <a href="docs/shop32.png"><img src="docs/shop32.png" width="730" alt="KiCad render of the green Shop32 carrier on a DIN rail, with a narrow P4 Ethernet board, OLED, two PWM modules and two rows of screw terminals"></a>
  <br>
  <em>KiCad render with the narrow P4. The two PWM modules sit component-side down.</em>
</p>

[**Schematic**](docs/Schematic.pdf) · [**KiCad project**](hardware/rev-f/) · [**Top view**](docs/top.png) · [**Single-channel test**](bench/) · [**Firmware**](firmware/)

## Before seating the controller

With power disconnected, place the terminal row X8–X5 at the top and match **VBUS to J11 pin 40 at upper right**. A reversed module can fit the sockets and suffer damage. Check the actual module and plugs against the [1:1 fit sheets](docs/J11-fit-check.pdf).

[![Under-module artwork, S3 jack, six printed PoE contacts and antenna](docs/S3-Alignment.png)](docs/Shop32-J11-Outline.pdf)

The narrow S3 has both ports at the top, with USB-C facing the carrier. The narrow P4 has Ethernet at the opposite end. The P4-NANO is too wide. [See the carrier with the socket empty](docs/carrier.png).

## How one light gets dimmed

The ESP32 talks to two PCA9685 modules over I²C. Each PWM output drives an optocoupler. On the other side of that optocoupler, a phototransistor pulls down or releases the fixture’s own DIM pair. The longer the pair stays released, the brighter a compatible driver should run.

Each light has its own pair of wires all the way back to the board. The returns stay separate from each other and from controller ground. **Only the dimming signal goes through Shop32.** Fixture power stays with the driver. Never put mains, LED power, PoE or an external voltage on a DIM terminal.

| On the carrier | What it does |
| --- | --- |
| Waveshare ESP32-S3-ETH or narrow ESP32-P4-ETH | Runs the controller over wired Ethernet. I’m aiming for a single PoE cable with the matching module and Wi-Fi backup on the S3. |
| Two Lonely Binary PCA9685 modules | Bank A at `0x40` serves channels 1–16. Bank B at `0x41` serves 17–32. The PWM rows plug straight in. Each stock module uses one five-wire control ribbon. |
| 32 optical channels | Eight 3.81 mm screw terminal blocks each carry four independent DIM pairs. [Follow any channel from socket to terminal](hardware/rev-f/assembly/Channels.csv). |
| Onboard 3.3 V supply | Takes the load of the optocouplers and PWM modules off the ESP32 board’s regulator. A 5 V screw input provides a manually selected alternative to host power. |
| Local controls | A push button wakes the optional OLED to show the IP address. A mechanical switch opens both optocoupler LED feeds to request full brightness. |

## Build the first channel

1. Check [power selection and assembly](hardware/rev-f/) before moving any jumpers. Choose a single source. Disconnect PoE before plugging in USB.
2. Start with the common components and **R1, OC1, D1 and X1**. A 110 Ω carrier resistor and the module’s 220 Ω give 330 Ω nominal. The [shopping list](shopping/) covers two builds with selected spares. The plug-in boards and enclosure are separate.
3. Follow the [first-board plan](hardware/rev-f/Bench-plan.md). With fixtures disconnected, verify both PWM banks wake before ARM. The [Arduino and Tasmota programs](firmware/) are for attended bench work. A cold start can leave the lights dark. After setup, STOP can request full brightness. Neither control isolates power.
4. Verify OFF, a stable intermediate level, FULL and the physical override on one channel before soldering the rest. [DIN mounting and cabinet layout](hardware/rev-f/mechanical/Install.md) cover the optional panel override at JP4.

## Bench log

[**Test 3 · One powered fixture on 47 ft of Cat6**](docs/tests/03-fixture/)

At 1,000 Hz the fixture started three times at 43% and held at 39% after full brightness. At 1,221 Hz it started three times at 49%. These percentages describe commands on that rig. Light output and calibration depend on the fixture.


[**Test 2 · Optocoupler output at 1,221 Hz**](docs/tests/02-optocoupler/) &nbsp; · &nbsp; 2 January 2027

With the measured 99.5 kΩ pull-up and a 50% command, 47 ft of Cat6 reduced the time at or above 5.025 V from 213.6 to 165.4 µs. The log includes both resistor values and the correction to the original load label. No fixture was connected.

[![ShopFour output on short leads and 47 ft of Cat6](docs/tests/02-optocoupler/target/pulse-comparison.png)](docs/tests/02-optocoupler/)

[**Test 1 · Three oscilloscope captures**](docs/tests/01-gpio4/) &nbsp; · &nbsp; 2 January 2027

With my four-channel ShopFour rig driving the optocoupler inputs, I measured GPIO4 at 1,000, 1,221 and 2,000 Hz. Each frequency was within 0.1 Hz of its target. The 50% command measured about 50.29% duty. The fixtures were disconnected.

[![Rigol CH1 capture of the ShopFour GPIO4 signal at 1221 Hz](docs/tests/01-gpio4/gpio4-1221Hz.png)](docs/tests/01-gpio4/)

## Design files and checks

KiCad 10.0.9 reported [zero ERC errors or warnings](hardware/rev-f/checks/erc.rpt) and [zero layout or schematic parity issues](hardware/rev-f/checks/drc.rpt). The [fabrication audit](hardware/rev-f/checks/Copper-check.txt) matched 498 pads and 181 nets. Physical fit, thermal performance and installation suitability require a real build.

The earlier [single-channel experiment](bench/) includes a wiring card, sketch, simulation and blank worksheets. The measured results are in the three test logs above.
