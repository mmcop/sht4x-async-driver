#pragma once
#include <cstdint>

namespace periph {
    class IPeriodicTimer {
    public:
        virtual bool start(uint32_t periodicMs) = 0;
        virtual bool update(uint32_t periodicMs) = 0;
        virtual bool stop() = 0;
    protected:
        ~IPeriodicTimer() = default;
    };
}