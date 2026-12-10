#pragma once

#include <atomic>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

namespace tubecity::ui {

class RideAudio {
public:
    void update(bool playing, float speed, int district, float intersectionOffset);
    void announce(std::wstring text, std::wstring recording);
    void clearAnnouncement();
    [[nodiscard]] bool hasPlayed() const noexcept { return audible_.load(std::memory_order_relaxed); }
    [[nodiscard]] bool hasPlayedIntersection() const noexcept { return intersectionAudible_.load(std::memory_order_relaxed); }
    [[nodiscard]] unsigned completedAnnouncements() const noexcept { return completedAnnouncements_.load(std::memory_order_relaxed); }
    [[nodiscard]] unsigned completedRecordings() const noexcept { return completedRecordings_.load(std::memory_order_relaxed); }

private:
    void run(std::stop_token stop);

    std::atomic<bool> playing_{false};
    std::atomic<float> speed_{0};
    std::atomic<float> intersectionOffset_{1000};
    std::atomic<int> district_{0};
    std::atomic<bool> audible_{false};
    std::atomic<bool> intersectionAudible_{false};
    std::atomic<unsigned> completedAnnouncements_{0};
    std::atomic<unsigned> completedRecordings_{0};
    std::mutex speechLock_;
    struct SpeechRequest {
        std::wstring text;
        std::wstring recording;
    };
    std::optional<SpeechRequest> pendingAnnouncement_;
    bool cancelAnnouncement_ = false;
    std::jthread worker_;
};

}
