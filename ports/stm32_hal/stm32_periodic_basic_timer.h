#pragma once
#include <periph/periodic_timer.h>
#include "stm32f4xx_hal.h"

class Stm32PeriodicBasicTimer final : public periph::IPeriodicTimer {
    public:
        // ticksPerMs: timer counter ticks per millisecond (timer_clk / (PSC + 1) / 1000).
        // maxMs: upper limit accepted by start(); must satisfy maxMs * ticksPerMs <= ARR max (0xFFFF for 16-bit timers).
        Stm32PeriodicBasicTimer(TIM_HandleTypeDef* htim, uint32_t ticksPerMs, uint32_t maxMs);
        ~Stm32PeriodicBasicTimer(){stop();}

        bool start(uint32_t periodicMs) override;
        bool update(uint32_t uptPeriodicMs) override;
        bool stop() override;

private:
    TIM_HandleTypeDef* htim_;
    uint32_t ticksPerMs_;
    uint32_t maxMs_;
};