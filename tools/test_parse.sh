#!/usr/bin/env bash
# Tests the forecast parser on your computer with a saved Open-Meteo reply.
#   bash tools/test_parse.sh
# To test a real reply, paste the URL from the serial log into a browser,
# save the page as a .json file, and run: bash tools/test_parse.sh my.json
set -euo pipefail
cd "$(dirname "$0")/.."
CC="${CC:-gcc}"
mkdir -p sim_out
"$CC" -std=c11 -Wall -Wextra -Icomponents/panel_ui/include \
  -Icomponents/weather/include -Icomponents/cjson \
  sim/test_parse.c components/weather/open_meteo_parse.c \
  components/panel_ui/panel_state.c components/cjson/cJSON.c -lm \
  -o sim_out/test_parse
./sim_out/test_parse "${1:-sim/sample_open_meteo.json}"
