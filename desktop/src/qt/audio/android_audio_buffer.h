#pragma once

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <span>

// The producer never posts PCM to an event queue. The audio thread consumes
// this bounded buffer directly, so an output stall cannot retain old clicks.
class AndroidAudioBuffer
{
public:
    using Clock = std::chrono::steady_clock;
    static constexpr int SampleRate = 32000;
    static constexpr int MaxQueueMs = 60;
    static constexpr size_t Capacity = SampleRate * MaxQueueMs / 1000;

    struct Statistics
    {
        size_t queued = 0;
        uint64_t dropped = 0;
        uint64_t silence = 0;
        uint64_t played = 0;
    };

    void Push(std::span<const int16_t> samples, Clock::time_point now = Clock::now())
    {
        std::scoped_lock lock(mutex);
        DiscardExpired(now);
        if (samples.size() > Capacity)
        {
            dropped += samples.size() - Capacity;
            samples = samples.last(Capacity);
        }
        const size_t overflow = size + samples.size() > Capacity
            ? size + samples.size() - Capacity : 0;
        head = (head + overflow) % Capacity;
        size -= overflow;
        dropped += overflow;

        for (const int16_t sample : samples)
        {
            const size_t tail = (head + size) % Capacity;
            pcm[tail] = sample;
            timestamps[tail] = now;
            ++size;
        }
    }

    void Read(char* output, size_t frames, Clock::time_point now = Clock::now())
    {
        std::scoped_lock lock(mutex);
        DiscardExpired(now);
        const size_t available = std::min(frames, size);
        const size_t first = std::min(available, Capacity - head);
        std::memcpy(output, pcm.data() + head, first * sizeof(int16_t));
        std::memcpy(output + first * sizeof(int16_t), pcm.data(),
                    (available - first) * sizeof(int16_t));
        // Silence exists only in this device read, never in the waiting queue.
        std::memset(output + available * sizeof(int16_t), 0,
                    (frames - available) * sizeof(int16_t));
        head = (head + available) % Capacity;
        size -= available;
        played += available;
        silence += frames - available;
    }

    Statistics GetStatistics() const
    {
        std::scoped_lock lock(mutex);
        return {size, dropped, silence, played};
    }

    void Clear()
    {
        std::scoped_lock lock(mutex);
        head = 0;
        size = 0;
    }

private:
    void DiscardExpired(Clock::time_point now)
    {
        while (size && now - timestamps[head] > std::chrono::milliseconds(MaxQueueMs))
        {
            head = (head + 1) % Capacity;
            --size;
            ++dropped;
        }
    }

    mutable std::mutex mutex;
    std::array<int16_t, Capacity> pcm = {};
    std::array<Clock::time_point, Capacity> timestamps = {};
    size_t head = 0;
    size_t size = 0;
    uint64_t dropped = 0;
    uint64_t silence = 0;
    uint64_t played = 0;
};
