extends RefCounted

const Route = preload("res://route.gd")
const Network = preload("res://white_line/network.gd")
const SCALE := Network.SCALE
const LANES := Network.LANES
# SI units. Speed is the forward component in the local tunnel frame.
const MASS := 1200.0
const G := 9.80665
const GRAVITY := Vector3.DOWN * G
const AIR_DENSITY := 0.02
const DRAG_AREA := 0.6
const THRUST_RATING := 26000.0
const RIDE_RADIUS := Network.RADIUS - Network.EYE
const LANE_WIDTH := TAU * RIDE_RADIUS / LANES
const SPEED_MAX := 200.0
const DEFAULT_CRUISE := 150.0
const SPEED_STEP := 10.0
const DRIVE_ACCEL := 3.0
const BRAKE := 3.5
const PLAN_BRAKE := 1.9
const DRIVE_JERK := 2.0
const TURN_SPEED := 16.0
const TURN_ACCEL := 3.0
const TURN_JERK := 3.0
const BEND_ACCEL := 2.0
const SHIFT_ACCEL := 4.0
const SHIFT_JERK := 1.6
const CAPTURE_SECONDS := 10.0
const MAIN := Route.Branch.HARBOR
const RING := Route.Branch.LOOP
const NAMES := ["Main line", "Gardens", "Skyline", "Circle", "Forge", "Lift", "Falls", "Frost", "Prism", "Express"]
# First lane of each ten-lane exit, indexed by destination.
const EXITS := Network.EXITS
const SERVICES := ["Garden Line", "Sky Line", "Circle Line", "Free drive"]
const PLANS := [[1, 4, 7, 9], [2, 5, 6, 8], [3, 4, 6, 9], []]
const GATES := [9, 0, 1, 2, 3, 4, 5, 6, 7, 8]


enum Phase { GRID, MOVING, PAUSED, ARRIVED }
var phase := Phase.GRID
var route: Network
var service := 0
var distance := 0.0
var travelled := 0.0
var seconds := 0.0
var speed := 0.0
var cruise := DEFAULT_CRUISE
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
var shift := Vector3.ZERO
var acceleration := Vector3.ZERO
var thrust := -GRAVITY * MASS
var forward_accel := 0.0
var roll_speed := 0.0
var roll_accel := 0.0
var aligned := false
var committed_speed := 0.0
var governing := ""
var limits := {}

func _init(course: Network, line := 0) -> void:
	route = course
	service = line
	for id in route.legs:
		var seg: Dictionary = route.legs[id]
		var k: float = seg.max_curve
		var bend := minf(SPEED_MAX,sqrt(BEND_ACCEL*(1.0/k-RIDE_RADIUS)))
		# A straight transfer can carry speed into the tightest receiving bend.
		var exit_speed := 115.0
		if seg.link >= 0:
			var link := route.links[seg.link]
			var possible := Network.choices(seg.path,link.gate)
			if link.gate == -1:
				possible = [MAIN]
			for path in possible:
				var offset: Vector2 = Network.CENTERS[path]-Network.CENTERS[seg.path]
				exit_speed = minf(exit_speed,transfer_limit(offset.length()))
		elif seg.path != RING:
			exit_speed = 0.0
		limits[id] = Vector2(bend,exit_speed)

# Exact extrema of the quintic's second and third derivatives are 10/sqrt(3)
# and 60. Reserve 1% for the sampled approach controller.
static func transfer_limit(metres: float) -> float:
	if metres == 0.0:
		return SPEED_MAX
	var by_force := sqrt(10.0*metres/(sqrt(3.0)*SHIFT_ACCEL))
	var by_jerk := pow(60.0*metres/SHIFT_JERK,1.0/3.0)
	return 0.99*Network.GAP/maxf(by_force,by_jerk)

func lane() -> int:
	return wrapi(roundi(position), 0, LANES)

