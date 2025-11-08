#include "mock_gpio.h"
#include "mock_events.h"
#include <map>
#include <sstream>

// Track GPIO states
static std::map<gpio_num_t, uint32_t> g_gpio_levels;

int gpio_config(const gpio_config_t *config) {
    std::ostringstream input;
    input << R"({"mode": )" << static_cast<int>(config->mode)
          << R"(, "pin_bit_mask": )" << config->pin_bit_mask
          << R"(, "pull_down": )" << static_cast<int>(config->pull_down_en)
          << R"(, "pull_up": )" << static_cast<int>(config->pull_up_en)
          << "}";

    std::string output = R"({"return": 0})";
    mockEventsLog("gpio_config", input.str(), output);
    return 0;  // Success
}

int gpio_set_level(gpio_num_t gpio_num, uint32_t level) {
    g_gpio_levels[gpio_num] = level;

    std::ostringstream input;
    input << R"({"gpio_num": )" << gpio_num
          << R"(, "level": )" << level << "}";

    std::string output = R"({"return": 0})";
    mockEventsLog("gpio_set_level", input.str(), output);
    return 0;  // Success
}

uint32_t mockGpioGetLastLevel(gpio_num_t gpio_num) {
    auto it = g_gpio_levels.find(gpio_num);
    return (it != g_gpio_levels.end()) ? it->second : 0;
}
