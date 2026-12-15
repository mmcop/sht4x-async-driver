#include <sht4x/sht4x.h>

using periph::I2cResults;
using periph::I2cTransfer;
using periph::II2cBus;
using periph::IOneShotTimer;

namespace sht4x {
    namespace {
        constexpr uint32_t I2C_BLOCKING_TIMEOUT_MS = 100;

        constexpr uint32_t POWER_UP_MS       = 1;
        constexpr uint32_t SOFT_RESET_MS     = 1;
        constexpr uint32_t SERIAL_NUMBER_MS  = 10;
        constexpr uint32_t MEAS_HIGH_MS      = 10;
        constexpr uint32_t MEAS_MEDIUM_MS    = 5;
        constexpr uint32_t MEAS_LOW_MS       = 2;
        constexpr uint32_t HEATER_1_S_MS     = 1100;
        constexpr uint32_t HEATER_0_1_S_MS   = 110;

        uint8_t computeCrc(const uint8_t* data, size_t len) {
            uint8_t crc = 0xFF;

            for (size_t i = 0; i < len; i++) {
                crc ^= data[i];
                for (uint8_t bit = 8; bit > 0; --bit) {
                    if (crc & 0x80) {
                        crc = (crc << 1) ^ 0x31;
                    } else {
                        crc = crc << 1;
                    }
                }
            }
            return crc;
        }

        int16_t convertTemperature(uint16_t raw) {
            return static_cast<int16_t>((17500 * static_cast<int32_t>(raw)) / 65535 - 4500);
        }

        uint16_t convertHumidity(uint16_t raw) {
            int32_t rh = (12500 * static_cast<int32_t>(raw)) / 65535 - 600;
            if (rh < 0) rh = 0;
            if (rh > 10000) rh = 10000;
            return static_cast<uint16_t>(rh);
        }

        uint32_t waitTimeMs(sSht4x_Commands cmd) {
            switch (cmd) {
                case sSht4x_Commands::SOFT_RESET:                    return SOFT_RESET_MS;
                case sSht4x_Commands::READ_SERIAL_NUMBER:            return SERIAL_NUMBER_MS;
                case sSht4x_Commands::MEASURE_T_RH_HIGH_PRECISION:   return MEAS_HIGH_MS;
                case sSht4x_Commands::MEASURE_T_RH_MEDIUM_PRECISION: return MEAS_MEDIUM_MS;
                case sSht4x_Commands::MEASURE_T_RH_LOWEST_PRECISION: return MEAS_LOW_MS;
                case sSht4x_Commands::ACTIVATE_HEATER_200_mW_1_SN:
                case sSht4x_Commands::ACTIVATE_HEATER_110_mW_1_SN:
                case sSht4x_Commands::ACTIVATE_HEATER_20_mW_1_SN:    return HEATER_1_S_MS;
                case sSht4x_Commands::ACTIVATE_HEATER_200_mW_0_1_SN:
                case sSht4x_Commands::ACTIVATE_HEATER_110_mW_0_1_SN:
                case sSht4x_Commands::ACTIVATE_HEATER_20_mW_0_1_SN:  return HEATER_0_1_S_MS;
            }
            return MEAS_HIGH_MS;
        }

        ErrorCause toCause(I2cResults r) {
            switch (r) {
                case I2cResults::Nack:     return ErrorCause::I2C_NACK;
                case I2cResults::Timeout:  return ErrorCause::I2C_TIMEOUT;
                case I2cResults::BusStuck: return ErrorCause::I2C_BUS_STUCK;
                default:                   return ErrorCause::I2C_ERROR;
            }
        }
    }

    Sht4x::Sht4x(II2cBus& i2c_bus, IOneShotTimer& asyncTimer, void (&delayFn)(uint32_t), uint8_t devAddr) : i2c_bus_(i2c_bus),
    asyncTimer_(asyncTimer), delayFn_(delayFn), devAddr_(devAddr) {}

