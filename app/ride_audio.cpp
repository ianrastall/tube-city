#include "ride_audio.hpp"
#include "ride_scene.hpp"

#include <windows.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <wrl/client.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace tubecity::ui {
namespace {

using Microsoft::WRL::ComPtr;
using namespace std::chrono_literals;

constexpr int sampleRate = 48000;
constexpr float tau = 2 * std::numbers::pi_v<float>;
constexpr float samplePeriod = 1.0f / sampleRate;

struct Inputs {
    bool playing;
    float distance;
    float speed;
    int district;
};

class Mix {
public:
    bool fill(std::int16_t* data, UINT32 frames, Inputs input);

private:
    float noise();
    float engine_ = 0;
    float bass_ = 0;
    float middle_ = 0;
    float fast_ = 0;
    float lowAir_ = 0;
    float highAir_ = 0;
    float sway_ = 0;
    float gain_ = 0;
    float speed_ = 0;
    float day_ = 0;
    float wave_ = 0;
    float radio_ = 0;
    uint32_t random_ = 0x965df287;
};

float Mix::noise()
{
    random_ ^= random_ << 13;
    random_ ^= random_ >> 17;
    random_ ^= random_ << 5;
    return static_cast<float>(random_ >> 8) * (2.0f / 16777215.0f) - 1.0f;
}

bool Mix::fill(std::int16_t* data, UINT32 frames, Inputs input)
{
    bool audible = false;
    constexpr std::array lowAir{.046f, .107f, .024f, .063f};
    constexpr std::array highAir{.019f, .022f, .066f, .009f};
    constexpr std::array sway{.17f, .28f, .61f, .12f};
    const auto district = std::clamp(input.district, 0, 3);
    const float targetGain = input.playing ? 1.0f : 0.0f;
    for (UINT32 i = 0; i < frames; ++i) {
        gain_ += (targetGain - gain_) * .00048f;
        speed_ += (input.speed / 84.0f - speed_) * .00060f;
        lowAir_ += (lowAir[district] - lowAir_) * .00011f;
        highAir_ += (highAir[district] - highAir_) * .00011f;
        sway_ += (sway[district] - sway_) * .00011f;
        engine_ += tau * samplePeriod * (37.0f + 37.0f * speed_);
        if (engine_ >= tau) {
            engine_ -= tau;
        }
        if (gain_ < .0003f && !input.playing) {
            data[i * 2] = 0;
            data[i * 2 + 1] = 0;
            continue;
        }
        const float grain = noise();
        bass_ += (grain - bass_) * .013f;
        middle_ += (grain - middle_) * .067f;
        fast_ += (grain - fast_) * .19f;
        wave_ = std::fmod(wave_ + tau * sway_ * samplePeriod, tau);
        day_ = std::fmod(day_ + samplePeriod, 29.0f);
        radio_ = std::fmod(radio_ + tau * (370.0f + 92.0f * std::sin(day_ * 2.1f)) * samplePeriod, tau);
        const float motor = (std::sin(engine_) + .34f * std::sin(2 * engine_ + .7f)
            + .11f * std::sin(3 * engine_)) * (.025f + .009f * speed_);
        const float portal = std::remainder(input.distance + input.speed * static_cast<float>(i) * samplePeriod,
            passageRingSpacing) / 2.35f;
        const float whoosh = std::exp(-portal * portal) * std::min(1.0f, speed_ * 3) * .095f * middle_;
        const float air = (lowAir_ * (bass_ - middle_) + highAir_ * (middle_ - fast_))
            * (.74f + .26f * std::sin(wave_));
        // A short, wordless radio squelch, well below the vehicle hum.
        const float radioWindow = std::max(0.0f, 1 - std::abs(day_ - 19.4f) * 1.2f);
        const float radio = .0042f * (fast_ - bass_) * radioWindow
            * (.4f + .6f * std::sin(radio_) * std::sin(wave_ * 13));
        const float sample = motor + whoosh + air + radio;
        const float width = .22f * (middle_ - bass_) * (lowAir_ + highAir_);
        const auto pcm = [this](float value) {
            return static_cast<std::int16_t>(std::clamp(value * gain_, -.2f, .2f) * 32767.0f);
        };
        data[i * 2] = pcm(sample + width);
        data[i * 2 + 1] = pcm(sample - width);
        audible |= data[i * 2] != 0 || data[i * 2 + 1] != 0;
    }
    return audible;
}

struct Event {
    HANDLE handle = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    ~Event() { if (handle) CloseHandle(handle); }
};

}

