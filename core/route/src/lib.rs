use std::panic::{RefUnwindSafe, UnwindSafe, catch_unwind};

mod ride;

const LANE_COUNT: i32 = 8;
const SECTOR_LENGTH: u32 = 8240;
const SECTORS: usize = 4;
const SECTOR_ENTRANCES: [[u32; 6]; SECTORS] = [
    [420, 1740, 3060, 4350, 5670, 6930],
    [340, 1230, 2580, 4060, 5430, 7070],
    [610, 1910, 2950, 4650, 5900, 7130],
    [310, 1460, 2860, 4150, 5620, 6980],
];
const SECTOR_EXITS: [[u32; 6]; SECTORS] = [
    [1440, 2760, 4050, 5370, 6630, 7920],
    [990, 2320, 3880, 5020, 6800, 7900],
    [1660, 2690, 4360, 5630, 6870, 7950],
    [1120, 2620, 3900, 5330, 6720, 7950],
];
const JUNCTIONS_PER_SECTOR: usize = SECTOR_ENTRANCES[0].len();
const JUNCTIONS: usize = SECTORS * JUNCTIONS_PER_SECTOR;
const STARTER_PILLS: [(u32, i32, u32); 8] = [
    (72, 0, 0),
    (133, 0, 3),
    (184, 1, 0),
    (228, 1, 1),
    (268, 7, 2),
    (310, 7, 3),
    (351, 0, 0),
    (388, 0, 3),
];
const OK: i32 = 0;
const INVALID_ARGUMENT: i32 = 1;
const INTERNAL_ERROR: i32 = 2;

#[repr(C)]
#[derive(Clone, Copy)]
pub struct Route {
    pub length_m: u32,
    pub start_m: u32,
    pub terminal_m: u32,
    pub stop_m: u32,
    pub lane_count: i32,
    pub pill_count: u32,
    pub junctions_m: [u32; JUNCTIONS],
    pub merges_m: [u32; JUNCTIONS],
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
    start_m: 24,
    terminal_m: SECTOR_LENGTH * (SECTORS as u32 - 1) + 8110,
    stop_m: SECTOR_LENGTH * (SECTORS as u32 - 1) + 8190,
    lane_count: LANE_COUNT,
    pill_count: (JUNCTIONS * 4 + STARTER_PILLS.len()) as u32,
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
    if let Some(&(distance_m, lane, kind)) = STARTER_PILLS.get(index as usize) {
        return Some(Pill {
            distance_m,
            branch: 0,
            lane,
            kind,
        });
    }
    let index = index - STARTER_PILLS.len() as u32;
    let junction = (index / 4) as usize;
    let entry = *ROUTE.junctions_m.get(junction)?;
    let span = ROUTE.merges_m[junction] - entry;
    let marker = index % 4;
    let later = marker >= 2;
    let branch = if marker.is_multiple_of(2) { -1 } else { 1 };
    let offset = if later { span * 2 / 3 } else { span / 3 };
    // The same side has both pills within one roll of its entry lanes. Rotating the
    // four effects makes successive junctions favor different routes.
    let lane = match (branch, later) {
        (-1, false) => 7,
        (-1, true) => 6,
        (1, false) => 1,
        _ => 2,
    };
    Some(Pill {
        distance_m: entry + offset,
        branch,
        lane,
        kind: (marker + junction as u32) % 4,
    })
}

fn apply_pill(kind: u32, speed: f64, points_multiplier: u32) -> Option<Tally> {
    if !(1.0..=3.0).contains(&speed) || !(1..=32).contains(&points_multiplier) {
        return None;
    }
    let (speed, points_multiplier) = match kind {
        0 => ((speed + 0.5).min(3.0), points_multiplier),
        1 => ((speed - 0.5).max(1.0), points_multiplier),
        2 => (1.0, points_multiplier),
        3 => (speed, (points_multiplier * 2).min(32)),
        _ => return None,
    };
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
    fn route_extends_the_draft_profile() {
        let mut output = Route {
            length_m: 0,
            ..ROUTE
        };
        assert_eq!(unsafe { tubecity_core_get_route(&mut output) }, OK);
        assert_eq!(output.length_m, 32960);
        assert_eq!(&output.junctions_m[..6], &SECTOR_ENTRANCES[0]);
        assert_eq!(&output.merges_m[..6], &SECTOR_EXITS[0]);
        assert_eq!(output.junctions_m[23], 31700);
        assert_eq!(output.stop_m, 32910);
        for (index, (&split, &merge)) in output.junctions_m.iter().zip(&output.merges_m).enumerate()
        {
            assert!(split < merge);
            assert!(
                merge
                    < output
                        .junctions_m
                        .get(index + 1)
                        .copied()
                        .unwrap_or(output.terminal_m)
            );
        }
        assert_eq!(
            unsafe { tubecity_core_get_route(std::ptr::null_mut()) },
            INVALID_ARGUMENT
        );
    }

    #[test]
    fn pills_are_on_branches_and_all_effects_are_present() {
        let mut pill = Pill {
            distance_m: 0,
            branch: 0,
            lane: 0,
            kind: 0,
        };
        let mut counts = [0; 4];
        for index in STARTER_PILLS.len() as u32..ROUTE.pill_count {
            assert_eq!(unsafe { tubecity_core_get_pill(index, &mut pill) }, OK);
            let junction = (index as usize - STARTER_PILLS.len()) / 4;
            assert!(
                (ROUTE.junctions_m[junction]..ROUTE.merges_m[junction]).contains(&pill.distance_m)
            );
            counts[pill.kind as usize] += 1;
        }
        assert_eq!(counts, [24; 4]);
        assert_eq!(
            unsafe { tubecity_core_get_pill(ROUTE.pill_count, &mut pill) },
            INVALID_ARGUMENT
        );
    }

    #[test]
    fn speed_and_red_pills_raise_tally_independently() {
        let mut tally = Tally {
            speed: 1.0,
            points_multiplier: 1,
            points_per_meter: 0.0,
        };
        assert_eq!(
            unsafe { tubecity_core_apply_pill(0, 1.0, 1, &mut tally) },
            OK
        );
        assert_eq!(tally.speed, 1.5);
        assert!(tally.points_per_meter > 10.0 / 28.0);
        assert_eq!(
            unsafe { tubecity_core_apply_pill(1, 1.5, 1, &mut tally) },
            OK
        );
        assert_eq!(tally.speed, 1.0);
        assert_eq!(
            unsafe { tubecity_core_apply_pill(3, 2.5, 2, &mut tally) },
            OK
        );
        assert_eq!(tally.points_multiplier, 4);
        assert_eq!(
            unsafe { tubecity_core_apply_pill(2, 2.5, 4, &mut tally) },
            OK
        );
        assert_eq!(tally.speed, 1.0);
        assert_eq!(tally.points_multiplier, 4);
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
