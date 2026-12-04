#include "desktop/src/qt/audio/android_audio_buffer.h"

#include <atomic>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>

using namespace std::chrono_literals;
using Clock = AndroidAudioBuffer::Clock;

void Check(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

std::vector<int16_t> Read(AndroidAudioBuffer& buffer, size_t frames, Clock::time_point now)
{
    std::vector<int16_t> output(frames, -1);
    buffer.Read(reinterpret_cast<char*>(output.data()), frames, now);
    return output;
}

int main()
{
    const Clock::time_point start{};
    {
        AndroidAudioBuffer buffer;
        const std::vector<int16_t> tone(320, 1234);
        buffer.Push(tone, start);
        const auto output = Read(buffer, 640, start + 10ms);
        Check(std::all_of(output.begin(), output.begin() + 320,
                          [](auto frame) { return frame == 1234; }), "Tone was shortened");
        Check(std::all_of(output.begin() + 320, output.end(),
                          [](auto frame) { return frame == 0; }), "Underrun was not silent");
        Check(buffer.GetStatistics().queued == 0, "Silence entered the waiting queue");
        buffer.Push(tone, start + 20ms);
        Check(Read(buffer, 320, start + 20ms) == tone, "Silence delayed the next click");
    }
    {
        AndroidAudioBuffer buffer;
        const std::vector<int16_t> old_tone(320, 1);
        const std::vector<int16_t> new_tone(320, 2);
        buffer.Push(old_tone, start);
        buffer.Push(new_tone, start + 500ms);
        Check(Read(buffer, 320, start + 500ms) == new_tone, "Old sound survived a stall");
        Check(buffer.GetStatistics().dropped == 320, "Stale samples were not accounted for");
        buffer.Push(new_tone, start + 510ms);
        const auto output = Read(buffer, 320, start + 1s);
        Check(std::all_of(output.begin(), output.end(), [](auto frame) { return frame == 0; }),
              "Consumer played expired sound");
    }
    {
        AndroidAudioBuffer buffer;
        std::vector<int16_t> burst(10000);
        for (size_t i = 0; i < burst.size(); ++i)
            burst[i] = static_cast<int16_t>(i);
        buffer.Push(burst, start);
        Check(buffer.GetStatistics().queued == AndroidAudioBuffer::Capacity, "Queue exceeded its bound");
        const auto output = Read(buffer, AndroidAudioBuffer::Capacity, start);
        Check(std::equal(output.begin(), output.end(), burst.end() - output.size()),
              "Overload did not retain the most recent audio");
    }
    {
        AndroidAudioBuffer buffer;
        const std::vector<int16_t> tone(320, 3456);
        for (int tick = 0; tick < 30000; ++tick) {
            const auto now = start + tick * 10ms;
            buffer.Push(tone, now);
            Check(Read(buffer, 320, now) == tone, "Normal playback lost tone samples");
        }
        const auto stats = buffer.GetStatistics();
        Check(stats.dropped == 0 && stats.silence == 0, "Normal playback created glitches");
    }
    {
        AndroidAudioBuffer buffer;
        const std::vector<int16_t> tone(320, 1);
        for (int tick = 0; tick < 30000; ++tick) {
            const auto now = start + tick * 10ms;
            buffer.Push(tone, now);
            if (tick % 50 == 0)
                buffer.Push(tone, now);
            Read(buffer, 320, now);
            Check(buffer.GetStatistics().queued <= AndroidAudioBuffer::Capacity,
                  "Clock drift accumulated a growing delay");
        }
        Check(buffer.GetStatistics().dropped > 0, "Drift recovery was not exercised");
    }
    {
        AndroidAudioBuffer buffer;
        const std::vector<int16_t> tone(320, 99);
        std::atomic<bool> done = false;
        std::thread producer([&] {
            for (int i = 0; i < 10000; ++i)
                buffer.Push(tone);
            done = true;
        });
        do {
            Read(buffer, 640, Clock::now());
        } while (!done);
        producer.join();
        Check(buffer.GetStatistics().queued <= AndroidAudioBuffer::Capacity, "Concurrent queue overflow");
        buffer.Clear();
        Check(buffer.GetStatistics().queued == 0, "Shutdown did not empty audio");
    }
    std::cout << "PASS: FIFO, silence, expiry, overflow, wraparound, five-minute playback, drift, concurrency\n";
}
