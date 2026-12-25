#!/usr/bin/env bash

# Exit immediately if any command fails
set -e

# Create the build directory if it doesn't exist yet
mkdir -p build

# Compile the test
gcc -Wall -Wextra -std=gnu11 -Iinc \
    src/tests/modulation_bpsk_test.c \
    src/modulation/modulation.c \
    src/modulation/bpsk.c \
    -o build/modulation_bpsk_test -lm

# Run the resulting executable
./build/modulation_bpsk_test
