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
./test_esc_controller
echo ""
./test_ultrasound_sensor_controller

echo ""
./test_scheduler

echo ""
echo "Test build and execution complete!"
