#ifndef MOCK_MCPWM_H
#define MOCK_MCPWM_H

#include <cstdint>
#include <cstddef>

// Mock ESP-IDF types
typedef int gpio_num_t;
typedef void* mcpwm_timer_handle_t;
typedef void* mcpwm_oper_handle_t;
typedef void* mcpwm_cmpr_handle_t;
typedef void* mcpwm_gen_handle_t;

enum {
    ESP_OK = 0,
    ESP_ERR_NO_MEM = -1
};

// Mock clock sources
enum {
    MCPWM_TIMER_CLK_SRC_DEFAULT = 0
};

// Mock count modes
typedef enum {
    MCPWM_TIMER_COUNT_MODE_UP,
    MCPWM_TIMER_COUNT_MODE_DOWN,
    MCPWM_TIMER_COUNT_MODE_UP_DOWN,
    MCPWM_TIMER_COUNT_MODE_PAUSE
} mcpwm_timer_count_mode_t;

// Mock timer direction
typedef enum {
    MCPWM_TIMER_DIRECTION_UP,
    MCPWM_TIMER_DIRECTION_DOWN
} mcpwm_timer_direction_t;

// Mock timer events
typedef enum {
    MCPWM_TIMER_EVENT_EMPTY,
    MCPWM_TIMER_EVENT_FULL
} mcpwm_timer_event_t;

// Mock generator actions
typedef enum {
    MCPWM_GEN_ACTION_KEEP,
    MCPWM_GEN_ACTION_LOW,
    MCPWM_GEN_ACTION_HIGH,
    MCPWM_GEN_ACTION_TOGGLE
} mcpwm_generator_action_t;

// Mock timer start/stop commands
typedef enum {
    MCPWM_TIMER_STOP_EMPTY,
    MCPWM_TIMER_STOP_FULL,
    MCPWM_TIMER_START_NO_STOP,
    MCPWM_TIMER_START_STOP_EMPTY,
    MCPWM_TIMER_START_STOP_FULL
} mcpwm_timer_start_stop_cmd_t;

// Mock MCPWM timer configuration flags
struct mcpwm_timer_config_flags_t {
    uint32_t update_period_on_empty : 1;
    uint32_t update_period_on_sync : 1;
};

// Mock MCPWM timer configuration
struct mcpwm_timer_config_t {
    int group_id;
    uint32_t clk_src;
    uint32_t resolution_hz;
    mcpwm_timer_count_mode_t count_mode;
    uint32_t period_ticks;
    mcpwm_timer_config_flags_t flags;
};

// Mock MCPWM operator configuration flags
struct mcpwm_operator_config_flags_t {
    uint32_t update_gen_action_on_tez : 1;
    uint32_t update_gen_action_on_tep : 1;
    uint32_t update_gen_action_on_sync : 1;
    uint32_t update_dead_time_on_tez : 1;
    uint32_t update_dead_time_on_tep : 1;
    uint32_t update_dead_time_on_sync : 1;
};

// Mock MCPWM operator configuration
struct mcpwm_operator_config_t {
    int group_id;
    mcpwm_operator_config_flags_t flags;
};

// Mock MCPWM comparator configuration flags
struct mcpwm_comparator_config_flags_t {
    uint32_t update_cmp_on_tez : 1;
    uint32_t update_cmp_on_tep : 1;
    uint32_t update_cmp_on_sync : 1;
};

// Mock MCPWM comparator configuration
struct mcpwm_comparator_config_t {
    mcpwm_comparator_config_flags_t flags;
};

// Mock MCPWM generator configuration flags
struct mcpwm_generator_config_flags_t {
    uint32_t invert_pwm : 1;
    uint32_t io_loop_back : 1;
    uint32_t io_od_mode : 1;
    uint32_t pull_up : 1;
    uint32_t pull_down : 1;
};

// Mock MCPWM generator configuration
struct mcpwm_generator_config_t {
    int gen_gpio_num;
    mcpwm_generator_config_flags_t flags;
};

// Action configuration structs
struct mcpwm_gen_timer_event_action_t {
    mcpwm_timer_direction_t direction;
    mcpwm_timer_event_t event;
    mcpwm_generator_action_t action;
};

struct mcpwm_gen_compare_event_action_t {
    mcpwm_timer_direction_t direction;
    mcpwm_cmpr_handle_t comparator;
    mcpwm_generator_action_t action;
};

// Helper macros for setting generator actions (C++ style)
#define MCPWM_GEN_TIMER_EVENT_ACTION(dir, evt, act) \
    mcpwm_gen_timer_event_action_t{dir, evt, act}

#define MCPWM_GEN_COMPARE_EVENT_ACTION(dir, cmp, act) \
    mcpwm_gen_compare_event_action_t{dir, cmp, act}

// Mock function declarations
int mcpwm_new_timer(const mcpwm_timer_config_t *config, mcpwm_timer_handle_t *output_timer);
int mcpwm_new_operator(const mcpwm_operator_config_t *config, mcpwm_oper_handle_t *output_operator);
int mcpwm_operator_connect_timer(mcpwm_oper_handle_t oper, mcpwm_timer_handle_t timer);
int mcpwm_new_comparator(mcpwm_oper_handle_t oper, const mcpwm_comparator_config_t *config, mcpwm_cmpr_handle_t *output_comparator);
int mcpwm_comparator_set_compare_value(mcpwm_cmpr_handle_t cmpr, uint32_t cmp_value);
int mcpwm_new_generator(mcpwm_oper_handle_t oper, const mcpwm_generator_config_t *config, mcpwm_gen_handle_t *output_generator);
int mcpwm_timer_enable(mcpwm_timer_handle_t timer);
int mcpwm_timer_start_stop(mcpwm_timer_handle_t timer, mcpwm_timer_start_stop_cmd_t command);

// Generator action setting functions
int mcpwm_generator_set_action_on_timer_event(mcpwm_gen_handle_t gen, mcpwm_gen_timer_event_action_t action);
int mcpwm_generator_set_action_on_compare_event(mcpwm_gen_handle_t gen, mcpwm_gen_compare_event_action_t action);

#endif // MOCK_MCPWM_H
