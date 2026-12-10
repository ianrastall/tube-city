#include <tubecity/core.hpp>
#include <tubecity/course_pilot.hpp>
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
    if (command == "--replay") {
        tubecity::Ride ride;
        for (int second = 0; second < 2000; ++second) {
            const auto frame = ride.step(120);
            if (!frame) {
                break;
            }
            if (frame->finished) {
                std::println("Finished at {:.0f} m, score {}, time {:.3f} s, {} {}",
                    frame->distance_m, static_cast<uint64_t>(frame->score), frame->elapsed_s, frame->collected,
                    frame->collected == 1 ? "pill" : "pills");
                return 0;
            }
        }
        std::println(stderr, "The no-input replay could not finish.");
        return 1;
    }
    if (command == "--junction-replay") {
        tubecity::Ride ride;
        tubecity::CoursePilot pilot;
        if (!ride.adjustSpeed(8)) {
            return 1;
        }
        auto frame = ride.step(0);
        for (int sample = 0; frame && !frame->finished && sample < 20000; ++sample) {
            if (const auto lane = pilot.commandAt(frame->distance_m); lane && !ride.selectLane(*lane)) {
                return 1;
            }
            frame = ride.step(12);
            if (frame) {
                pilot.observe(*frame);
            }
        }
        std::print("{}", pilot.report());
        return pilot.passed() ? 0 : 1;
    }
    std::println(stderr, "Usage: tube-city-cli --version | --route | --replay | --junction-replay");
    return command.empty() || command == "--help" ? 0 : 2;
}
