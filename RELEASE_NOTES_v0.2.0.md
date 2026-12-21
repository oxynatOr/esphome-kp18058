## KP18058 / KP18068 – v0.2.0 (pre-release)

ESPHome external components for the **KP18058 / KP18068** 5-channel LED driver, found in Tuya RGBCW bulbs and in the Shelly Multicolor Bulb E27 Gen3.

> **Changed defaults:** `rgb_current` 22.5 → 9 mA and `cw_current` 75 → 10 mA. The tags v0.1.0 and v0.1.1 still have the old, high defaults. If you relied on them, set the currents of your LEDs explicitly.

### kp18058 – LED driver
- Bit-banged 2-wire bus on any two GPIOs, one hub entry per chip (multi-chip)
- Five 10-bit float outputs (`channel: 1-5`) for `rgbww`, `rgbw`, `cwww`, …
- Output current in mA: RGB 1.5–48 mA, CW 0–77.5 mA
- Analog or chop dimming, chop frequency 500 Hz – 4 kHz
- Changes of several outputs in one loop cycle are sent as a single frame; standby when all outputs are 0
- Idle components no longer run in the main loop
- On a missing ACK the **whole frame** is resent (up to 3 times), then retried every 2 s with a warning status. Earlier code repeated single bytes, which could shift all following registers.
- Validation fails when two outputs use the same channel of one chip
- `ignore_ack` option for debugging
- `refresh_interval` option (default off, at least 100 ms): send the current state again periodically
- No short blackout after a reboot: the first frame is sent after the light has restored its state
- SDA is released right at the falling edge of the 8th clock, so the master never drives it against the chip's ACK
- Standby frame keeps the configured currents and chop frequency (like the Espressif `lightbulb_driver`)
- A hub without any output now compiles (`output` is loaded automatically)
- Low default currents (9 mA / 10 mA), so an unconfigured bulb is not overdriven; the examples use them too
- A data line stuck low is no longer taken for an ACK: the frame counts as failed, sets a warning and is retried
- `data_pin` and `clock_pin` only accept GPIOs of the microcontroller, not of an I/O expander
- Host test with a simulated chip and `docker/check.ps1` / `check.sh` (config, compile and bus tests with a cached toolchain)

### rgbw_ct_table – new light platform
- For lamps with red, green, blue and **one** white LED
- Exclusive RGB and colour temperature modes; the colour temperature comes from a calibration table (linear interpolation in kelvin)
- Optional RGB white balance (`red_gain`, `green_gain`, `blue_gain`)
- Works with any `FloatOutput`

### Devices
- **Shelly Multicolor Bulb E27 Gen3** (ESP32-C3, KP18068, DAT=GPIO4, CLK=GPIO5): pins, currents, channel order and colour temperature table taken from the stock firmware 2.0.1, see [`examples/rgbw-ct-table.yaml`](examples/rgbw-ct-table.yaml)
- Tuya RGBCW bulbs with CB2L / BK7231N (KP18058): see [`examples/kp18058-rgbcw.yaml`](examples/kp18058-rgbcw.yaml)

### Known limitations
- This version has **not been run on a powered chip yet**. An earlier build drove a real Shelly Multicolor Bulb E27 Gen3 (KP18068) in October 2026
- Colour accuracy, the lowest dimming steps and the LED currents are not measured
- The KP18058 itself (Tuya bulbs) is not tested

### Safety
The driver sits on the mains side of a bulb, which is not isolated. Never connect a bulb to the mains while it is wired to a programmer or an ESP.

### Install
```yaml
external_components:
  - source:
      type: git
      url: https://github.com/oxynatOr/esphome-kp18058
      ref: v0.2.0
    components: [kp18058, rgbw_ct_table]
```

See the [README](https://github.com/oxynatOr/esphome-kp18058#readme) for configuration and wiring.

### Credits
Protocol knowledge from the OpenBeken KP18058 driver, the unmerged ESPHome PR #7685 and the Espressif `lightbulb_driver`.
