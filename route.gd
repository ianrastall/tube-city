extends RefCounted

enum Branch { HARBOR, GARDENS, SKYLINE, LOOP, FORGE, LIFT, FALLS, FROST, PRISM, EXPRESS }
enum Pill { FASTER, SLOWER, POINTS, RESET, BOOST }

const RADIUS := 3.5
const LANES := 8
const LANE_ANGLE := TAU / LANES
const GARDENS_IN := 350.0
const SKYLINE_IN := 660.0
const GARDENS_OUT := 1060.0
const SKYLINE_OUT := 1370.0
const FINISH := 1570.0
const TOUR_FINISH := 8240.0
const RUNOUT := 120.0
const DEPART_RING := 1500.0
const SECTORS := [0.0, 1560.0, 3660.0, 5760.0]
const DISTRICTS := ["Harbor", "Foundry", "Glacier", "Aurora"]
const LIGHTS := [Color("#9adbd1"), Color("#ffae62"), Color("#64deff"), Color("#d1a3ff")]
# Start, rejoin, first exit lane, last exit lane. Gate numbers follow the three Harbor gates.
const FORKS := [
	Vector4i(1920, 2580, 5, 6), Vector4i(2940, 3600, 2, 3),
	Vector4i(4000, 4660, 6, 7), Vector4i(5040, 5700, 3, 4),
	Vector4i(6100, 6760, 1, 2), Vector4i(7160, 7820, 5, 6),
]
const MAIN_LINES := [2, 6, 3, 7, 5, 2]
const OFFSETS := [Vector2(-66, 0), Vector2(16, 74), Vector2(-12, -82),
	Vector2(65, -15), Vector2(48, 56), Vector2(-36, 38)]
const WORDS := ["zero", "one", "two", "three", "four", "five", "six", "seven"]
const SPARK_ORIGIN := 1390.0
const SAMPLE_STEP := 2.0
const LAP := 3600.0
const RING_RADIUS := LAP / TAU
const JUNCTIONS := [GARDENS_IN, SKYLINE_IN, 1260.0]
const STOPS := ["Gardens", "Skyline", "Docks"]
const JOIN_LANE := 1
const LEAVE_LANE := 7
const ISLAND := Vector3(RING_RADIUS, 46.0, 0.0)

const BRANCH_NAMES := ["Harbor", "Gardens", "Skyline", "Roundabout", "Forge", "Lift", "Falls", "Frost", "Prism", "Express"]
const BRANCH_COLORS := [Color("#92acbf"), Color("#a8be8f"), Color("#eca98c"), Color("#9adbd1"), Color("#ff8958"), Color("#ffd07e"), Color("#67edda"), Color("#6dabff"), Color("#ee95f4"), Color("#b2a1ff")]
const PILL_NAMES := ["Faster", "Slower", "Points", "Reset", "Boost"]
const PILL_SYMBOLS := ["+", "−", "×2", "↺", "»"]
const PILL_COLORS := [Color("#5de498"), Color("#75bcff"), Color("#ff7c80"), Color("#c6a0ff"), Color("#ffdc56")]

