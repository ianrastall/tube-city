extends Node3D

const Route = preload("res://route.gd")
const Ride = preload("res://ride.gd")
const NAMES := ["You", "Kite", "Nova", "Flint"]
const COLORS := [Color("#9adbd1"), Color("#ffad47"), Color("#b199ff"), Color("#ff5869")]
const GRID_LANES := [2, 6, 4]
# Each rider steers towards a sequence of (route marker, target lane) pairs.
# The ride simulation handles acceleration, rolls, pills and forks for all four.
const PLANS := [
	[[24, 0], [112, 1], [184, 7], [264, 0], [390, 7], [553, 2], [735, 3], [951, 4], [1080, 2], [1280, 1], [1350, 0]],
	[[45, 7], [245, 6], [748, 5], [926, 6], [1130, 7], [1345, 6]],
	[[16, 1], [57, 0], [118, 1], [210, 0], [474, 7], [589, 0], [740, 7], [890, 0], [1010, 7], [1152, 0], [1380, 7]],
]

# Zero follows the main line. One takes the alternate, two targets a main-line boost.
const STRATEGIES := [[1, 2, 2, 1, 0, 2], [2, 1, 1, 0, 1, 0], [0, 2, 0, 2, 2, 1]]
var _plans := []
var riders: Array[Ride] = []
var countdown := 3.0
var _moves := [0, 0, 0]
var _craft: Array[Node3D] = []


func reset(player: Ride) -> void:
	_plans = PLANS.duplicate(true)
	if player.route.tour:
		_plan_tour(player.route.leg_count)
	riders = [player]
	countdown = 3.0
	for i in PLANS.size():
		_moves[i] = 0
		var rival := Ride.new(player.route)
		rival.distance = 6.4 + i * 2.1
		rival.previous_distance = rival.distance
		rival.set_grid_lane(GRID_LANES[i])
		rival.phase = Ride.Phase.RIDING
		riders.append(rival)
		if i >= _craft.size():
			var craft := _make_craft(COLORS[i + 1])
			_craft.append(craft)
			add_child(craft)
	draw_riders(1.0)


func _plan_tour(leg_count: int) -> void:
	for i in PLANS.size():
		var plan: Array = _plans[i]
		if i == 1:
			plan.insert(0, [15, 0])
			plan[1] = [105, 7]
		plan.append([1455, 0])
		if i == 0:
			plan.append([1560, 7])
		for j in leg_count * Route.FORKS_PER_LEG:
			var f: Vector4i = Route.FORKS[j]
			var aim := Route.main_lane(j)
			var step := 1 if j % 2 == 0 else -1
			var leg := Route.leg_at(f.x)
			if leg > 0 and j % Route.FORKS_PER_LEG == 0:
				var base := leg * Route.LEG
				if (leg + i) % 3 == 0:
					# Take the inner arc, collect its gold, then leave at gate two.
					plan.append_array([[base, 1], [base + Route.RINGS[leg][0] + 3, (leg + 1) % 8], [base + 570, 7]])
				else:
					plan.append_array([[base, 0], [base + 395, (leg + 2) % 8],
						[base + 545, 0], [base + 915, (leg + 6) % 8], [base + 1030, 0]])
			match STRATEGIES[i][(j + leg) % Route.FORKS_PER_LEG]:
				1:
					plan.append_array([[f.x - 160, f.z], [f.x + 128, f.w],
						[f.x + 265, wrapi(f.w + 2, 0, 8)], [f.y - 70, 0]])
				2:
					plan.append_array([[f.x - 125, aim], [f.x + 115, aim + step],
						[f.x + 355, aim], [f.y - 60, 0]])
				_:
					plan.append_array([[f.x - 122, 0], [f.x + 218, 1], [f.x + 512, aim]])
			plan.append([f.y + 25, (j + 2) % 8])
			if j % Route.FORKS_PER_LEG == Route.FORKS_PER_LEG - 1 and i != 2:
				plan.append([leg * Route.LEG + 7925, 1])


func tick(dt: float) -> void:
	var player := riders[0]
	if player.phase == Ride.Phase.COUNTDOWN:
		countdown = maxf(0.0, countdown - dt)
		if countdown < 0.00001:
			countdown = 0.0
			player.phase = Ride.Phase.RIDING
		return
	if player.phase != Ride.Phase.RIDING and player.phase != Ride.Phase.FINISHED:
		return
	for i in PLANS.size():
		var rival := riders[i + 1]
		var step: int = _moves[i]
		if step < _plans[i].size() and rival.distance >= _plans[i][step][0]:
			var delta := wrapi(int(_plans[i][step][1]) - rival.lane(), -4, 4)
			if delta:
				rival.roll(signi(delta), absi(delta))
				if absi(delta) == 4:
					rival.roll(signi(delta), 1)
			_moves[i] += 1
		rival.tick(dt)


