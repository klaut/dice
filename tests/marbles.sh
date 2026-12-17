#!/bin/sh
set -eu
mi=vendor/eurorack
m=$mi/marbles
mkdir -p build/host
sed -n '/^const Scale preset_scales\[6\] = {/,/^};/p' "$m/settings.cc" >build/host/scales.inc
clang++ -std=c++17 -O2 -DTEST -Isrc -I"$mi" -Ibuild/host tests/marbles.cpp \
  "$m"/random/t_generator.cc "$m"/random/x_y_generator.cc "$m"/random/output_channel.cc \
  "$m"/random/lag_processor.cc "$m"/random/quantizer.cc "$m"/ramp/ramp_extractor.cc \
  "$m"/resources.cc "$mi"/stmlib/dsp/units.cc -o build/marbles-test
build/marbles-test
