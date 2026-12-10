#pragma once

#include <tubecity/core.hpp>

#include <string>
#include <vector>

namespace tubecity {

// A repeatable playthrough that uses the same absolute lane commands as the player.
class CoursePilot {
public:
    CoursePilot();
    [[nodiscard]] std::optional<int> commandAt(double distance);
    void observe(const RideSnapshot& frame);
    [[nodiscard]] bool passed() const;
    [[nodiscard]] std::string report() const;

private:
    struct Command {
        uint32_t distance;
        int lane;
    };

    struct Visit {
        uint32_t split;
        uint32_t pillDistance;
        uint32_t pill;
        int branch;
        int entryLane;
        int pickupLane;
        double splitTime = 0;
        double entrySpeed = 0;
        bool branchReached = false;
        bool pillCollected = false;
        bool pillSkippedAtCap = false;
    };

    std::vector<Command> commands_;
    std::vector<Visit> visits_;
    std::size_t nextCommand_ = 0;
    uint32_t collected_ = 0;
    double maxSpeed_ = 0;
    RideSnapshot last_{};
};

}
