extends Node3D

const Net = preload("res://white_line/network.gd")
const Drive = preload("res://white_line/drive.gd")
const SIDES := 200
const HALL := 2250.0
const FAR := 24500.0
const CERAMIC = preload("res://white_line/ceramic.gdshader")
const SHAFT = preload("res://white_line/shaft.gdshader")
var network: Net
var tubes: Array[Node3D] = []
var complexes := {}
var visible_parts: Array[Node3D] = []
var profiles := {}
var sign_font := SystemFont.new()
var motion := 0.0

# Reuse a small library of normalized shells. The vertex shader evaluates
# the same bend or transfer as the pilot, so the 3,000 km line does not need
# a separate mesh per metre. Each profile can also be a subset of the lanes.
func _profile(first: int, last: int, rows: int) -> ArrayMesh:
	var key := Vector3i(first,last,rows)
	if profiles.has(key):
		return profiles[key]
	var columns := (last-first)*2+1
	var points := PackedVector3Array()
	var uv := PackedVector2Array()
	var indices := PackedInt32Array()
	for row in rows+1:
		var t := float(row)/rows
		for col in columns:
			var lane := first-0.5+col*0.5
			points.append(Net.radial(lane)*Net.RADIUS)
			uv.append(Vector2(lane,t))
			if row < rows and col < columns-1:
				var a := row*columns+col
				indices.append_array(PackedInt32Array([a,a+1,a+columns,a+columns,a+1,a+columns+1]))
	var data := []
	data.resize(Mesh.ARRAY_MAX)
	data[Mesh.ARRAY_VERTEX] = points
	data[Mesh.ARRAY_TEX_UV] = uv
	data[Mesh.ARRAY_INDEX] = indices
	var mesh := ArrayMesh.new()
	mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,data)
	profiles[key] = mesh
	return mesh

func _surface(parent: Node3D, mesh: ArrayMesh, mat: ShaderMaterial, length_m: float) -> void:
	var shell := MeshInstance3D.new()
	shell.mesh = mesh
	shell.material_override = mat
	shell.custom_aabb = AABB(Vector3(-8500,-8500,-length_m-100),Vector3(17000,17000,length_m+200))
	shell.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	parent.add_child(shell)

func _parent(path: int) -> Node3D:
	var root := Node3D.new()
	root.position = Net.mouth(path,0)
	add_child(root)
	root.hide()
	return root

func build(course: Net) -> void:
	network = course
	sign_font.font_names = PackedStringArray(["Bahnschrift","Segoe UI"])
	sign_font.font_weight = 700
	for id in course.legs:
		var seg: Dictionary = course.legs[id]
		var parent := _parent(seg.path)
		tubes.append(parent)
		var mat := ShaderMaterial.new()
		mat.shader = CERAMIC
		var length_m: float = (seg.end-seg.start)*Net.SCALE
		mat.set_shader_parameter("body",Net.COLORS[seg.path])
		mat.set_shader_parameter("length_m",length_m)
		mat.set_shader_parameter("bend_start",(seg.begin-seg.start)*Net.SCALE)
		mat.set_shader_parameter("wave",seg.wave)
		mat.set_shader_parameter("side",seg.side)
		mat.set_shader_parameter("amplitude",seg.amplitude)
		mat.set_shader_parameter("has_gap",seg.link >= 0)
		if seg.link >= 0:
			var link := course.links[seg.link]
			var exits := Net.choices(seg.path,link.gate)
			if link.gate < 0 and seg.path != Net.MAIN:
				mat.set_shader_parameter("merge",true)
				mat.set_shader_parameter("exit_a",Net.COLORS[Net.MAIN])
			for n in exits.size():
				var path: int = exits[n]
				mat.set_shader_parameter("exit_a" if n == 0 else "exit_b",Net.COLORS[path])
				mat.set_shader_parameter("lane_a" if n == 0 else "lane_b",float(Net.EXITS[path]))
			complexes[id] = _junction(seg,link)
		_surface(parent,_profile(0,Net.LANES,1024),mat,length_m)

