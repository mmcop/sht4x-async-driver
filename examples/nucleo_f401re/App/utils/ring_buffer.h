#pragma once
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>

template <uint32_t N>
class RingBuffer {
    static_assert(N > 0 && (N & (N - 1)) == 0, "N must be a power of two");

public:
    size_t push(const uint8_t* data, size_t len) {
        const uint32_t head = head_.load();
        const uint32_t tail = tail_.load();

        const uint32_t freeSpace  = N - (head - tail);
        const uint32_t n          = std::min(static_cast<uint32_t>(len), freeSpace);
        const uint32_t writePos   = head % N;
        const uint32_t firstChunk = std::min(n, N - writePos);

        memcpy(&buf_[writePos], data, firstChunk);
        memcpy(&buf_[0], data + firstChunk, n - firstChunk);

        head_.store(head + n);
        return n;
    }

    size_t pop(uint8_t* out, size_t maxLen) {
        const uint32_t head = head_.load();
        const uint32_t tail = tail_.load();

        const uint32_t available  = head - tail;
        const uint32_t n          = std::min(static_cast<uint32_t>(maxLen), available);
        const uint32_t readPos    = tail % N;
        const uint32_t firstChunk = std::min(n, N - readPos);

        memcpy(out, &buf_[readPos], firstChunk);
        memcpy(out + firstChunk, &buf_[0], n - firstChunk);

        tail_.store(tail + n);
        return n;
    }

    size_t peek(const uint8_t*& out) const {
        const uint32_t head = head_.load();
        const uint32_t tail = tail_.load();

        const uint32_t available  = head - tail;
        const uint32_t readPos    = tail % N;
        out = &buf_[readPos];
        return std::min(available, (N - readPos));
    }

    void consume(size_t len) {
        const uint32_t head = head_.load();
        const uint32_t tail = tail_.load();

        const uint32_t n = std::min(static_cast<uint32_t>(len), head - tail);

        tail_.store(tail + n);
    }

private:
    uint8_t buf_[N]{};
    std::atomic<uint32_t> head_{0};
    std::atomic<uint32_t> tail_{0};
};
