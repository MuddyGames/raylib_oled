# raylib_oled

Real raylib on the LAFVIN ESP32 kit: Espressif's `espressif/raylib` component
(raylib's CPU software renderer) drawing to the 0.96" SSD1306 OLED, with four
push buttons as raylib keys.

`main/game.c` is a plain raylib game. The same file builds on the desktop.

## Working setup

![Working setup: ESP32, four buttons and the OLED running the coin game](docs/working_setup.jpg)

Tested on 2026-12-03: LAFVIN ESP32 (ESP-WROOM-32, CP2102 USB chip), ESP-IDF
v5.5.6, espressif/raylib 6.2. The game runs on the OLED and all four buttons
move the player.

## Wiring (all on the 3V3 side of the board)

| Part | ESP32 pin |
|---|---|
| OLED VCC | 3V3 |
| OLED GND | GND |
| OLED SCL | D22 |
| OLED SDA | D21 |
| Up button | RX2 (GPIO 16) |
| Down button | TX2 (GPIO 17) |
| Left button | D18 |
| Right button | D19 |

Each button: pin to one leg, **GND to the diagonally opposite leg**. No
resistors: the ESP32's internal pull-ups do that job.

The breadboard's power rails are split in the middle. Bridge the gap with a
short jumper on both + and −, or keep everything on one half.

Pins live in `main/board_config.h`. Spare pins for an action or restart
button: D4 and D23.

## Setup on a new machine

`setup.sh` installs everything: ESP-IDF v5.5.6 for the ESP32 and ESP32-S3,
the `get_idf` command, and access to the USB serial port. It then builds the
project once to check.

```bash
cd raylib_oled
./setup.sh
```

| System | How ESP-IDF is installed |
|---|---|
| Pop!_OS, Linux Mint, Ubuntu, Debian | Espressif's installer (EIM) from their apt repository |
| Arch, EndeavourOS, Manjaro | Cloned from GitHub into `~/esp/esp-idf-v5.5.6` |

Run it as yourself, not with `sudo`: it asks for your password when it needs
it. The first run takes a while and downloads a few GB. Running it again is
safe: it skips what's already there.

After it finishes, log out and back in once (for the serial port), then use a
new terminal for the commands below.

Options: `--no-build` skips the test build. `--git` uses the GitHub clone on a
Debian-based system too.

## Build and flash

```bash
get_idf
cd raylib_oled
idf.py set-target esp32
idf.py -p /dev/ttyUSB0 -b 115200 build flash monitor
```

The first build downloads raylib from the ESP Component Registry. Ctrl+] leaves
the monitor.

## How it fits together

| File | What it does |
|---|---|
| `main/game.c` | The game: plain raylib, `main()` like on the desktop |
| `main/oled.c` | raylib's flush callback: colour frame → on/off pixels → SSD1306 over I2C |
| `main/input.c`, `input.h` | Buttons as raylib keys (`KEY_UP` and `KEY_W` are the same button) |
| `main/main.c` | Start-up: OLED, buttons, then runs `main()` in a task with a 64 KB stack |
| `main/board_config.h` | Pins and sizes |

**Screen:** 128 x 64, black and white. Anything but very dark colours lights
up, so draw on `BLACK` and tell things apart by shape.

**Speed:** sending a frame over I2C takes about 23 ms, so 30 FPS is about the
limit.

**Input:** espressif/raylib has no keyboard, so `input.h` reroutes
`IsKeyDown()`, `IsKeyPressed()` and friends to the buttons. Include it after
`raylib.h`. On the desktop it does nothing.

## Troubleshooting

Problems hit while getting the working setup going:

- **OLED not found (i2cdetect shows `UU` everywhere):** the OLED had no power. The breadboard's + and − rails are split in the middle, and the OLED was on the other half from the ESP32's 3V3 and GND. Bridge the rails, or keep both on the same half.
- **OLED found only with SDA and SCL swapped:** the data wires were crossed at the OLED end. Go by the labels printed on the OLED, not the pin order: batches differ.
- **"Unable to verify flash chip connection" after "Changing baud rate to 460800":** the board connects but can't keep up at the faster speed. Flash with `-b 115200`.

Other things to check:


- **Picture upside down:** in `oled.c`, change `0xA1` to `0xA0` and `0xC8` to `0xC0`.
- **Nothing on screen:** run the `i2c_tools` example and check the OLED answers at `3c`.
- **"Failed to connect" when flashing:** keep `-b 115200`, and hold BOOT as `Connecting...` appears.
- **Out of memory at start-up:** lower `RAYLIB_TASK_STACK` in `board_config.h` to `48 * 1024`.
