#pragma once
#include <periph/i2c_bus.h>
#include <periph/one_shot_timer.h>
#include "sht4x_commands.h"
#include "sht4x_types.h"

namespace sht4x {
    using delayFn = void (&)(uint32_t);

    class Sht4x {
    public:
        Sht4x(periph::II2cBus& i2c_bus, periph::IOneShotTimer& asyncTimer, delayFn, uint8_t devAddr = DEFAULT_ADDRESS);

        Status begin();
        uint32_t serialNumber() const { return serialNumber_; }

        Status softReset();
        Status startMeasurement(MeasurePrecision precision = MeasurePrecision::HIGH);
        Status startHeater(HeaterMode mode);

        Status readMeasurements(Measurements& out);

        bool isBusy()   const;
        bool isReady()  const { return state_ == State::READY; }
        bool hasError() const { return state_ == State::ERROR; }
        ErrorCause lastError() const { return lastError_; }

        void onI2cComplete();
        void onI2cError(periph::I2cResults cause);
        void onTimerExpired();

    private:
        enum class State { NOT_INITIALIZED, INITIALIZING, IDLE, WRITING, WAITING, READING, READY, ERROR };

        periph::II2cBus& i2c_bus_;
        periph::IOneShotTimer& asyncTimer_;
        void (&delayFn_)(uint32_t);
        const uint8_t devAddr_;

        volatile State state_ = State::NOT_INITIALIZED;
        volatile ErrorCause lastError_ = ErrorCause::NONE;
        sSht4x_Commands active_cmd_ = sSht4x_Commands::SOFT_RESET;
        uint32_t serialNumber_ = 0;

        uint8_t cmdBuf_ = 0;
        uint8_t rxBuf_[6] = {};

        void fail(ErrorCause cause);
        Status startCommand(sSht4x_Commands command);
        periph::I2cResults sendStartCommand(sSht4x_Commands command);
        periph::I2cResults sendStartRead();
    };
}
