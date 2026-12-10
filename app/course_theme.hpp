#pragma once

#include <QString>
#include <array>
#include <cstddef>

namespace tubecity::ui {

using Tint = std::array<float, 4>;

enum class Destination {
    Scenic, Central, Express, Harbor, Skyline, Gardens, Overpass, Canal, Market, Towers,
    Terminal
};

// Clockwise from the floor, as seen looking down the tube.
inline constexpr std::array<int, 8> laneKeys{2, 3, 6, 9, 8, 7, 4, 1};

[[nodiscard]] Destination destinationAt(std::size_t junction, int branch);
[[nodiscard]] const Tint& destinationTint(Destination destination);
[[nodiscard]] QString destinationName(Destination destination);
[[nodiscard]] QString junctionAnnouncement(std::size_t junction);
[[nodiscard]] QString districtName(int district);

}
