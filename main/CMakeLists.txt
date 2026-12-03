# ESP-IDF builds a component called "main". Ours holds no code of its own:
# it builds the shared game in src/ plus the ESP32 platform files.
idf_component_register(
    SRCS
        "../src/main.c"
        "../src/game.c"
        "../src/esp32/main.c"
        "../src/esp32/oled.c"
        "../src/esp32/input.c"
    INCLUDE_DIRS "../include")
