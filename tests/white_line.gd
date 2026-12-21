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

func capture(name: String) -> void:
	game._refresh()
	await RenderingServer.frame_post_draw
	await RenderingServer.frame_post_draw
	root.get_texture().get_image().save_png("res://build/express-%s.png" % name)

func render_checks() -> void:
	await capture("start")
	press(KEY_F)
	await capture("rolling")
	press(KEY_R)
	press(KEY_J)
	await capture("preview")
	for km in [23.0,24.7,25.7,28.0,48.0]:
		while game.drive.flight >= 0 and game.drive.progress < km/Network.SPAN:
			game.drive.advance(STEP)
		await capture("garden-%d" % roundi(km*10.0))
	for lane in [0,25,75]:
		var d := Drive.new(game.route)
		game.drive = d
		d.position = lane
		d.target = lane
		d.speed = Drive.DEFAULT_CRUISE
		d.start()
		for km in [130.0,179.0,184.0,199.0,204.0,205.0,206.0]:
			if km >= 180.0:
				if d.flight < 0:
					d._launch(0)
				d.progress = (km-180.0)/Network.SPAN
				d._guide_motion()
			d.distance = km
			if d.flight < 0:
				d.advance(STEP)
			await capture("lane-%d-%d" % [lane,km])

func test_transfers(net: Network) -> void:
	var count := 0
	var peak := 0.0
	var lateral := 0.0
	for id in net.links.size():
		var link := net.links[id]
		for path in link.incoming:
			var d := Drive.new(net)
			for v in [50.0,Drive.DEFAULT_CRUISE,Drive.SPEED_MAX]:
				for lane in Network.LANES:
					d.branch = path
					d.speed = v
					d.position = lane
					d.target = lane
					d.distance = link.mark
					d._launch(id)
					check(d.arrival in link.outgoing,"Missing receiving bore")
					var expected := Network.mouth(d.arrival,link.mark+Network.SPAN)+Network.radial(lane)*Drive.RIDE_RADIUS
					check(d.guide_point(0).distance_to(d.launch)<0.01,"Launch discontinuity")
					check(d.guide_point(1).distance_to(expected)<0.01,"Missed receiving lane")
					check(d.speed <= Drive.transfer_limit(d.shift.length()),"Guide too short")
					for u in [0.0,0.211324865,Network.RELEASE,0.5,Network.CATCH,0.788675135,1.0]:
						d.progress = u
						d._guide_motion()
						if u == 0.0 or u == 1.0:
							check(d.velocity.distance_to(Vector3.FORWARD*v)<0.001 and d.acceleration.length()<0.001,"Endpoint impulse")
						if u == 0.5:
							check(d.coil_force.length()<0.001,"Guideway force in free space")
						if u == Network.CATCH:
							var xy: Vector2 = Network.CENTERS[path]
							var center := Vector3(xy.x,xy.y,0)+d.shift*Network.ease(Network.CATCH)
							var offset := d.guide_point(u,link.mark+Network.SPAN*u)-center
							check(absf(offset.length()-Drive.RIDE_RADIUS)<0.01,"Receiving wall clearance")
						check((d.thrust-d.jet_force-d.coil_force).length()<0.01,"Force sharing")
						peak = maxf(peak,d.thrust.length())
						lateral = maxf(lateral,d.acceleration.length())
					count += 1
	check(peak<Drive.THRUST_RATING and lateral<=Drive.SHIFT_ACCEL,"Guide load budget")
	check(count==8400,"Lane coverage")
	print(count," transfers, peak sampled thrust ",peak," N, acceleration ",lateral," m/s²")

func test_controls() -> void:
	press(KEY_F)
	check(game.drive.speed == Drive.SPEED_MAX and game.drive.cruise == Drive.SPEED_MAX,"Rolling start")
	press(KEY_R)
	press(KEY_0)
	press(KEY_0)
	press(KEY_J)
	check(game.drive.arrival == Drive.MAIN,"Explicit lane 00 in preview")
	press(KEY_R)
	press(KEY_7)
	press(KEY_KP_2)
	check(game.drive.target == 72,"Lane input")
	press(KEY_SPACE)
	press(KEY_UP)
	check(game.drive.cruise == 700.0,"Accelerator")
	press(KEY_DOWN)
	for i in 7200:
		game.drive.advance(STEP)
	check(game.drive.lane() == 72,"Roll to target")
	press(KEY_LEFT)
	check(game.drive.target == 71,"Left")
	press(KEY_RIGHT)
	check(game.drive.target == 72,"Right")
	press(KEY_R)
	press(KEY_J)
	var d: Drive = game.drive
	check(d.lane() == 75 and d.arrival == 1 and d.speed == Drive.DEFAULT_CRUISE,"Gardens preview")
	for i in 2000:
		d.advance(STEP)
		if d.in_gap():
			break
	check(d.in_gap() and d.jet_force.length()>10000.0 and d.coil_force.length()<0.01,"Open flight")
	press(KEY_SPACE)
	var saved := d.progress
	d.advance(1.0)
	check(d.progress == saved,"Pause in flight")
	press(KEY_SPACE)
	press(KEY_4)
	press(KEY_5)
	press(KEY_UP)
	for i in 8000:
		d.advance(STEP)
		if d.flight < 0:
			break
	print("Gardens open flight ",d.air_time," seconds. Arrival speed after throttle ",d.speed)
	check(absf(d.air_time-1.85)<0.01,"Default flight time")
	check(d.status(1)==1 and d.lane()==75 and d.target==45 and d.speed>690.0,"Capture or queued controls")
	press(KEY_R)
	press(KEY_TAB)
	check(game.drive.service == 1,"Route switch")
	var hover := Drive.new(game.route)
	hover.position = 50
	hover.target = 50
	hover.cruise = 0.0
	hover.start()
	hover.advance(STEP)
	check(hover.coil_force.distance_to(Vector3.UP*Drive.G*Drive.MASS)<0.01,"Gravity rotated on ceiling")

