#include <tubecity_c.h>

#include <tubecity/core.hpp>
#include <tubecity/version.hpp>

#include <cstring>
#include <iterator>

namespace {

constexpr uint32_t abiVersion = 1;
thread_local const char* lastError = "";

tubecity_status fail(tubecity_status status, const char* message) noexcept
{
    lastError = message;
    return status;
}

}

tubecity_status TUBECITY_CALL tubecity_get_abi_version(uint32_t* version) noexcept
{
    lastError = "";
    if (!version) {
        return fail(TUBECITY_INVALID_ARGUMENT, "An ABI version output is required.");
    }
    *version = abiVersion;
    return TUBECITY_OK;
}

tubecity_status TUBECITY_CALL tubecity_get_version(char* buffer, size_t capacity, size_t* required) noexcept
{
    lastError = "";
    if (!required || (!buffer && capacity != 0)) {
        return fail(TUBECITY_INVALID_ARGUMENT, "Provide a size output and a valid buffer or zero capacity.");
    }

    const auto version = tubecity::version();
    *required = version.size() + 1;
    if (!buffer) {
        return TUBECITY_OK;
    }
    if (capacity < *required) {
        return fail(TUBECITY_BUFFER_TOO_SMALL, "The version buffer is too small.");
    }

    std::memcpy(buffer, version.data(), version.size());
    buffer[version.size()] = '\0';
    return TUBECITY_OK;
}

tubecity_status TUBECITY_CALL tubecity_get_route_info(tubecity_route_info* output) noexcept
{
    lastError = "";
    if (!output) {
        return fail(TUBECITY_INVALID_ARGUMENT, "A route information output is required.");
    }
    const auto route = tubecity::route();
    if (!route) {
        return fail(TUBECITY_INTERNAL_ERROR, "The route profile could not be read.");
    }
    *output = {
        route->length_m, route->start_m, route->terminal_m, route->stop_m,
        static_cast<uint32_t>(route->lane_count),
        static_cast<uint32_t>(std::size(route->junctions_m)),
        route->pill_count,
    };
    return TUBECITY_OK;
}

const char* TUBECITY_CALL tubecity_last_error(void) noexcept
{
    return lastError;
}
