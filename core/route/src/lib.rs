use std::panic::{RefUnwindSafe, UnwindSafe, catch_unwind};

mod ride;

const LANE_COUNT: i32 = 8;
const SECTOR_LENGTH: u32 = stretch(8240);
const SECTORS: usize = 4;
const SECTOR_ENTRANCES: [[u32; 6]; SECTORS] = [
    [860, 2610, 4590, 6525, 8505, 10395],
    [510, 2080, 3930, 6270, 8145, 10650],
    [915, 2940, 4510, 6990, 8895, 10755],
    [465, 2190, 4380, 6300, 8445, 10530],
];
const SECTOR_EXITS: [[u32; 6]; SECTORS] = [
    [2160, 4140, 6075, 8055, 9945, 11880],
    [1630, 3480, 5820, 7530, 10200, 11850],
    [2490, 4060, 6540, 8445, 10305, 11925],
    [1680, 3930, 5850, 7995, 10080, 11925],
];
const JUNCTIONS_PER_SECTOR: usize = SECTOR_ENTRANCES[0].len();
const JUNCTIONS: usize = SECTORS * JUNCTIONS_PER_SECTOR;
// Slot positions retain the red pickups from the previous course.
const RED_SLOTS: [u32; JUNCTIONS] = [
    4, 3, 2, 1, 0, 4, 3, 2, 1, 0, 4, 3, 3, 1, 0, 4, 3, 2, 2, 0, 4, 3, 2, 1,
];
const JUNCTION_CLEARANCE: u32 = 320;
const POINT_PILL: u32 = 3;
const OK: i32 = 0;
const INVALID_ARGUMENT: i32 = 1;
const INTERNAL_ERROR: i32 = 2;
const MAX_SPEED_FACTOR: f64 = 5.0;
const MAX_POINTS_MULTIPLIER: u32 = 16;

#[repr(C)]
#[derive(Clone, Copy)]
pub struct Route {
    pub length_m: u32,
    pub start_m: u32,
    pub terminal_m: u32,
    pub stop_m: u32,
    pub lane_count: i32,
    pub pill_count: u32,
    pub lane_branches: [i32; LANE_COUNT as usize],
    pub junctions_m: [u32; JUNCTIONS],
    pub merges_m: [u32; JUNCTIONS],
}

const fn stretch(distance: u32) -> u32 {
    distance * 3 / 2
}

const fn sector_distances(local: [[u32; 6]; SECTORS]) -> [u32; JUNCTIONS] {
    let mut distances = [0; JUNCTIONS];
    let mut index = 0;
    while index < distances.len() {
        let sector = index / JUNCTIONS_PER_SECTOR;
        distances[index] =
            sector as u32 * SECTOR_LENGTH + local[sector][index % JUNCTIONS_PER_SECTOR];
        index += 1;
    }
    distances
}

const ROUTE: Route = Route {
    length_m: SECTOR_LENGTH * SECTORS as u32,
    start_m: stretch(24),
    terminal_m: SECTOR_LENGTH * (SECTORS as u32 - 1) + stretch(8110),
    stop_m: SECTOR_LENGTH * (SECTORS as u32 - 1) + stretch(8190),
    lane_count: LANE_COUNT,
    pill_count: JUNCTIONS as u32 + 1,
    lane_branches: [0, 1, 1, 1, 0, -1, -1, -1],
    junctions_m: sector_distances(SECTOR_ENTRANCES),
    merges_m: sector_distances(SECTOR_EXITS),
};

#[repr(C)]
#[derive(Clone, Copy)]
pub struct Pill {
    pub distance_m: u32,
    pub branch: i32,
    pub lane: i32,
    pub kind: u32,
}

#[repr(C)]
#[derive(Clone, Copy)]
pub struct Tally {
    pub speed: f64,
    pub points_multiplier: u32,
    pub points_per_meter: f64,
}

unsafe fn write_result<T: RefUnwindSafe>(
    output: *mut T,
    make_value: impl FnOnce() -> Option<T> + UnwindSafe,
) -> i32 {
    catch_unwind(move || {
        if output.is_null() {
            return INVALID_ARGUMENT;
        }
        let Some(value) = make_value() else {
            return INVALID_ARGUMENT;
        };
        // The C caller supplies aligned, writable storage for one T.
        unsafe { output.write(value) };
        OK
    })
    .unwrap_or(INTERNAL_ERROR)
}

/// # Safety
/// A non-null output must point to aligned, writable storage for one Pill.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn tubecity_core_get_pill(index: u32, output: *mut Pill) -> i32 {
    unsafe { write_result(output, || pill_at(index)) }
}

fn pill_at(index: u32) -> Option<Pill> {
    if index == 0 {
        return Some(Pill {
            distance_m: 264,
            branch: 0,
            lane: 1,
            kind: POINT_PILL,
        });
    }
    let junction = (index - 1) as usize;
    let marker = *RED_SLOTS.get(junction)?;
    let entry = ROUTE.junctions_m[junction];
    let span = ROUTE.merges_m[junction] - entry;
    let branch = if (marker as usize + junction).is_multiple_of(2) {
        -1
    } else {
        1
    };
    let lane_offset = ((marker as usize / 2 + junction) % 3) as i32;
    let lane = if branch < 0 {
        7 - lane_offset
    } else {
        1 + lane_offset
    };
    let distance_m = entry + JUNCTION_CLEARANCE + (span - 2 * JUNCTION_CLEARANCE) * marker / 4;
    Some(Pill {
        distance_m,
        branch,
        lane,
        kind: POINT_PILL,
    })
}

