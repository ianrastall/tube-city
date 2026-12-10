#include <tubecity/core.hpp>
#include <tubecity/version.hpp>

#include <cstdio>
#include <iterator>
#include <print>
#include <string_view>

int main(int argc, char* argv[])
{
    const std::string_view command = argc > 1 ? argv[1] : "";
    if (command == "--version") {
        std::println("tube-city-cli {}", tubecity::version());
        return 0;
    }
    if (command == "--route") {
        if (const auto route = tubecity::route()) {
            std::println("{} m route, {} lanes, {} junctions, {} pills (start {} m, terminal {} m, stop {} m)",
                route->length_m, route->lane_count, std::size(route->junctions_m), route->pill_count,
                route->start_m, route->terminal_m, route->stop_m);
            return 0;
        }
        std::println(stderr, "The route profile could not be read.");
        return 1;
    }
    std::println(stderr, "Usage: tube-city-cli --version | --route");
    return command.empty() || command == "--help" ? 0 : 2;
}
