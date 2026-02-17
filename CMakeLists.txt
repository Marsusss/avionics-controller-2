# STM32F405 Drone Avionics Controller
# Root CMakeLists.txt - firmware build requires arm-none-eabi-gcc toolchain
# For native tests: cd test && ./build_and_run.sh
cmake_minimum_required(VERSION 3.16)
project(stm32_drone_avionics C CXX ASM)

# TODO: Add cross-compilation toolchain and HAL submodule for firmware builds
# For now, this project builds and runs tests natively (no hardware required)