func test_handoff() -> void:
	var d := Drive.new(game.route)
	d.start()
	d.distance = Network.GATE_KM[0]-20.0
	d.speed = Drive.SPEED_MAX
	d.cruise = Drive.SPEED_MAX
	d.position = 75.0
	d.target = 55
	var peak := 0.0
	for i in 12000:
		if d.aligned:
			d.target = 25
		if d.in_gap():
			d.cruise = 0
		var previous := d.velocity
		d.advance(STEP)
		if i>0:
			peak = maxf(peak,previous.distance_to(d.velocity)/STEP)
		if d.in_gap():
			check(absf(d.speed-Drive.SPEED_MAX)<0.01,"Throttle changed during jet flight")
		if d.flight < 0 and d.jumps>0:
			break
	check(d.jumps == 1 and d.flight < 0 and d.air_time >= 1.2 and d.air_time<1.21,"High-speed crossing")
	check(d.target == 25 and d.lane() != 25 and d.speed < 930.0,"Queued steer and brake")
	check(peak<7.0,"Velocity impulse on late steering")
	print("Maximum-speed gap ",d.air_time," s, peak acceleration under late steering ",peak)

func test_routes() -> void:
	for line in 4:
		var d := Drive.new(game.route,line)
		d.cruise = Drive.SPEED_MAX
		d.start()
		var last := -2
		var peak_load := 0.0
		var peak_thrust := 0.0
		var peak_dv := 0.0
		var peak_speed := 0.0
		for i in 700000:
			var j := d.gate()
			if d.flight < 0 and j >= 0 and j != last:
				last = j
				d.target = 0
				if d.branch == Drive.RING:
					d.target = 75 if j == 2 else 0
				elif d.next_stop() in d.choices(j):
					d.target = (Drive.first_lane(d.next_stop()) + 4) % 100
			var old := d.velocity
			var previous_flight := d.flight
			d.advance(STEP)
			peak_speed = maxf(peak_speed,d.velocity.length())
			peak_load = maxf(peak_load,d.felt_g())
			peak_thrust = maxf(peak_thrust,d.thrust.length())
			peak_dv = maxf(peak_dv,old.distance_to(d.velocity)/STEP)
			if previous_flight == -1 and d.flight >= 0:
				check(absf(d.roll_speed)<0.001,"Residual roll at handoff")
			if previous_flight >= 0 and d.flight == -1:
				check(d.air_time >= 1.199 and d.air_time < 1.86,"Unexpected open gap time")
			if d.phase == Drive.Phase.ARRIVED:
				break
		print(Drive.SERVICES[line], " visits ",d.visited, " time ", d.seconds," distance ",d.travelled," peak m/s ",peak_speed," peak g ",peak_load," peak N ",peak_thrust," peak dv/dt ",peak_dv)
		check(absf(peak_speed-Drive.SPEED_MAX)<0.01,"Express speed not reached or exceeded")
		check(peak_thrust<Drive.THRUST_RATING and peak_dv < 8.0,"Force budget")
		check(d.phase == Drive.Phase.ARRIVED and d.completed() == Drive.PLANS[line].size(),"Itinerary failed")
	var loop := Drive.new(game.route)
	loop.branch = Drive.RING
	loop.distance = Network.LAP-0.0005
	loop.start()
	loop.speed = 650
	loop.advance(1.0/120.0)
	check(loop.distance < 1 and loop.gate() == 0,"Loop seam")

func run() -> void:
	game = preload("res://white_line/white_line.tscn").instantiate()
	root.add_child(game)
	game.set_process(false)
	game.muted = true
	if DisplayServer.get_name() != "headless":
		await render_checks()
	else:
		test_transfers(game.route)
		test_controls()
		test_handoff()
		test_routes()
	game.motor.stop()
	game.queue_free()
	await process_frame
	await create_timer(0.15).timeout
	quit(1 if failed else 0)
