#include "stm32_periodic_basic_timer.h"

Stm32PeriodicBasicTimer::Stm32PeriodicBasicTimer(TIM_HandleTypeDef* htim, uint32_t ticksPerMs, uint32_t maxMs) :
htim_(htim), ticksPerMs_(ticksPerMs), maxMs_(maxMs) {}

bool Stm32PeriodicBasicTimer::start(uint32_t periodicMs) {
    if (htim_ == nullptr) return false;
    if (periodicMs == 0 || periodicMs > maxMs_) return false;

    HAL_TIM_Base_Stop_IT(htim_);
    __HAL_TIM_SET_AUTORELOAD(htim_, periodicMs * ticksPerMs_ - 1);
    __HAL_TIM_SET_COUNTER(htim_, 0);
    HAL_TIM_GenerateEvent(htim_, TIM_EVENTSOURCE_UPDATE);
    __HAL_TIM_CLEAR_FLAG(htim_, TIM_FLAG_UPDATE);

    return HAL_TIM_Base_Start_IT(htim_) == HAL_OK;
}

bool Stm32PeriodicBasicTimer::update(uint32_t uptPeriodicMs) {
    if (htim_ == nullptr) return false;
    if (uptPeriodicMs == 0 || uptPeriodicMs > maxMs_) return false;

    __HAL_TIM_SET_AUTORELOAD(htim_, uptPeriodicMs * ticksPerMs_ - 1);

    return __HAL_TIM_GET_AUTORELOAD(htim_) == uptPeriodicMs * ticksPerMs_ - 1;
}

bool Stm32PeriodicBasicTimer::stop() {
    if (htim_ == nullptr) return false;
    return HAL_TIM_Base_Stop_IT(htim_) == HAL_OK;
}
