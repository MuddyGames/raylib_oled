#!/usr/bin/env bash
# setup.sh: everything raylib_oled needs, on a fresh machine
#
#   Debian-based (Pop!_OS, Linux Mint, Ubuntu, Debian):
#       ESP-IDF through Espressif's installer (EIM) from their apt repository
#   Arch-based (Arch, EndeavourOS, Manjaro):
#       ESP-IDF cloned from GitHub and set up with its own install.sh
#
# Both give ESP-IDF v5.5.6 for the ESP32 (LAFVIN kit) and the ESP32-S3
# (Waveshare boards), a 'get_idf' command, and access to the USB serial port.
# It also builds the desktop raylib into ~/raylib/src (for 'make run' and
# debugging), then builds raylib_oled both ways to prove it all works.
#
# Usage (from the raylib_oled folder, as yourself, not with sudo):
#   ./setup.sh               install and test-build
#   ./setup.sh --no-build    install only
#   ./setup.sh --no-desktop  skip the desktop raylib
#   ./setup.sh --git         Debian-based too: use the GitHub clone, not EIM
#
# Settings you can override:
#   IDF_VER=v5.5.6  TARGETS=esp32,esp32s3  ./setup.sh

set -euo pipefail

IDF_VER="${IDF_VER:-v5.5.6}"
TARGETS="${TARGETS:-esp32,esp32s3}"
BUILD=1
DESKTOP=1
FORCE_GIT=0
RAYLIB_DIR="$HOME/raylib"

for arg in "$@"; do
	case "$arg" in
	--no-build) BUILD=0 ;;
	--no-desktop) DESKTOP=0 ;;
	--git) FORCE_GIT=1 ;;
	-h | --help) sed -n '2,22p' "$0"; exit 0 ;;
	*) echo "Unknown option: $arg (try --help)" >&2; exit 1 ;;
	esac
done

step() { printf '\n\033[1;36m==> %s\033[0m\n' "$*"; }
warn() { printf '\033[1;33mWARN: %s\033[0m\n' "$*"; }
die() { printf '\033[1;31mERROR: %s\033[0m\n' "$*" >&2; exit 1; }

[[ $EUID -ne 0 ]] || die "Run as yourself, not with sudo: the script asks for sudo when it needs it."
PROJECT_DIR="$(cd "$(dirname "$0")" && pwd)"

# ------------------------------------------------------------------ which distro
if command -v apt-get >/dev/null; then
	DISTRO=debian
	SERIAL_GROUP="dialout"
elif command -v pacman >/dev/null; then
	DISTRO=arch
	SERIAL_GROUP="uucp"
else
	die "Couldn't find apt-get or pacman. This script covers Debian- and Arch-based systems."
fi
METHOD=$([[ $DISTRO == debian && $FORCE_GIT -eq 0 ]] && echo eim || echo git)
echo "System: $DISTRO-based, ESP-IDF $IDF_VER for $TARGETS, installed with $METHOD"

# Where each method leaves its activation script
EIM_ACTIVATE="$HOME/.espressif/tools/activate_idf_${IDF_VER}.sh"
GIT_IDF="$HOME/esp/esp-idf-${IDF_VER}"
GIT_ACTIVATE="$GIT_IDF/export.sh"

# ------------------------------------------------------------------ 1. packages
step "Installing system packages"
if [[ $DISTRO == debian ]]; then
	sudo apt-get update
	sudo apt-get install -y git wget curl unzip flex bison gperf \
		python3 python3-pip python3-venv cmake ninja-build ccache \
		libffi-dev libssl-dev dfu-util libusb-1.0-0 build-essential gdb
	((DESKTOP)) && sudo apt-get install -y libasound2-dev libx11-dev libxrandr-dev \
		libxi-dev libgl1-mesa-dev libglu1-mesa-dev libxcursor-dev libxinerama-dev \
		libwayland-dev libxkbcommon-dev
else
	sudo pacman -S --needed --noconfirm git wget curl unzip flex bison gperf \
		python python-pip cmake ninja ccache libffi openssl dfu-util libusb base-devel gdb
	((DESKTOP)) && sudo pacman -S --needed --noconfirm alsa-lib mesa libx11 libxrandr \
		libxi libxcursor libxinerama wayland libxkbcommon
fi

# ------------------------------------------------------------------ 2. disk space
FREE_GB=$(df -BG --output=avail "$HOME" | tail -1 | tr -dc '0-9')
if ((FREE_GB < 10)); then
	warn "Only ${FREE_GB} GB free in your home folder. ESP-IDF needs several GB, and a"
	warn "full disk shows up later as 'IO error: failed to unpack'."
	read -rp "Carry on anyway? [y/N] " answer
	[[ $answer =~ ^[Yy]$ ]] || exit 1
fi

# ------------------------------------------------------------------ 3. ESP-IDF
if [[ -f $EIM_ACTIVATE ]]; then
	ACTIVATE=$EIM_ACTIVATE
	step "ESP-IDF $IDF_VER is already installed (EIM): skipping"
