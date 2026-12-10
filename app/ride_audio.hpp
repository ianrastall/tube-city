#pragma once

#include <atomic>
#include <thread>

namespace tubecity::ui {

class RideAudio {
public:
    void update(bool playing, float distance, float speed, int district);
    [[nodiscard]] bool hasPlayed() const noexcept { return audible_.load(std::memory_order_relaxed); }

private:
    void run(std::stop_token stop);

    std::atomic<bool> playing_{false};
    std::atomic<float> distance_{0};
    std::atomic<float> speed_{0};
    std::atomic<int> district_{0};
    std::atomic<bool> audible_{false};
    std::jthread worker_;
};

}
