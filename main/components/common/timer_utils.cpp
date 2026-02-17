#include "timer_utils.h"

#ifdef TESTING_MODE
#include "../../../mocks/mock_timer.h"
#else
#include "stm32f4xx_hal.h"
#endif

static constexpr uint32_t TIM_CHANNELS[] = {
    TIM_CHANNEL_1, TIM_CHANNEL_2, TIM_CHANNEL_3, TIM_CHANNEL_4
};

PWMTimerHandle initPWMTimer(
    uint32_t prescaler,
    uint16_t period_ticks,
    const PWMChannelConfig* channels,
    uint8_t num_channels
) {
    TIM_HandleTypeDef htim = {};
    htim.Init.Prescaler = prescaler;
    htim.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim.Init.Period = period_ticks - 1;
    htim.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    HAL_TIM_PWM_Init(&htim);

    for (uint8_t i = 0; i < num_channels; i++) {
        TIM_OC_InitTypeDef oc_config = {};
        oc_config.OCMode = TIM_OCMODE_PWM1;
        oc_config.Pulse = channels[i].initial_pulse_ticks;
        oc_config.OCPolarity = TIM_OCPOLARITY_HIGH;
        HAL_TIM_PWM_ConfigChannel(&htim, &oc_config, TIM_CHANNELS[i]);
        HAL_TIM_PWM_Start(&htim, TIM_CHANNELS[i]);
    }

    PWMTimerHandle handle;
    handle.timer = HAL_TIM_GetHandle(&htim);
    return handle;
}

void setPWMCompare(TIM_HandleTypeDef_ptr timer, uint8_t channel_index, uint32_t pulse_ticks) {
    HAL_TIM_SetCompare(timer, TIM_CHANNELS[channel_index], pulse_ticks);
}

uint32_t readCaptureValue(TIM_HandleTypeDef_ptr timer, uint8_t channel_index) {
    return HAL_TIM_ReadCapturedValue(timer, TIM_CHANNELS[channel_index]);
}

void configureCaptureEdge(TIM_HandleTypeDef_ptr capture_timer, uint8_t num_channels, bool falling_edge) {
    uint32_t polarity = falling_edge ? TIM_INPUTCHANNELPOLARITY_FALLING
                                     : TIM_INPUTCHANNELPOLARITY_RISING;
    for (uint8_t i = 0; i < num_channels; i++) {
        TIM_IC_InitTypeDef ic_config = {};
        ic_config.ICPolarity = polarity;
        ic_config.ICSelection = TIM_ICSELECTION_DIRECTTI;
        ic_config.ICPrescaler = TIM_ICPSC_DIV1;
        ic_config.ICFilter = 0;
        HAL_TIM_IC_ConfigChannel(capture_timer, &ic_config, TIM_CHANNELS[i]);
        HAL_TIM_IC_Start(capture_timer, TIM_CHANNELS[i]);
    }
}

void restoreCaptureEdge(TIM_HandleTypeDef_ptr capture_timer, uint8_t num_channels, bool falling_edge) {
    for (uint8_t i = 0; i < num_channels; i++) {
        HAL_TIM_IC_Stop(capture_timer, TIM_CHANNELS[i]);
    }
    configureCaptureEdge(capture_timer, num_channels, falling_edge);
}

SynchronizedCaptureHandle initSynchronizedTriggerAndCapture(
    uint32_t trigger_prescaler,
    uint16_t trigger_period_ticks,
    uint16_t trigger_pulse_width_ticks,
    uint32_t capture_prescaler,
    uint8_t num_capture_channels,
    bool capture_falling_edge
) {
    // 1. Configure trigger timer as PWM master
    TIM_HandleTypeDef htim_trigger = {};
    htim_trigger.Init.Prescaler = trigger_prescaler;
    htim_trigger.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim_trigger.Init.Period = trigger_period_ticks - 1;
    htim_trigger.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    HAL_TIM_PWM_Init(&htim_trigger);

    TIM_OC_InitTypeDef oc_config = {};
    oc_config.OCMode = TIM_OCMODE_PWM1;
    oc_config.Pulse = trigger_pulse_width_ticks;
    oc_config.OCPolarity = TIM_OCPOLARITY_HIGH;
    HAL_TIM_PWM_ConfigChannel(&htim_trigger, &oc_config, TIM_CHANNEL_1);

    TIM_MasterConfigTypeDef master_config = {};
    master_config.MasterOutputTrigger = TIM_TRGO_UPDATE;
    master_config.MasterSlaveMode = TIM_MASTERSLAVEMODE_ENABLE;
    HAL_TIMEx_MasterConfigSynchronization(&htim_trigger, &master_config);

    // 2. Configure capture timer as slave, reset on trigger
    TIM_HandleTypeDef htim_capture = {};
    htim_capture.Init.Prescaler = capture_prescaler;
    htim_capture.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim_capture.Init.Period = 0xFFFFFFFF;  // TIM2 is 32-bit
    htim_capture.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    HAL_TIM_IC_Init(&htim_capture);

    TIM_SlaveConfigTypeDef slave_config = {};
    slave_config.SlaveMode = TIM_SLAVEMODE_RESET;
    slave_config.InputTrigger = TIM_TS_ITR3;
    HAL_TIM_SlaveConfigSynchro(&htim_capture, &slave_config);

    // Get handles before configuring capture channels (they use the handle)
    SynchronizedCaptureHandle handle;
    handle.trigger_timer = HAL_TIM_GetHandle(&htim_trigger);
    handle.capture_timer = HAL_TIM_GetHandle(&htim_capture);

    // 3. Configure capture channels - reuses configureCaptureEdge
    configureCaptureEdge(handle.capture_timer, num_capture_channels, capture_falling_edge);

    // 4. Start trigger
    HAL_TIM_PWM_Start(&htim_trigger, TIM_CHANNEL_1);

    return handle;
}
