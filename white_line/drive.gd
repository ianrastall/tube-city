extends RefCounted

const Route = preload("res://route.gd")
const Network = preload("res://white_line/network.gd")
const SCALE := Network.SCALE
const LANES := Network.LANES
# SI units. Speed is the commanded motion along the guide, before allowing
# for steering. The instruments read the length of the physical velocity.
const MASS := 1200.0
const G := 9.80665
const GRAVITY := Vector3.DOWN * G
const AIR_DENSITY := 0.00002
const DRAG_AREA := 0.6
const THRUST_RATING := 26000.0
const RIDE_RADIUS := Network.RADIUS - Network.EYE
const LANE_WIDTH := TAU * RIDE_RADIUS / LANES
const SPEED_MAX := 1000.0
const DEFAULT_CRUISE := 650.0
const SPEED_STEP := 50.0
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
var lane_selected := false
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
var progress := 0.0
var coil_force := -GRAVITY*MASS
var jet_force := Vector3.ZERO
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
		# Every receiving bend accepts the maximum line speed.
		var exit_speed := SPEED_MAX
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
	return 0.99*Network.LENGTH/maxf(by_force,by_jerk)

func lane() -> int:
	return wrapi(roundi(position), 0, LANES)

func steer(direction: int) -> void:
	lane_selected = true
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
		lane_selected = true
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
	var left := Network.gate_mark(next) - distance
	return left + Network.LAP if left < 0 and branch == RING else left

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
	if distance >= Network.gate_mark(GATES[path]):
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
	var old_roll := roll_speed
	_steering(dt)
	var old := speed
	var old_accel := forward_accel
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
	# Allocate part of the speed budget to roll. Differentiate the projection
	# too, so the force meter includes braking and recovery during a turn.
	var fraction := sqrt(1.0-roll_speed*roll_speed/(SPEED_MAX*SPEED_MAX))
	var forward := speed*fraction
	var old_forward := old*sqrt(1.0-old_roll*old_roll/(SPEED_MAX*SPEED_MAX))
	var turn := forward*curvature/factor
	var basis := Network.orientation(seg,bend.y)
	var normal := side*(forward*turn) - radial*(roll_speed*roll_speed/RIDE_RADIUS)
	var along := forward_accel*fraction - speed*roll_speed*roll_accel/(SPEED_MAX*SPEED_MAX*fraction)
	along -= turn*roll_speed*across.dot(side)
	_motion(basis*(Vector3.FORWARD*forward + across*roll_speed),
		basis*(Vector3.FORWARD*along + across*roll_accel + normal))
	var metres := 0.5*(old_forward+forward)*dt
	var reach := left*stretch*factor
	if seg.link >= 0 and metres >= reach and speed > 0.0:
		var used := clampf(reach/metres,0.0,1.0)
		speed = lerpf(old,speed,used)
		forward_accel = lerpf(old_accel,forward_accel,used)
		travelled += reach
		distance = end
		_launch(seg.link)
		_fly(dt*(1.0-used))
		return
	travelled += sqrt(metres*metres+pow(0.5*(roll_speed+old_roll)*dt,2.0))
	distance += metres/(SCALE*stretch*factor)
	if branch == RING and distance >= Network.LAP:
		distance -= Network.LAP
	if terminal and left < 0.001 and speed < 0.001:
		distance = Network.FINISH
		speed = 0.0
		forward_accel = 0.0
		_motion(Vector3.ZERO,Vector3.ZERO)
		phase = Phase.ARRIVED

func _motion(v: Vector3, a: Vector3) -> void:
	velocity = v
	acceleration = a
	# Inverse dynamics of a fully vectored drive in still, residual gas.
	var drag := -0.5*AIR_DENSITY*DRAG_AREA*v.length()*v
	thrust = MASS*(a-GRAVITY)-drag
	# The guideway carries the load until the edge. Onboard reaction jets
	# take over smoothly in the final 1.5 km and release it after capture.
	var coupling := 1.0
	if flight >= 0:
		var clear := absf(progress-0.5)*Network.LENGTH-Network.GAP*0.5
		coupling = smoothstep(0.0,1500.0,clear)
	coil_force = thrust*coupling
	jet_force = thrust-coil_force

func felt_g() -> float:
	return (acceleration-GRAVITY).length()/G

