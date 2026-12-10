#include <tubecity/core.hpp>

std::optional<tubecity::Route> tubecity::route() noexcept
{
    Route result{};
    if (tubecity_core_get_route(&result) == TUBECITY_CORE_OK) {
        return result;
    }
    return std::nullopt;
}

std::optional<int> tubecity::rollLane(int lane, int steps) noexcept
{
    int32_t result = 0;
    if (tubecity_core_roll_lane(lane, steps, &result) == TUBECITY_CORE_OK) {
        return result;
    }
    return std::nullopt;
}

std::optional<tubecity::Pill> tubecity::pillAt(uint32_t index) noexcept
{
    Pill result{};
    if (tubecity_core_get_pill(index, &result) == TUBECITY_CORE_OK) {
        return result;
    }
    return std::nullopt;
}

std::optional<tubecity::Tally> tubecity::applyPill(uint32_t kind, const Tally& tally) noexcept
{
    Tally result{};
    if (tubecity_core_apply_pill(kind, tally.speed, tally.points_multiplier, &result) == TUBECITY_CORE_OK) {
        return result;
    }
    return std::nullopt;
}
