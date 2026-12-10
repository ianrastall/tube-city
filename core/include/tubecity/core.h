#ifndef TUBECITY_INTERNAL_CORE_H
#define TUBECITY_INTERNAL_CORE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    TUBECITY_CORE_OK = 0,
    TUBECITY_CORE_INVALID_ARGUMENT = 1,
    TUBECITY_CORE_INTERNAL_ERROR = 2
};

typedef struct tubecity_core_route {
    uint32_t length_m;
    uint32_t start_m;
    uint32_t terminal_m;
    uint32_t stop_m;
    int32_t lane_count;
    uint32_t pill_count;
    uint32_t junctions_m[24];
    uint32_t merges_m[24];
} tubecity_core_route;

enum {
    TUBECITY_PILL_FASTER = 0,
    TUBECITY_PILL_SLOWER = 1,
    TUBECITY_PILL_RESET = 2,
    TUBECITY_PILL_POINTS = 3
};

typedef struct tubecity_core_pill {
    uint32_t distance_m;
    int32_t branch;
    uint32_t kind;
} tubecity_core_pill;

typedef struct tubecity_core_tally {
    double speed;
    uint32_t points_multiplier;
    double points_per_meter;
} tubecity_core_tally;

/* Outputs point to caller-owned, writable storage. Failures leave it untouched.
   INVALID_ARGUMENT indicates a missing output or a lane/step outside its range.
   INTERNAL_ERROR indicates an unexpected Rust panic, caught at this boundary. */
int32_t tubecity_core_get_route(tubecity_core_route* output);
int32_t tubecity_core_get_pill(uint32_t index, tubecity_core_pill* output);
int32_t tubecity_core_apply_pill(uint32_t kind, double speed, uint32_t points_multiplier,
    tubecity_core_tally* output);
int32_t tubecity_core_roll_lane(int32_t lane, int32_t steps, int32_t* output);

#ifdef __cplusplus
}
#endif

#endif
