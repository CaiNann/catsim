# Cat Sim

A Raspberry Pi device hidden in a box that **vibrates and plays cat meow sounds when the box is picked up**.

Sim Status

| Part | Status |
|------|--------|
| Vibration motor circuit | In progress (this README) |
| Meow sound playback | Not started |
| Pickup detection | Not started |
| Enclosure and power | Not started |

## How it works

1. A sensor detects that the box has been picked up.
2. The Pi plays a meow sound.
3. At the same time, the Pi switches on a small vibration motor.

A Raspberry Pi GPIO pin can only supply about 16mA safely, and a small vibration motor draws roughly 60-100mA or more. So the GPIO pin does not power the motor. Instead, it signals an NPN transistor, which acts as an electrically controlled switch. The motor is powered from the Pi's 5V pin through the transistor.

## Parts list (vibration circuit)

| Qty | Part | Notes |
|-----|------|-------|
| 1 | Vibration motor | MTDELE 7x25mm, DC 1.5V-6V, 50mm cable |
| 1 | NPN transistor | 2N2222 / PN2222 or 2N3904 |
| 1 | Diode | 1N4001, 1N4148, or similar (flyback diode) |
| 1 | 1kΩ resistor | Base resistor (330Ω-1kΩ also works) |
| 1 | 10kΩ resistor | Optional pull-down, keeps the motor off while the Pi boots |
| - | Breadboard, jumper wires | For testing; solder to perfboard for the final build |

## Wiring

| From | To |
|------|----|
| Pi 5V (pin 2) | Motor + (red wire) |
| Motor − (black wire) | Transistor collector |
| Transistor emitter | Pi GND (pin 6) |
| Pi GPIO17 (pin 11) | 1kΩ resistor, then transistor base |
| Transistor base | 10kΩ resistor to GND (optional pull-down) |
| Diode | Across the motor terminals (see below) |

```
Pi 5V (pin 2) ──────────┬─────────────────┐
                        │                 │
                     [Motor]          [Diode]   stripe (cathode) toward 5V
                        │                 │
                        ├─────────────────┘
                        │
                   Collector
GPIO17 (pin 11) ─[1kΩ]─ Base      (NPN transistor)
                   Emitter
                        │
Pi GND (pin 6) ─────────┘
```

### Things to check

- **Diode orientation:** the striped end (cathode) goes to the 5V side. It sits "backwards" on purpose. If the motor runs constantly regardless of the GPIO pin, a reversed diode is the first suspect.
- **Transistor pinout:** the leg order varies by brand and package. Check the datasheet for your exact part. A 2N3904 or PN2222 in a TO-92 package is usually Emitter-Base-Collector with the flat face toward you and the legs pointing down, but some 2N2222 variants are reversed.
- **Common ground:** the transistor emitter must connect to the Pi's GND.
- **GPIO voltage:** GPIO pins are 3.3V only. Never connect one directly to 5V.
- **More motors later:** use a separate supply for the motors and connect its ground to the Pi's ground.

### Why each part is there

- **Transistor:** lets a tiny base current (about 2.6mA) control the much larger motor current.
- **1kΩ resistor:** limits the base current so the GPIO pin and transistor are not overloaded.
- **Diode (flyback):** when the transistor switches off, the motor's coil produces a voltage spike. The diode gives that current a safe loop through the motor instead of hitting the transistor.
- **10kΩ pull-down:** holds the base at 0V when the GPIO pin is floating (for example, during boot), so the motor stays off.

## Software setup

Requires Raspberry Pi OS with Python 3 and `gpiozero` (preinstalled on most recent images).

```bash
sudo apt update
sudo apt install python3-gpiozero
```

### Motor test

```python
from gpiozero import PWMOutputDevice
from time import sleep

motor = PWMOutputDevice(17)

motor.value = 1.0   # full strength
sleep(1)
motor.value = 0.5   # half strength
sleep(1)
motor.off()
```

PWM lets you vary the vibration strength, which could be used for a purring effect later. gpiozero releases the pin when the script exits, but calling `motor.off()` before finishing is a good habit.

## Troubleshooting

| Symptom | Likely cause |
|---------|--------------|
| Motor never spins | Transistor legs reversed, missing ground connection, or a loose motor wire |
| Motor runs constantly | Diode reversed, or transistor legs reversed |
| Motor twitches at boot | Add the 10kΩ pull-down from base to GND |
| Connections cut out when the box moves | Move from breadboard to soldered connections |

## Roadmap

- [ ] Get the motor circuit working on a breadboard
- [ ] Add meow audio playback (speaker or audio output, sound files)
- [ ] Choose and wire a pickup sensor (tilt switch with edge detection, or an accelerometer such as the MPU6050)
- [ ] Combine sensor, sound, and vibration in one script
- [ ] Solder the circuit onto perfboard
- [ ] Power the device (battery or USB power bank) and run the script on boot
- [ ] Fit everything inside the box

## Notes

- Pickup detection will probably use GPIO edge detection (reacting to a pin changing state) with debouncing, since a switch in a moving box will bounce.
- Do not leave the motor running continuously. Small vibration motors are not built for constant duty.