func _guide(parent: Node3D, path: int, dest: int, first: int, last: int, receiving: bool) -> void:
	var mat := ShaderMaterial.new()
	mat.shader = CERAMIC
	mat.set_shader_parameter("body",Net.COLORS[dest])
	mat.set_shader_parameter("length_m",Net.GUIDE)
	mat.set_shader_parameter("transfer",true)
	mat.set_shader_parameter("receiving",receiving)
	mat.set_shader_parameter("shift",Net.CENTERS[dest]-Net.CENTERS[path])
	mat.set_shader_parameter("guide_start",Net.GUIDE+Net.GAP if receiving else 0.0)
	mat.set_shader_parameter("span",Net.LENGTH)
	mat.set_shader_parameter("colored",path != dest and not receiving)
	_surface(parent,_profile(first,last,256),mat,Net.LENGTH)

func _junction(seg: Dictionary, link: Dictionary) -> Node3D:
	var root := _parent(seg.path)
	# Split along the actual tile boundaries. The departure strips gradually
	# diverge, end at the launch lip, and resume as complete receiving tubes.
	var first := 0
	var portals: Array[int] = []
	while first < Net.LANES:
		var dest := Net.destination(seg.path,link.gate,first)
		var last := first+1
		while last < Net.LANES and Net.destination(seg.path,link.gate,last) == dest:
			last += 1
		_guide(root,seg.path,dest,first,last,false)
		if dest not in portals:
			portals.append(dest)
			_guide(root,seg.path,dest,0,Net.LANES,true)
		first = last

	var vault := ShaderMaterial.new()
	vault.shader = SHAFT
	vault.set_shader_parameter("radius",HALL)
	vault.set_shader_parameter("depth",Net.GUIDE+Net.GAP)
	_surface(root,_profile(0,Net.LANES,1),vault,Net.LENGTH)
	var face := MeshInstance3D.new()
	var quad := QuadMesh.new()
	quad.size = Vector2.ONE*HALL*2.1
	face.mesh = quad
	face.position.z = -Net.GUIDE-Net.GAP
	root.add_child(face)
	var wall := vault.duplicate() as ShaderMaterial
	face.material_override = wall
	wall.set_shader_parameter("end_wall",true)
	wall.set_shader_parameter("bore",Net.RADIUS)
	for i in portals.size():
		var path := portals[i]
		var xy: Vector2 = (Net.CENTERS[path]-Net.CENTERS[seg.path])*Net.ease(Net.CATCH)
		wall.set_shader_parameter("center%d" % i,xy)
		wall.set_shader_parameter("tint%d" % i,Net.COLORS[path])
		var label := Label3D.new()
		var lettering := FontVariation.new()
		lettering.base_font = sign_font
		lettering.spacing_glyph = 9
		label.font = lettering
		label.text = Drive.NAMES[path].to_upper()
		label.font_size = 108
		label.pixel_size = 0.56
		label.outline_size = 8
		label.modulate = Color("#97eaff")
		label.outline_modulate = Color("#03182d")
		label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
		label.visibility_range_end = 14000
		label.position = Vector3(xy.x,xy.y+479.0,face.position.z+2)
		root.add_child(label)
	return root

func _show_part(node: Node3D, relative_km: float) -> void:
	node.position.z = relative_km*Net.SCALE
	for part in node.get_children():
		if part is MeshInstance3D and part.material_override.shader == CERAMIC:
			part.material_override.set_shader_parameter("motion",motion)
	node.show()
	visible_parts.append(node)

# The camera stays near z=0, even at the far end of the continental line.
func follow(drive: Drive) -> void:
	motion = smoothstep(30.0,520.0,drive.speed) if drive.phase == Drive.Phase.MOVING else 0.0
	var previous := visible_parts
	visible_parts = []
	if drive.flight >= 0:
		var mark: float = network.links[drive.flight].mark
		var inbound := network.segment(drive.branch,mark-0.001)
		_show_part(complexes[inbound.id],drive.distance-mark)
		if drive.progress >= Net.CATCH:
			var out := network.segment(drive.arrival,mark+Net.SPAN)
			_show_part(tubes[out.id],drive.distance-out.start)
	else:
		var seg := drive.segment()
		_show_part(tubes[seg.id],drive.distance-seg.start)
		if seg.link >= 0 and (seg.end-drive.distance)*Net.SCALE < FAR:
			_show_part(complexes[seg.id],drive.distance-seg.end)
	for node in previous:
		if node not in visible_parts:
			node.hide()