elif [[ -f $GIT_ACTIVATE ]]; then
	ACTIVATE=$GIT_ACTIVATE
	step "ESP-IDF $IDF_VER is already installed ($GIT_IDF): skipping"
elif [[ $METHOD == eim ]]; then
	step "Installing Espressif's installer (EIM)"
	if [[ ! -f /etc/apt/sources.list.d/espressif.list ]]; then
		echo "deb [trusted=yes] https://dl.espressif.com/dl/eim/apt/ stable main" |
			sudo tee /etc/apt/sources.list.d/espressif.list >/dev/null
		sudo apt-get update
	fi
	# eim (with GUI) and eim-cli both ship /usr/bin/eim: only one can be installed
	dpkg -s eim >/dev/null 2>&1 || sudo apt-get install -y eim-cli

	step "Installing ESP-IDF $IDF_VER (a while: it downloads a few GB)"
	# The component-cache step at the end can fail ('compote ... cooking')
	# without harming the install, so success is judged by the activation script.
	set +e
	ESP_TARGET="$TARGETS" eim install -i "$IDF_VER" -p "$HOME/.espressif" \
		--idf-features=core,ide --idf-tools=cmake
	rc=$?
	set -e
	[[ -f $EIM_ACTIVATE ]] || die "ESP-IDF didn't install (eim exit $rc). See ~/.local/share/eim/logs/eim.log; if it says 'failed to unpack', free some space, run: rm -rf ~/.espressif/tools/esp-clang ~/.espressif/dist  and run this script again."
	((rc == 0)) || warn "eim finished with code $rc, but ESP-IDF is installed (usually the harmless cache step)"
	ACTIVATE=$EIM_ACTIVATE
else
	step "Cloning ESP-IDF $IDF_VER into $GIT_IDF"
	mkdir -p "$HOME/esp"
	if [[ ! -d $GIT_IDF ]]; then
		git clone -b "$IDF_VER" --recursive --shallow-submodules --depth 1 \
			https://github.com/espressif/esp-idf "$GIT_IDF"
	fi
	step "Installing the ESP-IDF tools (a while: it downloads a few GB)"
	"$GIT_IDF/install.sh" "$TARGETS"
	ACTIVATE=$GIT_ACTIVATE
fi

# ------------------------------------------------------------------ 4. get_idf
# Points at this version, replacing any older get_idf
if grep -q "alias get_idf=" "$HOME/.bashrc" 2>/dev/null; then
	sed -i "s|^alias get_idf=.*|alias get_idf='source $ACTIVATE'|" "$HOME/.bashrc"
else
	echo "alias get_idf='source $ACTIVATE'" >>"$HOME/.bashrc"
fi
echo "'get_idf' in a new terminal now sets up ESP-IDF $IDF_VER"

# ------------------------------------------------------------------ 5. USB serial port
NEED_RELOGIN=0
if ! id -nG "$USER" | grep -qw "$SERIAL_GROUP"; then
	sudo usermod -aG "$SERIAL_GROUP" "$USER"
	NEED_RELOGIN=1
fi
# brltty (a Braille display service) grabs CH340 USB chips on some systems.
# The LAFVIN board's CP2102 isn't affected, but other cheap boards are.
if [[ $DISTRO == debian ]] && dpkg -s brltty >/dev/null 2>&1; then
	warn "brltty is installed. If a board with a CH340 USB chip appears and vanishes,"
	warn "remove it with: sudo apt remove brltty"
fi

# ------------------------------------------------------------------ 6. desktop raylib
# Built from source into ~/raylib/src, where the Makefile looks
if ((DESKTOP)); then
	if [[ -f $RAYLIB_DIR/src/libraylib.a ]]; then
		step "Desktop raylib is already built ($RAYLIB_DIR/src): skipping"
	else
		step "Building the desktop raylib into $RAYLIB_DIR"
		[[ -d $RAYLIB_DIR ]] || git clone --depth 1 https://github.com/raysan5/raylib "$RAYLIB_DIR"
		make -C "$RAYLIB_DIR/src" PLATFORM=PLATFORM_DESKTOP -j"$(nproc)"
	fi
fi

# ------------------------------------------------------------------ 7. test build
if ((BUILD)) && [[ -f $PROJECT_DIR/src/game.c ]]; then
	cd "$PROJECT_DIR"
	if ((DESKTOP)); then
		step "Test build: desktop"
		make
	fi
	step "Test build: ESP32 (downloads espressif/raylib the first time)"
	make esp IDF_ACTIVATE="$ACTIVATE"
fi

# ------------------------------------------------------------------ done
step "Done"
cat <<EOF
Plug in the board and, in a new terminal:

    cd $PROJECT_DIR
    make run              # the game on the desktop
    make flash-monitor    # the game on the ESP32 (Ctrl+] leaves the monitor)

Or open the folder in VS Code: Ctrl+Shift+B builds, F5 debugs on the desktop.
EOF
((NEED_RELOGIN)) && warn "You were added to the '$SERIAL_GROUP' group: log out and back in before flashing."
exit 0
