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

func test_jumps(net: Network) -> void:
	var count := 0
	for id in net.links.size():
		var link := net.links[id]
		for path in link.incoming:
			for speed in [50.0,650.0,Drive.SPEED_MAX]:
				for lane in Drive.LANES:
					var d := Drive.new(net)
					d.branch = path
					d.distance = link.mark - 0.001
					d.position = lane
					d.target = lane
					d.cruise = speed
					d.speed = speed
					d.start()
					d.advance(1.0/120.0)
					check(d.flight == id and d.arrival in link.outgoing,"Launch into missing portal")
					var expected := Network.mouth(d.arrival,link.mark+Network.SPAN) + Network.radial(lane)*(Network.RADIUS-Network.EYE)
					var apex := d.flight_point(d.duration*0.5)
					var rise := (d.launch.lerp(expected,0.5)-apex).dot(Network.radial(lane))
					check(rise > 0.0 and rise < 64.1,"Flight outside envelope")
					check(d.flight_point(d.duration).distance_to(expected)<0.05,"Trajectory misses target")
					d.target = (lane+20)%Drive.LANES
					d.advance(d.duration)
					check(d.flight == -1 and d.branch == d.arrival and d.lane() == lane,"In-flight steering changed landing")
					check(d.pose().origin.distance_to(expected)<0.05 and d.speed == speed,"Landing discontinuity or speed change")
					count += 1
	print(count," flight checks passed" if not failed else " flight checks completed with failures")

func run() -> void:
	game = preload("res://white_line/white_line.tscn").instantiate()
	root.add_child(game)
	game.set_process(false)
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
				game.drive.speed = 650
				if mark in [350,370,362,383]:
					game.drive.distance = 349.98
					game.drive.advance(1.0/120.0)
					game.drive._fly((mark-350)*32.0/650.0)
				else:
					game.drive.flight = -1
				game.drive.visited.clear()
				game._refresh()
			await RenderingServer.frame_post_draw
			await RenderingServer.frame_post_draw
			root.get_texture().get_image().save_png("res://build/ceramic-%d.png" % mark)
	else:
		test_jumps(game.route)
		press(KEY_7)
		press(KEY_KP_2)
		check(game.drive.target == 72, "Numeric input")
		press(KEY_SPACE)
		press(KEY_UP)
		check(game.drive.cruise == 700, "Accelerator")
		press(KEY_DOWN)
		check(game.drive.cruise == 650, "Decelerator")
		for i in 360:
			game.drive.advance(1.0/120.0)
		check(game.drive.lane() == 72, "Roll to target")
		press(KEY_LEFT)
		check(game.drive.target == 71, "Left")
		press(KEY_RIGHT)
		game.drive.distance = 349.99
		game.drive.advance(1.0/120.0)
		check(game.drive.flight >= 0 and game.drive.status(1) == 0,"Inbound shown as missed")
		press(KEY_SPACE)
		var before: float = game.drive.distance
		var air: float = game.drive.air_time
		game.drive.advance(1.0)
		check(before == game.drive.distance and game.drive.target == 72 and air == game.drive.air_time,"Midair pause")
		press(KEY_SPACE)
		for i in 300:
			game.drive.advance(1.0/120.0)
		check(game.drive.status(1) == 1,"Gardens not visited after landing")
		press(KEY_R)
		press(KEY_TAB)
		check(game.drive.service == 1 and game.drive.distance == 0.0,"Route switch")
		for line in 4:
			var d := Drive.new(game.route,line)
			d.cruise = Drive.SPEED_MAX
			d.start()
			var last := -2
			for i in 42000:
				var j := d.gate()
				if j >= 0 and j != last:
					last = j
					d.target = 0
					if d.branch == Drive.RING:
						d.target = 75 if j == 2 else 0
					elif d.next_stop() in d.choices(j):
						d.target = (Drive.first_lane(d.next_stop()) + 4) % 100
				d.advance(1.0/120.0)
				if d.phase == Drive.Phase.ARRIVED:
					break
			print(Drive.SERVICES[line], " visits ",d.visited, " time ", d.seconds)
			check(d.phase == Drive.Phase.ARRIVED and d.completed() == Drive.PLANS[line].size(),"Itinerary failed")
		var loop := Drive.new(game.route)
		loop.branch = Drive.RING
		loop.distance = 3599.95
		loop.start()
		loop.speed = 600
		loop.advance(1.0/120.0)
		check(loop.distance < 1 and loop.gate() == 0,"Loop seam")
	game.motor.stop()
	game.queue_free()
	await process_frame
	await create_timer(0.15).timeout
	quit(1 if failed else 0)
