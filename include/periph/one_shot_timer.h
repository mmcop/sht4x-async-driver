#pragma once
#include <cstdint>

namespace periph {
    class IOneShotTimer {
    public:
        virtual bool start(uint32_t ms) = 0;
        virtual bool stop() = 0;

    protected:
        ~IOneShotTimer() = default;
    };
}
