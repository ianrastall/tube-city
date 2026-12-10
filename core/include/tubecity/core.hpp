#pragma once

#include <tubecity/core.h>

#include <memory>
#include <optional>

namespace tubecity {

using Route = tubecity_core_route;
using Pill = tubecity_core_pill;
using Tally = tubecity_core_tally;

[[nodiscard]] std::optional<Route> route() noexcept;
[[nodiscard]] std::optional<Pill> pillAt(uint32_t index) noexcept;
[[nodiscard]] std::optional<Tally> applyPill(uint32_t kind, const Tally& tally) noexcept;
[[nodiscard]] std::optional<int> rollLane(int lane, int steps) noexcept;

using RideSnapshot = tubecity_core_ride_snapshot;

class Ride {
public:
    Ride() noexcept;
    [[nodiscard]] std::optional<RideSnapshot> step(uint32_t ticks, int steps = 0) noexcept;

private:
    struct Deleter {
        void operator()(tubecity_core_ride* ride) const noexcept;
    };
    std::unique_ptr<tubecity_core_ride, Deleter> ride_;
};

}
