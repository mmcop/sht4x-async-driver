#pragma once
#include <cstdint>
#include "sht4x_commands.h"

namespace sht4x {
    enum class MeasurePrecision : uint8_t {
        HIGH   = toByte(sSht4x_Commands::MEASURE_T_RH_HIGH_PRECISION),
        MEDIUM = toByte(sSht4x_Commands::MEASURE_T_RH_MEDIUM_PRECISION),
        LOW    = toByte(sSht4x_Commands::MEASURE_T_RH_LOWEST_PRECISION)
    };

    enum class HeaterMode : uint8_t {
        POWER_200_mW_1_S   = toByte(sSht4x_Commands::ACTIVATE_HEATER_200_mW_1_SN),
        POWER_200_mW_0_1_S = toByte(sSht4x_Commands::ACTIVATE_HEATER_200_mW_0_1_SN),
        POWER_110_mW_1_S   = toByte(sSht4x_Commands::ACTIVATE_HEATER_110_mW_1_SN),
        POWER_110_mW_0_1_S = toByte(sSht4x_Commands::ACTIVATE_HEATER_110_mW_0_1_SN),
        POWER_20_mW_1_S    = toByte(sSht4x_Commands::ACTIVATE_HEATER_20_mW_1_SN),
        POWER_20_mW_0_1_S  = toByte(sSht4x_Commands::ACTIVATE_HEATER_20_mW_0_1_SN)
    };

    enum class Status {
        OK,
        BUSY,
        NOT_READY,
        NOT_INITIALIZED,
        CRC_ERROR,
        COMMUNICATION_ERROR
    };

    enum class ErrorCause {
        NONE,
        I2C_NACK,
        I2C_ERROR,
        I2C_TIMEOUT,
        I2C_BUS_STUCK,
        TIMER,
        CRC_MISMATCH
    };

    struct Measurements {
        int16_t  Temperature;
        uint16_t Humidity;
    };
}
