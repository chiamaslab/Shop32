# Shop32 · An ESP32 dimmer for 32 shop lights

I have 28 lights in my shop. I want to dim just the lights I need, all the way down to a single fixture. Two 16-channel PWM boards give each fixture its own control and leave four channels spare.

> [!WARNING]
> **Rev E is on hold. Do not fabricate, assemble or power this revision.** An earlier mounting guide put the S3 in backwards. The socket fits either way. With JP1 fitted, the 5 V backup input can feed GPIO34 on a reversed S3. The [corrected fit sheets](docs/J11-fit-check.pdf) are for an unpowered paper check. The dimming range still needs a bench test.

<p align="center">
  <a href="docs/shop32.png"><img src="docs/shop32.png" width="730" alt="KiCad render of the green Shop32 carrier on a DIN rail, with a narrow P4 Ethernet board, OLED, two PWM modules and two rows of screw terminals"></a>
  <br>
  <em>KiCad render with the narrow P4. The two PWM modules sit component-side down.</em>
</p>

[**Schematic**](docs/Schematic.pdf) · [**KiCad project**](hardware/rev-e/) · [**Top view**](docs/top.png) · [**Single-channel test**](bench/) · [**Firmware**](firmware/)

## How one light gets dimmed

The ESP32 talks to two PCA9685 modules over I²C. Each PWM output drives an optocoupler. On the other side of that optocoupler, a phototransistor pulls down or releases the fixture’s own DIM pair. The longer the pair stays released, the brighter a compatible driver should run.

Each light has its own pair of wires all the way back to the board. The returns stay separate from each other and from controller ground. **Only the dimming signal goes through Shop32.** Fixture power stays with the driver. Never put mains, LED power, PoE or an external voltage on a DIM terminal.

| On the carrier | What it does |
| --- | --- |
| Waveshare ESP32-S3-ETH or narrow ESP32-P4-ETH | Runs the controller over wired Ethernet. I’m aiming for a single PoE cable with the matching module and Wi-Fi backup on the S3. |
| Two Lonely Binary PCA9685 modules | Bank A at `0x40` serves channels 1–16. Bank B at `0x41` serves 17–32. The PWM rows plug straight in. Each stock module uses one five-wire control ribbon. |
| 32 optical channels | Eight 3.81 mm screw terminal blocks each carry four independent DIM pairs. [Follow any channel from socket to terminal](hardware/rev-e/parts/Channels.csv). |
| Onboard 3.3 V supply | Takes the load of the optocouplers and PWM modules off the ESP32 board’s regulator. A 5 V screw input provides a manually selected alternative to host power. |
| Local controls | A push button wakes the optional OLED to show the IP address. A mechanical switch opens both optocoupler LED feeds to request full brightness. |

## Why I’m testing one channel first

In an early trial the light first came on around **44%**. At 1 kHz, that’s about 438 microseconds. I want to know how much of that time the optocoupler takes to release, how much the cable adds and what the driver does with the remaining pulse.

The [bench experiment](bench/README.md) starts with a spare ESP32-S3, one optocoupler and an isolated 9 V battery load. It compares 1 and 2 kHz directly on the ESP32, then repeats the sweep with the actual PCA9685 at frequencies it supports. A short cable and a roughly 60 ft run will help separate the effects. The [timing predictions](bench/Predictions.csv) are estimates. The [measurement sheet](bench/Measurements.csv) is still blank.

[**Printable wiring card**](bench/Wiring-card.pdf) · [Parts for one channel](bench/parts.md) · [Test sketch](bench/Shop32PulseTest/Shop32PulseTest.ino) · [Simulation](bench/Simulation/)

## Before the next board

- Check the S3’s underside USB plug against the fuse and diode with the actual sockets and PoE hardware. Both S3 ports face the same end. The P4’s ports face opposite ends.
- Pick the optocoupler after testing the long run. A six-pin part would change all 32 footprints.
- Test what happens during a reset, a frozen controller and a failed display. I want the full-bright switch accessible from outside the enclosure.

KiCad’s electrical and layout checks and the desktop simulations cover the design files and software. The assembled board, PoE power budget and behavior with real lights remain unverified. [Review notes and open questions](hardware/rev-e/README.md)
