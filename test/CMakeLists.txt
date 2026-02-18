cmake_minimum_required(VERSION 3.16)
project(stm32_drone_tests CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Mock sources
set(MOCK_SOURCES
    ../mocks/mock_events.cpp
    ../mocks/mock_gpio.cpp
    ../mocks/mock_freertos.cpp
    ../mocks/mock_timer.cpp
    ../mocks/mock_time.cpp
    ../mocks/mock_scheduler_time.cpp
)

# Shared compile settings
function(configure_test_target target)
    target_include_directories(${target} PRIVATE ../main ../mocks)
    target_compile_definitions(${target} PRIVATE TESTING_MODE=1)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
endfunction()

# Test: LED blink
add_executable(test_led_blink
    test_led_blink.cpp
    ../main/led_blink.cpp
    ${MOCK_SOURCES}
)
configure_test_target(test_led_blink)

# Test: ESC Controller
add_executable(test_esc_controller
    test_esc_controller.cpp
    ../main/components/ESCController/ESCController.cpp
    ../main/components/common/timer_utils.cpp
    ${MOCK_SOURCES}
)
configure_test_target(test_esc_controller)

# Test: Ultrasound Sensor Controller
add_executable(test_ultrasound_sensor_controller
    test_ultrasound_sensor_controller.cpp
    ../main/components/UltrasoundSensorController/UltrasoundSensorController.cpp
    ../main/components/common/timer_utils.cpp
    ${MOCK_SOURCES}
)
configure_test_target(test_ultrasound_sensor_controller)

# Test: Scheduler
add_executable(test_scheduler
    test_scheduler.cpp
    ../main/components/Scheduler/Scheduler.cpp
    ${MOCK_SOURCES}
)
configure_test_target(test_scheduler)
