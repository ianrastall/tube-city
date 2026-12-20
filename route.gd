extends RefCounted

enum Branch { HARBOR, GARDENS, SKYLINE, LOOP, FORGE, LIFT, FALLS, FROST, PRISM, EXPRESS }
enum Course { GRAND_TOUR, CITY_DASH, SPRINT, CLASSIC }
const COURSES := ["Grand Tour", "City Dash", "Harbor Sprint", "Classic"]
enum Pill { FASTER, SLOWER, POINTS, RESET, BOOST }

const RADIUS := 3.5
const LANES := 8
const LANE_ANGLE := TAU / LANES
const GARDENS_IN := 350.0
const SKYLINE_IN := 660.0
const GARDENS_OUT := 1060.0
const SKYLINE_OUT := 1370.0
const FINISH := 1570.0
const LEG := 8240
const LEGS := 6
const GATES := 9
const TOUR_FINISH := float(LEG * LEGS)
const RUNOUT := 120.0
const DEPART_RING := 1500.0
const SECTORS := [0.0, 1560.0, 3660.0, 5760.0, 8240.0, 16480.0, 24720.0, 32960.0, 41200.0]
const DISTRICTS := ["Harbor", "Foundry", "Glacier", "Aurora", "Delta", "Magma", "Reef", "Summit", "Metro"]
const LIGHTS := [Color("#9adbd1"), Color("#ffae62"), Color("#64deff"), Color("#d1a3ff"),
	Color("#62f4af"), Color("#ff8165"), Color("#61eaff"), Color("#ffe497"), Color("#ff98ca")]
const LEG_NAMES := ["Harbor", "Delta", "Magma", "Reef", "Summit", "Metro"]
const GATE_NAMES := [
	["Gardens", "Skyline", "Docks"], ["Inlet", "Weir", "Locks"], ["Kiln", "Caldera", "Crater"],
	["Tide", "Shoal", "Lagoon"], ["Pass", "Ridge", "Peak"], ["West End", "Central", "East End"],
]
# Ring entrances followed by six independent bypasses in each leg.
const RINGS := [[350, 660, 1260], [300, 800, 1300], [370, 750, 1210],
	[290, 700, 1330], [400, 880, 1320], [320, 810, 1270]]
const FORKS_PER_LEG := 6
# Absolute entrance and merge markers, then the two exit lanes.
const FORKS := [
	# Harbor
	Vector4i(1920, 2580, 5, 6), Vector4i(2940, 3600, 2, 3),
	Vector4i(4000, 4660, 6, 7), Vector4i(5040, 5700, 3, 4),
	Vector4i(6100, 6760, 1, 2), Vector4i(7160, 7820, 5, 6),
	# Delta
	Vector4i(10080, 10740, 2, 3), Vector4i(11120, 11780, 5, 6),
	Vector4i(12160, 12820, 3, 4), Vector4i(13260, 13920, 6, 7),
	Vector4i(14250, 14910, 4, 5), Vector4i(15340, 16000, 1, 2),
	# Magma
	Vector4i(18490, 19150, 6, 7), Vector4i(19470, 20130, 1, 2),
	Vector4i(20430, 21090, 5, 6), Vector4i(21350, 22010, 2, 3),
	Vector4i(22440, 23100, 4, 5), Vector4i(23660, 24320, 3, 4),
	# Reef
	Vector4i(26600, 27260, 3, 4), Vector4i(27580, 28240, 6, 7),
	Vector4i(28770, 29430, 2, 3), Vector4i(29810, 30470, 5, 6),
	Vector4i(30770, 31430, 1, 2), Vector4i(31840, 32500, 4, 5),
	# Summit
	Vector4i(34910, 35570, 1, 2), Vector4i(36020, 36680, 4, 5),
	Vector4i(37040, 37700, 6, 7), Vector4i(38060, 38720, 3, 4),
	Vector4i(39140, 39800, 5, 6), Vector4i(40160, 40820, 2, 3),
	# Metro
	Vector4i(43100, 43760, 4, 5), Vector4i(44110, 44770, 3, 4),
	Vector4i(45140, 45800, 1, 2), Vector4i(46210, 46870, 5, 6),
	Vector4i(47310, 47970, 2, 3), Vector4i(48340, 49000, 6, 7),
]
const OFFSETS := [Vector2(-66, 0), Vector2(16, 74), Vector2(-12, -82),
	Vector2(65, -15), Vector2(48, 56), Vector2(-36, 38)]
const WORDS := ["zero", "one", "two", "three", "four", "five", "six", "seven"]
const SPARK_ORIGIN := 1390.0
const SAMPLE_STEP := 2.0
const LAP := 3600.0
const RING_RADIUS := LAP / TAU
const JUNCTIONS := [GARDENS_IN, SKYLINE_IN, 1260.0]
const STOPS := GATE_NAMES[0]
const JOIN_LANE := 1
const LEAVE_LANE := 7
const ISLAND := Vector3(RING_RADIUS, 46.0, 0.0)

