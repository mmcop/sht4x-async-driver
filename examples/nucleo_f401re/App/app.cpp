#include "app.h"
#include <cstdio>
#include <cstdlib>
#include <sht4x/sht4x.h>
#include "stm32_i2c.h"
#include "stm32_one_shot_timer.h"
#include "stm32_periodic_basic_timer.h"

namespace {
    I2C_HandleTypeDef* g_sht_i2c_h = nullptr;
    TIM_HandleTypeDef* g_sht_tim_h = nullptr;
    TIM_HandleTypeDef* g_periodic_tim_h = nullptr;
    UART_HandleTypeDef* g_uart_h = nullptr;

    Stm32I2c* g_i2c_bus = nullptr;
    sht4x::Sht4x* g_sht4x = nullptr;

    volatile bool g_tick = false;
    char measurementUartBuffer[48];

    constexpr uint32_t MIN_PERIOD_MS = 100;
    uint8_t ch;
    char lineBuf[16];
    volatile uint8_t lineLen = 0;
    volatile bool lineReady = false;

    void delayFn(uint32_t ms) {
        HAL_Delay(ms);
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
    g_uart_h = appPeripherals.uartHandle;

    g_i2c_bus = &i2c_bus;
    g_sht4x = &sensor;

    bool sensorReady = (sensor.begin() == sht4x::Status::OK);
    uint8_t errorCount = 0;

    if (!periodicTimer.start(1000)) {
        Error_Handler();
    }
    HAL_UART_Receive_IT(g_uart_h, &ch,1);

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

        sht4x::Measurements m{};
        if (sensor.isReady() && sensor.readMeasurements(m) == sht4x::Status::OK) {
            errorCount = 0;

            int len = snprintf(measurementUartBuffer, sizeof(measurementUartBuffer), "T=%d RH=%u (x0.01)\r\n", m.Temperature,
                     m.Humidity);
            if (len > 0 && static_cast<size_t>(len) < sizeof(measurementUartBuffer)) {
                HAL_UART_Transmit_IT(g_uart_h, reinterpret_cast<const uint8_t *>(measurementUartBuffer),
                                 len);
            }

        }

        if (lineReady) {
            lineBuf[lineLen] = '\0';
            uint32_t ms = strtoul(lineBuf, nullptr, 10);
            if (ms >= MIN_PERIOD_MS) periodicTimer.update(ms);
            lineLen = 0;
            lineReady = false;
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

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart != g_uart_h) return;

    if (ch == '\n' || ch == '\r') {
        lineReady = true;
    } else if (!lineReady && lineLen < sizeof(lineBuf) - 1) {
        lineBuf[lineLen] = static_cast<char>(ch);
        lineLen = lineLen + 1;
    }
    HAL_UART_Receive_IT(huart, &ch, 1);
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart) {
    if (huart == g_uart_h) {
        HAL_UART_Receive_IT(huart, &ch, 1);
    }
}
}