# Distance, path, lane, pill. The tutorial placements are authored for this section.
const PILLS := [
	Vector4i(88, Branch.HARBOR, 0, Pill.FASTER),
	Vector4i(176, Branch.HARBOR, 1, Pill.POINTS),
	Vector4i(232, Branch.HARBOR, 7, Pill.FASTER),
	Vector4i(450, Branch.HARBOR, 0, Pill.FASTER),
	Vector4i(536, Branch.HARBOR, 7, Pill.POINTS),
	Vector4i(610, Branch.GARDENS, 5, Pill.SLOWER),
	Vector4i(708, Branch.GARDENS, 6, Pill.POINTS),
	Vector4i(804, Branch.GARDENS, 5, Pill.POINTS),
	Vector4i(826, Branch.HARBOR, 1, Pill.RESET),
	Vector4i(898, Branch.GARDENS, 6, Pill.RESET),
	Vector4i(932, Branch.SKYLINE, 3, Pill.FASTER),
	Vector4i(974, Branch.HARBOR, 0, Pill.POINTS),
	Vector4i(1012, Branch.SKYLINE, 4, Pill.FASTER),
	Vector4i(1076, Branch.SKYLINE, 2, Pill.POINTS),
	Vector4i(1108, Branch.HARBOR, 7, Pill.SLOWER),
	Vector4i(1184, Branch.SKYLINE, 3, Pill.SLOWER),
	Vector4i(1218, Branch.HARBOR, 0, Pill.POINTS),
	Vector4i(1440, Branch.HARBOR, 1, Pill.RESET),
	Vector4i(498, Branch.LOOP, 1, Pill.FASTER),
	Vector4i(816, Branch.LOOP, 0, Pill.POINTS),
	Vector4i(960, Branch.LOOP, 1, Pill.FASTER),
	Vector4i(1340, Branch.LOOP, 1, Pill.FASTER),
	Vector4i(1450, Branch.LOOP, 0, Pill.POINTS),
	Vector4i(1610, Branch.LOOP, 6, Pill.SLOWER),
	Vector4i(1780, Branch.LOOP, 5, Pill.POINTS),
	Vector4i(1940, Branch.LOOP, 3, Pill.FASTER),
	Vector4i(2110, Branch.LOOP, 1, Pill.FASTER),
	Vector4i(2260, Branch.LOOP, 0, Pill.POINTS),
	Vector4i(2420, Branch.LOOP, 7, Pill.SLOWER),
	Vector4i(2600, Branch.LOOP, 6, Pill.POINTS),
	Vector4i(2760, Branch.LOOP, 4, Pill.RESET),
	Vector4i(2950, Branch.LOOP, 2, Pill.FASTER),
	Vector4i(3100, Branch.LOOP, 1, Pill.POINTS),
	Vector4i(3310, Branch.LOOP, 0, Pill.FASTER),
	Vector4i(3480, Branch.LOOP, 7, Pill.POINTS),
	Vector4i(164, Branch.LOOP, 6, Pill.SLOWER),
]

var _spine := PackedVector3Array()
var roundabout: bool
var tour: bool
var finish := FINISH
var pills: Array = []
var pill_groups: Dictionary = {}
var course_name: String


func _init(use_roundabout := true, full_length := false) -> void:
	tour = full_length
	roundabout = use_roundabout or tour
	course_name = "Grand Tour" if tour else ("Harbor Sprint" if roundabout else "Classic")
	finish = TOUR_FINISH if tour else FINISH
	pills = PILLS.duplicate()
	if tour:
		_build_extension()
	for i in pills.size():
		var key := floori(pills[i].x / 64.0)
		if not pill_groups.has(key):
			pill_groups[key] = []
		pill_groups[key].append(i)
	if roundabout:
		return
	var horizontal := Vector3.ZERO
	for i in range(-1, int((FINISH + 26.0) / SAMPLE_STEP) + 1):
		var s := float(i) * SAMPLE_STEP + SPARK_ORIGIN
		horizontal.y = 46.0 + 9.0 * sin(s / 380.0) + 4.0 * sin(s / 150.0 + 0.7) - 4.0 * sin(0.7)
		_spine.append(horizontal)
		var heading := 0.9 * sin(s / 420.0) + 0.5 * sin(s / 170.0 + 1.3) - 0.5 * sin(1.3)
		horizontal += Vector3(sin(heading), 0.0, -cos(heading)) * SAMPLE_STEP