fn apply_pill(kind: u32, speed: f64, points_multiplier: u32) -> Option<Tally> {
    if kind != POINT_PILL
        || !(1.0..=MAX_SPEED_FACTOR).contains(&speed)
        || !(1..=MAX_POINTS_MULTIPLIER).contains(&points_multiplier)
    {
        return None;
    }
    let points_multiplier = (points_multiplier * 2).min(MAX_POINTS_MULTIPLIER);
    Some(Tally {
        speed,
        points_multiplier,
        points_per_meter: points_per_meter(speed, points_multiplier),
    })
}

fn points_per_meter(speed: f64, multiplier: u32) -> f64 {
    (10.0 / 28.0) * f64::from(multiplier) * (1.0 + 0.5 * (speed - 1.0).max(0.0))
}

/// # Safety
/// A non-null output must point to aligned, writable storage for one Tally.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn tubecity_core_apply_pill(
    kind: u32,
    speed: f64,
    points_multiplier: u32,
    output: *mut Tally,
) -> i32 {
    unsafe { write_result(output, || apply_pill(kind, speed, points_multiplier)) }
}

/// # Safety
/// A non-null output must point to aligned, writable storage for one Route.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn tubecity_core_get_route(output: *mut Route) -> i32 {
    unsafe { write_result(output, || Some(ROUTE)) }
}

/// # Safety
/// A non-null output must point to aligned, writable storage for one i32.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn tubecity_core_roll_lane(lane: i32, steps: i32, output: *mut i32) -> i32 {
    unsafe {
        write_result(output, || {
            ((0..LANE_COUNT).contains(&lane) && (-3..=3).contains(&steps))
                .then(|| (lane + steps).rem_euclid(LANE_COUNT))
        })
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn route_preserves_its_length_and_fork_reading_windows() {
        let mut output = Route {
            length_m: 0,
            ..ROUTE
        };
        assert_eq!(unsafe { tubecity_core_get_route(&mut output) }, OK);
        assert_eq!(output.length_m, 49440);
        assert_eq!(&output.junctions_m[..6], &SECTOR_ENTRANCES[0]);
        assert_eq!(&output.merges_m[..6], &SECTOR_EXITS[0]);
        assert_eq!(output.junctions_m[23], 47610);
        assert_eq!(output.stop_m, 49365);
        let mut previous_merge = output.start_m;
        for (&split, &merge) in output.junctions_m.iter().zip(&output.merges_m) {
            assert!(split - previous_merge >= 450);
            assert!(merge - split >= 2 * JUNCTION_CLEARANCE + 4 * 120);
            previous_merge = merge;
        }
        assert!(previous_merge < output.terminal_m);
        assert_eq!(
            unsafe { tubecity_core_get_route(std::ptr::null_mut()) },
            INVALID_ARGUMENT
        );
    }

    #[test]
    fn only_red_pills_remain_and_keep_clear_of_entries_and_exits() {
        assert_eq!(ROUTE.pill_count, 25);
        let mut previous_distance = ROUTE.start_m;
        for index in 0..ROUTE.pill_count {
            let mut pill = pill_at(index).unwrap();
            assert_eq!(unsafe { tubecity_core_get_pill(index, &mut pill) }, OK);
            assert_eq!(pill.kind, POINT_PILL);
            assert!(pill.distance_m - previous_distance >= 225);
            previous_distance = pill.distance_m;
            if index == 0 {
                assert_eq!((pill.branch, pill.lane), (0, 1));
                assert!(pill.distance_m < ROUTE.junctions_m[0]);
            } else {
                let junction = (index - 1) as usize;
                assert!(
                    (ROUTE.junctions_m[junction] + JUNCTION_CLEARANCE
                        ..=ROUTE.merges_m[junction] - JUNCTION_CLEARANCE)
                        .contains(&pill.distance_m)
                );
                assert!(matches!((pill.branch, pill.lane), (-1, 5..=7) | (1, 1..=3)));
            }
        }
        assert!(ROUTE.terminal_m - previous_distance >= JUNCTION_CLEARANCE);
        assert!(pill_at(ROUTE.pill_count).is_none());
    }

    #[test]
    fn red_pills_double_points_up_to_sixteen_at_any_valid_speed() {
        let initial = apply_pill(POINT_PILL, 1.0, 1).unwrap();
        let fast = apply_pill(POINT_PILL, 5.0, 8).unwrap();
        assert_eq!(initial.points_multiplier, 2);
        assert_eq!(fast.speed, 5.0);
        assert_eq!(fast.points_multiplier, 16);
        assert_eq!(
            apply_pill(POINT_PILL, 5.0, 16).unwrap().points_multiplier,
            16
        );
        assert!(fast.points_per_meter > initial.points_per_meter);
        assert!(apply_pill(0, 1.0, 1).is_none());
    }

    #[test]
    fn rolls_wrap_and_invalid_input_preserves_output() {
        let mut lane = 0;
        assert_eq!(unsafe { tubecity_core_roll_lane(0, -1, &mut lane) }, OK);
        assert_eq!(lane, 7);
        assert_eq!(unsafe { tubecity_core_roll_lane(7, 3, &mut lane) }, OK);
        assert_eq!(lane, 2);
        assert_eq!(
            unsafe { tubecity_core_roll_lane(2, 4, &mut lane) },
            INVALID_ARGUMENT
        );
        assert_eq!(lane, 2);
    }

    #[test]
    fn cargo_version_matches_cmake() {
        if let Ok(version) = std::env::var("TUBECITY_CMAKE_VERSION") {
            assert_eq!(env!("CARGO_PKG_VERSION"), version);
        }
    }
}
