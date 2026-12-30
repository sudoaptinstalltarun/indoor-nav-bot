# indoor-nav-bot firmware

Motor and encoder firmware for the [indoor-nav-bot](https://github.com/sudoaptinstalltarun/indoor-nav-bot) robot. The board counts the wheel encoders, controls the wheel speeds and talks to the Raspberry Pi over USB.

The ROS 2 package is on the [`main`](https://github.com/sudoaptinstalltarun/indoor-nav-bot/tree/main) branch.

| Folder | Board | Motor driver | Status |
|---|---|---|---|
| `esp32/ROSArduinoBridge` | ESP32 DevKit V1 (30-pin) | Cytron MDD10A Rev 2.0 | **On the robot now** |
| `arduino/ROSArduinoBridge` | Arduino Nano (ATmega328P). The code also runs on an Uno | L298N type | Used before the ESP32 |

Both boards answer the same serial commands, so ROS only needs the right serial port.

```
                    USB, 57600 baud            PWM + DIR
 Raspberry Pi  <--------------------->  ESP32  ----------->  MDD10A  ----->  2 motors
                                          ^                    ^               |
                                          |                    |               |
                                          |              12 V battery          |
                                          +------ encoder A and B signals -----+
```

## ESP32 and Arduino Nano compared

| | ESP32 | Arduino Nano |
|---|---|---|
| Logic level | 3.3 V | 5 V |
| Encoder supply | `3V3` | `5V` |
| Signals per motor | 1 PWM + 1 direction | 1 forward PWM + 1 backward PWM |
| PWM range | -2047 to 2047 (11-bit) | -255 to 255 (8-bit) |
| PWM frequency | 20 kHz | about 490 Hz on D9 and D10, 980 Hz on D5 and D6 |
| Speed control gains (Kp, Kd, Ki, Ko) | 160, 96, 0, 50 | 20, 12, 0, 50 |
| Speed control rate | 30 Hz | 30 Hz |
| Stops without a command after | 2 seconds | 2 seconds |
| Serial speed | 57600 baud | 57600 baud |

The ESP32's Kp and Kd are 8 times the Nano's because its PWM range is 8 times larger.

## Get the code

```bash
git clone -b hardware https://github.com/sudoaptinstalltarun/indoor-nav-bot.git nav-bot-firmware
```

---

## 1. ESP32

### Parts

| Part | Details |
|---|---|
| Board | ESP32 DevKit V1, 30-pin (ESP32-WROOM-32, CP2102 USB chip) |
| Motor driver | Cytron MDD10A Rev 2.0: 5 to 30 V, 10 A per motor, 3.3 V logic is fine |
| Motors | 2 x Rhino GB37 12 V 330 RPM with quadrature encoders |

### Wiring: ESP32 to MDD10A

| MDD10A | ESP32 | Purpose |
|---|---|---|
| PWM1 | D25 | Left motor speed |
| DIR1 | D26 | Left motor direction |
| PWM2 | D32 | Right motor speed |
| DIR2 | D33 | Right motor direction |
| GND | GND | Common ground |

### Wiring: motors

Each motor has one 6-pin connector, in this order: **M2, V, A, B, G, M1**.

| Label | What it is | Left motor | Right motor |
|---|---|---|---|
| A | Encoder channel A | ESP32 D18 | ESP32 D21 |
| B | Encoder channel B | ESP32 D19 | ESP32 D22 |
| V | Encoder supply | ESP32 3V3 | ESP32 3V3 |
| G | Encoder ground | ESP32 GND | ESP32 GND |
| M1 and M2 | Motor power | MDD10A M1A and M1B | MDD10A M2A and M2B |

- **Power the encoders from `3V3`, not `VIN`.** With a 5 V supply the encoder output measured 5 V, which can damage the ESP32.
- **M1 and M2 carry 12 V.** Connect them only to the MDD10A.
- **One motor needs M1 and M2 the other way round,** because the two motors are mounted as mirror images. The [test](#4-test-before-using-ros) shows which one.
- **Recommended:** a 10 kΩ resistor from PWM1 to GND and another from PWM2 to GND. They keep the motors off until the firmware starts.

### Wiring: power

| From | To |
|---|---|
| 12 V battery + | MDD10A power + |
| 12 V battery - | MDD10A power - |
| Raspberry Pi USB | ESP32 USB (power and serial) |

All grounds must be joined: ESP32, MDD10A, both encoders and battery -.

### Flash

Switch the 12 V motor supply off first. The motors can spin while the ESP32 has no firmware.

1. In the Arduino IDE, open **File > Preferences** and add this to **Additional boards manager URLs**:
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
2. In **Boards Manager**, install **esp32 by Espressif**. The code is written for core versions 2.x and 3.x.
3. Open `esp32/ROSArduinoBridge/ROSArduinoBridge.ino`. The folder name must stay `ROSArduinoBridge`.
4. Select **ESP32 Dev Module** and the port (usually `/dev/ttyUSB0`), then click **Upload**. If it stalls at `Connecting...`, hold the **BOOT** button.

### Settings

| File | Setting | Value |
|---|---|---|
| `motor_driver.h` | `LEFT_MOTOR_INVERT`, `RIGHT_MOTOR_INVERT` | `true`, `true` |
| `motor_driver.h` | `MOTOR_PWM_FREQ`, `MOTOR_PWM_RES_BITS` | `20000`, `11` |
| `encoder_driver.h` | `LEFT_ENC_INVERT`, `RIGHT_ENC_INVERT` | `false`, `true` |
| `ROSArduinoBridge.ino` | `BAUDRATE`, `MAX_PWM` | `57600`, `2047` |
| `ROSArduinoBridge.ino` | `PID_RATE`, `AUTO_STOP_INTERVAL` | `30` Hz, `2000` ms |
| `diff_controller.h` | `Kp`, `Kd`, `Ki`, `Ko` | `160`, `96`, `0`, `50` |

If you move a signal to another pin, avoid GPIO 6 to 11 (flash memory), 0, 2, 5, 12 and 15 (boot settings), 1 and 3 (USB serial). GPIO 34 to 39 are inputs only and have no pull-ups.

---

## 2. Arduino Nano

### Wiring: motor driver (L298N type)

| Signal | Nano |
|---|---|
| Left motor forward | D10 |
| Left motor backward | D6 |
| Right motor forward | D9 |
| Right motor backward | D5 |
| GND | GND |

Leave the L298N's two enable jumpers fitted. The code assigns D13 (left) and D12 (right) as enable pins but never sets them as outputs.

**This code can't drive an MDD10A properly.** It sends a forward and a backward PWM, but the MDD10A needs one PWM and one direction signal, so each motor would only turn one way. Use the ESP32 firmware with the MDD10A.

### Wiring: encoders

| Label | Left motor | Right motor |
|---|---|---|
| A | D2 | A4 |
| B | D3 | A5 |
| V | 5V | 5V |
| G | GND | GND |

Keep these pins. The code reads them directly from the chip's port registers.

### Flash

1. Open `arduino/ROSArduinoBridge/ROSArduinoBridge.ino` in the Arduino IDE.
2. Select **Arduino Nano**, processor **ATmega328P** and the port, then click **Upload**.
3. If you get `stk500_getsync() not in sync`, change the processor to **ATmega328P (Old Bootloader)**.

### Settings

| File | Setting | Value |
|---|---|---|
| `ROSArduinoBridge.ino` | Motor driver | `L298_MOTOR_DRIVER` |
| `ROSArduinoBridge.ino` | `BAUDRATE`, `MAX_PWM` | `57600`, `255` |
| `ROSArduinoBridge.ino` | `PID_RATE`, `AUTO_STOP_INTERVAL` | `30` Hz, `2000` ms |
| `diff_controller.h` | `Kp`, `Kd`, `Ki`, `Ko` | `20`, `12`, `0`, `50` |

The Nano code has no invert settings. To change a direction, swap the wires instead.

---

## 3. Serial commands

57600 baud. Every command ends with a carriage return.

| Command | What it does | Reply |
|---|---|---|
| `e` | Reads both encoder counts | `left right` |
| `r` | Resets both counts to 0 | `OK` |
| `o left right` | Sets raw PWM, without speed control | `OK` |
| `m left right` | Sets wheel speeds in encoder counts per 1/30 second. ROS uses this one | `OK` |
| `u Kp:Kd:Ki:Ko` | Changes the gains until the next restart | `OK` |
| `b` | Shows the serial speed | `57600` |

- Negative numbers drive backwards.
- The motors stop 2 seconds after the last `o` or `m` command.
- On this robot, `m 38 38` is about 0.15 m/s.
- The Nano also has simple pin commands (`a`, `c`, `d`, `p`, `w`, `x`), listed in its `commands.h`.

## 4. Test before using ROS

**Lift the wheels off the ground.** Then open the Arduino IDE's Serial Monitor at **57600 baud** with line ending **Carriage Return**, or use this on the Raspberry Pi:

```bash
sudo apt install picocom
picocom -b 57600 --echo /dev/ttyUSB0
```

Wait about 2 seconds after it opens, because opening the port can restart the board. To leave picocom, press Ctrl+A, then Ctrl+X. ROS can't use the port while it's open.

1. **Connection:** type `e`. You should get two numbers.
2. **Encoders:** turn each wheel forward by hand and type `e` again. Its count should go **up**.
   - If it goes down, change that wheel's `ENC_INVERT` setting (ESP32), or swap its A and B wires (Nano).
3. **Motors:** type `o 400 400` on the ESP32, or `o 100 100` on the Nano. Both wheels should turn **forward**.
   - If a wheel turns backward, swap that motor's two power wires at the motor driver, or change its `MOTOR_INVERT` setting (ESP32).
4. **Speed control:** type `m 20 20`. Both wheels should turn **slowly**.

> **Warning:** if a wheel runs at full speed in step 4, its motor and encoder disagree about which way is forward. Switch the motor supply off and repeat steps 2 and 3. Don't put the robot on the floor until step 4 is slow.

## 5. Encoder counts per wheel turn

This robot has **1556 counts per wheel turn**. To measure your own:

1. Type `r`.
2. Turn one wheel exactly 10 full turns by hand.
3. Type `e` and divide that wheel's count by 10.

## 6. Settings ROS must match

These are in `description/ros2_control.xacro` on the `main` branch.

| Setting | Value | Must match |
|---|---|---|
| `baud_rate` | `57600` | `BAUDRATE` |
| `loop_rate` | `30` | `PID_RATE` |
| `enc_counts_per_rev` | `1556` | The measurement in section 5 |
| `device` | The board's serial port | On this robot, the ESP32 goes in the Raspberry Pi 4's lower blue USB socket |

## Troubleshooting

| Problem | Cause and fix |
|---|---|
| No reply to commands | Use 57600 baud and the **Carriage Return** line ending |
| A few strange characters when the ESP32 starts | Normal. Its boot messages use 115200 baud |
| Motors spin before the firmware is running | The PWM pins are floating. Flash with the 12 V off and add the 10 kΩ resistors |
| A wheel runs at full speed | Its motor and encoder directions disagree. Repeat the [test](#4-test-before-using-ros) |
| One count stays near 0 while its wheel turns | An A or B wire is loose or on the wrong pin |
| A wheel doesn't start at low `o` values | Normal. On the ESP32, the left wheel starts at about 90 and the right at about 200 |
| `Cannot enable. Maybe the USB cable is bad?` in `dmesg` | Try another USB cable |
| `Permission denied` on the port | Run `sudo usermod -aG dialout $USER`, then log out and back in |

## Credits and license

Based on ROSArduinoBridge by Patrick Goebel and James Nugen, from [joshnewans/ros_arduino_bridge](https://github.com/joshnewans/ros_arduino_bridge). ESP32 version by Tarun Kumar ([@sudoaptinstalltarun](https://github.com/sudoaptinstalltarun)).

BSD license. The full text is in `esp32/ROSArduinoBridge/LICENSE` and at the top of `arduino/ROSArduinoBridge/ROSArduinoBridge.ino`.
