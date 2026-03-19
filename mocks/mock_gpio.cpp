#include "mock_gpio.h"
#include "mock_events.h"
#include <map>
#include <string>

// Track GPIO states
static std::map<gpio_num_t, uint32_t> g_gpio_levels;

int gpio_config(const gpio_config_t* config) {
    mockEventsLog("gpio_config",
                  {{"mode", std::to_string(config->mode)},
                   {"pin_bit_mask", std::to_string(config->pin_bit_mask)},
                   {"pull_down", std::to_string(config->pull_down_en)},
                   {"pull_up", std::to_string(config->pull_up_en)}},
                  R"({"return": 0})");
    return 0;
}

int gpio_set_level(gpio_num_t gpio_num, uint32_t level) {
    g_gpio_levels[gpio_num] = level;
    mockEventsLog("gpio_set_level",
                  {{"gpio_num", std::to_string(gpio_num)}, {"level", std::to_string(level)}},
                  R"({"return": 0})");
    return 0;
}

uint32_t mockGpioGetLastLevel(gpio_num_t gpio_num) {
    auto it = g_gpio_levels.find(gpio_num);
    return (it != g_gpio_levels.end()) ? it->second : 0;
}
