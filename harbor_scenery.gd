extends Node3D

const Route = preload("res://route.gd")


func build(route: Route) -> void:
	var world := WorldEnvironment.new()
	var env := Environment.new()
	env.background_mode = Environment.BG_COLOR
	env.background_color = Color("#0d1c2b")
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color("#c7e6f1")
	env.ambient_light_energy = 0.86
	world.environment = env
	add_child(world)
	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-35, -40, 0)
	sun.light_energy = 0.7
	add_child(sun)

	var finish := route.frame(route.finish + (Route.RUNOUT if route.tour else 0.0) + 7.0, Route.Branch.HARBOR)
	var wall := MeshInstance3D.new()
	var mesh := BoxMesh.new()
	mesh.size = Vector3(9, 9, 0.5)
	var material := StandardMaterial3D.new()
	material.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	material.albedo_color = Color("#142831")
	mesh.material = material
	wall.mesh = mesh
	wall.transform = finish
	add_child(wall)
	for radius in [2.99, 3.25]:
		var light := MeshInstance3D.new()
		var ring := TorusMesh.new()
		ring.inner_radius = radius - 0.04
		ring.outer_radius = radius + 0.04
		ring.material = material.duplicate()
		ring.material.albedo_color = Color("#91f9de")
		light.mesh = ring
		light.transform = finish.translated_local(Vector3.BACK * 0.32).rotated_local(Vector3.RIGHT, PI / 2.0)
		add_child(light)
	var nameplate := Label3D.new()
	nameplate.text = "HARBOR TERMINAL"
	nameplate.font_size = 96
	nameplate.pixel_size = 0.006
	nameplate.outline_size = 0
	nameplate.modulate = Color("#d5e7da")
	nameplate.transform = finish.translated_local(Vector3(0, -1.1, 0.4))
	add_child(nameplate)
