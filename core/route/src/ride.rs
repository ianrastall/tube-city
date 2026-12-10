use super::{INVALID_ARGUMENT, MAX_SPEED_FACTOR, OK, ROUTE, apply_pill, pill_at, points_per_meter};
use std::panic::{AssertUnwindSafe, catch_unwind};

const TICKS_PER_SECOND: f64 = 120.0;
const STEP: f64 = 1.0 / TICKS_PER_SECOND;
const BASE_SPEED: f64 = 28.0;
const PRACTICE_APPROACH_M: u32 = 350;

#[repr(C)]
#[derive(Clone, Copy)]
pub struct Snapshot {
    pub distance_m: f64,
    pub elapsed_s: f64,
    pub speed_mps: f64,
    pub target_speed: f64,
    pub score: f64,
    pub roll_lanes: f64,
    pub lane: i32,
    pub branch: i32,
    pub junction: u32,
    pub points_multiplier: u32,
    pub collected: u32,
    pub last_pill_kind: u32,
    pub last_pill_index: u32,
    pub finished: u32,
}

pub struct Ride {
    frame: Snapshot,
    next_pill: u32,
    roll_from: f64,
    roll_to: f64,
    roll_elapsed: f64,
    roll_duration: f64,
}

impl Ride {
    fn new() -> Self {
        Self {
            frame: Snapshot {
                distance_m: f64::from(ROUTE.start_m),
                elapsed_s: 0.0,
                speed_mps: 0.0,
                target_speed: 1.0,
                score: 0.0,
                roll_lanes: 0.0,
                lane: 0,
                branch: 0,
                junction: 0,
                points_multiplier: 1,
                collected: 0,
                last_pill_kind: u32::MAX,
                last_pill_index: u32::MAX,
                finished: 0,
            },
            next_pill: 0,
            roll_from: 0.0,
            roll_to: 0.0,
            roll_elapsed: 0.0,
            roll_duration: 0.0,
        }
    }

    fn practice(junction: u32) -> Option<Self> {
        let split = *ROUTE.junctions_m.get(junction as usize)?;
        let mut ride = Self::new();
        let start = f64::from(split - PRACTICE_APPROACH_M);
        ride.frame.distance_m = start;
        ride.frame.junction = junction;
        while pill_at(ride.next_pill).is_some_and(|pill| f64::from(pill.distance_m) <= start) {
            ride.next_pill += 1;
        }
        Some(ride)
    }

    fn roll(&mut self, steps: i32) {
        if self.frame.distance_m >= f64::from(ROUTE.terminal_m) || steps == 0 {
            return;
        }
        // Normalize the origin without losing the current direction on a wrap.
        let turns = (self.frame.roll_lanes / 8.0).floor() * 8.0;
        self.roll_from = self.frame.roll_lanes - turns;
        self.roll_to = (self.roll_to - turns + f64::from(steps))
            .clamp(self.roll_from - 6.0, self.roll_from + 6.0)
            .round();
        self.frame.roll_lanes = self.roll_from;
        self.roll_duration = (0.2 * (self.roll_to - self.roll_from).abs()).max(0.1);
        self.roll_elapsed = 0.0;
    }

    fn select_lane(&mut self, lane: i32, snap: bool) {
        if self.frame.distance_m >= f64::from(ROUTE.terminal_m) {
            return;
        }
        self.roll_elapsed = 0.0;
        if snap {
            self.frame.roll_lanes = f64::from(lane);
            self.frame.lane = lane;
            self.roll_from = f64::from(lane);
            self.roll_to = self.roll_from;
            self.roll_duration = 0.0;
        } else {
            self.roll_from = self.frame.roll_lanes.rem_euclid(8.0);
            let delta = (f64::from(lane) - self.roll_from + 4.0).rem_euclid(8.0) - 4.0;
            self.roll_to = self.roll_from + delta;
            self.frame.roll_lanes = self.roll_from;
            self.roll_duration = (0.2 * delta.abs()).max(0.1);
        }
    }

    fn adjust_speed(&mut self, steps: i32) {
        if self.frame.distance_m < f64::from(ROUTE.terminal_m) {
            self.frame.target_speed =
                (self.frame.target_speed + 0.5 * f64::from(steps)).clamp(1.0, MAX_SPEED_FACTOR);
        }
    }

