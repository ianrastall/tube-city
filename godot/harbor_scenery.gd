extends Node3D

const Route = preload("res://route.gd")
const PANORAMA = preload("res://assets/harbor-canal.png")
const FACADE = preload("res://facade.gdshader")
const WATER = preload("res://water.gdshader")

var _boxes: Array[Transform3D] = []
var _box_colors: Array[Color] = []
var _buildings: Array[Transform3D] = []
var _building_colors: Array[Color] = []
var _clearance := PackedVector3Array()
var _rng := RandomNumberGenerator.new()


func build(route: Route) -> void:
	_rng.seed = 1145
	_atmosphere()
	_add_water(route.center(Route.FINISH * 0.5, Route.Branch.HARBOR))
	if route.roundabout:
		# Keep towers, cranes and garden platforms clear of all four paths.
		for s in range(0, int(Route.FINISH) + 20, 6):
			_clearance.append(route.center(s, Route.Branch.HARBOR))
			if s >= Route.GARDENS_IN and s <= Route.GARDENS_OUT:
				_clearance.append(route.center(s, Route.Branch.GARDENS))
			if s >= Route.SKYLINE_IN and s <= Route.SKYLINE_OUT:
				_clearance.append(route.center(s, Route.Branch.SKYLINE))
		for s in range(0, int(Route.LAP), 6):
			_clearance.append(route.center(s, Route.Branch.LOOP))
		_loop_waterfront(route)
		_beacon()
	_make_city(route)
	_make_harbor(route)
	_make_gardens(route)
	_make_skyline(route)
	_clearance.clear()
	_make_station(route)
	var plain := StandardMaterial3D.new()
	plain.vertex_color_use_as_albedo = true
	plain.roughness = 0.88
	var facade := ShaderMaterial.new()
	facade.shader = FACADE
	_batch(_boxes, _box_colors, plain)
	_batch(_buildings, _building_colors, facade)


func _atmosphere() -> void:
	var world := WorldEnvironment.new()
	var env := Environment.new()
	var sky := Sky.new()
	var panorama := PanoramaSkyMaterial.new()
	panorama.panorama = PANORAMA
	sky.sky_material = panorama
	env.background_mode = Environment.BG_SKY
	env.sky = sky
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color("#bfced5")
	env.ambient_light_energy = 0.64
	env.fog_enabled = true
	env.fog_mode = Environment.FOG_MODE_DEPTH
	env.fog_depth_begin = 48.0
	env.fog_depth_end = 650.0
	env.fog_density = 0.35
	env.fog_light_color = Color("#91aab1")
	env.fog_sky_affect = 0.12
	world.environment = env
	add_child(world)

	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-24, -38, 0)
	sun.light_color = Color("#ffd8b0")
	sun.light_energy = 0.92
	add_child(sun)


func _add_water(center: Vector3) -> void:
	var water := MeshInstance3D.new()
	var plane := PlaneMesh.new()
	plane.size = Vector2(3600.0, 3600.0)
	var material := ShaderMaterial.new()
	material.shader = WATER
	water.mesh = plane
	water.material_override = material
	water.position = Vector3(center.x, -1.0, center.z)
	water.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(water)


func _loop_waterfront(route: Route) -> void:
	for s in range(0, int(Route.LAP), 60):
		var frame := route.frame(s, Route.Branch.LOOP)
		if route.center(s, Route.Branch.HARBOR).distance_to(frame.origin) > 12.0:
			_box(frame.origin - Vector3.UP * 25.0, Vector3(2.4, 42.5, 2.4), Color("#506e74"))
			_box(frame.origin - Vector3.UP * 3.9, Vector3(10, 0.75, 2), Color("#9eaca6"), frame.basis.get_euler().y)
		if s < 1680 or s > 3480:
			continue
		for side in [-1.0, 1.0]:
			var point := frame.origin + frame.basis.x * float(side) * _rng.randf_range(66, 108)
			var height := _rng.randf_range(24, 82)
			if s > 2240 and s < 2880 and side > 0:
				continue
			point.y = height * 0.5
			var tint := Color("#637e89") if s < 2400 else Color("#937f71")
			_box(point, Vector3(24, height, 26), tint, frame.basis.get_euler().y, true)
			_box(point + Vector3.UP * height * 0.5, Vector3(16, 4, 16), tint.lightened(0.12))


