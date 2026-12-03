# raylib_oled: one game, two targets
#
#   Desktop (real raylib, keyboard):            make          make run
#   ESP32 (espressif/raylib, OLED + buttons):   make esp      make flash    make monitor
#
# ESP-IDF itself is CMake (idf.py runs CMake and Ninja). This Makefile is the
# front door, so everything is a 'make' away, in the terminal and in VS Code.
# ESP32 targets load ESP-IDF themselves if get_idf hasn't been run.

PROJECT         := raylib_oled

# ---------------------------------------------------------------- desktop
RAYLIB_SRC_PATH ?= $(HOME)/raylib/src
CONFIG          ?= debug
CC              ?= cc

DESKTOP_BUILD   := build/desktop/$(CONFIG)
DESKTOP_BIN     := $(DESKTOP_BUILD)/$(PROJECT)
GAME_SRC        := $(wildcard src/*.c)
GAME_OBJ        := $(patsubst src/%.c,$(DESKTOP_BUILD)/obj/%.o,$(GAME_SRC))

CFLAGS          := -std=c99 -Wall -Wextra -Iinclude -I$(RAYLIB_SRC_PATH) -MMD -MP
ifeq ($(CONFIG),release)
  CFLAGS        += -O2 -DNDEBUG
else
  CFLAGS        += -g -O0
endif
LDLIBS          := -L$(RAYLIB_SRC_PATH) -lraylib -lGL -lm -lpthread -ldl -lrt -lX11

# ---------------------------------------------------------------- ESP32
PORT            ?= /dev/ttyUSB0
BAUD            ?= 115200
ESP_BUILD       := build/esp32
export IDF_TARGET ?= esp32

# ESP-IDF's activation script: whichever setup.sh installed (EIM or git)
IDF_VER         ?= v5.5.6
IDF_ACTIVATE    ?= $(firstword $(wildcard $(HOME)/.espressif/tools/activate_idf_$(IDF_VER).sh \
                                          $(HOME)/esp/esp-idf-$(IDF_VER)/export.sh))
# Already set up (get_idf)? Use it. If not, each command loads ESP-IDF first,
# so 'make esp' works in any terminal and from VS Code tasks.
ifeq ($(shell command -v idf.py),)
  IDF_ENV       := . "$(IDF_ACTIVATE)" >/dev/null &&
endif
IDF             := $(IDF_ENV) idf.py -C $(CURDIR) -B $(ESP_BUILD)
SHELL           := /bin/bash

.PHONY: all desktop run clean esp flash monitor flash-monitor menuconfig size esp-clean fullclean check-idf help

all: desktop

help:
	@sed -n '3,4p' Makefile
	@echo "  Others: make CONFIG=release, make menuconfig, make size, make clean, make esp-clean, make fullclean"
	@echo "  Options: PORT=$(PORT) BAUD=$(BAUD) RAYLIB_SRC_PATH=$(RAYLIB_SRC_PATH)"

# ---------------------------------------------------------------- desktop rules
desktop: $(DESKTOP_BIN)

$(DESKTOP_BIN): $(GAME_OBJ)
	$(CC) $^ -o $@ $(LDLIBS)

$(DESKTOP_BUILD)/obj/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

run: $(DESKTOP_BIN)
	./$(DESKTOP_BIN)

clean:
	rm -rf build/desktop

-include $(GAME_OBJ:.o=.d)

# ---------------------------------------------------------------- ESP32 rules
check-idf:
	@[[ -z "$(IDF_ENV)" || -n "$(IDF_ACTIVATE)" ]] || { echo "ESP-IDF $(IDF_VER) not found: run ./setup.sh"; exit 1; }

esp: check-idf
	$(IDF) build

flash: check-idf
	$(IDF) -p $(PORT) -b $(BAUD) flash

monitor: check-idf
	$(IDF) -p $(PORT) monitor

flash-monitor: check-idf
	$(IDF) -p $(PORT) -b $(BAUD) flash monitor

menuconfig: check-idf
	$(IDF) menuconfig

size: check-idf
	$(IDF) size

esp-clean: check-idf
	$(IDF) fullclean

fullclean:
	rm -rf build sdkconfig sdkconfig.old managed_components dependencies.lock