func steer(direction: int) -> void:
	entry = ""
	# An arrow can also interrupt a long automatic crossing.
	var ahead := direction*wrapi(target-lane(),-50,50)
	if ahead < -1.0 or ahead > 4.0:
		target = lane()
	elif ahead >= 3.0:
		return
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
	_drive(dt)

# Slew acceleration, allowing enough velocity error to ramp it back to zero.
static func _servo(error: float, a: float, limit: float, jerk: float, dt: float) -> float:
	var step := jerk*dt
	var goal := minf(limit,sqrt(2.0*jerk*absf(error)+0.25*step*step)-0.5*step)
	return move_toward(a,signf(error)*goal,step)

func _steering(dt: float) -> void:
	var delta := wrapf(target-position,-50.0,50.0)*LANE_WIDTH
	var goal := minf(TURN_SPEED,minf(absf(delta)*0.8,sqrt(3.0*absf(delta))))
	if aligned:
		goal = 0.0
	roll_accel = _servo(signf(delta)*goal-roll_speed,roll_accel,TURN_ACCEL,TURN_JERK,dt)
	var old := roll_speed
	roll_speed += roll_accel*dt
	position = wrapf(position+(old+roll_speed)*0.5*dt/LANE_WIDTH,0.0,LANES)

func _drive(dt: float) -> void:
	var seg := segment()
	var terminal: bool = seg.link < 0 and branch != RING
	var end: float = Network.FINISH if terminal else seg.end
	var left := (end-distance)*SCALE
	var cap: Vector2 = limits[seg.id]
	# A staging straight, then a full ten seconds to arrest even a hard roll.
	# Use axial distance conservatively. Actual distance along the inner wall
	# can be shorter by at most radius * max curvature.
	var room: float = left*(1.0-RIDE_RADIUS*seg.max_curve)
	var reserve := CAPTURE_SECONDS*cap.y + 150.0
	var approach := sqrt(cap.y*cap.y+2.0*PLAN_BRAKE*maxf(0,room-reserve))
	if terminal:
		# Ease off braking over the final metres.
		approach = sqrt(2.0*PLAN_BRAKE*room+9.0)-3.0
	elif seg.link < 0:
		# The Circle seam is straight. Look ahead to its next bend.
		approach = cap.y
	if not aligned and seg.link >= 0 and room <= minf(CAPTURE_SECONDS*cap.y,speed*CAPTURE_SECONDS+150.0):
		aligned = true
	if terminal and room < speed*CAPTURE_SECONDS+150.0:
		aligned = true
	var goal := minf(cruise,minf(cap.x,approach))
	governing = ""
	if goal < cruise:
		governing = "BEND" if cap.x < approach else ("TERMINAL" if terminal else "APPROACH")
	if aligned:
		governing = "TERMINAL" if terminal else "STABILIZING"
		if not terminal and absf(roll_speed)<0.01 and absf(roll_accel)<0.01:
			governing = "LANE LOCK"
	_steering(dt)
	var old := speed
	# Commit to the velocity reached by tapering the current acceleration to
	# zero. Keep enough runway for a slow approach to reach minimum transit speed.
	if seg.link >= 0 and room <= 5.0*maxf(speed,SPEED_STEP) and committed_speed == 0.0:
		var coast := speed+forward_accel*absf(forward_accel)/(2.0*DRIVE_JERK)
		committed_speed = clampf(coast,SPEED_STEP,cap.y)
	if committed_speed > 0.0:
		goal = committed_speed
	forward_accel = _servo(goal-speed,forward_accel,BRAKE if goal<speed else DRIVE_ACCEL,DRIVE_JERK,dt)
	speed = maxf(0.0,speed+forward_accel*dt)

	# Offset-curve metric and curvature for this lane, including the change of
	# the longitudinal tangent as the pilot steers around the cylinder.
	var bend := Network.profile(seg,distance)
	var stretch := sqrt(1.0+bend.y*bend.y)
	var curvature := bend.z/(stretch*stretch*stretch)
	var radial := Network.radial(position)
	var across := Vector3(-radial.y,radial.x,0.0)
	var side: Vector3 = seg.side
	var factor := 1.0-RIDE_RADIUS*radial.dot(side)*curvature
	var turn := speed*curvature/factor
	var basis := Network.orientation(seg,bend.y)
	var normal := side*(speed*turn) - radial*(roll_speed*roll_speed/RIDE_RADIUS)
	var along := forward_accel - turn*roll_speed*across.dot(side)
	_motion(basis*(Vector3.FORWARD*speed + across*roll_speed),
		basis*(Vector3.FORWARD*along + across*roll_accel + normal))
	var metres := 0.5*(old+speed)*dt
	var reach := left*stretch*factor
	if seg.link >= 0 and metres >= reach and speed > 0.0:
		travelled += reach
		distance = end
		_launch(seg.link)
		_fly(maxf(0.0,(metres-reach)/speed))
		return
	travelled += sqrt(metres*metres+roll_speed*roll_speed*dt*dt)
	distance += metres/(SCALE*stretch*factor)
	if branch == RING and distance >= Route.LAP:
		distance -= Route.LAP
	if terminal and left < 0.001 and speed < 0.001:
		distance = Network.FINISH
		speed = 0.0
		forward_accel = 0.0
		_motion(Vector3.ZERO,Vector3.ZERO)
		phase = Phase.ARRIVED

