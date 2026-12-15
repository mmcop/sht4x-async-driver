#include "stm32_i2c.h"

using periph::I2cResults;
using periph::I2cTransfer;

namespace {
    constexpr uint16_t shiftAddr(uint8_t addr) { return static_cast<uint16_t>(addr << 1);}
    constexpr uint16_t dataLen(size_t len) { return static_cast<uint16_t>(len); }

    I2cResults fromErrorCode(uint32_t errorCode) {
        if (errorCode & HAL_I2C_ERROR_AF)      return I2cResults::Nack;
        if (errorCode & HAL_I2C_ERROR_TIMEOUT) return I2cResults::Timeout;
        return I2cResults::Error;
    }
}

Stm32I2c::Stm32I2c(I2C_HandleTypeDef& h) : h_(h) {}

// HAL waits ~25 ms for the BUSY flag before any transfer; if it never clears it returns
// HAL_BUSY with ERROR_TIMEOUT set. That means the bus is stuck, not just in use.
I2cResults Stm32I2c::map(HAL_StatusTypeDef status) const {
    switch (status) {
        case HAL_OK:      return I2cResults::Ok;
        case HAL_BUSY:    return (h_.ErrorCode & HAL_I2C_ERROR_TIMEOUT) ? I2cResults::BusStuck : I2cResults::Busy;
        case HAL_TIMEOUT: return I2cResults::Timeout;
        default:          return fromErrorCode(h_.ErrorCode);
    }
}

I2cResults Stm32I2c::lastError() const {
    return fromErrorCode(h_.ErrorCode);
}

I2cResults Stm32I2c::transfer(uint8_t addr, const I2cTransfer &t, uint32_t timeOut) {
    if (t.txDataLength == 0) {
        return map(HAL_I2C_Master_Receive(&h_, shiftAddr(addr), t.rxData, dataLen(t.rxDataLength), timeOut));
    }
    if (t.rxDataLength == 0) {
        return map(HAL_I2C_Master_Transmit(&h_, shiftAddr(addr), const_cast<uint8_t*>(t.txData), dataLen(t.txDataLength), timeOut));
    }
    if (t.txDataLength == 1) {
        return map(HAL_I2C_Mem_Read(&h_, shiftAddr(addr), t.txData[0],
            I2C_MEMADD_SIZE_8BIT, t.rxData, dataLen(t.rxDataLength), timeOut));
    }
    if (t.txDataLength == 2) {
        return map(HAL_I2C_Mem_Read(&h_, shiftAddr(addr), (t.txData[0] << 8) | t.txData[1],
            I2C_MEMADD_SIZE_16BIT, t.rxData, dataLen(t.rxDataLength), timeOut));
    }
    return I2cResults::Error;
}

I2cResults Stm32I2c::startTransfer(uint8_t addr, const I2cTransfer &t) {
    if (t.txDataLength == 0) {
        return map(HAL_I2C_Master_Receive_IT(&h_, shiftAddr(addr), t.rxData, dataLen(t.rxDataLength)));
    }
    if (t.rxDataLength == 0) {
        return map(HAL_I2C_Master_Transmit_IT(&h_, shiftAddr(addr), const_cast<uint8_t*>(t.txData), dataLen(t.txDataLength)));
    }
    if (t.txDataLength == 1) {
        return map(HAL_I2C_Mem_Read_IT(&h_, shiftAddr(addr), t.txData[0],
            I2C_MEMADD_SIZE_8BIT, t.rxData, dataLen(t.rxDataLength)));
    }
    if (t.txDataLength == 2) {
        return map(HAL_I2C_Mem_Read_IT(&h_, shiftAddr(addr), (t.txData[0] << 8) | t.txData[1],
            I2C_MEMADD_SIZE_16BIT, t.rxData, dataLen(t.rxDataLength)));
    }
    return I2cResults::Error;
}