func _beacon() -> void:
	# Concentric seawalls and a striped harbor light at the center of the junction.
	for band in [[0, 4, 43, "#48636b"], [4, 6, 38, "#a4b297"], [6, 9, 21, "#607984"],
			[9, 20, 10, "#ece3c6"], [20, 31, 10, "#c35d41"], [31, 42, 10, "#ece3c6"],
			[42, 53, 10, "#c35d41"], [53, 56, 13, "#374e5a"], [56, 64, 8, "#ffe4a0"],
			[64, 66, 11, "#374e5a"], [66, 72, 5, "#bf6341"]]:
		var mesh := CylinderMesh.new()
		mesh.height = band[1] - band[0]
		mesh.bottom_radius = band[2]
		mesh.top_radius = 0.5 if band[0] == 66 else mesh.bottom_radius
		var material := StandardMaterial3D.new()
		material.albedo_color = Color(band[3])
		if band[0] == 56:
			material.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
		mesh.material = material
		var piece := MeshInstance3D.new()
		piece.mesh = mesh
		piece.position = Vector3(Route.ISLAND.x, (band[0] + band[1]) * 0.5, Route.ISLAND.z)
		add_child(piece)


func _make_city(route: Route) -> void:
	var palette := [Color("#455b69"), Color("#5c6d74"), Color("#728489"), Color("#7b7871")]
	for s in range(2, int(Route.FINISH), 66):
		var frame := route.frame(s, Route.Branch.HARBOR)
		for side in [-1, 1]:
			var side_sign := float(side)
			for row in range(3):
				var width := _rng.randf_range(13.0, 27.0)
				var depth := _rng.randf_range(18.0, 30.0)
				var height := _rng.randf_range(24.0, 76.0) + row * 9.0
				var offset := (98.0 + row * 36.0 + _rng.randf_range(-8.0, 8.0)) * side_sign
				var point := frame.origin + frame.basis.x * offset + frame.basis.z * _rng.randf_range(-19.0, 19.0)
				point.y = height * 0.5 - 0.4
				if not _clearance.is_empty() and Vector2(point.x - Route.ISLAND.x, point.z).length() < 82.0:
					continue
				if _blocks_track(point, Vector3(width, height + 8.0, depth)):
					continue
				var tower_color: Color = palette[_rng.randi_range(0, palette.size() - 1)]
				_box(Vector3(point.x, -0.4, point.z), Vector3(width + 12.0, 3.1, depth + 12.0), Color("#596b6a"))
				_box(point, Vector3(width, height, depth), tower_color, 0.0, true)
				_box(point + Vector3.UP * height * 0.5, Vector3(width * 0.68, 4.0, depth * 0.70), tower_color.darkened(0.1))
		# Regular close supports give a reliable speed reference over the water.
		var height := frame.origin.y - 3.5
		var support := frame.origin
		support.y = height * 0.5 - 0.3
		_box(support, Vector3(2.6, height, 3.4), Color("#455a61"))
		_box(frame.origin - Vector3.UP * 3.75, Vector3(10.3, 0.55, 1.75), Color("#85908c"))


func _make_harbor(route: Route) -> void:
	var dock := Color("#606b66")
	var steel := Color("#b57557")
	var cargo := [Color("#92735e"), Color("#738b7b"), Color("#557380")]
	for s in [40, 160, 298, 475, 600, 800, 1040, 1260, 1430]:
		var frame := route.frame(s, Route.Branch.HARBOR)
		var dock_center := frame.origin + frame.basis.x * 44.0
		dock_center.y = 1.0
		_box(dock_center, Vector3(51, 3, 56), dock)
		for i in range(14):
			var point := dock_center + Vector3(_rng.randf_range(-18, 18), 2.4, _rng.randf_range(-21, 21))
			var cargo_color: Color = cargo[i % cargo.size()]
			_box(point, Vector3(10.0, 2.6, 3.1), cargo_color)
			if i % 3 == 0:
				_box(point + Vector3.UP * 2.5, Vector3(10.0, 2.6, 3.1), cargo_color.lightened(0.10))
		for z in [-10.0, 10.0]:
			_box(dock_center + Vector3(-14, 15, z), Vector3(1.4, 30, 1.4), steel)
			_box(dock_center + Vector3(9, 15, z), Vector3(1.4, 30, 1.4), steel)
			_box(dock_center + Vector3(-8, 30, z), Vector3(44, 1.4, 1.4), steel)
		_box(dock_center + Vector3(-26, 24, 0), Vector3(0.25, 11.0, 0.25), Color("#44545b"))
		_box(dock_center + Vector3(-26, 17, 0), Vector3(5.4, 2.4, 2.8), cargo[0])


