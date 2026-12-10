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

bool tubecity::pillHasEffect(uint32_t kind, double speed, uint32_t multiplier) noexcept
{
    const auto next = applyPill(kind, {speed, multiplier, 0});
    return next && (next->speed != speed || next->points_multiplier != multiplier);
}

tubecity::Ride::Ride() noexcept
    : ride_(tubecity_core_ride_create())
{
}

tubecity::Ride::Ride(uint32_t practiceJunction) noexcept
    : ride_(tubecity_core_ride_create_practice(practiceJunction))
{
}

void tubecity::Ride::Deleter::operator()(tubecity_core_ride* ride) const noexcept
{
    tubecity_core_ride_destroy(ride);
}

std::optional<tubecity::RideSnapshot> tubecity::Ride::step(uint32_t ticks, int steps) noexcept
{
    RideSnapshot snapshot{};
    if (tubecity_core_ride_step(ride_.get(), ticks, steps, &snapshot) == TUBECITY_CORE_OK) {
        return snapshot;
    }
    return std::nullopt;
}

bool tubecity::Ride::selectLane(int lane, bool snap) noexcept
{
    return tubecity_core_ride_select_lane(ride_.get(), lane, snap ? 1u : 0u) == TUBECITY_CORE_OK;
}

bool tubecity::Ride::adjustSpeed(int steps) noexcept
{
    return tubecity_core_ride_adjust_speed(ride_.get(), steps) == TUBECITY_CORE_OK;
}
