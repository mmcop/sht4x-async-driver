#pragma once
#include <cstdint>

namespace sht4x {
    constexpr uint8_t DEFAULT_ADDRESS = 0x44;

    enum class sSht4x_Commands : uint8_t {
        MEASURE_T_RH_HIGH_PRECISION = 0xFD,
        MEASURE_T_RH_MEDIUM_PRECISION = 0xF6,
        MEASURE_T_RH_LOWEST_PRECISION = 0xE0,

        READ_SERIAL_NUMBER = 0x89,
        SOFT_RESET = 0x94,

        ACTIVATE_HEATER_200_mW_1_SN = 0x39,
        ACTIVATE_HEATER_200_mW_0_1_SN = 0x32,
        ACTIVATE_HEATER_110_mW_1_SN = 0x2F,
        ACTIVATE_HEATER_110_mW_0_1_SN = 0x24,
        ACTIVATE_HEATER_20_mW_1_SN = 0x1E,
        ACTIVATE_HEATER_20_mW_0_1_SN = 0x15
    };

    constexpr uint8_t toByte(sSht4x_Commands command) {
        return static_cast<uint8_t>(command);
    }
}