const BRANCH_NAMES := ["Harbor", "Gardens", "Skyline", "Roundabout", "Forge", "Lift", "Falls", "Frost", "Prism", "Express",
	"Marsh", "Canal", "Willow", "Bank", "Flood", "Jetty",
	"Ember", "Vent", "Cinder", "Lava", "Core", "Ash",
	"Coral", "Drift", "Deep", "Pearl", "Kelp", "Trench",
	"Cliff", "Spire", "Cloud", "Crest", "Vista", "Slope",
	"Arc", "Plaza", "Tower", "Rail", "Vault", "Quay"]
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

var _rings: Array[Transform3D] = []
var _spine := PackedVector3Array()
var roundabout: bool
var tour: bool
var finish := FINISH
var pills: Array = []
var pill_groups: Dictionary = {}
var course_name: String
var record_key: String
var course: Course
var leg_count: int


func _init(mode := Course.GRAND_TOUR) -> void:
	course = mode
	course_name = COURSES[mode]
	leg_count = LEGS if mode == Course.GRAND_TOUR else 1
	tour = mode == Course.GRAND_TOUR or mode == Course.CITY_DASH
	roundabout = mode != Course.CLASSIC
	# Keep records set on the original 8.24 km course under their old key.
	record_key = course_name
	if mode == Course.GRAND_TOUR:
		record_key = "Grand Tour 49.44"
	elif mode == Course.CITY_DASH:
		record_key = "Grand Tour"
	finish = LEG * leg_count if tour else FINISH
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
	# Each new ring starts tangent to the previous straight. Alternate the turn
	# direction so the track winds forward without folding back through itself.
	var origin := _circle(0, 45)
	var heading := 0.0
	for leg in leg_count:
		var hand := 1.0 if leg % 2 == 0 else -1.0
		var basis := Basis(Vector3.UP, -heading).scaled_local(Vector3(hand, 1, 1))
		var placement := Transform3D(basis, origin - basis * _circle(0, 45))
		_rings.append(placement)
		for d in range(0, int(DEPART_RING), int(SAMPLE_STEP)):
			var gap := INF
			for mark in RINGS[leg]:
				gap = minf(gap, absf(d - mark))
			_spine.append(placement * _circle(d, 45.0 * smoothstep(0.0, 150.0, gap)))
		origin = placement * _circle(DEPART_RING, 45.0)
		heading += hand * DEPART_RING / RING_RADIUS
		var extent := LEG + (int(RUNOUT) + 30 if leg == leg_count - 1 else 0)
		for i in range(int(DEPART_RING), extent, int(SAMPLE_STEP)):
			_spine.append(origin)
			var d := i + 1.0 - DEPART_RING
			var blend := smoothstep(0, 120, d) * (1.0 - smoothstep(6460, 6640, d))
			var yaw := heading + blend * (0.54 * sin(d / (153 + 12 * leg) + leg) + 0.26 * sin(d / (72 + leg * 4)))
			var pitch := blend * (0.22 * sin(d / (115 + leg * 13)) + 0.12 * sin(d / 62 + leg))
			if leg == 4:
				pitch += 0.22 * sin(TAU * d / (LEG - DEPART_RING)) * blend
			origin += Vector3(sin(yaw) * cos(pitch), sin(pitch), -cos(yaw) * cos(pitch)) * SAMPLE_STEP

	for leg in range(1, leg_count):
		var base := LEG * leg
		for item: Vector4i in PILLS:
			if item.y == Branch.LOOP:
				var kind := item.w
				if item.x in [498, 960, 2110, 3310]:
					kind = Pill.BOOST
				pills.append(Vector4i(base + item.x, Branch.LOOP, (item.z + leg) % LANES, kind))
		# The outer line offers a recovery route and the inner loop has more boosts.
		for item in [Vector3i(115, 0, Pill.FASTER), Vector3i(215, 5, Pill.POINTS),
				Vector3i(490, 2, Pill.BOOST), Vector3i(620, 4, Pill.POINTS),
				Vector3i(990, 6, Pill.FASTER), Vector3i(1110, 0, Pill.BOOST),
				Vector3i(1430, 7, Pill.FASTER), Vector3i(1620, 3, Pill.POINTS)]:
			pills.append(Vector4i(base + item.x, 0, (item.y + leg) % LANES, item.z))
	pills.append_array([Vector4i(1520, 0, 0, Pill.FASTER), Vector4i(1650, 0, 7, Pill.BOOST),
		Vector4i(1780, 0, 6, Pill.POINTS)])
	# Each alternate line has two gold boosts. The main line has a single
	# boost plus an extra opportunity to build up cruising speed.
	for i in leg_count * FORKS_PER_LEG:
		var f: Vector4i = FORKS[i]
		var side := Branch.FORGE + i
		var aim := main_lane(i)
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
	for leg in leg_count:
		pills.append(Vector4i(leg * LEG + 7990, Branch.HARBOR, 1, Pill.BOOST))


