extends Node3D

const Net = preload("res://white_line/network.gd")
const Drive = preload("res://white_line/drive.gd")
const SIDES := 200
const HALL := 1200.0
const FAR := 5400.0
const CERAMIC = preload("res://white_line/ceramic.gdshader")
const SHAFT = preload("res://white_line/shaft.gdshader")
var network: Net
var tubes: Array[Node3D] = []
var halls: Array[Node3D] = []
var visible_parts: Array[Node3D] = []
var active_parts: Array[Node3D] = []
var indices := PackedInt32Array()
var directions := PackedVector3Array()
var sign_font := SystemFont.new()

func build(course: Net) -> void:
	network = course
	sign_font.font_names = PackedStringArray(["Bahnschrift","Segoe UI"])
	sign_font.font_weight = 700
	for k in SIDES+1:
		directions.append(Net.radial(k*0.5))
	for i in 64:
		for k in SIDES:
			var a := i*(SIDES+1)+k
			indices.append_array(PackedInt32Array([a,a+1,a+SIDES+1,a+1,a+SIDES+2,a+SIDES+1]))
	for id in course.legs:
		var seg: Dictionary = course.legs[id]
		var parent := Node3D.new()
		add_child(parent)
		parent.hide()
		tubes.append(parent)
		var mat := ShaderMaterial.new()
		mat.shader = CERAMIC
		mat.set_shader_parameter("body",Net.COLORS[seg.path])
		mat.set_shader_parameter("length_m",(seg.end-seg.start)*Net.SCALE)
		mat.set_shader_parameter("has_gap",seg.link >= 0)
		var destinations: Array = []
		if seg.link >= 0:
			var gate: int = course.links[seg.link].gate
			destinations = Net.choices(seg.path,gate)
			if gate < 0 and seg.path != Net.MAIN:
				mat.set_shader_parameter("merge",true)
				mat.set_shader_parameter("exit_a",Net.COLORS[Net.MAIN])
		for n in destinations.size():
			var path: int = destinations[n]
			mat.set_shader_parameter("exit_a" if n == 0 else "exit_b",Net.COLORS[path])
			mat.set_shader_parameter("lane_a" if n == 0 else "lane_b",float(Net.EXITS[path]))
		var rings := ceili((seg.end-seg.start)*0.5)
		for first in range(0,rings,64):
			_strip(parent,seg,first,mini(first+64,rings),rings,mat)
	for id in course.links.size():
		_hall(course.links[id])

func _strip(parent: Node3D, seg: Dictionary, first: int, last: int, rings: int, mat: Material) -> void:
	var points := PackedVector3Array()
	var uv := PackedVector2Array()
	points.resize((last-first+1)*(SIDES+1))
	uv.resize(points.size())
	for row in range(first,last+1):
		var s := lerpf(seg.start,seg.end,float(row)/rings)
		var frame := Net.frame(seg,s)
		for k in SIDES+1:
			var index := (row-first)*(SIDES+1)+k
			points[index] = frame.origin + (frame.basis*directions[k])*Net.RADIUS
			uv[index] = Vector2(k*0.5,(s-seg.start)*Net.SCALE)
	_surface(parent,points,uv,last-first,mat)

func _surface(parent: Node3D, points: PackedVector3Array, uv: PackedVector2Array, rows: int, mat: Material) -> void:
	var data := []
	data.resize(Mesh.ARRAY_MAX)
	data[Mesh.ARRAY_VERTEX] = points
	data[Mesh.ARRAY_TEX_UV] = uv
	data[Mesh.ARRAY_INDEX] = indices.slice(0,rows*SIDES*6)
	var shell := MeshInstance3D.new()
	shell.mesh = ArrayMesh.new()
	shell.mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,data)
	shell.material_override = mat
	shell.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	parent.add_child(shell)

func _hall(link: Dictionary) -> void:
	var hall := Node3D.new()
	hall.position.z = -link.mark*Net.SCALE
	add_child(hall)
	halls.append(hall)
	hall.hide()
	var mat := ShaderMaterial.new()
	mat.shader = SHAFT
	var points := PackedVector3Array()
	var uv := PackedVector2Array()
	for row in 2:
		for k in SIDES+1:
			points.append(directions[k]*HALL + Vector3.FORWARD * row*Net.GAP)
			uv.append(Vector2(k*0.5,row*Net.GAP))
	_surface(hall,points,uv,1,mat)
	var face := MeshInstance3D.new()
	var quad := QuadMesh.new()
	quad.size = Vector2.ONE*HALL*2.1
	face.mesh = quad
	face.position.z = -Net.GAP
	hall.add_child(face)
	var wall := mat.duplicate() as ShaderMaterial
	face.material_override = wall
	wall.set_shader_parameter("end_wall",true)
	for i in link.outgoing.size():
		var path: int = link.outgoing[i]
		var xy: Vector2 = Net.CENTERS[path]
		wall.set_shader_parameter("center%d" % i,xy)
		wall.set_shader_parameter("tint%d" % i,Net.COLORS[path])
		var label := Label3D.new()
		var lettering := FontVariation.new()
		lettering.base_font = sign_font
		lettering.spacing_glyph = 9
		label.font = lettering
		label.text = Drive.NAMES[path].to_upper()
		label.font_size = 108
		label.pixel_size = 0.33
		label.outline_size = 8
		label.modulate = Color("#97eaff")
		label.outline_modulate = Color("#03182d")
		label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
		label.visibility_range_end = 3900
		label.position = Vector3(xy.x,xy.y+247.0,-Net.GAP+1)
		hall.add_child(label)

func _enable(node: Node3D) -> void:
	active_parts.append(node)
	if not node.visible:
		node.show()

func _ahead(seg: Dictionary, s: float) -> void:
	_enable(tubes[seg.id])
	if seg.link < 0 or (seg.end-s)*Net.SCALE > FAR:
		return
	_open(seg.link,s)

func _open(id: int,s: float) -> void:
	var link := network.links[id]
	_enable(halls[id])
	for path in link.outgoing:
		_ahead(network.segment(path,link.mark+Net.SPAN),s)

func follow(drive: Drive) -> void:
	active_parts.clear()
	if drive.flight >= 0:
		_open(drive.flight,drive.distance)
	else:
		_ahead(drive.segment(),drive.distance)
	for node in visible_parts:
		if node not in active_parts:
			node.hide()
	var previous := visible_parts
	visible_parts = active_parts
	active_parts = previous