func _make_gardens(route: Route) -> void:
	for s in range(480, 960, 38):
		var frame := route.frame(s, Route.Branch.GARDENS)
		var platform := frame.origin - frame.basis.x * 20.0 - Vector3.UP * 8.0
		if _blocks_track(platform + Vector3.UP * 5.0, Vector3(23, 12, 23)):
			continue
		_box(platform, Vector3(22, 1.8, 22), Color("#a1ad8c"))
		_box(platform - Vector3.UP * 15.0, Vector3(4, 29.0, 6), Color("#687775"))
		for i in range(5):
			var tree := platform + Vector3(_rng.randf_range(-8, 8), 0.0, _rng.randf_range(-8, 8))
			var height := _rng.randf_range(3.2, 6.8)
			_box(tree + Vector3.UP * (height * 0.5), Vector3(0.58, height, 0.58), Color("#6d5e46"))
			_box(tree + Vector3.UP * (height + 0.8), Vector3(4.4, 3.2, 4.4), Color("#728e67"), i * 0.75)
			_box(tree + Vector3.UP * (height + 2.4), Vector3(3.05, 2.1, 3.05), Color("#98af75"), i * 0.75)


func _make_skyline(route: Route) -> void:
	for s in range(806, 1250, 49):
		var frame := route.frame(s, Route.Branch.SKYLINE)
		var side := 1.0 if s % 2 == 0 else -1.0
		var point := frame.origin + frame.basis.x * _rng.randf_range(18.0, 25.0) * side
		var height := frame.origin.y + _rng.randf_range(-4.0, 17.0)
		point.y = height * 0.5 - 1.0
		if _blocks_track(point, Vector3(15.0, height + 16.0, 17.0)):
			continue
		_box(point, Vector3(15.0, height, 17), Color("#626d76"), 0.0, true)
		_box(point + Vector3.UP * height * 0.5, Vector3(13.0, 0.9, 15.0), Color("#a8a6a0"))
		_box(point + Vector3.UP * (height * 0.5 + 3.6), Vector3(0.38, 7, 0.38), Color("#ac8168"))


func _make_station(route: Route) -> void:
	var station := route.frame(Route.FINISH + 15.0, Route.Branch.HARBOR)
	var deck := Color("#34494e")
	var yaw := station.basis.get_euler().y
	_box(station.origin, Vector3(13.5, 9.0, 0.8), deck, yaw)
	_box(station * Vector3(0.0, -4.65, 12.0), Vector3(15.0, 2.4, 28.0), deck, yaw)
	_box(station * Vector3(0.0, 4.16, 10.0), Vector3(13.0, 1.0, 24.0), deck, yaw)
	for side in [-1.0, 1.0]:
		_box(station * Vector3(side * 3.90, -0.45, 11.0), Vector3(0.52, 7.6, 23.5), deck, yaw)
		_box(station * Vector3(side * 3.48, -2.80, 12.0), Vector3(0.25, 0.19, 25.0), Color("#9ac5b9"), yaw)
	var nameplate := Label3D.new()
	nameplate.text = "HARBOR TERMINAL"
	nameplate.font_size = 72
	nameplate.pixel_size = 0.008
	nameplate.modulate = Color("#d5e7da")
	nameplate.outline_size = 0
	nameplate.transform = station.translated_local(Vector3(0, -1.80, 0.54))
	add_child(nameplate)


func _blocks_track(point: Vector3, dimensions: Vector3) -> bool:
	var bounds := AABB(point - dimensions * 0.5, dimensions).grow(5.0)
	for sample in _clearance:
		if bounds.has_point(sample):
			return true
	return false


func _box(point: Vector3, dimensions: Vector3, color: Color, yaw := 0.0, facade := false) -> void:
	var basis := Basis(Vector3.UP, yaw).scaled_local(dimensions)
	if facade:
		_buildings.append(Transform3D(basis, point))
		_building_colors.append(color)
	else:
		_boxes.append(Transform3D(basis, point))
		_box_colors.append(color)


func _batch(poses: Array[Transform3D], colors: Array[Color], material: Material) -> void:
	var mesh := BoxMesh.new()
	mesh.size = Vector3.ONE
	mesh.material = material
	var batch := MultiMesh.new()
	batch.transform_format = MultiMesh.TRANSFORM_3D
	batch.use_colors = true
	batch.mesh = mesh
	batch.instance_count = poses.size()
	for i in poses.size():
		batch.set_instance_transform(i, poses[i])
		batch.set_instance_color(i, colors[i])
	var geometry := MultiMeshInstance3D.new()
	geometry.multimesh = batch
	geometry.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(geometry)
