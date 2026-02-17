#ifndef MOCK_TIMER_H
#define MOCK_TIMER_H

#include <cstdint>

// STM32 HAL timer constants (mirroring stm32f4xx_hal_tim.h)
#define TIM_COUNTERMODE_UP         0x0000U
#define TIM_CLOCKDIVISION_DIV1     0x0000U
#define TIM_OCMODE_PWM1            0x0060U
#define TIM_OCPOLARITY_HIGH        0x0000U
#define TIM_CHANNEL_1              0x0000U
#define TIM_CHANNEL_2              0x0004U
#define TIM_CHANNEL_3              0x0008U
#define TIM_CHANNEL_4              0x000CU
#define TIM_TRGO_UPDATE            0x0020U
#define TIM_MASTERSLAVEMODE_ENABLE 0x0080U
#define TIM_SLAVEMODE_RESET        0x0004U
#define TIM_TS_ITR3                0x0030U
#define TIM_INPUTCHANNELPOLARITY_FALLING  0x0002U
#define TIM_INPUTCHANNELPOLARITY_RISING   0x0000U
#define TIM_ICSELECTION_DIRECTTI   0x0001U
#define TIM_ICPSC_DIV1             0x0000U

#ifndef ESP_OK
enum { ESP_OK = 0 };
#endif

typedef void* TIM_HandleTypeDef_ptr;

// HAL timer init structure
struct TIM_Init {
    uint32_t Prescaler;
    uint32_t CounterMode;
    uint32_t Period;
    uint32_t ClockDivision;
};

// HAL timer handle (simplified for mock)
struct TIM_HandleTypeDef {
    TIM_Init Init;
};

// HAL output compare config
struct TIM_OC_InitTypeDef {
    uint32_t OCMode;
    uint32_t Pulse;
    uint32_t OCPolarity;
};

// HAL input capture config
struct TIM_IC_InitTypeDef {
    uint32_t ICPolarity;
    uint32_t ICSelection;
    uint32_t ICPrescaler;
    uint32_t ICFilter;
};

// HAL master config
struct TIM_MasterConfigTypeDef {
    uint32_t MasterOutputTrigger;
    uint32_t MasterSlaveMode;
};

// HAL slave config
struct TIM_SlaveConfigTypeDef {
    uint32_t SlaveMode;
    uint32_t InputTrigger;
};

// Mock HAL functions
int HAL_TIM_PWM_Init(TIM_HandleTypeDef* htim);
int HAL_TIM_PWM_ConfigChannel(TIM_HandleTypeDef* htim, TIM_OC_InitTypeDef* config, uint32_t channel);
int HAL_TIM_PWM_Start(TIM_HandleTypeDef* htim, uint32_t channel);
TIM_HandleTypeDef_ptr HAL_TIM_GetHandle(TIM_HandleTypeDef* htim);
void HAL_TIM_SetCompare(TIM_HandleTypeDef_ptr timer, uint32_t channel, uint32_t value);
int HAL_TIM_IC_Init(TIM_HandleTypeDef* htim);
int HAL_TIM_IC_ConfigChannel(TIM_HandleTypeDef_ptr htim, TIM_IC_InitTypeDef* config, uint32_t channel);
int HAL_TIM_IC_Start(TIM_HandleTypeDef_ptr htim, uint32_t channel);
int HAL_TIM_IC_Stop(TIM_HandleTypeDef_ptr htim, uint32_t channel);
uint32_t HAL_TIM_ReadCapturedValue(TIM_HandleTypeDef_ptr htim, uint32_t channel);
int HAL_TIMEx_MasterConfigSynchronization(TIM_HandleTypeDef* htim, TIM_MasterConfigTypeDef* config);
int HAL_TIM_SlaveConfigSynchro(TIM_HandleTypeDef* htim, TIM_SlaveConfigTypeDef* config);

// Test helpers
void mockSetCaptureValue(uint8_t channel_index, uint32_t value);
void mockClearCaptureValues();

#endif // MOCK_TIMER_H
