cmake_minimum_required(VERSION 3.16)
project(esp32_drone_tests CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Warning flags (always on)
set(WARNING_FLAGS -Wall -Wextra -Wpedantic -Wshadow -Wdouble-promotion)

# Stricter warnings for CI (enabled via -DSTRICT_WARNINGS=ON)
option(STRICT_WARNINGS "Enable -Werror and -Wconversion (used in CI)" OFF)
if(STRICT_WARNINGS)
    list(APPEND WARNING_FLAGS -Werror -Wconversion)
endif()

# Sanitizers (enabled via -DENABLE_SANITIZERS=ON)
option(ENABLE_SANITIZERS "Enable ASan and UBSan" OFF)
if(ENABLE_SANITIZERS)
    set(SANITIZER_FLAGS -fsanitize=address,undefined -fno-omit-frame-pointer)
    add_compile_options(${SANITIZER_FLAGS})
    add_link_options(${SANITIZER_FLAGS})
endif()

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

# Helper function to configure test targets consistently
function(add_test_target TARGET_NAME TEST_SOURCE EXTRA_SOURCES)
    add_executable(${TARGET_NAME}
        ${TEST_SOURCE}
        ${EXTRA_SOURCES}
        ${MOCK_SOURCES}
    )

    target_include_directories(${TARGET_NAME} PRIVATE
        ../main
        ../mocks
    )

    target_compile_definitions(${TARGET_NAME} PRIVATE
        TESTING_MODE=1
    )

    target_compile_options(${TARGET_NAME} PRIVATE
        ${WARNING_FLAGS}
    )
endfunction()

add_test_target(test_led_blink test_led_blink.cpp "${MAIN_SOURCES}")
add_test_target(test_esc_controller test_esc_controller.cpp "../main/components/ESCController/ESCController.cpp")
add_test_target(test_ultrasound_sensor_controller test_ultrasound_sensor_controller.cpp "../main/components/UltrasoundSensorController/UltrasoundSensorController.cpp")
