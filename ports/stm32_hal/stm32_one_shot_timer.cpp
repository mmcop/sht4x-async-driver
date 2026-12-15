#include "stm32_one_shot_timer.h"

Stm32OneShotTimer::Stm32OneShotTimer(TIM_HandleTypeDef* htim, uint32_t ticksPerMs, uint32_t maxMs)
    : htim_(htim), ticksPerMs_(ticksPerMs), maxMs_(maxMs) {}

bool Stm32OneShotTimer::start(uint32_t ms) {
    if (htim_ == nullptr) return false;
    if (ms == 0 || ms > maxMs_) return false;

    HAL_TIM_Base_Stop_IT(htim_);
    htim_->Instance->CR1 |= TIM_CR1_OPM;
    __HAL_TIM_SET_AUTORELOAD(htim_, ms * ticksPerMs_ - 1);
    __HAL_TIM_SET_COUNTER(htim_, 0);
    __HAL_TIM_CLEAR_FLAG(htim_, TIM_FLAG_UPDATE);

    return HAL_TIM_Base_Start_IT(htim_) == HAL_OK;
}

bool Stm32OneShotTimer::stop() {
    if (htim_ == nullptr) return false;
    return HAL_TIM_Base_Stop_IT(htim_) == HAL_OK;
}
