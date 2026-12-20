extends RefCounted

enum Branch { HARBOR, GARDENS, SKYLINE, LOOP }
enum Pill { FASTER, SLOWER, POINTS, RESET }

const RADIUS := 3.5
const LANES := 8
const LANE_ANGLE := TAU / LANES
const GARDENS_IN := 350.0
const SKYLINE_IN := 660.0
const GARDENS_OUT := 1060.0
const SKYLINE_OUT := 1370.0
const FINISH := 1570.0
const SPARK_ORIGIN := 1390.0
const SAMPLE_STEP := 2.0
const LAP := 3600.0
const RING_RADIUS := LAP / TAU
const JUNCTIONS := [GARDENS_IN, SKYLINE_IN, 1260.0]
const STOPS := ["Gardens", "Skyline", "Docks"]
const JOIN_LANE := 1
const LEAVE_LANE := 7
const ISLAND := Vector3(RING_RADIUS, 46.0, 0.0)

const BRANCH_NAMES := ["Harbor", "Gardens", "Skyline", "Roundabout"]
const BRANCH_COLORS := [Color("#92acbf"), Color("#a8be8f"), Color("#eca98c"), Color("#9adbd1")]
const PILL_NAMES := ["Faster", "Slower", "Points", "Reset"]
const PILL_SYMBOLS := ["+", "−", "×2", "↺"]
const PILL_COLORS := [Color("#5de498"), Color("#75bcff"), Color("#ff7c80"), Color("#c6a0ff")]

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


func _init(use_roundabout := true) -> void:
	roundabout = use_roundabout
	if roundabout:
		return
	var horizontal := Vector3.ZERO
	for i in range(-1, int((FINISH + 26.0) / SAMPLE_STEP) + 1):
		var s := float(i) * SAMPLE_STEP + SPARK_ORIGIN
		horizontal.y = 46.0 + 9.0 * sin(s / 380.0) + 4.0 * sin(s / 150.0 + 0.7) - 4.0 * sin(0.7)
		_spine.append(horizontal)
		var heading := 0.9 * sin(s / 420.0) + 0.5 * sin(s / 170.0 + 1.3) - 0.5 * sin(1.3)
		horizontal += Vector3(sin(heading), 0.0, -cos(heading)) * SAMPLE_STEP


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
	if lane == JOIN_LANE:
		return Branch.LOOP
	var side := lane_destination(lane)
	if (junction == 0 and side == Branch.GARDENS) or (junction == 1 and side == Branch.SKYLINE):
		return side
	return Branch.HARBOR


func _base(distance: float) -> Vector3:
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
