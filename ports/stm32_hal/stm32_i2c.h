#pragma once
#include <periph/i2c_bus.h>
#include "stm32f4xx_hal.h"

class Stm32I2c final : public periph::II2cBus {
    public:
    Stm32I2c(I2C_HandleTypeDef& h);

    periph::I2cResults transfer(uint8_t addr, const periph::I2cTransfer& t, uint32_t timeOut) override;
    periph::I2cResults startTransfer(uint8_t addr, const periph::I2cTransfer& t) override;

    // Cause of the last failed async transfer; call from HAL_I2C_ErrorCallback.
    periph::I2cResults lastError() const;

private:
    periph::I2cResults map(HAL_StatusTypeDef status) const;

    I2C_HandleTypeDef& h_;
};
