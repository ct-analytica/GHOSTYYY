# panel_ui: drawing only. Plain C with no ESP-IDF calls, so the desktop
# simulator in sim/ can compile the same files.
idf_component_register(
    SRCS "gfx.c" "panel_state.c" "weather_codes.c" "weather_screen.c"
    INCLUDE_DIRS "include")
