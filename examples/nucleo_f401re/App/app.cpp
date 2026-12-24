#include "app.h"
#include <cstdio>
#include <sht4x/sht4x.h>
#include "stm32_i2c.h"
#include "stm32_one_shot_timer.h"
#include "stm32_periodic_basic_timer.h"

namespace {
    I2C_HandleTypeDef* g_sht_i2c_h = nullptr;
    TIM_HandleTypeDef* g_sht_tim_h = nullptr;
    TIM_HandleTypeDef* g_periodic_tim_h = nullptr;

    Stm32I2c* g_i2c_bus = nullptr;
    sht4x::Sht4x* g_sht4x = nullptr;

    volatile bool g_tick = false;
    sht4x::Measurements g_latest = {};

    void delayFn(uint32_t ms) {
        HAL_Delay(ms);
    }


    void swoPrint(const char* s) {
        while (*s) ITM_SendChar(*s++);
    }

    // Re-initializes the I2C peripheral if the last failure was a stuck bus.
    bool recoverBusIfStuck(const sht4x::Sht4x& sensor) {
        if (sensor.lastError() != sht4x::Status::I2C_BUS_STUCK) return false;
        HAL_I2C_DeInit(g_sht_i2c_h);
        HAL_I2C_Init(g_sht_i2c_h);
        return true;
    }
}

void app_main(AppPeripheral_TypeDef appPeripherals) {
    static Stm32I2c i2c_bus(*appPeripherals.shtI2cHandle);
    // TIM10: 84 MHz / (8399 + 1) = 10 kHz -> 10 ticks per ms, 16-bit ARR -> max 6553 ms
    static Stm32OneShotTimer oneShotTimer(appPeripherals.oneShotTimerHandle, 10, 6553);
    // TIM3: 84 MHz / (8399 + 1) = 10 kHz -> 10 ticks per ms, 16-bit ARR -> max 6553 ms
    static Stm32PeriodicBasicTimer periodicTimer(appPeripherals.periodicTimerHandle, 10, 6553);

    static sht4x::Sht4x sensor(i2c_bus, oneShotTimer, delayFn);

    g_sht_i2c_h = appPeripherals.shtI2cHandle;
    g_sht_tim_h = appPeripherals.oneShotTimerHandle;
    g_periodic_tim_h = appPeripherals.periodicTimerHandle;
    g_i2c_bus = &i2c_bus;
    g_sht4x = &sensor;

    bool sensorReady = (sensor.begin() == sht4x::Status::OK);
    uint8_t errorCount = 0;

    if (!periodicTimer.start(1000)) {
        Error_Handler();
    }

    while (1) {
        if (g_tick) {
            g_tick = false;

            if (!sensorReady) {
                sensorReady = (sensor.begin() == sht4x::Status::OK);
                recoverBusIfStuck(sensor);
            } else if (sensor.hasError()) {
                errorCount++;
                bool busStuck = recoverBusIfStuck(sensor);

                if (errorCount >= 5) {
                    errorCount = 0;
                    sensorReady = (sensor.begin() == sht4x::Status::OK);
                } else if (busStuck || errorCount == 3) {
                    sensor.softReset();
                } else {
                    sensor.startMeasurement();
                }
            } else if (!sensor.isBusy()) {
                sensor.startMeasurement();
            }
        }

        sht4x::Measurements m;
        if (sensor.isReady() && sensor.readMeasurements(m) == sht4x::Status::OK) {
            g_latest = m;
            errorCount = 0;

            char buf[48];
            snprintf(buf, sizeof(buf), "T=%d RH=%u (x0.01)\r\n", m.Temperature, m.Humidity);
            swoPrint(buf);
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
    else if (htim == g_periodic_tim_h) {
        g_tick = true;
    }
}
}