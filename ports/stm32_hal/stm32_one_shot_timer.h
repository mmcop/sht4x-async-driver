#pragma once
#include "stm32f4xx_hal.h"
#include <periph/one_shot_timer.h>

class Stm32OneShotTimer final : public periph::IOneShotTimer {
public:
    // ticksPerMs: timer counter ticks per millisecond (timer_clk / (PSC + 1) / 1000).
    // maxMs: upper limit accepted by start(); must satisfy maxMs * ticksPerMs <= ARR max (0xFFFF for 16-bit timers).
    Stm32OneShotTimer(TIM_HandleTypeDef* htim, uint32_t ticksPerMs, uint32_t maxMs);
    ~Stm32OneShotTimer(){stop();}

    bool start(uint32_t ms) override;
    bool stop() override;

private:
    TIM_HandleTypeDef* htim_;
    uint32_t ticksPerMs_;
    uint32_t maxMs_;
};
