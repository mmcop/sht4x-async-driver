#pragma once
#include <periph/i2c_bus.h>
#include "stm32f4xx_hal.h"

class Stm32I2c : public periph::II2cBus {
    public:
    Stm32I2c(I2C_HandleTypeDef& h);

    periph::I2cResults transfer(uint8_t addr, const periph::I2cTransfer& t, uint32_t timeOut) override;
    periph::I2cResults startTransfer(uint8_t addr, const periph::I2cTransfer& t) override;
private:
    I2C_HandleTypeDef& h_;
};
