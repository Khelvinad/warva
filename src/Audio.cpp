#include "Audio.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#endif

namespace warva {
struct Audio::Output {
#ifdef _WIN32
    static constexpr int rate = 22050;
    static constexpr int frames = 768;
    static constexpr float tau = 6.2831853f;
    struct Buffer {
        WAVEHDR header{};
        std::array<std::int16_t, frames> samples{};
        bool prepared = false;
        bool queued = false;
    };
    HWAVEOUT device{};
    std::array<Buffer, 3> buffers{};
    unsigned noiseState = 0xB710Au;
    float low = 0, high = 0, motorPhase = 0;
    float rainGain = 0, motorGain = 0, stoveGain = 0, master = 0;
    int clean = 0, paid = 0, ready = 0;
    int clink = 0, receipt = 0, bell = 0, notice = 0;
    bool positiveNotice = false;
    bool paused = false;

    Output() {
        WAVEFORMATEX format{WAVE_FORMAT_PCM, 1, rate, rate * 2, 2, 16, 0};
        if (waveOutOpen(&device, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
            device = nullptr;
            return;
        }
        for (auto& buffer : buffers) {
            buffer.header.lpData = reinterpret_cast<LPSTR>(buffer.samples.data());
            buffer.header.dwBufferLength = static_cast<DWORD>(sizeof(buffer.samples));
            buffer.prepared = waveOutPrepareHeader(device, &buffer.header, sizeof(WAVEHDR)) == MMSYSERR_NOERROR;
        }
    }
    ~Output() {
        if (!device) return;
        waveOutReset(device);
        for (auto& buffer : buffers)
            if (buffer.prepared) waveOutUnprepareHeader(device, &buffer.header, sizeof(WAVEHDR));
        waveOutClose(device);
    }
    float random() {
        noiseState = noiseState * 1664525u + 1013904223u;
        return static_cast<float>(noiseState >> 16) / 32768.f - 1.f;
    }
    void update(bool rain, bool traffic, bool stove, int cleaned, int settled, int ordersReady, int volume) {
        if (!device || paused) return;
        if (cleaned > clean) clink = rate / 3;
        if (settled > paid) receipt = rate / 6;
        if (ordersReady > ready) bell = rate / 4;
        clean = cleaned; paid = settled; ready = ordersReady;
        const float level = static_cast<float>(std::clamp(volume, 0, 100)) / 100.f;
        for (auto& buffer : buffers) {
            if (!buffer.prepared || (buffer.queued && !(buffer.header.dwFlags & WHDR_DONE))) continue;
            for (auto& sample : buffer.samples) {
                rainGain += ((rain ? .29f : 0.f) - rainGain) * .0009f;
                motorGain += ((traffic ? .12f : 0.f) - motorGain) * .0006f;
                stoveGain += ((stove ? .15f : 0.f) - stoveGain) * .0014f;
                master += (level - master) * .004f;
                const float white = random();
                low += (white - low) * .055f;
                const float hiss = white - high;
                high += hiss * .34f;
                motorPhase = std::fmod(motorPhase + tau * (67.f + motorGain * 130.f) / rate, tau);
                float mixed = rainGain * (low + .33f * hiss) +
                              motorGain * (.65f * std::sin(motorPhase) +
                                           .22f * std::sin(motorPhase * 3.f) + .32f * low) +
                              stoveGain * (.45f * hiss + .35f * low);
                if (clink > 0) {
                    const float t = (rate / 3 - clink--) / static_cast<float>(rate);
                    mixed += .23f * std::exp(-t * 23.f) * (std::sin(tau * 1750.f * t) + .42f * std::sin(tau * 2360.f * t));
                }
                if (receipt > 0) {
                    const float t = (rate / 6 - receipt--) / static_cast<float>(rate);
                    mixed += .13f * std::exp(-t * 20.f) * std::sin(tau * 1070.f * t);
                }
                if (bell > 0) {
                    const float t = (rate / 4 - bell--) / static_cast<float>(rate);
                    mixed += .13f * std::exp(-t * 14.f) * std::sin(tau * 1320.f * t);
                }
                if (notice > 0) {
                    const float t = (rate / 4 - notice--) / static_cast<float>(rate);
                    const float first = positiveNotice ? 660.f : 400.f;
                    const float second = positiveNotice ? 880.f : 300.f;
                    const float phase = first * std::min(t, .085f) + second * std::max(t - .085f, 0.f);
                    mixed += .15f * std::exp(-t * 10.f) * std::sin(tau * phase);
                }
                sample = static_cast<std::int16_t>(std::clamp(master * mixed, -1.f, 1.f) * 32767.f);
            }
            buffer.queued = waveOutWrite(device, &buffer.header, sizeof(WAVEHDR)) == MMSYSERR_NOERROR;
        }
    }
    void notify(bool positive) {
        if (paused) return;
        positiveNotice = positive;
        notice = rate / 4;
    }
    void pause(bool shouldPause) {
        if (!device || paused == shouldPause) return;
        paused = shouldPause;
        if (paused) waveOutPause(device);
        else waveOutRestart(device);
    }
#else
    void update(bool, bool, bool, int, int, int, int) {}
    void notify(bool) {}
    void pause(bool) {}
#endif
};

Audio::Audio() : output_(std::make_unique<Output>()) {}
Audio::~Audio() = default;
void Audio::update(bool rain, bool traffic, bool stove, int clean, int paid, int ready, int volume) {
    output_->update(rain, traffic, stove, clean, paid, ready, volume);
}
void Audio::notify(bool positive) { output_->notify(positive); }
void Audio::pause(bool paused) { output_->pause(paused); }
}
