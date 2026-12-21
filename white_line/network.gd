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
	# Each bend lies in a fixed plane, with straight approaches at both ends.
	var begin := maxf(start,0.0)
	var finish := minf(end,3100.0) if path == RING else end
	var wave := PI / ((finish-begin)*SCALE)
	var phase := float(id)*2.36
	var side := Vector3(cos(phase),0.58*sin(phase),0).normalized()
	# sin^4 has |second derivative| <= 4. Widen short bends for the inside lanes.
	var amplitude := minf(1400.0,minf((finish-begin)*1.2,0.000135/(4.0*wave*wave)))
	legs[id] = {"id":id, "path":path, "start":start, "end":end, "link":link,
		"begin":begin,"finish":finish,"wave":wave,"side":side,"amplitude":amplitude,
		"max_curve":4.0*wave*wave*amplitude}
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

# x, dx/dz, d²x/dz² in metres along the bend plane. Positive z here means
# progress down the line (world -Z). The renderer and dynamics share this curve.
static func profile(seg: Dictionary, s: float) -> Vector3:
	if s <= seg.begin or s >= seg.finish:
		return Vector3.ZERO
	var k: float = seg.wave
	var t: float = (s-seg.begin)*SCALE*k
	var a := sin(t)
	var b := cos(t)
	return Vector3(a*a*a*a,4*k*a*a*a*b,4*k*k*a*a*(3*b*b-a*a))*seg.amplitude

static func orientation(seg: Dictionary, slope: float) -> Basis:
	return Basis(Vector3.FORWARD.cross(seg.side),atan(slope))

static func frame(seg: Dictionary, s: float) -> Transform3D:
	var bend := profile(seg,s)
	return Transform3D(orientation(seg,bend.y),mouth(seg.path,s)+seg.side*bend.x)
