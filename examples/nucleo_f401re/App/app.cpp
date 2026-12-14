#include "app.h"
#include <sht4x/sht4x.h>
#include "stm32_i2c.h"
#include "stm32_one_shot_timer.h"

namespace {
    I2C_HandleTypeDef* g_sht_i2c_h = nullptr;
    sht4x::Sht4x* g_sht4x = nullptr;
    Stm32OneShotTimer* g_oneShotTimer= nullptr;
    void delayFn(uint32_t ms) {
        HAL_Delay(ms);
    }
}

void app_main(AppPeripheral_TypeDef appPeripherals) {
    static Stm32I2c i2c_bus(*appPeripherals.shtI2cHandle);
    static Stm32OneShotTimer oneShotTimer(appPeripherals.oneShotTimerHandle, 0xFFFF);
    static sht4x::Sht4x sensorSht45(i2c_bus, oneShotTimer, delayFn);

    g_sht_i2c_h = appPeripherals.shtI2cHandle;
    g_oneShotTimer = &oneShotTimer;
    g_sht4x = &sensorSht45;
    while (1) {

    }
}
