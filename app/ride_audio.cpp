#include "ride_audio.hpp"

#include <windows.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <sapi.h>
#include <wrl/client.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <utility>

namespace tubecity::ui {
namespace {

using Microsoft::WRL::ComPtr;
using namespace std::chrono_literals;

constexpr int sampleRate = 48000;
constexpr float tau = 2 * std::numbers::pi_v<float>;
constexpr float samplePeriod = 1.0f / sampleRate;

struct Inputs {
    bool playing;
    float speed;
    int district;
    float intersectionOffset;
};

struct Levels {
    bool audible = false;
    bool intersection = false;
};

class Mix {
public:
    Levels fill(std::int16_t* data, UINT32 frames, Inputs input);

private:
    float noise();
    float engine_ = 0;
    float bass_ = 0;
    float middle_ = 0;
    float fast_ = 0;
    float lowAir_ = 0;
    float highAir_ = 0;
    float gain_ = 0;
    float speed_ = 0;
    uint32_t random_ = 0x965df287;
};

float Mix::noise()
{
    random_ ^= random_ << 13;
    random_ ^= random_ >> 17;
    random_ ^= random_ << 5;
    return static_cast<float>(random_ >> 8) * (2.0f / 16777215.0f) - 1.0f;
}

Levels Mix::fill(std::int16_t* data, UINT32 frames, Inputs input)
{
    Levels levels;
    constexpr std::array lowAir{.022f, .047f, .013f, .031f};
    constexpr std::array highAir{.009f, .012f, .024f, .007f};
    const auto district = std::clamp(input.district, 0, 3);
    const float targetGain = input.playing ? 1.0f : 0.0f;
    for (UINT32 i = 0; i < frames; ++i) {
        gain_ += (targetGain - gain_) * .00048f;
        speed_ += (input.speed / 140.0f - speed_) * .00060f;
        lowAir_ += (lowAir[district] - lowAir_) * .00011f;
        highAir_ += (highAir[district] - highAir_) * .00011f;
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
        const float motor = (std::sin(engine_) + .23f * std::sin(2 * engine_ + .7f)
            + .06f * std::sin(3 * engine_)) * (.011f + .005f * speed_);
        const float travel = input.speed * static_cast<float>(i) * samplePeriod;
        const float opening = (input.intersectionOffset + travel) / 10;
        const float crossflow = std::abs(opening) < 3
            ? std::exp(-opening * opening) * (.077f * (middle_ - bass_) + .038f * fast_)
            : 0;
        const float air = lowAir_ * (bass_ - middle_) + highAir_ * (middle_ - fast_);
        const float sample = motor + crossflow + air;
        const float width = .22f * (middle_ - bass_) * (lowAir_ + highAir_);
        const auto pcm = [this](float value) {
            return static_cast<std::int16_t>(std::clamp(value * gain_, -.2f, .2f) * 32767.0f);
        };
        data[i * 2] = pcm(sample + width);
        data[i * 2 + 1] = pcm(sample - width);
        levels.audible |= data[i * 2] != 0 || data[i * 2 + 1] != 0;
        levels.intersection |= std::abs(crossflow * gain_) > .0005f;
    }
    return levels;
}

struct Event {
    HANDLE handle = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    ~Event() { if (handle) CloseHandle(handle); }
};

bool selectFemaleVoice(ISpVoice& voice)
{
    ComPtr<ISpObjectTokenCategory> category;
    ComPtr<IEnumSpObjectTokens> voices;
    ComPtr<ISpObjectToken> token;
    return SUCCEEDED(CoCreateInstance(CLSID_SpObjectTokenCategory, nullptr, CLSCTX_INPROC_SERVER,
            IID_PPV_ARGS(&category)))
        && SUCCEEDED(category->SetId(SPCAT_VOICES, FALSE))
        && SUCCEEDED(category->EnumTokens(L"Gender=Female", L"Language=409", &voices))
        && voices->Next(1, token.GetAddressOf(), nullptr) == S_OK
        && SUCCEEDED(voice.SetVoice(token.Get()));
}

ComPtr<ISpStream> openRecording(const std::wstring& path)
{
    ComPtr<ISpStream> stream;
    if (path.empty() || FAILED(CoCreateInstance(CLSID_SpStream, nullptr, CLSCTX_INPROC_SERVER,
            IID_PPV_ARGS(&stream)))
        || FAILED(stream->BindToFile(path.c_str(), SPFM_OPEN_READONLY, nullptr, nullptr, 0))) {
        return {};
    }
    return stream;
}

}

void RideAudio::update(bool playing, float speed, int district, float intersectionOffset)
{
    speed_.store(speed, std::memory_order_relaxed);
    district_.store(district, std::memory_order_relaxed);
    intersectionOffset_.store(intersectionOffset, std::memory_order_relaxed);
    if (playing_.exchange(playing, std::memory_order_acq_rel) && !playing) {
        clearAnnouncement();
    }
    if (playing && !worker_.joinable()) {
        worker_ = std::jthread([this](std::stop_token stop) { run(stop); });
    }
}

void RideAudio::announce(std::wstring text, std::wstring recording)
{
    const std::lock_guard lock(speechLock_);
    pendingAnnouncement_ = SpeechRequest{std::move(text), std::move(recording)};
}

void RideAudio::clearAnnouncement()
{
    const std::lock_guard lock(speechLock_);
    pendingAnnouncement_.reset();
    cancelAnnouncement_ = true;
}

void RideAudio::run(std::stop_token stop)
{
    if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) {
        return;
    }
    ComPtr<ISpVoice> announcer;
    ComPtr<ISpStream> recording;
    bool femaleVoice = false;
    bool announcementInProgress = false;
    const auto dispatchSpeech = [&](bool playing) {
        std::optional<SpeechRequest> pending;
        bool cancel;
        {
            const std::lock_guard lock(speechLock_);
            pending.swap(pendingAnnouncement_);
            cancel = std::exchange(cancelAnnouncement_, false);
        }
        if (announcementInProgress && (cancel || !playing)) {
            announcer->Speak(nullptr, SPF_ASYNC | SPF_PURGEBEFORESPEAK, nullptr);
            announcementInProgress = false;
            recording.Reset();
        }
        if (playing && pending) {
            if (!announcer && SUCCEEDED(CoCreateInstance(CLSID_SpVoice, nullptr, CLSCTX_INPROC_SERVER,
                    IID_PPV_ARGS(&announcer)))) {
                femaleVoice = selectFemaleVoice(*announcer.Get());
            }
            if (announcer) {
                auto nextRecording = openRecording(pending->recording);
                constexpr DWORD replace = SPF_ASYNC | SPF_PURGEBEFORESPEAK;
                announcer->SetRate(0);
                announcer->SetVolume(65);
                if (nextRecording && SUCCEEDED(announcer->SpeakStream(nextRecording.Get(), replace, nullptr))) {
                    recording = std::move(nextRecording);
                    announcementInProgress = true;
                } else if (femaleVoice) {
                    announcer->SetRate(-1);
                    announcer->SetVolume(31);
                    announcementInProgress = SUCCEEDED(announcer->Speak(pending->text.c_str(),
                        replace | SPF_IS_NOT_XML, nullptr));
                    recording.Reset();
                }
            }
        }
        if (announcementInProgress && announcer->WaitUntilDone(0) == S_OK) {
            (recording ? completedRecordings_ : completedAnnouncements_).fetch_add(1, std::memory_order_relaxed);
            recording.Reset();
            announcementInProgress = false;
        }
    };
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
            const Inputs input{playing, speed_.load(std::memory_order_relaxed), district_.load(std::memory_order_relaxed),
                intersectionOffset_.load(std::memory_order_relaxed)};
            const auto levels = mix.fill(reinterpret_cast<std::int16_t*>(buffer), writable, input);
            if (FAILED(sink->ReleaseBuffer(writable, levels.audible ? 0 : AUDCLNT_BUFFERFLAGS_SILENT))) break;
            if (levels.audible) audible_.store(true, std::memory_order_relaxed);
            if (levels.intersection) intersectionAudible_.store(true, std::memory_order_relaxed);
            dispatchSpeech(playing);
            quietBlocks = levels.audible || playing ? 0 : quietBlocks + 1;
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
            dispatchSpeech(false);
            std::this_thread::sleep_for(60ms);
        }
    }
    dispatchSpeech(false);
    announcer.Reset();
    CoUninitialize();
}

}
