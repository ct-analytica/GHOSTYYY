idf_component_register(
    SRCS "epd_ssd1681.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_driver_spi esp_driver_gpio esp_timer)
