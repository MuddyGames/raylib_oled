# raylib_oled

Real raylib on the [LAFVIN ESP32 kit](https://lafvintech.com/products/lafvin-basic-starter-kit-for-esp32-s3-wroom-for-arduino-ide-programming-learning-kit-with-tutorial): [Espressif's `espressif/raylib` component](https://components.espressif.com/components/espressif/raylib)
(raylib's CPU software renderer) drawing to the 0.96" SSD1306 OLED, with four
push buttons as raylib keys.

`src/main.c is a plain raylib game. The same file builds for the desktop
(keyboard, a scaled-up window, gdb) and for the ESP32.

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

Pins live in `include/board_config.h`. Spare pins for an action or restart
button: D4 and D23.

## Setup on a new machine

`setup.sh` installs everything: ESP-IDF v5.5.6 for the ESP32 and ESP32-S3,
the desktop raylib in `~/raylib/src`, gdb, the `get_idf` command, and access
to the USB serial port. Then it builds the project both ways to check.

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
safe: it skips what's already there. Log out and back in once afterwards (for
the serial port).

Options: `--no-build` skips the test builds, `--no-desktop` skips the desktop
raylib, `--git` uses the GitHub clone on a Debian-based system too.

## Layout

```
raylib_oled/
├── Makefile            the front door: every build, flash and run is a make target
├── include/            headers
│   ├── board_config.h  pins and sizes
│   ├── platform.h      makes raylib fit the board (buttons as keys, scaled desktop window)
│   └── oled.h
├── src/
│   ├── game.c          the game: plain raylib, builds for both
│   └── esp32/          ESP32 only: start-up, OLED driver, buttons
├── main/               ESP-IDF insists on a component called main: it just points at src/ and include/
├── CMakeLists.txt      the ESP-IDF project (idf.py uses it; you don't edit it)
├── sdkconfig.defaults  ESP32 settings: 8-bit colour, 1 ms ticks, 240 MHz
├── .vscode/            tasks, debugging, IntelliSense
├── setup.sh
└── build/
    ├── desktop/debug/  make
    ├── desktop/release/
    └── esp32/          make esp
```

More `.c` files in `src/` are picked up by the desktop build automatically.
For the ESP32, add them to the list in `main/CMakeLists.txt` too.

## Make targets

| Command | What it does |
|---|---|
| `make` | Build for the desktop (debug) |
| `make run` | Build and run on the desktop: arrow keys or WASD |
| `make CONFIG=release` | Optimised desktop build |
| `make esp` | Build for the ESP32 |
| `make flash-monitor` | Flash the board and watch its log (Ctrl+] leaves) |
| `make flash`, `make monitor` | One or the other |
| `make menuconfig` | ESP32 settings |
| `make size` | How much flash and RAM the firmware uses |
| `make clean`, `make esp-clean` | Remove one build or the other |

Options: `PORT=/dev/ttyUSB1`, `BAUD=115200`, `RAYLIB_SRC_PATH=...`.

The ESP32 targets load ESP-IDF themselves, so `get_idf` isn't needed first.

**Why make and not CMake?** ESP-IDF *is* CMake: `idf.py` runs CMake and Ninja
underneath, and that's not optional. The Makefile doesn't replace it. It's one
place to type every command, and the desktop build is small enough that plain
make does it in a few lines. A CMake desktop build only earns its keep if you
want Windows and Visual Studio to build the same project.

## VS Code

Open the `raylib_oled` folder (not the parent).

| What | How |
|---|---|
| Build for the desktop | Ctrl+Shift+B |
| Debug on the desktop | F5: breakpoints, watches, stepping, with gdb |
| ESP32 build, flash and monitor | Terminal > Run Task > ESP32: ... |
| Code completion and errors | Pick **ESP32** or **Desktop** in the status bar, bottom right |

- **IntelliSense, ESP32:** reads `build/esp32/compile_commands.json`, so it sees exactly what the ESP32 compiler sees, ESP-IDF headers included. Run the *ESP32: build* task once to create it.
- **IntelliSense, Desktop:** uses `include/` and `~/raylib/src`.
- **Errors** from both builds appear in the Problems panel and are clickable.
- **Formatting:** `.clang-format` matches the code (tabs). Shift+Alt+F formats a file. Format-on-save is off.
- **Extensions:** only Microsoft's C/C++ extension (VS Code suggests it). Espressif's ESP-IDF extension isn't needed: it has its own build system and setup, and the tasks here do the same through make.

## Debugging

- **Game logic:** debug on the desktop (F5).
- **On the board:** `printf()` shows up in `make monitor`. If the ESP32 crashes, the monitor prints the backtrace with file names and line numbers.
- **Stepping through code on the board** needs a JTAG adapter such as an ESP-Prog, wired to GPIO 12 to 15. On this breadboard most of those pins are out of reach, and for a game the desktop route is easier anyway.

## What the ESP32 can do

| | LAFVIN ESP32 (ESP-WROOM-32) | Means for a game |
|---|---|---|
| CPU | 2 cores, 240 MHz, no GPU | raylib draws every pixel in software |
| Maths | Hardware `float`; `double` is done in software | Use `float`, `sinf()`, `2.0f`: a plain `2.0` is a slow `double` |
| RAM | 520 KB, about 300 KB free for the program | Shared with raylib: 64 KB stack, two 8 KB screen buffers, the font |
| PSRAM | None | No room for big textures or many sounds |
| Flash | 4 MB, 1 MB for the program by default | Room for code and small embedded assets; `make size` shows usage |
| Screen | 128 x 64, on or off per pixel | Shapes and outlines, not colour or shading |
| Frame rate | About 23 ms to send a frame over I2C | 30 FPS is the ceiling |
| Files | None: raylib's file loaders are switched off | `LoadTexture("x.png")` doesn't work: assets go in as C arrays |
| Sound | None wired up yet | A passive buzzer or an I2S amplifier would need adding |

## Performance tips

**Primitives over images.** Rectangles are the cheapest thing raylib draws.
Lines and text are fine. Each `DrawCircle` is dozens of triangles, so keep
circles few and small. Images can work, but they have to be compiled in as C
arrays, and on a black-and-white screen hand-made pixel art drawn with
rectangles usually looks as good and costs less.

**Keep the loop free of surprises:**
- No `malloc`, `Load...()` or `Unload...()` inside the game loop: load once before it, use fixed-size `static` arrays.
- `float` everywhere, with an `f` on every constant (`0.5f`), and `sinf`/`cosf`, not `sin`/`cos`.
- Move things by `speed * GetFrameTime()`, so the game runs at the same speed whatever the frame rate.
- Skip `Fade()` and transparency: blending costs time, and the OLED can't show it.

**Measure, don't guess:**
- `DrawFPS(0, 0)` or `printf("%d\n", GetFPS())` once a second shows the frame rate.
- `printf("%u\n", (unsigned)esp_get_free_heap_size())` in `src/esp32/main.c` shows free RAM.
- `make size` shows how full the flash is.

**If 30 FPS isn't enough:**
- Try a faster I2C clock: `OLED_I2C_HZ` 800000 or 1000000 in `board_config.h`. That's beyond the SSD1306's rated speed, but most modules cope. Change it back if the picture glitches.
- Send only what changed: `oled_flush()` sends the whole 1 KB screen every frame. Keeping last frame's copy and sending only the 8-row pages that differ can double the frame rate when little moves. A good challenge.

## Troubleshooting

Problems hit while getting the working setup going:

- **Squiggles showing (cannot find src):** Press Ctrl+Shift+P and run C/C++: Select a Configuration...
- **OLED not found (i2cdetect shows `UU` everywhere):** the OLED had no power. The breadboard's + and − rails are split in the middle, and the OLED was on the other half from the ESP32's 3V3 and GND. Bridge the rails, or keep both on the same half.
- **OLED found only with SDA and SCL swapped:** the data wires were crossed at the OLED end. Go by the labels printed on the OLED, not the pin order: batches differ.
- **"Unable to verify flash chip connection" after "Changing baud rate to 460800":** the board connects but can't keep up at the faster speed. Flash at 115200, the Makefile's default.

Other things to check:

- **Picture upside down:** in `src/esp32/oled.c`, change `0xA1` to `0xA0` and `0xC8` to `0xC0`.
- **Nothing on screen:** run ESP-IDF's `i2c_tools` example and check the OLED answers at `3c`.
- **"Failed to connect" when flashing:** hold BOOT as `Connecting...` appears. Close any monitor first: only one program can use the port.
- **Out of memory at start-up:** lower `RAYLIB_TASK_STACK` in `include/board_config.h` to `48 * 1024`.
- **IntelliSense shows ESP-IDF headers as missing:** pick the ESP32 configuration and run the *ESP32: build* task once.
