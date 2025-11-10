#include "mock_gpio.h"
#include "mock_events.h"
#include <map>

// Track GPIO states
static std::map<gpio_num_t, uint32_t> g_gpio_levels;

int gpio_config(const gpio_config_t *config) {
    mockEventsLogU64("gpio_config", {
        {"mode", static_cast<uint64_t>(config->mode)},
        {"pin_bit_mask", config->pin_bit_mask},
        {"pull_down", static_cast<uint64_t>(config->pull_down_en)},
        {"pull_up", static_cast<uint64_t>(config->pull_up_en)}
    }, R"({"return": 0})");
    return 0;
}

int gpio_set_level(gpio_num_t gpio_num, uint32_t level) {
    g_gpio_levels[gpio_num] = level;
    mockEventsLogU32("gpio_set_level", {
        {"gpio_num", static_cast<uint32_t>(gpio_num)},
        {"level", level}
    }, R"({"return": 0})");
    return 0;
}

uint32_t mockGpioGetLastLevel(gpio_num_t gpio_num) {
    auto it = g_gpio_levels.find(gpio_num);
    return (it != g_gpio_levels.end()) ? it->second : 0;
}
