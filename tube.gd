extends Node3D

const Route = preload("res://route.gd")
const WALL = preload("res://wall.gdshader")
const RING_STEP := 2.0
const SEGMENTS_PER_LANE := 6
const START := -2.0
const CHUNK := 192.0
var _route: Route

var _roundabout := false
var _wall := ShaderMaterial.new()
var _pills: Array[Node3D] = []
var _pill_mesh := SphereMesh.new()
var _pill_materials: Array[StandardMaterial3D] = []
var _chevron_meshes: Array[ArrayMesh] = []


func build(route: Route) -> void:
	_route = route
	_roundabout = route.roundabout
	_wall.shader = WALL
	_wall.set_shader_parameter("finish_mark", route.finish)
	_wall.set_shader_parameter("entries", Vector3(Route.SECTORS[1], Route.SECTORS[2], Route.SECTORS[3]))
	_add_shell(route, Route.Branch.HARBOR, START, route.finish + (Route.RUNOUT if route.tour else 0.0) + 20.0)
	_add_shell(route, Route.Branch.GARDENS, Route.GARDENS_IN, Route.GARDENS_OUT)
	_add_shell(route, Route.Branch.SKYLINE, Route.SKYLINE_IN, Route.SKYLINE_OUT)
	if _roundabout:
		_add_shell(route, Route.Branch.LOOP, 0.0, Route.LAP)
	if route.tour:
		for i in Route.FORKS.size():
			var fork: Vector4i = Route.FORKS[i]
			_add_shell(route, Route.Branch.FORGE + i, fork.x, fork.y)
	_build_pills(route)


func select_lane(lane: int) -> void:
	_wall.set_shader_parameter("selected_lane", lane)


func collect(index: int) -> void:
	_pills[index].hide()


func reset_pills() -> void:
	for pill in _pills:
		pill.show()


func _add_shell(route: Route, branch: int, start: float, end: float) -> void:
	# Short meshes let Godot cull distant parts of the closed course.
	while start < end:
		var stop := minf(start + CHUNK, end)
		_build_chunk(route, branch, start, stop)
		start = stop


func _build_chunk(route: Route, branch: int, start: float, end: float) -> void:
	var surface := SurfaceTool.new()
	surface.begin(Mesh.PRIMITIVE_TRIANGLES)
	var ring_count := ceili((end - start) / RING_STEP)
	var emitted := 0
	for ring in range(ring_count):
		var start_s := lerpf(start, end, float(ring) / ring_count)
		var end_s := lerpf(start, end, float(ring + 1) / ring_count)
		var mid_s := (start_s + end_s) * 0.5
		var first := route.frame(start_s, branch)
		var second := route.frame(end_s, branch)
		var mid := route.frame(mid_s, branch)
		var near_start: Array[Transform3D] = []
		var near_end: Array[Transform3D] = []
		var nearby: Array = []
		if mid_s < Route.FINISH:
			nearby = [Route.Branch.HARBOR, Route.Branch.GARDENS, Route.Branch.SKYLINE]
			if _roundabout:
				nearby.append(Route.Branch.LOOP)
		elif route.tour and branch != Route.Branch.LOOP:
			for i in Route.FORKS.size():
				var f: Vector4i = Route.FORKS[i]
				if mid_s > f.x and mid_s < f.y:
					nearby = [Route.Branch.HARBOR, Route.Branch.FORGE + i]
					break
		if not nearby.is_empty():
			var trunk := route.center(mid_s, Route.Branch.HARBOR)
			if branch != Route.Branch.HARBOR and mid.origin.distance_to(trunk) < 0.005:
				continue
			for other in nearby:
				if other == branch:
					continue
				var other_center := route.center(mid_s, other)
				if other != Route.Branch.HARBOR and trunk.distance_to(other_center) < 0.005:
					continue
				if mid.origin.distance_to(other_center) < 8.5:
					near_start.append(route.frame(start_s, other))
					near_end.append(route.frame(end_s, other))

		for lane in range(Route.LANES):
			var tint := _lane_tint(branch, lane, mid_s)
			var lead := _lead(branch, lane, mid_s)
			var guide := Vector2(1.0 - smoothstep(45.0, 115.0, lead), 0.0)
			if _roundabout:
				guide.y = 1.0 - smoothstep(10.0, 21.0, lead)
			if route.tour and branch != Route.Branch.LOOP:
				guide.y += 2.0 * Route.district(mid_s)
			# Share the two vertices at each division across adjacent triangles.
			var base := (emitted * Route.LANES + lane) * (SEGMENTS_PER_LANE + 1) * 2
			for segment in range(SEGMENTS_PER_LANE + 1):
				var a := float(lane) - 0.5 + float(segment) / SEGMENTS_PER_LANE
				_vertex(surface, first, a, start_s, tint, guide, near_start)
				_vertex(surface, second, a, end_s, tint, guide, near_end)
				if segment != SEGMENTS_PER_LANE:
					var v := base + segment * 2
					surface.add_index(v)
					surface.add_index(v + 1)
					surface.add_index(v + 2)
					surface.add_index(v + 2)
					surface.add_index(v + 1)
					surface.add_index(v + 3)

		emitted += 1
	if emitted == 0:
		return
	var shell := MeshInstance3D.new()
	shell.mesh = surface.commit()
	shell.material_override = _wall
	shell.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(shell)


