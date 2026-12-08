# cJSON 1.7.18 by Dave Gamble (MIT license, see LICENSE), copied in unchanged.
# ESP-IDF 5.x shipped cJSON as its "json" component, but 6.x removed it, so
# the project carries its own copy and builds the same on both.
idf_component_register(SRCS "cJSON.c" INCLUDE_DIRS ".")
