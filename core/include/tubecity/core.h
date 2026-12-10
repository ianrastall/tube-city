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
    int32_t lane_branches[8];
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
    int32_t lane;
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

typedef struct tubecity_core_ride tubecity_core_ride;

typedef struct tubecity_core_ride_snapshot {
    double distance_m;
    double elapsed_s;
    double speed_mps;
    double target_speed;
    double score;
    double roll_lanes;
    int32_t lane;
    int32_t branch;
    uint32_t junction;
    uint32_t points_multiplier;
    uint32_t collected;
    uint32_t last_pill_kind;
    uint32_t last_pill_index;
    uint32_t finished;
} tubecity_core_ride_snapshot;

/* Each handle belongs to one thread at a time. The caller owns snapshot storage.
   Advances 0–120 ticks at 120 Hz, with one optional signed roll command. */
tubecity_core_ride* tubecity_core_ride_create(void);
tubecity_core_ride* tubecity_core_ride_create_practice(uint32_t junction);
void tubecity_core_ride_destroy(tubecity_core_ride* ride);
int32_t tubecity_core_ride_select_lane(tubecity_core_ride* ride, int32_t lane, uint32_t snap);
/* Adds 0.5× per signed step, clamped to 1× through 5×. */
int32_t tubecity_core_ride_adjust_speed(tubecity_core_ride* ride, int32_t steps);
int32_t tubecity_core_ride_step(tubecity_core_ride* ride, uint32_t ticks, int32_t lane_steps,
    tubecity_core_ride_snapshot* output);

#ifdef __cplusplus
}
#endif

#endif
