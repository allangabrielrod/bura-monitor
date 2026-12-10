#!/bin/sh
# Build and run the host renderer. Needs LVGL fetched by a PlatformIO build first.
# usage: tools/sim/run.sh <output dir> [language: 0 pt, 1 en, 2 es]
set -e
root=$(cd "$(dirname "$0")/../.." && pwd)
out=${1:?output directory}
mkdir -p "$out/obj"
lvgl="$root/.pio/libdeps/esp32dev/lvgl"
flags="-DLV_CONF_INCLUDE_SIMPLE -DLV_MEM_SIZE=262144 -I$root/include -I$lvgl -I$lvgl/src -O1"
for f in $(find "$lvgl/src" -name '*.c') "$root"/src/fonts/*.c; do
    o="$out/obj/o_$(echo "$f" | sed "s|$root/||; s|/|_|g").o"
    [ "$o" -nt "$f" ] || cc $flags -c "$f" -o "$o"
done
c++ -std=c++17 -Wall $flags "$root/tools/sim/sim.cpp" "$root"/src/ui/*.cpp "$root/src/data.cpp" "$out"/obj/*.o -o "$out/sim"
"$out/sim" "$out" ${2:-}
