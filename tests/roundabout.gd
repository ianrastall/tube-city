extends SceneTree

const Route = preload("res://route.gd")
const Ride = preload("res://ride.gd")
const STEP := 1.0 / 120.0

var failures := 0


func _initialize() -> void:
	var circle := Route.new(Route.Course.SPRINT)
	var classic := Route.new(Route.Course.CLASSIC)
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


func _test_loop(course: Route, entry: int, exit_gate: int, leg := 0) -> void:
	var ride := Ride.new(course)
	var base := leg * Route.LEG
	ride.distance = base
	ride.previous_distance = base
	ride.phase = Ride.Phase.RIDING
	ride.speed_level = 3.0
	var entered := false
	var exited := false
	var lap_score := 0.0
	var previous := course.center(base, ride.branch)
	# Visit every gate, then leave at the requested one on the next lap.
	for i in 52000:
		if not entered and ride.crossed(base + Route.RINGS[leg][entry] - 90.0):
			ride.roll(1, 1)
		if ride.loop_metres > Route.LAP - 110.0 and ride.crossed(base + Route.RINGS[leg][exit_gate] - 80.0):
			ride.roll(-1, 2)
		var pickup := ride.tick(STEP)
		var position := course.center(ride.distance, ride.branch)
		if previous.distance_to(position) > 0.95:
			_check(false, "Path jumps at %f" % ride.distance)
			return
		previous = position
		if ride.branch == Route.Branch.LOOP:
			if not entered:
				_check(ride.crossed(base + Route.RINGS[leg][entry]), "Wrong entrance")
				entered = true
			if ride.loop_metres > Route.LAP + 2.0:
				if lap_score == 0.0:
					lap_score = ride.score
				if ride.score != lap_score or pickup >= 0:
					_check(false, "Repeated rewards on extra lap")
					return
		elif entered:
			_check(ride.crossed(base + Route.RINGS[leg][exit_gate]), "Wrong exit")
			exited = true
			break
	_check(entered and exited and ride.loop_metres >= Route.LAP - 1.0, "Incomplete loop")
	if not course.tour:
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


func _steer(ride: Ride, target: int) -> void:
	var delta := wrapi(target - ride.lane(), -4, 4)
	if delta != 0:
		ride.roll(signi(delta), absi(delta))
		if absi(delta) == 4:
			ride.roll(signi(delta), 1)


func _test_tour(game) -> void:
	var course: Route = game._ride.route
	game._motor.voice = ""
	_check(course.finish == 49440.0 and course.record_key != "Grand Tour", "Tour length or record key")
	for leg in Route.LEGS:
		for entry in 3:
			var gate := leg * Route.GATES + entry
			for path in [Route.Branch.LOOP, Route.Branch.HARBOR]:
				var rider := Ride.new(course)
				rider.phase = Ride.Phase.RIDING
				rider.distance = Route.gate_mark(gate) - 120
				rider.branch = path
				game._hud.update_ride(rider)
				game._sign.follow(rider, rider.distance, rider.angle)
				game._motor.update(rider)
				_check(game._sign._stop == gate and game._sign.visible, "Ring sign")
				_check(Route.gate_name(gate) in game._motor.last_call, "Ring voice")
				_check(Route.gate_name(gate) in game._hud._navigation.text, "Ring guidance")
			for exit_gate in 3:
				_test_loop(course, entry, exit_gate, leg)
	for i in Route.FORKS.size():
		var fork: Vector4i = Route.FORKS[i]
		for lane in Route.LANES:
			var ride := Ride.new(course)
			ride.phase = Ride.Phase.RIDING
			ride.speed_level = 3.0
			ride.speed = 84.0
			ride.set_grid_lane(lane)
			ride.distance = fork.x - 140.0
			game._sign.follow(ride, ride.distance, ride.angle)
			_check(game._sign.visible and game._sign._stop == Route.fork_gate(i), "Tour sign")
			game._motor.update(ride)
			_check(Route.gate_name(Route.fork_gate(i)) in game._motor.last_call, "Tour announcement")
			ride.distance = fork.x - 0.1
			ride.tick(STEP)
			var side := lane >= fork.z and lane <= fork.w
			_check(ride.branch == (Route.Branch.FORGE + i if side else Route.Branch.HARBOR), "Fork lane")
			if side:
				while ride.distance < fork.x + 106:
					ride.tick(STEP)
				_check((ride.boost_left > 2.9) == (lane == fork.z), "Wrong gold pickup")
				while ride.distance < fork.y + 1:
					ride.tick(STEP)
				_check(ride.branch == Route.Branch.HARBOR and ride.boost_left == 0.0, "Rejoin or boost timeout")
	game._restart()


