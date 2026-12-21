extends RefCounted

const Route = preload("res://route.gd")
const Network = preload("res://white_line/network.gd")
const SCALE := Network.SCALE
const LANES := Network.LANES
const SPEED_MAX := 1800.0
const ROLL_RATE := 14.0
const MAIN := Route.Branch.HARBOR
const RING := Route.Branch.LOOP
const NAMES := ["Main line", "Gardens", "Skyline", "Circle", "Forge", "Lift", "Falls", "Frost", "Prism", "Express"]
# First lane of each ten-lane exit, indexed by destination.
const EXITS := Network.EXITS
const SERVICES := ["Garden Line", "Sky Line", "Circle Line", "Free drive"]
const PLANS := [[1, 4, 7, 9], [2, 5, 6, 8], [3, 4, 6, 9], []]
const GATES := [9, 0, 1, 2, 3, 4, 5, 6, 7, 8]
const GRAVITY := 64.0

enum Phase { GRID, MOVING, PAUSED, ARRIVED }
var phase := Phase.GRID
var route: Network
var service := 0
var distance := 0.0
var travelled := 0.0
var seconds := 0.0
var speed := 0.0
var cruise := 650.0
var position := 0.0
var target := 0
var branch := MAIN
var visited := {}
var entry := ""
var entry_left := 0.0
var notice := ""
var notice_left := 0.0
var passes := 0
var jumps := 0
var flight := -1
var air_time := 0.0
var duration := 0.0
var arrival := 0
var launch := Vector3.ZERO
var velocity := Vector3.ZERO
var gravity := Vector3.ZERO

func _init(course: Network, line := 0) -> void:
	route = course
	service = line

func lane() -> int:
	return wrapi(roundi(position), 0, LANES)

func steer(direction: int) -> void:
	entry = ""
	# An arrow can also interrupt a long automatic crossing.
	if absf(wrapf(target - position, -50.0, 50.0)) > 3.0:
		target = lane()
	target = wrapi(target + direction, 0, LANES)

func digit(number: int) -> void:
	entry += str(number)
	entry_left = 1.5
	if entry.length() == 2:
		confirm()

func confirm() -> void:
	if not entry.is_empty():
		target = int(entry)
		entry = ""

func start() -> void:
	confirm()
	phase = Phase.MOVING

func segment() -> Dictionary:
	return route.segment(branch, distance)

func gate() -> int:
	var link: int = segment().link
	if link < 0:
		return 0 if branch == RING else -1
	return route.links[link].gate

func remaining(next: int) -> float:
	var left := Route.gate_mark(next) - distance
	return left + Route.LAP if left < 0 and branch == RING else left

func choices(next: int) -> Array:
	return Network.choices(branch,next)

static func first_lane(path: int) -> int:
	return EXITS[path]

static func lane_range(path: int) -> String:
	var first := first_lane(path)
	return "%02d–%02d" % [first, (first + 9) % LANES]

func destination(next: int, number: int) -> int:
	return Network.destination(branch,next,number)

func status(path: int) -> int:
	if visited.has(path):
		return 1
	if flight >= 0 and arrival == path:
		return 0
	if branch == RING:
		return 0
	if distance >= Route.gate_mark(GATES[path]):
		return -1
	return 0

func next_stop() -> int:
	for path in PLANS[service]:
		if status(path) == 0:
			return path
	return MAIN

func completed() -> int:
	var count := 0
	for path in PLANS[service]:
		if visited.has(path):
			count += 1
	return count

func advance(dt: float) -> void:
	if phase == Phase.PAUSED or phase == Phase.ARRIVED:
		return
	if not entry.is_empty():
		entry_left -= dt
		if entry_left <= 0.0:
			confirm()
	if phase != Phase.MOVING:
		return
	notice_left -= dt
	seconds += dt
	if flight >= 0:
		_fly(dt)
		return
	var delta := wrapf(float(target) - position, -50.0, 50.0)
	var step := minf(absf(delta), dt * minf(ROLL_RATE, 4.0 + absf(delta)*5.0))
	position = wrapf(position + signf(delta)*step, 0.0, LANES)
	speed = move_toward(speed, cruise, dt * (460.0 if cruise < speed else 320.0))
	var seg := segment()
	var metres := speed * dt
	var rate := Network.tangent(seg,distance).length()
	var left: float = (seg.end-distance)*rate
	if seg.link >= 0 and metres >= left and speed > 0.0:
		travelled += left
		distance = seg.end
		_launch(seg.link)
		_fly((metres-left)/speed)
		return
	travelled += metres
	distance += metres/rate
	if branch == RING and distance >= Route.LAP:
		distance -= Route.LAP
	if distance >= Network.FINISH:
		distance = Network.FINISH
		speed = 0.0
		phase = Phase.ARRIVED

func _launch(id: int) -> void:
	flight = id
	var link := route.links[id]
	arrival = destination(link.gate,lane())
	air_time = 0.0
	duration = Network.GAP / speed
	var outward := Network.radial(position)
	var offset := outward * (Network.RADIUS - Network.EYE)
	launch = Network.mouth(branch,link.mark) + offset
	var landing := Network.mouth(arrival,link.mark + Network.SPAN) + offset
	# Local gravity points back at the tile under the craft, even when inverted.
	# Limit the apex to 64 m at low speeds by reducing magnetic attraction.
	gravity = outward * minf(GRAVITY, 8.0*64.0/(duration*duration))
	velocity = (landing-launch)/duration - gravity*(0.5*duration)
	if link.gate >= 0:
		passes += 1
	jumps += 1

func flight_point(t: float) -> Vector3:
	return launch + velocity*t + gravity*(0.5*t*t)

func _fly(dt: float) -> void:
	var next_time := minf(duration,air_time+dt)
	travelled += flight_point(air_time).distance_to(flight_point(next_time))
	air_time = next_time
	var link := route.links[flight]
	distance = link.mark + Network.SPAN*(air_time/duration)
	if air_time >= duration:
		distance = link.mark + Network.SPAN
		branch = arrival
		visited[branch] = true
		notice = "Landed   /   " + NAMES[branch]
		notice_left = 1.7
		flight = -1

func pose() -> Transform3D:
	var outward := Network.radial(position)
	if flight >= 0:
		var level := Basis(Vector3.BACK,position*TAU/LANES)
		# Gently look into the receiving bore during a lateral jump.
		var shift: Vector2 = Network.CENTERS[arrival] - Network.CENTERS[branch]
		var focus := Vector3(shift.x,shift.y,-Network.GAP)
		var aim := Basis.looking_at(focus,level.y)
		var weight := sin(PI*air_time/duration)
		return Transform3D(level.slerp(aim,weight*weight),flight_point(air_time))
	var frame := Network.frame(segment(),distance)
	return Transform3D(frame.basis * Basis(Vector3.BACK,position*TAU/LANES),
		frame.origin + frame.basis*outward*(Network.RADIUS-Network.EYE))