void RideAudio::update(bool playing, float distance, float speed, int district)
{
    distance_.store(distance, std::memory_order_relaxed);
    speed_.store(speed, std::memory_order_relaxed);
    district_.store(district, std::memory_order_relaxed);
    playing_.store(playing, std::memory_order_release);
    if (playing && !worker_.joinable()) {
        worker_ = std::jthread([this](std::stop_token stop) { run(stop); });
    }
}

void RideAudio::run(std::stop_token stop)
{
    if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) {
        return;
    }
    const auto open = [&]() {
        Event event;
        ComPtr<IMMDeviceEnumerator> endpoints;
        ComPtr<IMMDevice> endpoint;
        ComPtr<IAudioClient> stream;
        ComPtr<IAudioRenderClient> sink;
        if (!event.handle || FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr,
                CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&endpoints)))
            || FAILED(endpoints->GetDefaultAudioEndpoint(eRender, eMultimedia, &endpoint))
            || FAILED(endpoint->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr,
                reinterpret_cast<void**>(stream.GetAddressOf())))) {
            return;
        }
        WAVEFORMATEX format{};
        format.wFormatTag = WAVE_FORMAT_PCM;
        format.nChannels = 2;
        format.nSamplesPerSec = sampleRate;
        format.wBitsPerSample = 16;
        format.nBlockAlign = 4;
        format.nAvgBytesPerSec = sampleRate * format.nBlockAlign;
        constexpr DWORD flags = AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM
            | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY;
        UINT32 capacity = 0;
        if (FAILED(stream->Initialize(AUDCLNT_SHAREMODE_SHARED, flags, 400000, 0, &format, nullptr))
            || FAILED(stream->SetEventHandle(event.handle))
            || FAILED(stream->GetBufferSize(&capacity))
            || FAILED(stream->GetService(IID_PPV_ARGS(&sink)))) {
            return;
        }
        BYTE* buffer = nullptr;
        if (FAILED(sink->GetBuffer(capacity, &buffer))
            || FAILED(sink->ReleaseBuffer(capacity, AUDCLNT_BUFFERFLAGS_SILENT))
            || FAILED(stream->Start())) {
            return;
        }

        Mix mix;
        int quietBlocks = 0;
        while (!stop.stop_requested()) {
            const auto wait = WaitForSingleObject(event.handle, 60);
            if (wait == WAIT_TIMEOUT) {
                if (++quietBlocks >= 20) break;
                continue;
            }
            if (wait != WAIT_OBJECT_0) break;
            UINT32 padding = 0;
            if (FAILED(stream->GetCurrentPadding(&padding))) break;
            const auto writable = capacity - std::min(capacity, padding);
            if (!writable) continue;
            if (FAILED(sink->GetBuffer(writable, &buffer))) break;
            const bool playing = playing_.load(std::memory_order_acquire);
            const Inputs input{playing, distance_.load(std::memory_order_relaxed),
                speed_.load(std::memory_order_relaxed), district_.load(std::memory_order_relaxed)};
            const bool nonzero = mix.fill(reinterpret_cast<std::int16_t*>(buffer), writable, input);
            if (FAILED(sink->ReleaseBuffer(writable, nonzero ? 0 : AUDCLNT_BUFFERFLAGS_SILENT))) break;
            if (nonzero) audible_.store(true, std::memory_order_relaxed);
            quietBlocks = nonzero || playing ? 0 : quietBlocks + 1;
            if (quietBlocks >= 30) break;
        }
        stream->Stop();
    };
    while (!stop.stop_requested()) {
        if (playing_.load(std::memory_order_acquire)) {
            open();
            // Let temporary device changes settle before reopening the default endpoint.
            for (int attempt = 0; attempt < 10 && !stop.stop_requested(); ++attempt) {
                std::this_thread::sleep_for(60ms);
            }
        } else {
            std::this_thread::sleep_for(60ms);
        }
    }
    CoUninitialize();
}

}
