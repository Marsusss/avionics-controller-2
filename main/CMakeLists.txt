# Main application sources for STM32F405 firmware build
# TODO: Configure with arm-none-eabi toolchain, HAL drivers, startup files
set(MAIN_SOURCES
    main.cpp
    led_blink.cpp
    components/ESCController/ESCController.cpp
    components/UltrasoundSensorController/UltrasoundSensorController.cpp
    components/common/timer_utils.cpp
)
