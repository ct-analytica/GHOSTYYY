idf_component_register(
    SRCS "open_meteo.c" "open_meteo_parse.c"
    INCLUDE_DIRS "include"
    REQUIRES panel_ui cjson esp_http_client)
