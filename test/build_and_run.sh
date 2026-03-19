#!/bin/bash
set -e

CMAKE_ARGS=""

# Enable sanitizers unless explicitly disabled
if [ "$NO_SANITIZERS" != "1" ]; then
    CMAKE_ARGS="$CMAKE_ARGS -DENABLE_SANITIZERS=ON"
fi

# Enable strict warnings if requested (CI sets this)
if [ "$STRICT_WARNINGS" = "1" ]; then
    CMAKE_ARGS="$CMAKE_ARGS -DSTRICT_WARNINGS=ON"
fi

echo "Building tests... (cmake args:${CMAKE_ARGS:- none})"
mkdir -p build
cd build
cmake ..$CMAKE_ARGS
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
echo "Test build and execution complete!"
