#pragma once
#include "stm32f4xx_hal.h"
#include <periph/one_shot_timer.h>

class Stm32OneShotTimer : public periph::IOneShotTimer {
public:
    Stm32OneShotTimer(TIM_HandleTypeDef* htim, uint32_t maxMs);
    bool start(uint32_t ms) override;
    bool stop() override;

private:
    TIM_HandleTypeDef* htim_;
    uint32_t maxMs_;
};