func _lane_tint(branch: int, lane: int, distance: float) -> Color:
	var tint: Color = Route.BRANCH_COLORS[branch]
	var next := _route.next_gate(distance, branch)
	if _roundabout and (branch == Route.Branch.LOOP or (branch == Route.Branch.HARBOR and next >= 0)):
		tint = Route.BRANCH_COLORS[Route.junction_path(branch, lane, next)]
	elif branch == Route.Branch.HARBOR and distance < Route.SKYLINE_IN:
		var destination := Route.lane_destination(lane)
		if destination != Route.Branch.GARDENS or distance < Route.GARDENS_IN:
			tint = Route.BRANCH_COLORS[destination]
	if _route.tour and branch != Route.Branch.LOOP and distance >= Route.SECTORS[1]:
		var district := Route.district(distance)
		if branch == Route.Branch.HARBOR and (next < 0 or Route.junction_path(branch, lane, next) == branch):
			tint = Route.LIGHTS[district]
	return tint


func _lead(branch: int, lane: int, distance: float) -> float:
	if branch != Route.Branch.HARBOR and branch != Route.Branch.LOOP:
		return INF
	if _roundabout:
		var next := _route.next_gate(distance, branch)
		if next >= 0 and Route.junction_path(branch, lane, next) != branch:
			return Route.gate_mark(next) - distance
	elif Route.lane_destination(lane) == Route.Branch.GARDENS and distance < Route.GARDENS_IN:
		return Route.GARDENS_IN - distance
	elif Route.lane_destination(lane) == Route.Branch.SKYLINE and distance < Route.SKYLINE_IN:
		return Route.SKYLINE_IN - distance
	return INF


func _vertex(surface: SurfaceTool, frame: Transform3D, lane: float, distance: float, tint: Color, guide: Vector2, neighbours: Array[Transform3D]) -> void:
	# Clip the wall against adjacent tubes. Interpolating clearance across each
	# triangle gives a smooth fork instead of cutting out entire panels.
	var vertex := frame.origin + Route.radial(frame.basis, lane * Route.LANE_ANGLE) * Route.RADIUS
	for other in neighbours:
		var offset := (vertex - other.origin).slide(other.basis.z)
		var clearance := offset.length() - Route.RADIUS
		tint.a = minf(tint.a, 0.5 + clearance * 0.25)
	surface.set_uv(Vector2(lane / Route.LANES, distance))
	surface.set_uv2(guide)
	surface.set_color(tint)
	surface.add_vertex(vertex)


func _build_pills(route: Route) -> void:
	_pill_mesh.radius = 0.5
	_pill_mesh.height = 1.0
	_pill_mesh.radial_segments = 20
	_pill_mesh.rings = 8
	for kind in Route.PILL_COLORS.size():
		var material := StandardMaterial3D.new()
		material.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
		material.albedo_color = Route.PILL_COLORS[kind]
		_pill_materials.append(material)
		_chevron_meshes.append(_make_chevron(material))

	for item: Vector4i in route.pills:
		if item.y == Route.Branch.LOOP and not _roundabout:
			continue
		var pill := Node3D.new()
		pill.transform = _wall_frame(route, item.x, item.y, item.z, 2.91)
		var body := MeshInstance3D.new()
		body.mesh = _pill_mesh
		body.material_override = _pill_materials[item.w]
		body.scale = Vector3(1.12, 0.84, 0.22)
		pill.add_child(body)

		var symbol := Label3D.new()
		symbol.text = Route.PILL_SYMBOLS[item.w]
		symbol.font_size = 64
		symbol.pixel_size = 0.010
		symbol.outline_size = 0
		symbol.modulate = Color("#10202a")
		symbol.position.z = 0.122
		pill.add_child(symbol)
		add_child(pill)
		_pills.append(pill)

		for lead in [11.0, 18.0, 27.0, 40.0, 57.0]:
			var arrows := MeshInstance3D.new()
			arrows.mesh = _chevron_meshes[item.w]
			var marker := _wall_frame(route, item.x - lead, item.y, item.z, 3.28)
			arrows.transform = pill.transform.affine_inverse() * marker
			pill.add_child(arrows)


func _wall_frame(route: Route, distance: float, branch: int, lane: int, radius: float) -> Transform3D:
	var frame := route.frame(distance, branch)
	var out := Route.radial(frame.basis, lane * Route.LANE_ANGLE)
	var forward := -frame.basis.z
	var up := -out
	return Transform3D(Basis(forward.cross(up), up, -forward), frame.origin + out * radius)


func _make_chevron(material: Material) -> ArrayMesh:
	var surface := SurfaceTool.new()
	surface.begin(Mesh.PRIMITIVE_TRIANGLES)
	var arrow_material := material.duplicate() as StandardMaterial3D
	arrow_material.cull_mode = BaseMaterial3D.CULL_DISABLED
	arrow_material.albedo_color = arrow_material.albedo_color.darkened(0.09)
	surface.set_material(arrow_material)
	for z in [0.38, -0.38]:
		for direction in [-1.0, 1.0]:
			var tip := Vector3(0.0, 0.0, z - 0.50)
			var inset := Vector3(0.0, 0.0, z - 0.14)
			var end := Vector3(direction * 0.78, 0.0, z + 0.47)
			var elbow := Vector3(direction * 0.64, 0.0, z + 0.58)
			for vertex in [tip, end, elbow, tip, elbow, inset]:
				surface.add_vertex(vertex)
	return surface.commit()
