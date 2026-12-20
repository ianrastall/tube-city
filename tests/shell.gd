extends SceneTree

# Run with a renderer at 854x480. Any visible magenta background is a missing wall.
const Route = preload("res://route.gd")
var game
var samples := 0
var leaks := 0


func _initialize() -> void:
	_check_shell.call_deferred()


func _check_shell() -> void:
	game = load("res://harbor.tscn").instantiate()
	root.add_child(game)
	game.set_physics_process(false)
	game.set_process(false)
	game._hud.hide()
	game._scenery.get_child(0).environment.background_color = Color.MAGENTA
	for leg in Route.LEGS:
		var base := leg * Route.LEG
		game._tube.prepare(base)
		game._tube._finish_section()
		for offset in [-1, 0, 1, 35, 144]:
			await _sample(base + offset, Route.Branch.HARBOR)
		for pos in Route.RINGS[leg]:
			for path in [Route.Branch.HARBOR, Route.Branch.LOOP]:
				for offset in [-90, -54, -32, -20, -9, -3, 0, 5, 15, 27, 46, 73]:
					await _sample(base + pos + offset, path)
		for offset in [-30, -10, -1, 0, 2]:
			await _sample(base + Route.LAP + offset if offset < 0 else base + offset, Route.Branch.LOOP)
		for j in Route.FORKS_PER_LEG:
			var i := leg * Route.FORKS_PER_LEG + j
			var f: Vector4i = Route.FORKS[i]
			for pos in [f.x, f.y]:
				for offset in [-94, -68, -45, -28, -12, -3, 0, 5, 15, 26, 43, 67, 90]:
					var d: int = pos + offset
					await _sample(d, Route.Branch.HARBOR)
					if d >= f.x and d <= f.y:
						await _sample(d, Route.Branch.FORGE + i)
		print(Route.LEG_NAMES[leg], " checked. Views ", samples, ", leaks ", leaks)
	for distance in [Route.TOUR_FINISH - 250, Route.TOUR_FINISH - 25, Route.TOUR_FINISH]:
		await _sample(distance, 0)
	game.queue_free()
	await process_frame
	await create_timer(0.2).timeout
	print(samples, " views, ", leaks, " leaks")
	quit(1 if leaks else 0)


func _sample(distance: float, branch: int) -> void:
	game._ride.distance = distance
	game._ride.angle = (samples % Route.LANES) * Route.LANE_ANGLE
	game._ride.branch = branch
	game._draw_camera(1.0)
	game._sign.hide()
	await RenderingServer.frame_post_draw
	var snap := root.get_texture().get_image()
	snap.convert(Image.FORMAT_RGB8)
	var buf := snap.get_data()
	var k := buf.find(255)
	while k != -1 and k + 2 < buf.size():
		if k % 3 == 0 and buf[k + 1] < 3 and buf[k + 2] > 250:
			leaks += 1
			print("Background at ", distance, " on branch ", branch, " lane ", samples % Route.LANES)
			if leaks == 1:
				snap.save_png("user://shell-gap.png")
			break
		k = buf.find(255, k + 1)
	samples += 1
