idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES board epd_ssd1681 panel_ui net weather)