func _motion(v: Vector3, a: Vector3) -> void:
	velocity = v
	acceleration = a
	# Inverse dynamics of a fully vectored drive in still, low-pressure air.
	var drag := -0.5*AIR_DENSITY*DRAG_AREA*v.length()*v
	thrust = MASS*(a-GRAVITY)-drag

func felt_g() -> float:
	return (acceleration-GRAVITY).length()/G

func _launch(id: int) -> void:
	flight = id
	var link := route.links[id]
	arrival = destination(link.gate,lane())
	air_time = 0.0
	duration = Network.GAP / speed
	launch = Network.mouth(branch,link.mark) + Network.radial(position)*RIDE_RADIUS
	var delta: Vector2 = Network.CENTERS[arrival]-Network.CENTERS[branch]
	shift = Vector3(delta.x,delta.y,0)
	if link.gate >= 0:
		passes += 1
	jumps += 1
	governing = "GUIDANCE"

# Powered rest-to-rest translation. Position, velocity and acceleration match
# both straight mouths. The second half actively cancels transverse momentum.
func flight_point(t: float) -> Vector3:
	var u := t/duration
	return launch + Vector3.FORWARD*(speed*t) + shift*(u*u*u*(10.0+u*(6.0*u-15.0)))

func flight_velocity(t: float) -> Vector3:
	var u := t/duration
	var q := u*(1.0-u)
	return Vector3.FORWARD*speed + shift*(30.0*q*q/duration)

func flight_accel(t: float) -> Vector3:
	var u := t/duration
	return shift*(60.0*u*(1.0-u)*(1.0-2.0*u)/(duration*duration))

func _fly(dt: float) -> void:
	var remaining_time := duration-air_time
	var next_time := minf(duration,air_time+dt)
	travelled += flight_velocity((air_time+next_time)*0.5).length()*(next_time-air_time)
	air_time = next_time
	_motion(flight_velocity(air_time),flight_accel(air_time))
	var link := route.links[flight]
	distance = link.mark + Network.SPAN*(air_time/duration)
	if air_time >= duration:
		distance = link.mark + Network.SPAN
		branch = arrival
		visited[branch] = true
		notice = "Landed   /   " + NAMES[branch]
		notice_left = 1.7
		flight = -1
		aligned = false
		committed_speed = 0.0
		governing = ""
		if dt > remaining_time:
			_drive(dt-remaining_time)

func pose() -> Transform3D:
	var level := Basis(Vector3.BACK,position*TAU/LANES)
	if flight >= 0:
		return Transform3D(Basis.looking_at(velocity,level.y),flight_point(air_time))
	var frame := Network.frame(segment(),distance)
	return Transform3D(frame.basis * level,
		frame.origin + frame.basis*Network.radial(position)*RIDE_RADIUS)
