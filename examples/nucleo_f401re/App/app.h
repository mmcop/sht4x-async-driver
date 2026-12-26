#pragma once
#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef HAL_TIM_MODULE_ENABLED
    typedef struct TIM_HandleTypeDef TIM_HandleTypeDef;
#endif

    typedef struct {
        I2C_HandleTypeDef* shtI2cHandle;
        TIM_HandleTypeDef* oneShotTimerHandle;
        TIM_HandleTypeDef* periodicTimerHandle;
        UART_HandleTypeDef* uartHandle;
    }AppPeripheral_TypeDef;
    
    void app_main(AppPeripheral_TypeDef app_periph_type_def);

#ifdef __cplusplus
}
#endif