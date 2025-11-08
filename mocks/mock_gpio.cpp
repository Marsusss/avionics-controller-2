#include "mock_gpio.h"
#include "mock_events.h"
#include <map>

// Track GPIO states
static std::map<gpio_num_t, uint32_t> g_gpio_levels;

int gpio_config(const gpio_config_t *config) {
    mockEventsLog("gpio_config",
                  static_cast<int64_t>(config->mode),
                  static_cast<int64_t>(config->pin_bit_mask),
                  0, 0);
    return 0;  // Success
}

int gpio_set_level(gpio_num_t gpio_num, uint32_t level) {
    g_gpio_levels[gpio_num] = level;
    mockEventsLog("gpio_set_level",
                  static_cast<int64_t>(gpio_num),
                  static_cast<int64_t>(level),
                  0, 0);
    return 0;  // Success
}

uint32_t mockGpioGetLastLevel(gpio_num_t gpio_num) {
    auto it = g_gpio_levels.find(gpio_num);
    return (it != g_gpio_levels.end()) ? it->second : 0;
}
