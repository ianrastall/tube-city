extends RefCounted

const Route = preload("res://route.gd")
const BASE_SPEED := 28.0
const SPEED_CAP := 3.0
const POINTS_CAP := 32
const SECONDS_PER_LANE := 0.2

enum Phase { READY, RIDING, PAUSED, FINISHED, COUNTDOWN }

var phase := Phase.READY
var distance := 0.0
var previous_distance := 0.0
var angle := 0.0
var previous_angle := 0.0
var speed := 0.0
var finish_speed := 0.0
var boost_left := 0.0
var speed_level := 1.0
var multiplier := 1
var score := 0.0
var seconds := 0.0
var branch := Route.Branch.HARBOR
var chosen_branch := Route.Branch.HARBOR
var collected := PackedByteArray()
var route: Route
var _furthest := 0.0
var used_loop := false
var loop_metres := 0.0
var ring_metres := 0.0
var _paid_arcs := {}
var _roll_start := 0.0
var _roll_target := 0.0
var _roll_duration := 0.0
var _roll_time := 0.0


func _init(course: Route) -> void:
	route = course
	collected.resize(route.pills.size())


func set_grid_lane(number: int) -> void:
	angle = number * Route.LANE_ANGLE
	previous_angle = angle
	_roll_start = angle
	_roll_target = angle


func lane() -> int:
	return wrapi(floori(angle / Route.LANE_ANGLE + 0.5), 0, Route.LANES)


func roll(direction: int, count: int) -> void:
	_roll_start = angle
	_roll_target += direction * clampi(count, 1, 3) * Route.LANE_ANGLE
	_roll_time = 0.0
	_roll_duration = maxf(0.1, SECONDS_PER_LANE * absf(_roll_target - angle) / Route.LANE_ANGLE)


func tick(dt: float) -> int:
	previous_distance = distance
	previous_angle = angle
	if phase != Phase.RIDING:
		return -1

	_roll_time = minf(_roll_time + dt, _roll_duration)
	if _roll_duration > 0.0:
		var progress := _roll_time / _roll_duration
		angle = lerpf(_roll_start, _roll_target, smoothstep(0.0, 1.0, progress))

	boost_left = maxf(0.0, boost_left - dt)
	var target := speed_level + (0.8 if boost_left > 0.0 else 0.0)
	var response := 1.2 if speed < BASE_SPEED * 0.6 else 5.0
	speed = lerpf(speed, BASE_SPEED * target, minf(1.0, dt * response))
	var on_loop := branch == Route.Branch.LOOP
	if not on_loop and not route.tour:
		speed = minf(speed, sqrt(14.0 * (route.finish - distance)))
	var metres := speed * dt
	distance += metres / route.tangent(distance, branch).length()
	seconds += dt
	var fresh := 0.0
	if on_loop:
		loop_metres += metres
		ring_metres += metres
		var leg := Route.leg_at(previous_distance)
		var arc := route.next_gate(previous_distance, branch)
		if arc < 0:
			arc = leg * Route.GATES
		if not _paid_arcs.has(arc):
			fresh = metres
		if distance >= leg * Route.LEG + Route.LAP:
			distance -= Route.LAP
			previous_distance -= Route.LAP
		if crossed(Route.gate_mark(arc)):
			_paid_arcs[arc] = true
	else:
		distance = minf(route.finish, distance)
		if distance > _furthest:
			fresh = metres * (distance - maxf(previous_distance, _furthest)) / (distance - previous_distance)
			_furthest = distance
	score += fresh * (10.0 / BASE_SPEED) * multiplier * (1.0 + 0.5 * maxf(0.0, speed / BASE_SPEED - 1.0))

	var active_lane := lane()
	if route.roundabout and (branch == Route.Branch.HARBOR or on_loop):
		var gate := route.next_gate(previous_distance, branch)
		if gate >= 0 and crossed(Route.gate_mark(gate)):
			branch = Route.junction_path(branch, active_lane, gate)
			if branch == Route.Branch.LOOP:
				if not on_loop:
					ring_metres = 0.0
				used_loop = true
			elif branch != Route.Branch.HARBOR:
				chosen_branch = branch
	elif not route.roundabout and branch == Route.Branch.HARBOR:
		var side := Route.lane_destination(active_lane)
		if (crossed(Route.GARDENS_IN) and side == Route.Branch.GARDENS) or (crossed(Route.SKYLINE_IN) and side == Route.Branch.SKYLINE):
			branch = side
			chosen_branch = branch
	if branch >= Route.Branch.FORGE and crossed(Route.FORKS[branch - Route.Branch.FORGE].y):
		branch = Route.Branch.HARBOR
	if (branch == Route.Branch.GARDENS and crossed(Route.GARDENS_OUT)) or (branch == Route.Branch.SKYLINE and crossed(Route.SKYLINE_OUT)):
		branch = Route.Branch.HARBOR

	var end_margin := 0.0 if route.tour else 0.05
	if branch != Route.Branch.LOOP and route.finish - distance <= end_margin:
		finish_speed = speed
		distance = route.finish
		speed = 0.0
		phase = Phase.FINISHED

	# Include every crossed bucket, including on the inside of a tight bend.
	if floori(previous_distance) == floori(distance):
		return -1
	for bucket in range(floori((floorf(previous_distance) + 1.0) / 64.0), floori(distance / 64.0) + 1):
		for i in route.pill_groups.get(bucket, []):
			var item: Vector4i = route.pills[i]
			if not collected[i] and item.y == branch and item.z == active_lane and crossed(item.x):
				_apply_pill(item.w)
				collected[i] = 1
				return i
	return -1


func crossed(mark: float) -> bool:
	return previous_distance < mark and distance >= mark


func _apply_pill(kind: int) -> void:
	match kind:
		Route.Pill.FASTER:
			speed_level = minf(SPEED_CAP, speed_level + 0.5)
		Route.Pill.SLOWER:
			speed_level = maxf(1.0, speed_level - 0.5)
		Route.Pill.POINTS:
			multiplier = mini(POINTS_CAP, multiplier * 2)
		Route.Pill.RESET:
			speed_level = 1.0
			boost_left = 0.0
		Route.Pill.BOOST:
			boost_left = 3.0
