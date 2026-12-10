#pragma once

#include <tubecity/core.h>

#include <optional>

namespace tubecity {

using Route = tubecity_core_route;
using Pill = tubecity_core_pill;
using Tally = tubecity_core_tally;

[[nodiscard]] std::optional<Route> route() noexcept;
[[nodiscard]] std::optional<Pill> pillAt(uint32_t index) noexcept;
[[nodiscard]] std::optional<Tally> applyPill(uint32_t kind, const Tally& tally) noexcept;
[[nodiscard]] std::optional<int> rollLane(int lane, int steps) noexcept;

}