    fn tick(&mut self) {
        if self.frame.finished != 0 {
            return;
        }
        if self.roll_elapsed < self.roll_duration {
            self.roll_elapsed = (self.roll_elapsed + STEP).min(self.roll_duration);
            let t = self.roll_elapsed / self.roll_duration;
            self.frame.roll_lanes =
                self.roll_from + (self.roll_to - self.roll_from) * t * t * (3.0 - 2.0 * t);
            self.frame.lane = ((self.frame.roll_lanes + 0.5).floor() as i32).rem_euclid(8);
        }

        let from = self.frame.distance_m;
        let stop = f64::from(ROUTE.stop_m);
        let remaining = stop - from;
        let target = BASE_SPEED * self.frame.target_speed;
        let ramp = if self.frame.speed_mps < BASE_SPEED * 0.6 {
            1.2
        } else {
            5.0
        };
        self.frame.speed_mps += (target - self.frame.speed_mps) * STEP * ramp;
        self.frame.speed_mps = self.frame.speed_mps.min((14.0 * remaining).sqrt());
        let progress = self.frame.speed_mps * STEP;
        let to = (from + progress).min(stop);
        self.frame.distance_m = to;
        self.frame.elapsed_s += if progress > remaining {
            STEP * remaining / progress
        } else {
            STEP
        };

        let scoring_distance = (to.min(f64::from(ROUTE.terminal_m)) - from).max(0.0);
        self.frame.score += scoring_distance
            * points_per_meter(
                self.frame.speed_mps / BASE_SPEED,
                self.frame.points_multiplier,
            );

        if let Some((&split, &merge)) = ROUTE
            .junctions_m
            .get(self.frame.junction as usize)
            .zip(ROUTE.merges_m.get(self.frame.junction as usize))
        {
            if from < f64::from(split) && to >= f64::from(split) {
                self.frame.branch = ROUTE.lane_branches[self.frame.lane as usize];
            }
            if to >= f64::from(merge) {
                self.frame.junction += 1;
                self.frame.branch = 0;
            }
        }

        while let Some(pill) = pill_at(self.next_pill) {
            if f64::from(pill.distance_m) > to {
                break;
            }
            self.next_pill += 1;
            if pill.branch == self.frame.branch
                && pill.lane == self.frame.lane
                && let Some(tally) = apply_pill(
                    pill.kind,
                    self.frame.target_speed,
                    self.frame.points_multiplier,
                )
                && tally.points_multiplier != self.frame.points_multiplier
            {
                self.frame.points_multiplier = tally.points_multiplier;
                self.frame.collected += 1;
                self.frame.last_pill_kind = pill.kind;
                self.frame.last_pill_index = self.next_pill - 1;
            }
        }
        if to >= stop {
            self.frame.finished = 1;
            self.frame.speed_mps = 0.0;
        }
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn tubecity_core_ride_create() -> *mut Ride {
    catch_unwind(|| Box::into_raw(Box::new(Ride::new()))).unwrap_or(std::ptr::null_mut())
}

#[unsafe(no_mangle)]
pub extern "C" fn tubecity_core_ride_create_practice(junction: u32) -> *mut Ride {
    catch_unwind(|| {
        Ride::practice(junction).map_or(std::ptr::null_mut(), |ride| Box::into_raw(Box::new(ride)))
    })
    .unwrap_or(std::ptr::null_mut())
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn tubecity_core_ride_destroy(ride: *mut Ride) {
    if !ride.is_null() {
        let _ = catch_unwind(AssertUnwindSafe(|| drop(unsafe { Box::from_raw(ride) })));
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn tubecity_core_ride_select_lane(
    ride: *mut Ride,
    lane: i32,
    snap: u32,
) -> i32 {
    if ride.is_null() || !(0..8).contains(&lane) || snap > 1 {
        return INVALID_ARGUMENT;
    }
    catch_unwind(AssertUnwindSafe(|| {
        unsafe { &mut *ride }.select_lane(lane, snap != 0);
        OK
    }))
    .unwrap_or(super::INTERNAL_ERROR)
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn tubecity_core_ride_adjust_speed(ride: *mut Ride, steps: i32) -> i32 {
    if ride.is_null() || !(-8..=8).contains(&steps) {
        return INVALID_ARGUMENT;
    }
    catch_unwind(AssertUnwindSafe(|| {
        unsafe { &mut *ride }.adjust_speed(steps);
        OK
    }))
    .unwrap_or(super::INTERNAL_ERROR)
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn tubecity_core_ride_step(
    ride: *mut Ride,
    ticks: u32,
    lane_steps: i32,
    output: *mut Snapshot,
) -> i32 {
    if ride.is_null() || output.is_null() || ticks > 120 || !(-3..=3).contains(&lane_steps) {
        return INVALID_ARGUMENT;
    }
    catch_unwind(AssertUnwindSafe(|| {
        // The caller exclusively owns the ride and supplies writable snapshot storage.
        let ride = unsafe { &mut *ride };
        ride.roll(lane_steps);
        for _ in 0..ticks {
            ride.tick();
        }
        unsafe { output.write(ride.frame) };
        OK
    }))
    .unwrap_or(super::INTERNAL_ERROR)
}

#[cfg(test)]
mod tests {
    use super::*;

    fn advance_to(ride: &mut Ride, distance: f64) {
        for _ in 0..240_000 {
            if ride.frame.distance_m >= distance {
                return;
            }
            ride.tick();
        }
        panic!("ride never reached {distance}");
    }

    #[test]
    fn red_pickup_doubles_points_without_changing_throttle() {
        let mut ride = Ride::new();
        ride.adjust_speed(1);
        ride.select_lane(1, true);
        advance_to(&mut ride, 268.0);
        assert_eq!(ride.frame.collected, 1);
        assert_eq!(ride.frame.points_multiplier, 2);
        assert_eq!(ride.frame.target_speed, 1.5);
        ride.select_lane(7, true);
        advance_to(&mut ride, 863.0);
        assert_eq!(ride.frame.branch, -1);
        advance_to(&mut ride, 2164.0);
        assert_eq!(ride.frame.branch, 0);
    }

    #[test]
    fn direct_lane_selection_uses_the_short_arc_and_can_preselect_at_departure() {
        let mut ride = Ride::new();
        ride.select_lane(7, true);
        assert_eq!(ride.frame.lane, 7);
        assert_eq!(ride.frame.elapsed_s, 0.0);
        ride.select_lane(0, false);
        assert_eq!(ride.roll_to, 8.0);
        for _ in 0..25 {
            ride.tick();
        }
        assert_eq!(ride.frame.lane, 0);
        ride.select_lane(4, false);
        for _ in 0..97 {
            ride.tick();
        }
        assert_eq!(ride.frame.lane, 4);
    }

    #[test]
    fn throttle_clamps_at_one_and_five_and_capped_reds_are_skipped() {
        let mut ride = Ride::new();
        ride.adjust_speed(-1);
        assert_eq!(ride.frame.target_speed, 1.0);
        ride.adjust_speed(8);
        ride.adjust_speed(1);
        assert_eq!(ride.frame.target_speed, 5.0);
        ride.select_lane(1, true);
        ride.frame.points_multiplier = 16;
        advance_to(&mut ride, 535.0);
        assert_eq!(ride.frame.collected, 0);
        assert!(ride.frame.speed_mps > 139.9);
        ride.adjust_speed(-1);
        assert_eq!(ride.frame.target_speed, 4.5);
        ride.adjust_speed(-8);
        assert_eq!(ride.frame.target_speed, 1.0);
        ride.frame.distance_m = f64::from(ROUTE.terminal_m);
        ride.adjust_speed(1);
        assert_eq!(ride.frame.target_speed, 1.0);
    }

    #[test]
    fn finishes_the_entire_course_and_freezes_the_result() {
        let mut ride = Ride::new();
        advance_to(&mut ride, f64::from(ROUTE.terminal_m) + 2.0);
        let score = ride.frame.score;
        advance_to(&mut ride, f64::from(ROUTE.stop_m));
        assert_eq!(ride.frame.finished, 1);
        assert_eq!(ride.frame.score, score);
        assert!(ride.frame.elapsed_s > 300.0);
        assert_eq!(ride.frame.junction, 24);
        let time = ride.frame.elapsed_s;
        ride.tick();
        assert_eq!(ride.frame.elapsed_s, time);
    }
}
