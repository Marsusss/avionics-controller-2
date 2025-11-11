#ifndef MOCK_GPIO_H
#define MOCK_GPIO_H

#include <cstdint>

// Mock ESP-IDF GPIO types and functions
typedef enum {
    GPIO_INTR_DISABLE = 0,
} gpio_int_type_t;

typedef enum {
    GPIO_MODE_OUTPUT = 1,
} gpio_mode_t;

typedef enum {
    GPIO_PULLDOWN_DISABLE = 0,
} gpio_pulldown_t;

typedef enum {
    GPIO_PULLUP_DISABLE = 0,
} gpio_pullup_t;

typedef int gpio_num_t;

typedef struct {
    gpio_int_type_t intr_type;
    gpio_mode_t mode;
    uint64_t pin_bit_mask;
    gpio_pulldown_t pull_down_en;
    gpio_pullup_t pull_up_en;
} gpio_config_t;

// Mock GPIO functions
int gpio_config(const gpio_config_t *config);
int gpio_set_level(gpio_num_t gpio_num, uint32_t level);

// Helper to get last GPIO level for testing
uint32_t mockGpioGetLastLevel(gpio_num_t gpio_num);

#endif // MOCK_GPIO_H
