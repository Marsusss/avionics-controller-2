#include "mock_mcpwm.h"
#include "mock_events.h"
#include <string>

// Counter for creating unique handles
static int handle_counter = 0;

int mcpwm_new_timer(const mcpwm_timer_config_t *config, mcpwm_timer_handle_t *ret_timer) {
    // Create a unique timer handle
    *ret_timer = reinterpret_cast<void*>(static_cast<intptr_t>(++handle_counter));

    mockEventsLog("mcpwm_new_timer", {
        {"group_id", std::to_string(config->group_id)},
        {"clk_src", std::to_string(config->clk_src)},
        {"resolution_hz", std::to_string(config->resolution_hz)},
        {"count_mode", std::to_string(config->count_mode)},
        {"period_ticks", std::to_string(config->period_ticks)},
        {"timer_handle", std::to_string(reinterpret_cast<intptr_t>(*ret_timer))}
    }, R"({"return": 0})");

    return ESP_OK;
}

int mcpwm_new_operator(const mcpwm_operator_config_t *config, mcpwm_oper_handle_t *ret_oper) {
    // Create a unique operator handle
    *ret_oper = reinterpret_cast<void*>(static_cast<intptr_t>(++handle_counter));

    mockEventsLog("mcpwm_new_operator", {
        {"group_id", std::to_string(config->group_id)},
        {"oper_handle", std::to_string(reinterpret_cast<intptr_t>(*ret_oper))}
    }, R"({"return": 0})");

    return ESP_OK;
}

int mcpwm_operator_connect_timer(mcpwm_oper_handle_t oper, mcpwm_timer_handle_t timer) {
    mockEventsLog("mcpwm_operator_connect_timer", {
        {"oper_handle", std::to_string(reinterpret_cast<intptr_t>(oper))},
        {"timer_handle", std::to_string(reinterpret_cast<intptr_t>(timer))}
    }, R"({"return": 0})");

    return ESP_OK;
}

int mcpwm_new_comparator(mcpwm_oper_handle_t oper, const mcpwm_comparator_config_t *config, mcpwm_cmpr_handle_t *ret_cmpr) {
    // Create a unique comparator handle
    *ret_cmpr = reinterpret_cast<void*>(static_cast<intptr_t>(++handle_counter));

    mockEventsLog("mcpwm_new_comparator", {
        {"oper_handle", std::to_string(reinterpret_cast<intptr_t>(oper))},
        {"update_cmp_on_tez", std::to_string(config->flags.update_cmp_on_tez)},
        {"update_cmp_on_tep", std::to_string(config->flags.update_cmp_on_tep)},
        {"cmpr_handle", std::to_string(reinterpret_cast<intptr_t>(*ret_cmpr))}
    }, R"({"return": 0})");

    return ESP_OK;
}

int mcpwm_comparator_set_compare_value(mcpwm_cmpr_handle_t cmpr, uint32_t cmp_value) {
    mockEventsLog("mcpwm_comparator_set_compare_value", {
        {"cmpr_handle", std::to_string(reinterpret_cast<intptr_t>(cmpr))},
        {"cmp_value", std::to_string(cmp_value)}
    }, R"({"return": 0})");

    return ESP_OK;
}

int mcpwm_new_generator(mcpwm_oper_handle_t oper, const mcpwm_generator_config_t *config, mcpwm_gen_handle_t *ret_gen) {
    // Create a unique generator handle
    *ret_gen = reinterpret_cast<void*>(static_cast<intptr_t>(++handle_counter));

    mockEventsLog("mcpwm_new_generator", {
        {"oper_handle", std::to_string(reinterpret_cast<intptr_t>(oper))},
        {"gen_gpio_num", std::to_string(config->gen_gpio_num)},
        {"gen_handle", std::to_string(reinterpret_cast<intptr_t>(*ret_gen))}
    }, R"({"return": 0})");

    return ESP_OK;
}

int mcpwm_timer_enable(mcpwm_timer_handle_t timer) {
    mockEventsLog("mcpwm_timer_enable", {
        {"timer_handle", std::to_string(reinterpret_cast<intptr_t>(timer))}
    }, R"({"return": 0})");

    return ESP_OK;
}

int mcpwm_timer_start_stop(mcpwm_timer_handle_t timer, mcpwm_timer_start_stop_cmd_t command) {
    mockEventsLog("mcpwm_timer_start_stop", {
        {"timer_handle", std::to_string(reinterpret_cast<intptr_t>(timer))},
        {"command", std::to_string(command)}
    }, R"({"return": 0})");

    return ESP_OK;
}

// Generator action setting functions
int mcpwm_generator_set_action_on_timer_event(mcpwm_gen_handle_t gen, mcpwm_gen_timer_event_action_t action) {
    mockEventsLog("mcpwm_generator_set_action_on_timer_event", {
        {"gen_handle", std::to_string(reinterpret_cast<intptr_t>(gen))},
        {"direction", std::to_string(action.direction)},
        {"event", std::to_string(action.event)},
        {"action", std::to_string(action.action)}
    }, R"({"return": 0})");

    return ESP_OK;
}

int mcpwm_generator_set_action_on_compare_event(mcpwm_gen_handle_t gen, mcpwm_gen_compare_event_action_t action) {
    mockEventsLog("mcpwm_generator_set_action_on_compare_event", {
        {"gen_handle", std::to_string(reinterpret_cast<intptr_t>(gen))},
        {"direction", std::to_string(action.direction)},
        {"comparator", std::to_string(reinterpret_cast<intptr_t>(action.comparator))},
        {"action", std::to_string(action.action)}
    }, R"({"return": 0})");

    return ESP_OK;
}
