extends RefCounted

const Route = preload("res://route.gd")
const SCALE := 32.0
const RADIUS := 200.0
const EYE := 2.4
const GAP := 1200.0
const SPAN := GAP / SCALE
const LANES := 100
const MAIN := Route.Branch.HARBOR
const RING := Route.Branch.LOOP
const FINISH := 8240.0
const COLORS := [
	Color("#388fc0"), Color("#32ae72"), Color("#ad76e9"), Color("#eb963a"),
	Color("#d25639"), Color("#3bcac4"), Color("#5082e6"), Color("#6ccce8"),
	Color("#e168a4"), Color("#e3ba42")]
const EXITS := [70,70,45,20,75,40,95,15,5,60]
# Parallel tube mouths in the plane of each landing wall, in metres.
const CENTERS := [Vector2.ZERO, Vector2(-510,0), Vector2(0,510), Vector2(510,0),
	Vector2(-510,0), Vector2(150,490), Vector2(-30,-510), Vector2(465,-220),
	Vector2(300,-415), Vector2(-410,310)]

# One row per jump. A negative gate number denotes a return to the trunk.
var links: Array[Dictionary] = []
var tracks := {}
var legs := {}

func _init() -> void:
	for j in Route.GATES:
		var incoming := [MAIN,RING] if j < 3 else [MAIN]
		var outgoing := incoming.duplicate()
		if j != 2:
			outgoing.append(j+1)
		_link(Route.gate_mark(j), j, incoming, outgoing)
	_link(Route.GARDENS_OUT,-1,[MAIN,1],[MAIN])
	_link(Route.SKYLINE_OUT,-1,[MAIN,2],[MAIN])
	for i in Route.FORKS_PER_LEG:
		_link(Route.FORKS[i].y,-1,[MAIN,i+4],[MAIN])
	links.sort_custom(func(a,b): return a.mark < b.mark)
	for path in COLORS.size():
		var start := -300.0 if path == RING else -2.0
		tracks[path] = []
		for id in links.size():
			var link := links[id]
			if path in link.incoming:
				_segment(path,start,link.mark,id)
			if path in link.outgoing:
				start = link.mark + SPAN
		if path == MAIN:
			_segment(path,start,FINISH+140.0,-1)
		if path == RING:
			_segment(path,start,Route.LAP+300.0,-1)

func _link(mark: float, gate: int, incoming: Array, outgoing: Array) -> void:
	links.append({"mark":mark,"gate":gate,"incoming":incoming,"outgoing":outgoing})

func _segment(path: int, start: float, end: float, link: int) -> void:
	var id := legs.size()
	legs[id] = {"id":id, "path":path, "start":start, "end":end, "link":link}
	tracks[path].append(id)

func segment(path: int, s: float) -> Dictionary:
	for id in tracks[path]:
		if s < legs[id].end:
			return legs[id]
	return legs[tracks[path][-1]]

static func choices(path: int, j: int) -> Array:
	if j < 0:
		return []
	if path == RING:
		return [MAIN]
	if j < 2:
		return [j+1, RING]
	return [RING] if j == 2 else [j+1]

static func destination(path: int, j: int, number: int) -> int:
	if j == -1:
		return MAIN
	for other in choices(path,j):
		if wrapi(number - EXITS[other], 0, LANES) < 10:
			return other
	return path

static func radial(lane: float) -> Vector3:
	var theta := lane * TAU / LANES
	return Vector3(sin(theta), -cos(theta), 0)

static func mouth(path: int, s: float) -> Vector3:
	var xy: Vector2 = CENTERS[path]
	return Vector3(xy.x,xy.y,-s*SCALE)

# Smooth bends with level, parallel ends for the jump calculation.
static func center(seg: Dictionary, s: float) -> Vector3:
	var point := mouth(seg.path,s)
	var start: float = maxf(0.0,seg.start)
	var end: float = minf(3100.0,seg.end) if seg.path == RING else seg.end
	if s <= start or s >= end:
		return point
	var t := (s-start)/(end-start)
	var phase := float(seg.id)*2.36
	var envelope := pow(sin(t*PI),3.0)*smoothstep(0.0,170.0,s-start)
	var radius := minf(1400.0, (end-start)*1.2)
	return point + Vector3(cos(phase+t*3.0),0.58*sin(phase+t*3.0),0)*radius*envelope

static func tangent(seg: Dictionary, s: float) -> Vector3:
	return center(seg,s+0.5) - center(seg,s-0.5)

static func frame(seg: Dictionary, s: float) -> Transform3D:
	var forward := tangent(seg,s).normalized()
	var right := forward.cross(Vector3.UP).normalized()
	return Transform3D(Basis(right,right.cross(forward),-forward),center(seg,s))
