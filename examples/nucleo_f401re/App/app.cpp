#include "app.h"
#include <sht4x/sht4x.h>
#include "stm32_i2c.h"
#include "stm32_one_shot_timer.h"

namespace {
    I2C_HandleTypeDef* g_sht_i2c_h = nullptr;
    TIM_HandleTypeDef* g_sht_tim_h = nullptr;
    Stm32I2c* g_i2c_bus = nullptr;
    sht4x::Sht4x* g_sht4x = nullptr;
    Stm32OneShotTimer* g_oneShotTimer= nullptr;
    uint32_t sht4xSerialNumber = 0;
    void delayFn(uint32_t ms) {
        HAL_Delay(ms);
    }
}

void app_main(AppPeripheral_TypeDef appPeripherals) {
    static Stm32I2c i2c_bus(*appPeripherals.shtI2cHandle);
    // TIM10: 84 MHz / (8399 + 1) = 10 kHz -> 10 ticks per ms, 16-bit ARR -> max 6553 ms
    static Stm32OneShotTimer oneShotTimer(appPeripherals.oneShotTimerHandle, 10, 6553);
    static sht4x::Sht4x sensorSht45(i2c_bus, oneShotTimer, delayFn);

    if ( sensorSht45.begin() == sht4x::Status::OK) {
        g_i2c_bus = &i2c_bus;
        g_oneShotTimer = &oneShotTimer;
        g_sht4x = &sensorSht45;
        g_sht_i2c_h = appPeripherals.shtI2cHandle;
        g_sht_tim_h = appPeripherals.oneShotTimerHandle;

        sht4xSerialNumber = sensorSht45.serialNumber();
    }

    while (1) {
        // Bus recovery is the application's decision: the bus may be shared and recovery is blocking.
        if (g_sht4x != nullptr && sensorSht45.hasError() && sensorSht45.lastError() == sht4x::ErrorCause::I2C_BUS_STUCK) {
            // Re-init with the config already stored in the handle; HAL_I2C_Init also soft-resets the peripheral.
            HAL_I2C_DeInit(appPeripherals.shtI2cHandle);
            if (HAL_I2C_Init(appPeripherals.shtI2cHandle) == HAL_OK) {
                sensorSht45.softReset();
            }
        }
    }
}

extern "C" {
void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *hi2c) {
    if (hi2c == g_sht_i2c_h && g_sht4x != nullptr) {
        g_sht4x->onI2cComplete();
    }
}

void HAL_I2C_MasterRxCpltCallback(I2C_HandleTypeDef *hi2c) {
    if (hi2c == g_sht_i2c_h && g_sht4x != nullptr) {
        g_sht4x->onI2cComplete();
    }
}

void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c) {
    if (hi2c == g_sht_i2c_h && g_sht4x != nullptr && g_i2c_bus != nullptr) {
        g_sht4x->onI2cError(g_i2c_bus->lastError());
    }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    if (htim == g_sht_tim_h && g_sht4x != nullptr) {
        g_sht4x->onTimerExpired();
    }
}
}