func _test_race(game) -> void:
	var race = game._race
	var player = game._ride
	game._action()
	for i in 100:
		game._physics_process(STEP)
	game._action()
	var remaining: float = race.countdown
	game._physics_process(STEP)
	_check(race.countdown == remaining and player.seconds == 0, "Countdown did not pause")
	game._action()
	for i in 260:
		game._physics_process(STEP)
	_check(player.phase == Ride.Phase.RIDING and player.seconds == 0, "Bad start signal")
	var tour: bool = player.route.tour
	var fork_index := 0
	for i in (230000 if tour else 8500):
		if player.crossed(164.0):
			player.roll(-1, 1)
		if player.crossed(270.0):
			player.roll(1, 1)
		if player.crossed(530.0):
			player.roll(1, 3)
		if player.crossed(948.0):
			player.roll(1, 1)
		if tour and player.crossed(1560.0):
			_steer(player, 7)
		if tour and fork_index < player.route.leg_count * Route.FORKS_PER_LEG:
			var f: Vector4i = Route.FORKS[fork_index]
			if player.crossed(f.x - 130):
				_steer(player, f.z)
			if player.crossed(f.x + 130):
				_steer(player, f.w)
			if player.crossed(f.x + 245):
				_steer(player, f.w + 2)
			if player.crossed(f.y):
				fork_index += 1
		if tour:
			var leg := Route.leg_at(player.distance)
			var base := leg * Route.LEG
			if player.crossed(base + 7875):
				_steer(player, 1)
			if leg > 0:
				if player.crossed(base + Route.RINGS[leg][0] + 3):
					_steer(player, (leg + 1) % 8)
				if player.crossed(base + 1020):
					_steer(player, 7)
			# At 20 rendered frames per second, the next section must be ready
			# before the rider can see it, including at full boost.
			if i % 6 == 0:
				game._tube.prepare(player.distance)
			if leg + 1 < player.route.leg_count and player.crossed(base + 7400):
				_check(game._tube._sections.has(leg + 1) and game._tube._jobs.is_empty(), "Late tube section")
			if i % 30 == 0:
				game._hud.update_ride(player)
		if i == 150:
			game._action()
			var before: float = race.riders[1].distance
			game._physics_process(STEP)
			_check(before == race.riders[1].distance, "Rival moved while paused")
			game._action()
		game._physics_process(STEP)
		if player.phase == Ride.Phase.FINISHED:
			break
	_check(player.phase == Ride.Phase.FINISHED and race.order()[0] == 0, "Boost run should win")
	for i in 18000:
		if race.riders.all(func(r): return r.phase == Ride.Phase.FINISHED):
			break
		game._physics_process(STEP)
	var results := PackedStringArray()
	var time := 0.0
	for index in race.order():
		var rider = race.riders[index]
		_check(rider.phase == Ride.Phase.FINISHED and rider.seconds >= time, "Race order")
		time = rider.seconds
		results.append("%s %.2fs" % [race.NAMES[index], time])
	print(player.route.course_name, " ", ", ".join(results))
	if tour:
		_check(player.finish_speed > 100.0, "Braking before the line")
	if player.route.leg_count > 1:
		_check(fork_index == Route.FORKS.size() and player.chosen_branch == Route.Branch.FORGE + Route.FORKS.size() - 1, "Missed tour gates")
		_check(player.loop_metres > 4200.0, "Missed inner lines")
		for ai in range(1, 4):
			_check(race.riders[ai].loop_metres > 200.0, "Rival missed inner line")
			_check(race.riders[ai].chosen_branch >= Route.Branch.FORGE + 30, "Rival missed Metro")
	elif tour:
		_check(fork_index == 6 and player.chosen_branch == Route.Branch.EXPRESS, "City Dash route")
	else:
		_check(race.riders[1].chosen_branch == Route.Branch.SKYLINE, "Kite missed Skyline")
		_check(race.riders[2].chosen_branch == Route.Branch.GARDENS, "Nova missed Gardens")
		_check(race.riders[3].chosen_branch == Route.Branch.HARBOR, "Flint missed Harbor")
	game._action()
	_check(game._ride.phase == Ride.Phase.COUNTDOWN and race.riders[1].seconds == 0, "Replay failed")
	game._restart()


