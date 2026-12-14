#pragma once
#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif
    typedef struct {
        I2C_HandleTypeDef* shtI2cHandle;
        TIM_HandleTypeDef* oneShotTimerHandle;
        TIM_HandleTypeDef* periodicTimerHandle;
    }AppPeripheral_TypeDef;

    void app_main(AppPeripheral_TypeDef app_periph_type_def);

#ifdef __cplusplus
}
#endif