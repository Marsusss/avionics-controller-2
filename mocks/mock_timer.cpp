#include "mock_timer.h"
#include "mock_events.h"
#include <sstream>
#include <map>

static int g_next_handle = 5000;
static std::map<uint8_t, uint32_t> g_capture_values;
static uint32_t g_default_capture_value = 400;  // Default: 400us at 1 tick/us

static const char* channelName(uint32_t channel) {
    switch (channel) {
        case TIM_CHANNEL_1: return "CH1";
        case TIM_CHANNEL_2: return "CH2";
        case TIM_CHANNEL_3: return "CH3";
        case TIM_CHANNEL_4: return "CH4";
        default: return "??";
    }
}

static uint8_t channelToIndex(uint32_t channel) {
    return static_cast<uint8_t>(channel / 4);  // CH1=0x00, CH2=0x04, CH3=0x08, CH4=0x0C
}

static void logChannel(const char* func, uint32_t channel) {
    std::ostringstream input;
    input << "{\"channel\": \"" << channelName(channel) << "\"}";
    mockEventsLog(func, input.str());
}

// Timer init (shared by PWM and IC)
static void logTimerInit(const char* func, TIM_HandleTypeDef* htim) {
    std::ostringstream input;
    input << "{\"prescaler\": " << htim->Init.Prescaler
          << ", \"period\": " << htim->Init.Period << "}";
    mockEventsLog(func, input.str());
}

int HAL_TIM_PWM_Init(TIM_HandleTypeDef* htim) {
    logTimerInit("HAL_TIM_PWM_Init", htim);
    return 0;
}

int HAL_TIM_IC_Init(TIM_HandleTypeDef* htim) {
    logTimerInit("HAL_TIM_IC_Init", htim);
    return 0;
}

int HAL_TIM_PWM_ConfigChannel(TIM_HandleTypeDef*, TIM_OC_InitTypeDef* config, uint32_t channel) {
    std::ostringstream input;
    input << "{\"channel\": \"" << channelName(channel)
          << "\", \"pulse\": " << config->Pulse << "}";
    mockEventsLog("HAL_TIM_PWM_ConfigChannel", input.str());
    return 0;
}

int HAL_TIM_PWM_Start(TIM_HandleTypeDef*, uint32_t channel) {
    logChannel("HAL_TIM_PWM_Start", channel);
    return 0;
}

TIM_HandleTypeDef_ptr HAL_TIM_GetHandle(TIM_HandleTypeDef*) {
    return (void*)(intptr_t)(g_next_handle++);
}

void HAL_TIM_SetCompare(TIM_HandleTypeDef_ptr, uint32_t channel, uint32_t value) {
    std::ostringstream input;
    input << "{\"channel\": \"" << channelName(channel)
          << "\", \"value\": " << value << "}";
    mockEventsLog("HAL_TIM_SetCompare", input.str());
}

int HAL_TIM_IC_ConfigChannel(TIM_HandleTypeDef_ptr, TIM_IC_InitTypeDef* config, uint32_t channel) {
    const char* polarity = (config->ICPolarity == TIM_INPUTCHANNELPOLARITY_FALLING) ? "falling" : "rising";
    std::ostringstream input;
    input << "{\"channel\": \"" << channelName(channel)
          << "\", \"polarity\": \"" << polarity << "\"}";
    mockEventsLog("HAL_TIM_IC_ConfigChannel", input.str());
    return 0;
}

int HAL_TIM_IC_Start(TIM_HandleTypeDef_ptr, uint32_t channel) {
    logChannel("HAL_TIM_IC_Start", channel);
    return 0;
}

int HAL_TIM_IC_Stop(TIM_HandleTypeDef_ptr, uint32_t channel) {
    logChannel("HAL_TIM_IC_Stop", channel);
    return 0;
}

uint32_t HAL_TIM_ReadCapturedValue(TIM_HandleTypeDef_ptr, uint32_t channel) {
    uint8_t index = channelToIndex(channel);
    uint32_t value = g_default_capture_value;
    auto it = g_capture_values.find(index);
    if (it != g_capture_values.end()) {
        value = it->second;
    }

    std::ostringstream input;
    input << "{\"channel\": \"" << channelName(channel) << "\"}";
    std::ostringstream output;
    output << "{\"value\": " << value << "}";
    mockEventsLog("HAL_TIM_ReadCapturedValue", input.str(), output.str());
    return value;
}

int HAL_TIMEx_MasterConfigSynchronization(TIM_HandleTypeDef*, TIM_MasterConfigTypeDef* config) {
    std::ostringstream input;
    input << "{\"trigger\": \"" << (config->MasterOutputTrigger == TIM_TRGO_UPDATE ? "UPDATE" : "OTHER")
          << "\", \"master_slave\": " << (config->MasterSlaveMode == TIM_MASTERSLAVEMODE_ENABLE ? "true" : "false") << "}";
    mockEventsLog("HAL_TIMEx_MasterConfigSynchronization", input.str());
    return 0;
}

int HAL_TIM_SlaveConfigSynchro(TIM_HandleTypeDef*, TIM_SlaveConfigTypeDef* config) {
    std::ostringstream input;
    input << "{\"slave_mode\": \"" << (config->SlaveMode == TIM_SLAVEMODE_RESET ? "RESET" : "OTHER")
          << "\", \"input_trigger\": \"ITR3\"}";
    mockEventsLog("HAL_TIM_SlaveConfigSynchro", input.str());
    return 0;
}

void mockSetCaptureValue(uint8_t channel_index, uint32_t value) {
    g_capture_values[channel_index] = value;
}

void mockClearCaptureValues() {
    g_capture_values.clear();
}