func _test_signs(game) -> void:
	var r = game._ride
	for path in [Route.Branch.HARBOR, Route.Branch.LOOP]:
		r.branch = path
		for i in Route.JUNCTIONS.size():
			for lane in Route.LANES:
				r.set_grid_lane(lane)
				game._sign.follow(r, Route.JUNCTIONS[i] - 80, r.angle)
				_check(game._sign.visible and game._sign._stop == i, "Wrong sign")
				_check(game._sign._on_loop == (path == Route.Branch.LOOP), "Wrong sign direction")
				_check(game._sign.transform.basis.is_conformal(), "Distorted sign")
	r.branch = Route.Branch.GARDENS
	game._sign.follow(r, 620, 0)
	_check(not game._sign.visible, "Sign on bypass")
	game._restart()


func _test_scene() -> void:
	var game = load("res://harbor.tscn").instantiate()
	root.add_child(game)
	await process_frame
	_check(game._ride.route.roundabout, "Roundabout missing")
	_check(game._ride.route.tour, "Expected Grand Tour")
	var preview := Ride.new(game._ride.route)
	preview.phase = Ride.Phase.RIDING
	preview.distance = 1988
	preview.branch = Route.Branch.FORGE
	game._hud.update_ride(preview)
	_check("Boost" in game._hud._pickup.text and "Lane 5" in game._hud._pickup.text, "Gold preview")
	preview.distance = 1900
	preview.branch = Route.Branch.HARBOR
	game._hud.update_ride(preview)
	_check("exit" in game._hud._pickup.text, "Preview leaked across a fork")
	_test_tour(game)
	_test_race(game)
	game._switch_course()
	_check(game._ride.route.finish == 8240 and game._ride.route.record_key == "Grand Tour", "City Dash length or records")
	_test_race(game)
	game._switch_course()
	_check(game._ride.route.roundabout and not game._ride.route.tour, "Expected Harbor Sprint")
	_test_signs(game)
	_test_race(game)
	var tab := InputEventKey.new()
	tab.keycode = KEY_TAB
	tab.pressed = true
	root.push_input(tab)
	await process_frame
	_check(not game._ride.route.roundabout, "Could not switch to original")
	_test_race(game)
	game._switch_course()
	game._action()
	game._action()
	_check(game._ride.phase == Ride.Phase.PAUSED, "Pause failed")
	game._restart()
	_check(game._ride.phase == Ride.Phase.READY and game._ride.route.roundabout, "Restart failed")
	game.queue_free()
	await process_frame
	await create_timer(0.25).timeout
	print("15 direct rides, 63 loop combinations, 288 fork lanes, four races, signs, audio, course switch and restart: %d failures" % failures)
	quit(1 if failures else 0)
