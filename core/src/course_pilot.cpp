#include <tubecity/course_pilot.hpp>

#include <algorithm>
#include <cstdlib>
#include <format>
#include <iterator>
#include <ranges>

namespace tubecity {
namespace {
constexpr std::size_t lastUsefulPickupJunction = 3;
}

CoursePilot::CoursePilot()
{
    const auto course = route();
    if (!course) {
        return;
    }
    std::vector<Pill> pickups;
    pickups.reserve(course->pill_count);
    for (uint32_t index = 0; index < course->pill_count; ++index) {
        if (const auto pill = pillAt(index)) {
            pickups.push_back(*pill);
        }
    }
    for (const auto& pill : pickups) {
        if (pill.distance_m >= course->junctions_m[0]) {
            break;
        }
        if (pill.kind == TUBECITY_PILL_POINTS) {
            commands_.push_back({pill.distance_m - 72, pill.lane});
        }
    }
    for (std::size_t junction = 0; junction < std::size(course->junctions_m); ++junction) {
        const auto split = course->junctions_m[junction];
        const auto merge = course->merges_m[junction];
        const auto pill = std::ranges::find_if(pickups, [split, merge](const Pill& p) {
            return p.distance_m > split && p.distance_m < merge;
        });
        if (pill == pickups.end()) {
            continue;
        }
        int entry = pill->lane;
        for (int lane = 0; lane < course->lane_count; ++lane) {
            if (course->lane_branches[lane] == pill->branch
                && std::abs(lane - pill->lane) > std::abs(entry - pill->lane)) {
                entry = lane;
            }
        }
        // Read the fork first, commit to one side, then move to the pickup's lane.
        commands_.push_back({split - 320, entry});
        commands_.push_back({split + 130, pill->lane});
        visits_.push_back({split, pill->distance_m,
            static_cast<uint32_t>(pill - pickups.begin()), pill->branch, entry, pill->lane});
    }
}

std::optional<int> CoursePilot::commandAt(double distance)
{
    if (nextCommand_ < commands_.size() && distance >= commands_[nextCommand_].distance) {
        return commands_[nextCommand_++].lane;
    }
    return std::nullopt;
}

void CoursePilot::observe(const RideSnapshot& frame)
{
    if (frame.junction < visits_.size()) {
        auto& visit = visits_[frame.junction];
        if (last_.distance_m < visit.split && frame.distance_m >= visit.split) {
            visit.branchReached = frame.branch == visit.branch && frame.lane == visit.entryLane;
            visit.splitTime = frame.elapsed_s;
            visit.entrySpeed = frame.speed_mps;
        }
        if (last_.distance_m < visit.pillDistance && frame.distance_m >= visit.pillDistance
            && frame.branch == visit.branch && frame.lane == visit.pickupLane) {
            visit.pillCollected = frame.collected > collected_ && frame.last_pill_index == visit.pill;
            visit.pillSkippedAtCap = frame.collected == collected_ && frame.points_multiplier == 16;
        }
    }
    maxSpeed_ = std::max(maxSpeed_, frame.speed_mps);
    collected_ = frame.collected;
    last_ = frame;
}

bool CoursePilot::passed() const
{
    return last_.finished && visits_.size() == 24 && maxSpeed_ > 139.9 && last_.points_multiplier == 16
        && std::ranges::all_of(visits_, &Visit::branchReached)
        && std::ranges::all_of(visits_ | std::views::take(lastUsefulPickupJunction), &Visit::pillCollected)
        && std::ranges::all_of(visits_ | std::views::drop(lastUsefulPickupJunction), &Visit::pillSkippedAtCap)
        && std::ranges::all_of(visits_, [](const Visit& visit) { return visit.entrySpeed > 139.9; });
}

std::string CoursePilot::report() const
{
    std::string text;
    for (std::size_t index = 0; index < visits_.size(); ++index) {
        const auto& v = visits_[index];
        text += std::format("J{:02} at {} m | {:.2f} s | {} | L{} -> L{} | split speed {:.2f}x"
            " | pickup {} m {} | {}\n", index + 1, v.split, v.splitTime, v.branch < 0 ? "left" : "right",
            v.entryLane + 1, v.pickupLane + 1, v.entrySpeed / 28.0, v.pillDistance,
            v.pillCollected ? "collected" : v.pillSkippedAtCap ? "inactive at cap" : "missed",
            v.branchReached ? "branch confirmed" : "branch unconfirmed");
    }
    const auto branches = std::ranges::count_if(visits_, &Visit::branchReached);
    const auto pickups = std::ranges::count_if(visits_, &Visit::pillCollected);
    const auto inactive = std::ranges::count_if(visits_, &Visit::pillSkippedAtCap);
    text += std::format("All junctions: {}/24 | planned pills collected: {} | inactive at cap: {} | total pills: {}"
        " | top speed {:.2f}x | points multiplier {}x | stopped at {:.0f} m | score {} | time {:.3f} s\n",
        branches, pickups, inactive, collected_, maxSpeed_ / 28.0, last_.points_multiplier,
        last_.distance_m, static_cast<uint64_t>(last_.score), last_.elapsed_s);
    return text;
}

}