func draw_riders(fraction: float) -> void:
	var player := riders[0]
	for i in _craft.size():
		var rival := riders[i + 1]
		var craft := _craft[i]
		var distance := lerpf(rival.previous_distance, rival.distance, fraction)
		var angle := lerpf(rival.previous_angle, rival.angle, fraction)
		var frame := rival.route.frame(distance, rival.branch)
		var up := -Route.radial(frame.basis, angle)
		var pose := Transform3D(Basis(up.cross(frame.basis.z), up, frame.basis.z), frame.origin - up * 2.47)
		craft.transform = pose
		# Riders can pass through one another. Keep the cockpit clear during a pass.
		var overlap := absf(distance - player.distance) < 2.0 and absf(angle_difference(player.angle, angle)) < 0.43
		craft.visible = not overlap and rival.phase != Ride.Phase.FINISHED


func progress(rider: Ride) -> float:
	# Beyond the last exit the rider must circle back to the first gate.
	if rider.branch == Route.Branch.LOOP:
		var leg := Route.leg_at(rider.distance)
		if rider.distance < leg * Route.LEG + Route.RINGS[leg][-1]:
			return rider.distance
		return rider.distance - Route.LAP
	return rider.distance


func _ahead(a: int, b: int) -> bool:
	var first := riders[a]
	var second := riders[b]
	if first.phase == Ride.Phase.FINISHED and second.phase == Ride.Phase.FINISHED:
		return first.seconds < second.seconds
	if first.phase == Ride.Phase.FINISHED or second.phase == Ride.Phase.FINISHED:
		return first.phase == Ride.Phase.FINISHED
	return progress(first) > progress(second)


func order() -> Array:
	var positions := range(riders.size())
	positions.sort_custom(_ahead)
	return positions


static func clock_text(seconds: float) -> String:
	var ticks := floori(seconds * 100.0)
	return "%d:%02d.%02d" % [floori(ticks / 6000.0), floori(ticks / 100.0) % 60, ticks % 100]


func _make_craft(paint: Color) -> Node3D:
	var model := Node3D.new()
	var body := _material(paint)
	var carbon := _material(Color("#1c2c3b"))
	var visor := _material(Color("#38576c"))
	var light := _material(paint.lightened(0.32), true)
	# Tapered central hull and tinted canopy.
	_pod(model, Vector3.ZERO, Vector3(0.94, 0.60, 2.12), body)
	_pod(model, Vector3(0, 0.19, -0.04), Vector3(0.72, 0.54, 1.26), visor)
	_part(model, Vector3(0, -0.16, 0.22), Vector3(1.06, 0.19, 1.38), carbon)
	_part(model, Vector3(0, 0.05, 0.86), Vector3(0.72, 0.25, 0.28), carbon)
	_part(model, Vector3(0, 0.07, 1.01), Vector3(0.59, 0.065, 0.03), light)
	for side in [-1.0, 1.0]:
		var x := float(side)
		var wing := _part(model, Vector3(0.60 * x, 0, 0.38), Vector3(0.62, 0.09, 0.47), body)
		wing.rotation.y = -0.44 * x
		var fin := _part(model, Vector3(0.76 * x, 0.13, 0.65), Vector3(0.072, 0.48, 0.54), body)
		fin.rotation.z = -0.4 * x
		fin.rotation.x = 0.45
		_pod(model, Vector3(0.53 * x, -0.072, 0.44), Vector3(0.35, 0.33, 1.33), carbon)
		_pod(model, Vector3(0.53 * x, -0.072, 1.04), Vector3(0.24, 0.22, 0.28), light)
	return model


func _material(tint: Color, lit := false) -> StandardMaterial3D:
	var mat := StandardMaterial3D.new()
	mat.albedo_color = tint
	mat.roughness = 0.38
	if lit:
		mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	return mat


func _part(parent: Node3D, point: Vector3, dimensions: Vector3, mat: Material) -> MeshInstance3D:
	var mesh := BoxMesh.new()
	mesh.size = dimensions
	var part := MeshInstance3D.new()
	part.mesh = mesh
	part.material_override = mat
	part.position = point
	parent.add_child(part)
	return part


func _pod(parent: Node3D, point: Vector3, dimensions: Vector3, mat: Material) -> void:
	var mesh := SphereMesh.new()
	mesh.radial_segments = 16
	mesh.rings = 10
	var part := MeshInstance3D.new()
	part.mesh = mesh
	part.material_override = mat
	part.position = point
	part.scale = dimensions
	parent.add_child(part)
