cmake_minimum_required(VERSION 3.16)
project(esp32_drone_tests CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Mock sources
set(MOCK_SOURCES
    ../mocks/mock_events.cpp
    ../mocks/mock_gpio.cpp
    ../mocks/mock_freertos.cpp
    ../mocks/mock_rmt.cpp
    ../mocks/mock_mcpwm_utils.cpp
    ../mocks/mock_mcpwm_cap.cpp
    ../mocks/mock_time.cpp
)

# Main sources (excluding app_main which has the infinite loop)
set(MAIN_SOURCES
    ../main/led_blink.cpp
)

# Test executable for LED blink
add_executable(test_led_blink
    test_led_blink.cpp
    ${MAIN_SOURCES}
    ${MOCK_SOURCES}
)

target_include_directories(test_led_blink PRIVATE
    ../main
    ../mocks
)

# Compile definitions to exclude printf/stdio when needed
target_compile_definitions(test_led_blink PRIVATE
    TESTING_MODE=1
)

# Enable warnings
target_compile_options(test_led_blink PRIVATE
    -Wall -Wextra -Wpedantic
)

# Test executable for ESC Controller
add_executable(test_esc_controller
    test_esc_controller.cpp
    ../main/components/ESCController/ESCController.cpp
    ${MOCK_SOURCES}
)

target_include_directories(test_esc_controller PRIVATE
    ../main
    ../mocks
)

target_compile_definitions(test_esc_controller PRIVATE
    TESTING_MODE=1
)

target_compile_options(test_esc_controller PRIVATE
    -Wall -Wextra -Wpedantic
)

# Test executable for Ultrasound Sensor Controller
add_executable(test_ultrasound_sensor_controller
    test_ultrasound_sensor_controller.cpp
    ../main/components/UltrasoundSensorController/UltrasoundSensorController.cpp
    ${MOCK_SOURCES}
)

target_include_directories(test_ultrasound_sensor_controller PRIVATE
    ../main
    ../mocks
)

target_compile_definitions(test_ultrasound_sensor_controller PRIVATE
    TESTING_MODE=1
)

target_compile_options(test_ultrasound_sensor_controller PRIVATE
    -Wall -Wextra -Wpedantic
)
