# Parts for the optical test

Use one device at a time with the [battery wiring card](Wiring-card.pdf). The resistor counts allow spares for the breadboard. The PCB itself uses surface-mount resistors.

| Part | Suggested quantity | Role |
| --- | ---: | --- |
| [Renesas PS2501-1-L-A](https://www.digikey.com/en/products/detail/renesas-electronics-corporation/PS2501-1-L-A/9564695) | 2 | Original four-pin part. [Switching curves](https://www.renesas.com/en/document/dst/ps2501-1-4-ps2501l-1-4-datasheet#page=7) |
| [onsemi FOD817A](https://www.digikey.com/en/products/detail/onsemi/FOD817A/1049821) | 2 | Lower current transfer ratio in the same pin arrangement. [Datasheet](https://www.onsemi.com/pdf/datasheet/fod814-d.pdf) |
| [Vishay 4N35](https://www.digikey.com/en/products/detail/vishay-semiconductor-opto-division/4N35/1738522) | 2 | Optional six-pin trial. Read the [different pinout](https://www.vishay.com/docs/81181/4n35.pdf) first. |
| [Nexperia PESD12VS1UA,115](https://www.digikey.com/en/products/detail/nexperia-usa-inc/PESD12VS1UA-115/2531746) | 2 | Output protection. Use a SOD-323 breakout. Include it in the final timing comparison. |
| 110 Ω and 820 Ω | 5 each | Compare the two LED drive currents, one resistor at a time. |
| 220 Ω | 5 | Emulate the PCA board resistor in the direct ESP32 test only. |
| 1 kΩ | 5 | OE pull-up during the PCA test. |
| 91 kΩ | 5 | Isolated 9 V battery load. Disconnect both battery and resistor before any fixture test. |
| 200 kΩ | 5 | Optional 4N35 base-to-emitter trial. |

Also needed are a spare USB-powered S3 with GPIO15–18 available, one Lonely Binary PCA9685 module, an isolated 9 V battery and clip, a breadboard, short and long cable pairs, a meter and appropriate isolated measuring equipment. Read the [test procedure](README.md) before wiring.