func _launch(id: int) -> void:
	flight = id
	var link := route.links[id]
	arrival = destination(link.gate,lane())
	air_time = 0.0
	progress = 0.0
	launch = Network.mouth(branch,link.mark) + Network.radial(position)*RIDE_RADIUS
	var delta: Vector2 = Network.CENTERS[arrival]-Network.CENTERS[branch]
	shift = Vector3(delta.x,delta.y,0)
	if link.gate >= 0:
		passes += 1
	governing = "GUIDANCE"

func in_gap() -> bool:
	return flight >= 0 and progress >= Network.RELEASE and progress < Network.CATCH

func phase_left() -> float:
	var boundary := Network.RELEASE if progress < Network.RELEASE else (Network.CATCH if in_gap() else 1.0)
	return (boundary-progress)*Network.LENGTH

# u is axial distance through the complex, normalized to 0..1. Use arc
# length for the speedometer and dynamics. This also keeps the total speed
# under the requested limit when the guide is pointing across the bore.
func slope(u: float) -> float:
	var q := u*(1.0-u)
	return 30.0*q*q/Network.LENGTH

func stretch_at(u: float) -> float:
	return sqrt(1.0 + shift.length_squared()*pow(slope(u),2.0))

func guide_point(u: float, origin_km := 0.0) -> Vector3:
	var p := launch + shift*Network.ease(u)
	p.z = -((route.links[flight].mark-origin_km)*SCALE + u*Network.LENGTH)
	return p

func _guide_motion() -> void:
	var u := progress
	var derivative := Vector3.FORWARD + shift*slope(u)
	var tangent := derivative.normalized()
	var second := shift*(60.0*u*(1.0-u)*(1.0-2.0*u)/(Network.LENGTH*Network.LENGTH))
	var curvature := (second-tangent*tangent.dot(second))/derivative.length_squared()
	_motion(tangent*speed,tangent*forward_accel+curvature*speed*speed)

func _fly(dt: float) -> void:
	var before := progress
	var runway := (Network.RELEASE-before)*Network.LENGTH
	var goal := cruise
	# Only the open jump requires a committed speed. Taper acceleration to
	# zero before release, and defer throttle changes until the other side.
	if committed_speed == 0.0 and runway > 0.0 and runway <= maxf(700.0,5.0*speed):
		committed_speed = clampf(speed+forward_accel*absf(forward_accel)/(2.0*DRIVE_JERK),SPEED_STEP,SPEED_MAX)
	if committed_speed > 0.0:
		goal = committed_speed
	var old := speed
	var old_accel := forward_accel
	forward_accel = _servo(goal-speed,forward_accel,BRAKE if goal<speed else DRIVE_ACCEL,DRIVE_JERK,dt)
	speed = maxf(0.0,speed+forward_accel*dt)
	var step := (old+speed)*0.5*dt/Network.LENGTH
	var mid := before+0.5*step/stretch_at(before)
	var du := step/stretch_at(mid)
	progress = minf(1.0,before+du)
	var used := (progress-before)/du if du > 0.0 else 1.0
	if progress == 1.0:
		speed = lerpf(old,speed,used)
		forward_accel = lerpf(old_accel,forward_accel,used)
	travelled += step*Network.LENGTH*used
	if before < Network.RELEASE and progress >= Network.RELEASE:
		jumps += 1
	if du > 0.0:
		var overlap := minf(progress,Network.CATCH)-maxf(before,Network.RELEASE)
		air_time += dt*maxf(0.0,overlap)/du
	if progress >= Network.CATCH:
		committed_speed = 0.0
	_guide_motion()
	var link := route.links[flight]
	distance = link.mark+Network.SPAN*progress
	if progress >= 1.0:
		branch = arrival
		visited[branch] = true
		notice = "On line   /   " + NAMES[branch]
		notice_left = 1.7
		flight = -1
		aligned = false
		governing = ""
		if used < 1.0:
			_drive(dt*(1.0-used))

func pose(origin_km := 0.0) -> Transform3D:
	var level := Basis(Vector3.BACK,position*TAU/LANES)
	if flight >= 0:
		var facing := Vector3.FORWARD+shift*slope(progress)
		return Transform3D(Basis.looking_at(facing,level.y),guide_point(progress,origin_km))
	var frame := Network.frame(segment(),distance,origin_km)
	return Transform3D(frame.basis * level,
		frame.origin + frame.basis*Network.radial(position)*RIDE_RADIUS)
