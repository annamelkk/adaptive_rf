#!/usr/bin/env bash

set -e

mkdir -p build

gcc -Wall -Wextra -std=gnu11 -Iinc \
 src/tests/pluto_transmitter.c \
  src/hardware/pluto.c src/modulation/modulation.c src/dsp/filtering.c \
  -o build/pluto_transmitter -liio -lm
./build/pluto_transmitter
