# Cat Sim

A Raspberry Pi device hidden in a box that **plays cat meow sounds when the box is picked up**.


## How it works

1. A GY-521 (MPU-6050) accelerometer is read continuously over I²C.
2. At rest, the combined acceleration (the magnitude of the x, y, and z readings) is about 1g, no matter how the box is tilted. Picking the box up pushes it away from 1g.
3. When that movement is large and sustained enough, the program plays a randomly chosen meow from the `audio/` folder.
4. A systemd service starts the program every time the Pi boots, so the device works as soon as it is plugged in.

## Hardware

| Part | Notes |
|------|-------|
| Raspberry Pi 5 | Built and tested on a Pi 5 |
| HiLetgo GY-521 (MPU-6050) | 3-axis accelerometer and gyroscope, I²C, address `0x68` |
| Waveshare USB sound card + 8Ω 5W speaker | The Pi 5 has no headphone jack, so audio goes over USB |
| Female-to-female jumper wires | Connect the sensor directly to the Pi header |
| Power source | Official 5V/5A supply, or a power bank that supports 5V/5A |

### Wiring: GY-521 to Raspberry Pi

| GY-521 pin | Raspberry Pi pin |
|-----------|------------------|
| VCC | Pin 1 (3.3V) |
| SDA | Pin 3 (GPIO2) |
| SCL | Pin 5 (GPIO3) |
| GND | Pin 9 (GND) |

Leave XDA, XCL, AD0, and INT unconnected.

- Power the sensor from **3.3V**, not 5V.
- Solder the header pins to the sensor first. The short ends go through the board and get soldered, and the long ends take the jumpers.
- SDA and SCL are fixed pins, so they can't be moved.

The speaker connects to the sound card's speaker header, and the sound card plugs into a USB port. Nothing audio-related touches the GPIO pins.

## Software setup

### 1. Enable I²C

```bash
sudo raspi-config nonint do_i2c 0
sudo reboot
```

Then confirm the sensor is detected. A `68` should appear in the grid:

```bash
i2cdetect -y 1
```

### 2. Install build tools

```bash
sudo apt update
sudo apt install build-essential libi2c-dev i2c-tools
```

### 3. Get miniaudio

Audio playback uses [miniaudio](https://github.com/mackron/miniaudio), a single-header library. `miniaudio.h` goes in the project folder, and `miniaudio_impl.c` compiles it once.

### 4. Set up audio

Plug in the USB sound card and make it the default output:

```bash
aplay -l                  # the card should be listed
wpctl status              # find the sink ID for the USB card
wpctl set-default <id>
speaker-test -c 2 -t wav  # you should hear audio
```

Put your meow files (WAV or MP3) in the `audio/` folder. Check the license of any sounds you download if you plan to share the project.

## Build and run

```bash
make
./catsim
```

Run the program **from the project folder**, because the audio paths are relative.

## Tuning sensitivity

If the meow triggers on small taps, or misses real pickups, adjust the movement threshold and the number of samples the movement has to last in the source. To find good values, print the deviation from 1g while you tap, lift, and carry the box. A tap is a short spike, while a pickup stays disturbed for longer.

The accelerometer measures **acceleration**, not distance. A slow, gentle lift produces smaller readings than a quick one.

## Run on boot (systemd)

Audio runs inside the user session, so this is a **user** service. Create `~/.config/systemd/user/catsim.service`:

```ini
[Unit]
Description=Cat Sim

[Service]
WorkingDirectory=/home/cainan/cat-sim
ExecStart=/home/cainan/cat-sim/catsim
Restart=on-failure
RestartSec=5

[Install]
WantedBy=default.target
```

Enable it, and allow it to start at boot without logging in:

```bash
systemctl --user daemon-reload
systemctl --user enable --now catsim.service
sudo loginctl enable-linger cainan
```

Useful commands:

```bash
systemctl --user status catsim
systemctl --user restart catsim              # after rebuilding
journalctl --user-unit catsim -b -n 20       # last 20 log lines
```

Stop the service before running the program by hand, or the two will conflict over the sensor.

## Troubleshooting

| Symptom | Likely cause |
|---------|--------------|
| `i2cdetect` says `/dev/i2c-1` doesn't exist | I²C isn't enabled. Run the `raspi-config` step and reboot |
| Sensor doesn't show `68` | Check SDA/SCL on pins 3 and 5, and reflow the soldered header joints |
| Sensor readings are all zero | The chip is asleep. It must be woken by writing 0 to register `0x6B` at startup, and a power glitch resets it |
| `Remote I/O error` | The sensor isn't answering, usually a loose connection or a wrong address |
| Values print as 0 or garbage | Use `%f` (not `%d`) to print floats, and cast the raw reading to `int16_t` before dividing |
| No sound | Check `aplay -l`, confirm the default sink with `wpctl status`, and confirm the file path is right |
| Playback error `-524` | The default output points at an unusable device, such as HDMI. Select the USB card |
| Service runs but nothing appears in the log | stdout is buffered. Use `setvbuf(stdout, NULL, _IOLBF, 0)` or print to stderr |
| Occasional crackling or low-power warning | The power source can't supply 5V/5A. Use the official supply |

## Project structure

```
catsim.c            main program: sensor loop, movement detection, meow playback
catsim.h            function declarations
miniaudio.h         miniaudio library (single header)
miniaudio_impl.c    compiles the miniaudio implementation
audio/              meow sound files
Makefile
```

## About the vibration motor

An earlier version of this project also vibrated the box with a small motor, driven by a GPIO pin through an NPN transistor with a flyback diode. The circuit was built and tested working. It was left out of the final version because of resource constraints, and because the vibration took away from the realism of the cat.

If you want to add it back, the design was:

- Motor + to the Pi's 5V (pin 2), and motor − to the transistor's collector
- Transistor emitter (2N2222 or 2N3904) to GND
- GPIO17 (pin 11) through a 1kΩ resistor to the transistor base, with an optional 10kΩ pull-down from base to GND
- A diode (such as a 1N4001) across the motor, with the stripe (cathode) on the 5V side

The motor can run from the Pi's 5V pin because the GPIO pin only drives the transistor, not the motor.

## Power

The Pi draws roughly 3 to 5W, so a 10,000mAh power bank should run it for about 6 to 8 hours. The Pi 5 wants a 5V/5A source. Pulling power without a shutdown can corrupt the SD card, so consider the read-only overlay filesystem in `raspi-config` (Performance Options) for a device that gets unplugged often.

## Credits

- [miniaudio](https://github.com/mackron/miniaudio) by David Reid (public domain / MIT-0)
- MPU-6050 register map from InvenSense (TDK)
