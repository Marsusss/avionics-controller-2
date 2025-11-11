#!/bin/bash
set -e

echo "Building tests..."
mkdir -p build
cd build
cmake ..
make

echo ""
echo "Running tests..."
echo "================="
./test_led_blink

echo ""
echo "Test build and execution complete!"
