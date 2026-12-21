extends SceneTree
const Drive = preload("res://white_line/drive.gd")
const Route = preload("res://route.gd")
const Network = preload("res://white_line/network.gd")
var failed := false
var game

func _initialize() -> void:
	run.call_deferred()

func check(value: bool, message: String) -> void:
	if not value:
		push_error(message)
		failed = true

func press(key: Key) -> void:
	var event := InputEventKey.new()
	event.keycode = key
	event.pressed = true
	game._unhandled_key_input(event)

const STEP := 1.0/120.0

func test_jumps(net: Network) -> void:
	var count := 0
	var peak := 0.0
	for id in net.links.size():
		var link := net.links[id]
		for path in link.incoming:
			var seg := net.segment(path,link.mark-0.01)
			var cap: float = Drive.new(net).limits[seg.id].y
			for speed in [10.0,cap*0.75,cap]:
				for lane in Drive.LANES:
					var d := Drive.new(net)
					d.branch = path
					d.distance = link.mark - 0.0001
					d.position = lane
					d.target = lane
					d.cruise = speed
					d.speed = speed
					d.start()
					d.advance(STEP)
					check(d.flight == id and d.arrival in link.outgoing,"Launch into missing portal")
					var expected := Network.mouth(d.arrival,link.mark+Network.SPAN) + Network.radial(lane)*Drive.RIDE_RADIUS
					check(d.flight_point(d.duration).distance_to(expected)<0.05,"Trajectory misses target")
					for t in [0.0,d.duration]:
						check(d.flight_velocity(t).distance_to(Vector3.FORWARD*speed)<0.001,"Lateral impulse")
						check(d.flight_accel(t).length()<0.001,"Acceleration at mouth")
					var jerk := 60.0*d.shift.length()/pow(d.duration,3)
					check(jerk <= Drive.SHIFT_JERK,"Excessive flight jerk")
					for u in [0.2113248654,0.5,0.7886751346]:
						var t: float = u*d.duration
						d._motion(d.flight_velocity(t),d.flight_accel(t))
						check(d.acceleration.length() <= Drive.SHIFT_ACCEL,"Transfer acceleration")
						check(d.thrust.length() <= Drive.THRUST_RATING and d.felt_g()<1.41,"Flight load")
						peak = maxf(peak,d.thrust.length())
					d.target = (lane+20)%Drive.LANES
					d.advance(d.duration-d.air_time)
					check(d.flight == -1 and d.branch == d.arrival and d.lane() == lane,"In-flight steering changed landing")
					check(d.pose().origin.distance_to(expected)<0.05 and absf(d.speed-speed)<0.001,"Landing discontinuity or speed change")
					count += 1
	print(count," flight checks, peak sampled thrust ",peak," N")

func test_approach(net: Network) -> void:
	var d := Drive.new(net)
	d.cruise = Drive.SPEED_MAX
	d.start()
	var peak := 0.0
	var max_diff := 0.0
	for i in 30000:
		if d.distance > 325 and not d.aligned:
			d.target = 50
		if d.aligned:
			d.target = 75
		var old := d.velocity
		d.advance(STEP)
		peak = maxf(peak,d.thrust.length())
		max_diff = maxf(max_diff,(d.velocity-old).length()/STEP)
		if d.flight >= 0:
			break
	print("Late steering, speed ",d.speed," roll ",d.roll_speed," max acceleration ",max_diff," thrust ",peak)
	check(d.flight == 0 and d.arrival == Drive.MAIN and d.target == 75,"Late steering not queued")
	check(absf(d.roll_speed)<0.001 and absf(d.roll_accel)<0.001 and absf(d.forward_accel)<0.001,"Unsettled launch")
	check(d.speed <= Drive.transfer_limit(510.0)+0.001 and max_diff<8.0,"Approach brake failure")
	d.advance(d.duration-d.air_time)
	d.cruise = 0.0
	for i in 3000:
		d.advance(STEP)
	check(d.speed < 0.001,"Failed to stop after landing")
	check(d.lane() == 75,"Queued steering did not resume")
	var hover := Drive.new(net)
	hover.position = 50
	hover.target = 50
	hover.cruise = 0.0
	hover.start()
	hover.advance(STEP)
	check(hover.thrust.distance_to(Vector3.UP*Drive.G*Drive.MASS)<0.01,"Gravity rotated on ceiling")