func _build_extension() -> void:
	# Continue tangent to the harbor ring. Integrating unit steps keeps speed
	# consistent through the downhill chutes and reverse curves.
	var point := _circle(DEPART_RING, 45.0)
	for i in range(int((TOUR_FINISH - DEPART_RING + RUNOUT + 30.0) / SAMPLE_STEP) + 1):
		_spine.append(point)
		var d := (i + 0.5) * SAMPLE_STEP
		var turn := 0.54 * sin(d / 153.0) + 0.26 * sin(d / 72.0)
		var pitch := 0.22 * sin(d / 115.0) + 0.12 * sin(d / 62.0)
		var blend := smoothstep(0.0, 120.0, d) * (1.0 - smoothstep(6460.0, 6640.0, d))
		var heading := DEPART_RING / RING_RADIUS + turn * blend
		pitch *= blend
		point += Vector3(sin(heading) * cos(pitch), sin(pitch), -cos(heading) * cos(pitch)) * SAMPLE_STEP

	pills.append_array([Vector4i(1520, 0, 0, Pill.FASTER), Vector4i(1650, 0, 7, Pill.BOOST),
		Vector4i(1780, 0, 6, Pill.POINTS)])
	# Each alternate line has two gold boosts. The main line has a single
	# boost plus an extra opportunity to build up cruising speed.
	for i in FORKS.size():
		var f: Vector4i = FORKS[i]
		var side := Branch.FORGE + i
		var aim: int = MAIN_LINES[i]
		var step := 1 if i % 2 == 0 else -1
		for item in [
				Vector4i(95, 0, aim, Pill.FASTER), Vector4i(187, 0, 0 if i % 2 == 0 else 1, Pill.SLOWER),
				Vector4i(278, 0, aim + step, Pill.BOOST), Vector4i(400, 0, aim + step * 2, Pill.POINTS),
				Vector4i(485, 0, 7 if i % 2 == 0 else 0, Pill.RESET), Vector4i(565, 0, aim, Pill.FASTER),
				Vector4i(105, side, f.z, Pill.BOOST), Vector4i(210, side, f.w, Pill.FASTER),
				Vector4i(325, side, f.z + 2, Pill.POINTS), Vector4i(428, side, f.z, Pill.SLOWER),
				Vector4i(542, side, f.w + 2, Pill.BOOST), Vector4i(750, 0, (i + 2) % 8, Pill.FASTER),
				Vector4i(890, 0, (i * 3 + 4) % 8, Pill.POINTS)]:
			pills.append(Vector4i(f.x + item.x, item.y, wrapi(item.z, 0, LANES), item.w))
	pills.append(Vector4i(7990, Branch.HARBOR, 1, Pill.BOOST))


static func district(distance: float) -> int:
	for i in range(SECTORS.size() - 1, 0, -1):
		if distance >= SECTORS[i]:
			return i
	return 0


func next_gate(distance: float, branch: int) -> int:
	if branch != Branch.HARBOR and branch != Branch.LOOP:
		return -1
	var gate := next_junction(distance)
	if gate >= 0:
		return gate if roundabout or gate < 2 else -1
	if tour and branch == Branch.HARBOR:
		for i in FORKS.size():
			if distance < FORKS[i].x:
				return i + JUNCTIONS.size()
	return -1


static func gate_mark(gate: int) -> float:
	return JUNCTIONS[gate] if gate < JUNCTIONS.size() else FORKS[gate - JUNCTIONS.size()].x


static func gate_name(gate: int) -> String:
	return STOPS[gate] if gate < JUNCTIONS.size() else BRANCH_NAMES[Branch.FORGE + gate - JUNCTIONS.size()]


static func lane_destination(lane: int) -> int:
	if lane == 5 or lane == 6:
		return Branch.GARDENS
	if lane >= 2 and lane <= 4:
		return Branch.SKYLINE
	return Branch.HARBOR


static func next_junction(distance: float) -> int:
	for i in JUNCTIONS.size():
		if distance < JUNCTIONS[i]:
			return i
	return -1