    Status Sht4x::begin() {
        state_ = State::INITIALIZING;
        delayFn_(POWER_UP_MS);

        uint8_t cmd = toByte(sSht4x_Commands::SOFT_RESET);
        I2cResults r = i2c_bus_.transfer(devAddr_, I2cTransfer {&cmd, 1, nullptr, 0}, I2C_BLOCKING_TIMEOUT_MS);
        if (r != I2cResults::Ok) {
            fail(toCause(r));
            return Status::COMMUNICATION_ERROR;
        }
        delayFn_(SOFT_RESET_MS);

        cmd = toByte(sSht4x_Commands::READ_SERIAL_NUMBER);
        r = i2c_bus_.transfer(devAddr_, I2cTransfer {&cmd, 1, nullptr, 0}, I2C_BLOCKING_TIMEOUT_MS);
        if (r != I2cResults::Ok) {
            fail(toCause(r));
            return Status::COMMUNICATION_ERROR;
        }
        delayFn_(SERIAL_NUMBER_MS);

        uint8_t rx[6];
        r = i2c_bus_.transfer(devAddr_, I2cTransfer {nullptr, 0, rx, 6}, I2C_BLOCKING_TIMEOUT_MS);
        if (r != I2cResults::Ok) {
            fail(toCause(r));
            return Status::COMMUNICATION_ERROR;
        }
        if (rx[2] != computeCrc(&rx[0], 2) || rx[5] != computeCrc(&rx[3], 2)) {
            fail(ErrorCause::CRC_MISMATCH);
            return Status::CRC_ERROR;
        }

        serialNumber_ = (static_cast<uint32_t>(rx[0]) << 24) | (static_cast<uint32_t>(rx[1]) << 16) | (rx[3] << 8) | rx[4];
        lastError_ = ErrorCause::NONE;
        state_ = State::IDLE;
        return Status::OK;
    }

    Status Sht4x::softReset() {
        return startCommand(sSht4x_Commands::SOFT_RESET);
    }

    Status Sht4x::startMeasurement(MeasurePrecision precision) {
        return startCommand(static_cast<sSht4x_Commands>(precision));
    }

    Status Sht4x::startHeater(HeaterMode mode) {
        return startCommand(static_cast<sSht4x_Commands>(mode));
    }

    Status Sht4x::readMeasurements(Measurements& out) {
        if (state_ != State::READY) return Status::NOT_READY;

        if (rxBuf_[2] != computeCrc(&rxBuf_[0], 2) || rxBuf_[5] != computeCrc(&rxBuf_[3], 2)) {
            lastError_ = ErrorCause::CRC_MISMATCH;
            state_ = State::IDLE;
            return Status::CRC_ERROR;
        }

        out.Temperature = convertTemperature(static_cast<uint16_t>((rxBuf_[0] << 8) | rxBuf_[1]));
        out.Humidity    = convertHumidity(static_cast<uint16_t>((rxBuf_[3] << 8) | rxBuf_[4]));
        state_ = State::IDLE;
        return Status::OK;
    }

    bool Sht4x::isBusy() const {
        State s = state_;
        return s == State::WRITING || s == State::WAITING || s == State::READING || s == State::INITIALIZING;
    }

    Status Sht4x::startCommand(sSht4x_Commands command) {
        State s = state_;
        if (s == State::NOT_INITIALIZED) return Status::NOT_INITIALIZED;
        if (s != State::IDLE && s != State::READY && s != State::ERROR) return Status::BUSY;

        active_cmd_ = command;
        state_ = State::WRITING;

        I2cResults r = sendStartCommand(command);
        switch (r) {
            case I2cResults::Ok:
                lastError_ = ErrorCause::NONE;
                return Status::OK;
            case I2cResults::Busy:
                state_ = s;
                return Status::BUSY;
            default:
                fail(toCause(r));
                return Status::COMMUNICATION_ERROR;
        }
    }

    void Sht4x::fail(ErrorCause cause) {
        lastError_ = cause;
        state_ = State::ERROR;
    }

    I2cResults Sht4x::sendStartCommand(sSht4x_Commands command) {
        cmdBuf_ = toByte(command);
        I2cTransfer t = {&cmdBuf_, 1, nullptr, 0};
        return i2c_bus_.startTransfer(devAddr_, t);
    }

    I2cResults Sht4x::sendStartRead() {
        I2cTransfer t = {nullptr, 0, rxBuf_, sizeof(rxBuf_)};
        return i2c_bus_.startTransfer(devAddr_, t);
    }

    void Sht4x::onI2cComplete() {
        switch (state_) {
            case State::WRITING:
                if (asyncTimer_.start(waitTimeMs(active_cmd_))) {
                    state_ = State::WAITING;
                } else {
                    fail(ErrorCause::TIMER);
                }
                break;

            case State::READING:
                state_ = State::READY;
                break;

            default:
                break;
        }
    }

    void Sht4x::onI2cError(I2cResults cause) {
        if (state_ == State::WRITING || state_ == State::READING) {
            fail(toCause(cause));
        }
    }

    void Sht4x::onTimerExpired() {
        if (state_ != State::WAITING) return;

        if (active_cmd_ == sSht4x_Commands::SOFT_RESET) {
            state_ = State::IDLE;
            return;
        }

        state_ = State::READING;
        I2cResults r = sendStartRead();
        if (r != I2cResults::Ok) {
            fail(toCause(r));
        }
    }
}
