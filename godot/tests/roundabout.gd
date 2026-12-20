extends SceneTree

const Route = preload("res://route.gd")
const Ride = preload("res://ride.gd")
const STEP := 1.0 / 120.0

var failures := 0


func _initialize() -> void:
	var circle := Route.new(true)
	var classic := Route.new(false)
	for lane in Route.LANES:
		for course in [circle, classic]:
			if course.roundabout and lane == Route.JOIN_LANE:
				continue
			var ride := Ride.new(course)
			ride.phase = Ride.Phase.RIDING
			if lane != 0:
				ride.roll(1 if lane < 4 else -1, mini(lane, 8 - lane))
			if lane == 4:
				ride.roll(-1, 1)
			_finish(ride, Route.lane_destination(lane))
	for entry in 3:
		for exit_gate in 3:
			_test_loop(circle, entry, exit_gate)
	_test_audio.call_deferred(circle)
	_test_scene.call_deferred()


func _check(ok: bool, detail: String) -> void:
	if not ok:
		push_error(detail)
		failures += 1


func _finish(ride: Ride, expected: int) -> void:
	for i in 12000:
		ride.tick(STEP)
		if ride.phase == Ride.Phase.FINISHED:
			break
	_check(ride.phase == Ride.Phase.FINISHED, "Did not reach terminal")
	_check(ride.chosen_branch == expected, "Wrong exit in lane %d" % ride.lane())
	_check(ride.branch == Route.Branch.HARBOR and ride.speed == 0.0, "Bad arrival")


func _test_loop(course: Route, entry: int, exit_gate: int) -> void:
	var ride := Ride.new(course)
	ride.phase = Ride.Phase.RIDING
	ride.speed_level = 3.0
	var entered := false
	var exited := false
	var lap_score := 0.0
	var previous := course.center(0, ride.branch)
	# Visit every gate, then leave at the requested one on the next lap.
	for i in 52000:
		if not entered and ride.crossed(Route.JUNCTIONS[entry] - 90.0):
			ride.roll(1, 1)
		if ride.loop_metres > Route.LAP - 100.0 and ride.crossed(Route.JUNCTIONS[exit_gate] - 80.0):
			ride.roll(-1, 2)
		var pickup := ride.tick(STEP)
		var position := course.center(ride.distance, ride.branch)
		if previous.distance_to(position) > 0.75:
			_check(false, "Path jumps at %f" % ride.distance)
			return
		previous = position
		if ride.branch == Route.Branch.LOOP:
			if not entered:
				_check(ride.crossed(Route.JUNCTIONS[entry]), "Wrong entrance")
				entered = true
			if ride.loop_metres > Route.LAP + 2.0:
				if lap_score == 0.0:
					lap_score = ride.score
				if ride.score != lap_score or pickup >= 0:
					_check(false, "Repeated rewards on extra lap")
					return
		elif entered:
			_check(ride.crossed(Route.JUNCTIONS[exit_gate]), "Wrong exit")
			exited = true
			break
	_check(entered and exited and ride.loop_metres >= Route.LAP - 1.0, "Incomplete loop")
	_finish(ride, Route.Branch.HARBOR)


func _test_audio(course: Route) -> void:
	var sound = preload("res://ride_sound.gd").new()
	root.add_child(sound)
	sound.voice = ""
	for path in [Route.Branch.HARBOR, Route.Branch.LOOP]:
		var ride := Ride.new(course)
		ride.phase = Ride.Phase.RIDING
		ride.speed = 28.0
		ride.branch = path
		for mark in Route.JUNCTIONS:
			ride.distance = mark - 130.0
			sound.update(ride)
			_check("lane one" in sound.last_call if path == Route.Branch.HARBOR else "seven" in sound.last_call, "Wrong announcement")
			_check(sound.playing and is_equal_approx(sound.pitch_scale, 1.0), "Hum missing")
		ride.speed = 84.0
		sound.update(ride)
		_check(is_equal_approx(sound.pitch_scale, 2.0), "Motor pitch")
		ride.phase = Ride.Phase.PAUSED
		sound.update(ride)
		_check(not sound.playing, "Hum on pause")
	sound.queue_free()


func _test_scene() -> void:
	var game = load("res://harbor.tscn").instantiate()
	root.add_child(game)
	await process_frame
	_check(game._ride.route.roundabout, "Roundabout missing")
	var tab := InputEventKey.new()
	tab.keycode = KEY_TAB
	tab.pressed = true
	root.push_input(tab)
	await process_frame
	_check(not game._ride.route.roundabout, "Could not switch to original")
	game._switch_course()
	game._action()
	game._action()
	_check(game._ride.phase == Ride.Phase.PAUSED, "Pause failed")
	game._restart()
	_check(game._ride.phase == Ride.Phase.READY and game._ride.route.roundabout, "Restart failed")
	await process_frame
	print("15 direct rides, 9 loop combinations, audio, course switch and restart: %d failures" % failures)
	quit(1 if failures else 0)
