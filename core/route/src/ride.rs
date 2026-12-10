use super::{INVALID_ARGUMENT, OK, ROUTE, apply_pill, pill_at, points_per_meter};
use std::panic::{AssertUnwindSafe, catch_unwind};

const TICKS_PER_SECOND: f64 = 120.0;
const STEP: f64 = 1.0 / TICKS_PER_SECOND;
const BASE_SPEED: f64 = 28.0;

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

fn branch_for_lane(lane: i32) -> i32 {
    match lane {
        1..=3 => 1,
        5..=7 => -1,
        _ => 0,
    }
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
                finished: 0,
            },
            next_pill: 0,
            roll_from: 0.0,
            roll_to: 0.0,
            roll_elapsed: 0.0,
            roll_duration: 0.0,
        }
    }

    fn roll(&mut self, steps: i32) {
        if self.frame.finished != 0 || steps == 0 {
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
                self.frame.branch = branch_for_lane(self.frame.lane);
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
            {
                self.frame.target_speed = tally.speed;
                self.frame.points_multiplier = tally.points_multiplier;
                self.frame.collected += 1;
                self.frame.last_pill_kind = pill.kind;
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
pub unsafe extern "C" fn tubecity_core_ride_destroy(ride: *mut Ride) {
    if !ride.is_null() {
        let _ = catch_unwind(AssertUnwindSafe(|| drop(unsafe { Box::from_raw(ride) })));
    }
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
    fn collects_each_effect_on_the_correct_lane() {
        let mut ride = Ride::new();
        advance_to(&mut ride, 99.0);
        assert_eq!(ride.frame.target_speed, 1.5);
        ride.roll(1);
        advance_to(&mut ride, 159.0);
        assert_eq!(ride.frame.points_multiplier, 2);
        assert_eq!(ride.frame.target_speed, 1.5);
        ride.roll(1);
        advance_to(&mut ride, 219.0);
        assert_eq!(ride.frame.target_speed, 1.0);
        ride.roll(1);
        advance_to(&mut ride, 279.0);
        assert_eq!(ride.frame.target_speed, 1.5);
        ride.roll(3);
        advance_to(&mut ride, 339.0);
        assert_eq!(ride.frame.lane, 6);
        assert_eq!(ride.frame.target_speed, 1.0);
        assert_eq!(ride.frame.points_multiplier, 2);
        ride.roll(1);
        advance_to(&mut ride, 423.0);
        assert_eq!(ride.frame.branch, -1);
        let before = ride.frame.collected;
        advance_to(&mut ride, 572.0);
        assert_eq!(ride.frame.collected, before + 1);
        advance_to(&mut ride, 1441.0);
        assert_eq!(ride.frame.branch, 0);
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