func run() -> void:
	game = preload("res://white_line/white_line.tscn").instantiate()
	root.add_child(game)
	game.set_process(false)
	# The headless simulation runs millions of ticks without mixing audio frames.
	game.muted = DisplayServer.get_name() == "headless"
	if DisplayServer.get_name() != "headless":
		for mark in [0, 69, 249, 343, 350, 370, 398, 1915, 323, 362, 383, 410, 700]:
			if mark:
				game.drive = Drive.new(game.route)
				game.drive.start()
				if mark in [323,362,383,410,700]:
					game.drive.position = 75
					game.drive.target = 75
					if mark > 387:
						game.drive.branch = 1
				game.drive.distance = mark
				game.drive.speed = 40
				game.drive.velocity = Vector3.FORWARD * 40.0
				if mark in [350,370,362,383]:
					game.drive.distance = 349.999
					game.drive.advance(1.0/120.0)
					game.drive._fly((mark-350)*32.0/40.0)
				else:
					game.drive.flight = -1
				game.drive.visited.clear()
				game._refresh()
			await RenderingServer.frame_post_draw
			await RenderingServer.frame_post_draw
			root.get_texture().get_image().save_png("res://build/ceramic-%d.png" % mark)
		# Capture the same guided approach a player gets with J at departure.
		press(KEY_R)
		press(KEY_J)
		for mark in [343,358,379]:
			while game.drive.distance < mark:
				game.drive.advance(STEP)
			game._refresh()
			await RenderingServer.frame_post_draw
			await RenderingServer.frame_post_draw
			root.get_texture().get_image().save_png("res://build/gardens-%d.png" % mark)
	else:
		test_jumps(game.route)
		test_approach(game.route)
		press(KEY_7)
		press(KEY_KP_2)
		check(game.drive.target == 72, "Numeric input")
		press(KEY_SPACE)
		press(KEY_UP)
		check(game.drive.cruise == Drive.DEFAULT_CRUISE+Drive.SPEED_STEP, "Accelerator")
		press(KEY_DOWN)
		check(game.drive.cruise == Drive.DEFAULT_CRUISE, "Decelerator")
		for i in 4200:
			game.drive.advance(1.0/120.0)
		check(game.drive.lane() == 72, "Roll to target")
		press(KEY_LEFT)
		check(game.drive.target == 71, "Left")
		press(KEY_RIGHT)
		check(game.drive.target == 72,"Reversing one steering tap changed the lane")
		game.drive.distance = 349.999
		game.drive.speed = 40.0
		game.drive.forward_accel = 0.0
		game.drive.advance(1.0/120.0)
		check(game.drive.flight >= 0 and game.drive.status(1) == 0,"Inbound shown as missed")
		press(KEY_SPACE)
		var before: float = game.drive.distance
		var air: float = game.drive.air_time
		game.drive.advance(1.0)
		check(before == game.drive.distance and game.drive.target == 72 and air == game.drive.air_time,"Midair pause")
		press(KEY_SPACE)
		for i in 3700:
			game.drive.advance(1.0/120.0)
		check(game.drive.status(1) == 1,"Gardens not visited after landing")
		press(KEY_R)
		press(KEY_TAB)
		check(game.drive.service == 1 and game.drive.distance == 0.0,"Route switch")
		press(KEY_J)
		check(game.drive.lane() == 75 and game.drive.distance > 318 and game.drive.forward_accel < 0,"Junction preview")
		for i in 3500:
			if game.drive.committed_speed > 0:
				game.drive.cruise = 0.0
			game.drive.advance(STEP)
			if game.drive.flight >= 0:
				break
		check(game.drive.flight == 0 and game.drive.arrival == 1 and game.drive.cruise == 0.0,"Approach lost its landing")
		check(absf(game.drive.forward_accel) < 0.001,"Launch acceleration")
		var t: float = game.drive.duration*0.211324865405
		game.drive.advance(t-game.drive.air_time)
		var net_force: Vector3 = game.drive.thrust+Drive.GRAVITY*Drive.MASS - 0.5*Drive.AIR_DENSITY*Drive.DRAG_AREA*game.drive.velocity.length()*game.drive.velocity
		print("Gardens peak cross force ",net_force," N, total thrust ",game.drive.thrust.length()," N, felt g ",game.drive.felt_g())
		check(net_force.distance_to(Vector3.LEFT*4704.48)<1.0,"Gardens force balance")
		for line in 4:
			var d := Drive.new(game.route,line)
			d.cruise = Drive.SPEED_MAX
			d.start()
			var last := -2
			var peak_load := 0.0
			var peak_thrust := 0.0
			var peak_dv := 0.0
			for i in 600000:
				var j := d.gate()
				if j >= 0 and j != last:
					last = j
					d.target = 0
					if d.branch == Drive.RING:
						d.target = 75 if j == 2 else 0
					elif d.next_stop() in d.choices(j):
						d.target = (Drive.first_lane(d.next_stop()) + 4) % 100
				var old := d.velocity
				var previous_flight := d.flight
				d.advance(STEP)
				peak_load = maxf(peak_load,d.felt_g())
				peak_thrust = maxf(peak_thrust,d.thrust.length())
				peak_dv = maxf(peak_dv,old.distance_to(d.velocity)/STEP)
				if previous_flight == -1 and d.flight >= 0:
					check(d.flight_accel(d.duration*0.2113248654).length()<=Drive.SHIFT_ACCEL,"Launch above limit")
					check(absf(d.roll_speed)<0.001,"Residual roll at launch")
					if line == 0 and d.flight == 0:
						print("Garden transfer ",d.speed," m/s for ",d.duration," s")
				if d.phase == Drive.Phase.ARRIVED:
					break
			print(Drive.SERVICES[line], " visits ",d.visited, " time ", d.seconds," distance ",d.distance," peak g ",peak_load," peak N ",peak_thrust," peak dv/dt ",peak_dv)
			check(peak_thrust<Drive.THRUST_RATING and peak_dv < 8.0,"Force budget")
			check(d.phase == Drive.Phase.ARRIVED and d.completed() == Drive.PLANS[line].size(),"Itinerary failed")
		var loop := Drive.new(game.route)
		loop.branch = Drive.RING
		loop.distance = 3599.99
		loop.start()
		loop.speed = 110
		loop.advance(1.0/120.0)
		check(loop.distance < 1 and loop.gate() == 0,"Loop seam")
	game.motor.stop()
	game.queue_free()
	await process_frame
	await create_timer(0.15).timeout
	quit(1 if failed else 0)
