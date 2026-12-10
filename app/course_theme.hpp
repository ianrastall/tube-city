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

[[nodiscard]] Destination destinationAt(std::size_t junction, int branch);
[[nodiscard]] const Tint& destinationTint(Destination destination);
[[nodiscard]] QString destinationName(Destination destination);

}
