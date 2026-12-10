#ifndef TUBECITY_C_H
#define TUBECITY_C_H

/* Tube City C ABI. Strings are UTF-8. Functions never throw. */

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32)
#if defined(TUBECITY_C_BUILD)
#define TUBECITY_API __declspec(dllexport)
#else
#define TUBECITY_API __declspec(dllimport)
#endif
#define TUBECITY_CALL __cdecl
#else
#define TUBECITY_API __attribute__((visibility("default")))
#define TUBECITY_CALL
#endif

#ifdef __cplusplus
#define TUBECITY_NOEXCEPT noexcept
extern "C" {
#else
#define TUBECITY_NOEXCEPT
#endif

/* Status codes never change meaning. */
typedef int32_t tubecity_status;
enum {
    TUBECITY_OK = 0,
    TUBECITY_INVALID_ARGUMENT = 1,
    TUBECITY_BUFFER_TOO_SMALL = 2,
    TUBECITY_INTERNAL_ERROR = 3
};

/* Read-only metadata for the desktop route profile. All distances are in metres. */
typedef struct tubecity_route_info {
    uint32_t length_m;
    uint32_t departure_m;
    uint32_t terminal_m;
    uint32_t stop_m;
    uint32_t lane_count;
    uint32_t junction_count;
    uint32_t pill_count;
} tubecity_route_info;

/* Increases with every incompatible change to this header. */
TUBECITY_API tubecity_status TUBECITY_CALL tubecity_get_abi_version(uint32_t* version) TUBECITY_NOEXCEPT;

/* required receives the byte count including the NUL. Pass NULL and zero to query it. */
TUBECITY_API tubecity_status TUBECITY_CALL tubecity_get_version(char* buffer, size_t capacity, size_t* required) TUBECITY_NOEXCEPT;

/* Writes the profile to caller-owned storage on success. */
TUBECITY_API tubecity_status TUBECITY_CALL tubecity_get_route_info(tubecity_route_info* output) TUBECITY_NOEXCEPT;

/* The UTF-8 message for the most recent failed call on this thread, or an empty string.
   Valid until the next call on this thread. */
TUBECITY_API const char* TUBECITY_CALL tubecity_last_error(void) TUBECITY_NOEXCEPT;

#ifdef __cplusplus
}
#endif

#endif
