# Two experiments with the full controller

> [!WARNING]
> The Rev E carrier is on hold. Keep it unpowered. These are review sources for the 32-channel design. Use the [separate loose-component sketch](../bench/) only with its own test circuit.

| Program | Purpose |
| --- | --- |
| [Shop32Test](Shop32Test/Shop32Test.ino) · [display code](Shop32Test/StatusScreen.h) | Arduino serial prototype with Ethernet and an optional SSD1306 IP display. |
| [shop32.be](Tasmota/shop32.be) | Tasmota Berry prototype with explicit arm, stop, status and channel commands. Requires the appropriate board and I²C configuration. |

The carrier uses an **inverting** RUN stage driving both PCA9685 OE inputs. The standalone bench circuit uses a **direct** OE connection instead. On the S3 the bench sketch drives GPIO15 as PWM, while the carrier uses it for a push button.

| Carrier signal | ESP32-S3 | Narrow ESP32-P4 |
| --- | ---: | ---: |
| SDA | 18 | 23 |
| SCL | 17 | 21 |
| RUN | 16 | 22 |
| Display button | 15 | 26 |

Both full-controller prototypes initialize all channels at zero. A two-minute inactivity timeout or failed display transfer can disarm both banks and darken the room. These programs do not provide unattended lighting control. The pending design questions are in the [hardware review](../hardware/rev-e/).

## Run desktop checks

The tests simulate the bus, display and processor I/O. No hardware is required. From this directory, run the C++ tests with a C++17 compiler.

```sh
set -e
out="$(mktemp -d)"
(
  cd Shop32Test/extras/check
  for cpu in ESP32S3 ESP32P4
  do
    c++ -std=c++17 -Wall -Wextra -Werror -I. -DCONFIG_IDF_TARGET_"${cpu}"=1 check.cpp -o "$out/$cpu"
    "$out/$cpu"
    "$out/$cpu" without-oled
  done
)
```

For the [Berry simulation](Tasmota/test_host.be), use Tasmota’s host Berry interpreter from the Tasmota subdirectory.

```sh
cd Tasmota
berry test_host.be
```

These simulations exercise software states. They do not establish compatibility with a specific Tasmota image, PoE hardware or P4 chip revision.
