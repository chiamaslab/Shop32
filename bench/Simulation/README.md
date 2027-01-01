# Offline command tests

From this folder, build the sketch against the small test doubles in this directory. Keep these files outside the Arduino sketch folder.

```sh
c++ -std=c++17 -DCONFIG_IDF_TARGET_ESP32S3=1 -I. -I../Shop32PulseTest sim.cpp -o sim
./sim
```

The assertions cover five modes, DC endpoints and intermediate counts, stopping, timeout across counter rollover, bad commands, a register change and a failed I²C transaction. The fake clock, registers and PWM readback model the expected software interface only. They cannot check physical frequency, driver timing, I²C signal integrity, optocoupler behavior or hardware safety.