static func junction_path(branch: int, lane: int, junction: int) -> int:
	if branch == Branch.LOOP:
		return Branch.HARBOR if lane == LEAVE_LANE else Branch.LOOP
	if junction >= JUNCTIONS.size():
		var index := junction - JUNCTIONS.size()
		var fork: Vector4i = FORKS[index]
		return Branch.FORGE + index if lane >= fork.z and lane <= fork.w else Branch.HARBOR
	if lane == JOIN_LANE:
		return Branch.LOOP
	var side := lane_destination(lane)
	if (junction == 0 and side == Branch.GARDENS) or (junction == 1 and side == Branch.SKYLINE):
		return side
	return Branch.HARBOR


func _base(distance: float) -> Vector3:
	if tour and distance >= DEPART_RING:
		var t := clampf((distance - DEPART_RING) / SAMPLE_STEP, 0.0, _spine.size() - 1.001)
		var j := floori(t)
		return _spine[j].lerp(_spine[j + 1], t - j)
	if roundabout:
		# Harbor curves away between interchanges. Its position and tangent
		# meet the same uninterrupted circle at each of the three gates.
		var gap := INF
		for mark in JUNCTIONS:
			gap = minf(gap, absf(distance - mark))
		var offset := 45.0 * smoothstep(0.0, 150.0, gap)
		return _circle(distance, offset)
	var sample := clampf(distance / SAMPLE_STEP + 1.0, 0.0, _spine.size() - 1.001)
	var index := floori(sample)
	return _spine[index].lerp(_spine[index + 1], sample - index)


static func _circle(distance: float, offset := 0.0) -> Vector3:
	var angle := distance / RING_RADIUS
	return ISLAND - Vector3(cos(angle), 0, sin(angle)) * (RING_RADIUS + offset)


func center(distance: float, branch: int) -> Vector3:
	if branch == Branch.LOOP:
		return _circle(distance)
	var point := _base(distance)
	if branch >= Branch.FORGE:
		var index := branch - Branch.FORGE
		var f: Vector4i = FORKS[index]
		var t := clampf(inverse_lerp(f.x, f.y, distance), 0.0, 1.0)
		var offset: Vector2 = OFFSETS[index] * pow(sin(PI * t), 2.0)
		var right := (_base(distance + 1.0) - _base(distance - 1.0)).cross(Vector3.UP).normalized()
		return point + right * offset.x + Vector3.UP * offset.y
	if branch == Branch.GARDENS and distance > GARDENS_IN and distance < GARDENS_OUT:
		var offset := sin(PI * inverse_lerp(GARDENS_IN, GARDENS_OUT, distance))
		var forward := (_base(distance + 1.0) - _base(distance - 1.0)).normalized()
		var spread := 55.0 * offset * offset
		if roundabout:
			spread = 58.0 * smoothstep(GARDENS_IN, 520.0, distance) * (1.0 - smoothstep(825.0, GARDENS_OUT, distance))
		point -= forward.cross(Vector3.UP).normalized() * spread
	elif branch == Branch.SKYLINE and distance > SKYLINE_IN and distance < SKYLINE_OUT:
		var offset := sin(PI * inverse_lerp(SKYLINE_IN, SKYLINE_OUT, distance))
		if roundabout:
			point.y += 36.0 * smoothstep(SKYLINE_IN, 810.0, distance) * (1.0 - smoothstep(1120.0, SKYLINE_OUT, distance))
		else:
			point.y += 24.0 * offset * offset
	return point


func tangent(distance: float, branch: int) -> Vector3:
	return (center(distance + 1.0, branch) - center(distance - 1.0, branch)) * 0.5


func frame(distance: float, branch: int) -> Transform3D:
	var forward := tangent(distance, branch).normalized()
	var right := forward.cross(Vector3.UP).normalized()
	return Transform3D(Basis(right, right.cross(forward), -forward), center(distance, branch))


static func radial(basis: Basis, angle: float) -> Vector3:
	return basis.x * sin(angle) - basis.y * cos(angle)
