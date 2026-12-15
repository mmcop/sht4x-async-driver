#pragma once
#include <cstdint>
#include <cstddef>

namespace periph {
    enum class I2cResults {Ok, Busy, Error, Timeout, Nack, BusStuck};

    struct I2cTransfer {
        const uint8_t* txData;
        size_t txDataLength;
        uint8_t* rxData;
        size_t rxDataLength;
    };

    class II2cBus {
    public:
        virtual I2cResults transfer(uint8_t addr, const I2cTransfer& t, uint32_t timeOut) = 0;
        virtual I2cResults startTransfer(uint8_t addr, const I2cTransfer& t) = 0;

    protected:
        ~II2cBus() = default;
    };
}