static func main_lane(index: int) -> int:
	if index < FORKS_PER_LEG:
		return [2, 6, 3, 7, 5, 2][index]
	var fork: Vector4i = FORKS[index]
	return 5 if fork.z <= 3 else 2


static func branch_color(path: int) -> Color:
	if path < BRANCH_COLORS.size():
		return BRANCH_COLORS[path]
	return Color.from_hsv(fposmod(0.17 + path * 0.382, 1.0), 0.46, 1.0)


static func leg_at(distance: float) -> int:
	return clampi(floori(distance / LEG), 0, LEGS - 1)


func area_at(distance: float) -> int:
	if not tour:
		return 0
	if course == Course.CITY_DASH:
		return mini(3, district(distance))
	return district(distance)


static func ring_gate(gate: int) -> bool:
	return gate >= 0 and gate % GATES < JUNCTIONS.size()


static func fork_index(gate: int) -> int:
	return floori(float(gate) / GATES) * FORKS_PER_LEG + gate % GATES - JUNCTIONS.size()


static func fork_gate(index: int) -> int:
	return floori(float(index) / FORKS_PER_LEG) * GATES + JUNCTIONS.size() + index % FORKS_PER_LEG


static func district(distance: float) -> int:
	for i in range(SECTORS.size() - 1, 0, -1):
		if distance >= SECTORS[i]:
			return i
	return 0


func next_gate(distance: float, branch: int) -> int:
	if branch != Branch.HARBOR and branch != Branch.LOOP:
		return -1
	var leg := mini(leg_at(distance), leg_count - 1)
	var start := leg * GATES
	for i in JUNCTIONS.size():
		if distance < leg * LEG + RINGS[leg][i]:
			return start + i if roundabout or i < 2 else -1
	if not tour or branch == Branch.LOOP:
		return -1
	for i in FORKS_PER_LEG:
		if distance < FORKS[leg * FORKS_PER_LEG + i].x:
			return start + JUNCTIONS.size() + i
	return start + GATES if leg + 1 < leg_count else -1


static func gate_mark(gate: int) -> float:
	if ring_gate(gate):
		var leg := floori(float(gate) / GATES)
		return leg * LEG + RINGS[leg][gate % GATES]
	return FORKS[fork_index(gate)].x


static func gate_name(gate: int) -> String:
	if ring_gate(gate):
		return GATE_NAMES[floori(float(gate) / GATES)][gate % GATES]
	return BRANCH_NAMES[Branch.FORGE + fork_index(gate)]


static func lane_destination(lane: int) -> int:
	if lane == 5 or lane == 6:
		return Branch.GARDENS
	if lane >= 2 and lane <= 4:
		return Branch.SKYLINE
	return Branch.HARBOR


static func junction_path(branch: int, lane: int, junction: int) -> int:
	if branch == Branch.LOOP:
		return Branch.HARBOR if lane == LEAVE_LANE else Branch.LOOP
	if not ring_gate(junction):
		var index := fork_index(junction)
		var fork: Vector4i = FORKS[index]
		return Branch.FORGE + index if lane >= fork.z and lane <= fork.w else Branch.HARBOR
	if lane == JOIN_LANE:
		return Branch.LOOP
	var side := lane_destination(lane)
	if (junction == 0 and side == Branch.GARDENS) or (junction == 1 and side == Branch.SKYLINE):
		return side
	return Branch.HARBOR


func _base(distance: float) -> Vector3:
	if tour and distance >= 0.0:
		var t := clampf(distance / SAMPLE_STEP, 0.0, _spine.size() - 1.001)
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
		if tour:
			# The interpolated first frame after wrapping can be just below zero.
			var leg := clampi(roundi(distance / LEG), 0, leg_count - 1)
			return _rings[leg] * _circle(distance - LEG * leg)
		return _circle(distance)
	var point := _base(distance)
	if branch >= Branch.FORGE:
		var index := branch - Branch.FORGE
		var f: Vector4i = FORKS[index]
		var t := clampf(inverse_lerp(f.x, f.y, distance), 0.0, 1.0)
		var shape: Vector2 = OFFSETS[index % FORKS_PER_LEG]
		var offset := shape.rotated(leg_at(distance) * 0.96) * pow(sin(PI * t), 2.0)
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
