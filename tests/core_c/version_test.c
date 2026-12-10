#include <tubecity_c.h>

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "Line %d: %s (%s)\n", __LINE__, #condition, tubecity_last_error()); \
        return 1; \
    } \
} while (0)

int main(void)
{
    uint32_t abi_version = 0;
    size_t required = 0;
    char version[64] = "";
    tubecity_route_info route = {0};

    CHECK(tubecity_get_abi_version(NULL) == TUBECITY_INVALID_ARGUMENT);
    CHECK(tubecity_last_error()[0] != '\0');
    CHECK(tubecity_get_abi_version(&abi_version) == TUBECITY_OK);
    CHECK(abi_version >= 1 && tubecity_last_error()[0] == '\0');

    CHECK(tubecity_get_version(NULL, 0, &required) == TUBECITY_OK);
    CHECK(required > 1 && required <= sizeof(version));
    CHECK(tubecity_get_version(version, required - 1, &required) == TUBECITY_BUFFER_TOO_SMALL);
    CHECK(version[0] == '\0' && tubecity_last_error()[0] != '\0');
    CHECK(tubecity_get_version(version, required, &required) == TUBECITY_OK);
    CHECK(strlen(version) + 1 == required && tubecity_last_error()[0] == '\0');

    CHECK(tubecity_get_route_info(NULL) == TUBECITY_INVALID_ARGUMENT);
    CHECK(tubecity_get_route_info(&route) == TUBECITY_OK && tubecity_last_error()[0] == '\0');
    CHECK(route.length_m == 49440 && route.departure_m == 36);
    CHECK(route.terminal_m == 49245 && route.stop_m == 49365);
    CHECK(route.lane_count == 8 && route.junction_count == 24 && route.pill_count == 125);
    return 0;
}
