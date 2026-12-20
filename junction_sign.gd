extends Sprite3D

const Route = preload("res://route.gd")
const Ride = preload("res://ride.gd")
const SIZE := Vector2i(840, 264)
const DEPTH := 7.5
const INK := Color("#0c252b")
const WHITE := Color("#f3f7ef")
const MINT := Color("#9adbd1")

var _screen := SubViewport.new()
var _face := Control.new()
var _stop := -1
var _metres := -1
var _on_loop := false
var _roundabout := false
var _lane := -1


func _ready() -> void:
	hide()
	_screen.size = SIZE
	_screen.disable_3d = true
	_screen.transparent_bg = true
	_screen.render_target_update_mode = SubViewport.UPDATE_DISABLED
	add_child(_screen)
	_screen.add_child(_face)
	_face.size = SIZE
	_face.draw.connect(_draw_board)
	texture = _screen.get_texture()
	pixel_size = 0.0056
	shaded = false
	double_sided = false
	cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF


func follow(ride: Ride, distance: float, angle: float) -> void:
	var stop := ride.route.next_gate(distance, ride.branch)
	var loop := ride.branch == Route.Branch.LOOP
	if stop < 0 or (not ride.route.roundabout and stop == 2):
		hide()
		return
	if not loop and ride.branch != Route.Branch.HARBOR:
		hide()
		return
	var remaining: float = Route.gate_mark(stop) - distance
	var lead := clampf(ride.speed * 5.0, 165.0, 285.0)
	if visible and _stop == stop:
		lead = 285.0
	if remaining > lead or remaining < 3.0:
		hide()
		return

	# Project the sign into the tube ahead. Hold it upright as the rider rolls,
	# then let the rider pass underneath the sign at the junction.
	var ahead := minf(DEPTH, remaining)
	var frame := ride.route.frame(distance + ahead, ride.branch)
	var up := -Route.radial(frame.basis, angle)
	var right := up.cross(frame.basis.z)
	transform = Transform3D(Basis(right, up, frame.basis.z), frame.origin + up * 1.42)
	visible = true
	var metres := ceili(remaining)
	var lane := ride.lane()
	if _stop == stop and _metres == metres and _lane == lane and _on_loop == loop and _roundabout == ride.route.roundabout:
		return
	_stop = stop
	_on_loop = loop
	_roundabout = ride.route.roundabout
	_metres = metres
	_lane = lane
	_face.queue_redraw()
	_screen.render_target_update_mode = SubViewport.UPDATE_ONCE


func _text(label: String, x: float, baseline: float, size_px: int, color: Color, width: float = -1.0, alignment := HORIZONTAL_ALIGNMENT_LEFT) -> void:
	_face.draw_string(_face.get_theme_default_font(), Vector2(x, baseline), label, alignment, width, size_px, color)


func _panel(rect: Rect2, color: Color, radius: int) -> void:
	var style := StyleBoxFlat.new()
	style.bg_color = color
	style.set_corner_radius_all(radius)
	_face.draw_style_box(style, rect)


func _choice(x: float, width: float, badge: String, name_text: String, branch: int, selected: bool) -> void:
	var color: Color = Route.BRANCH_COLORS[branch]
	var badge_width := 156.0 if badge == "Other" else (114.0 if badge.length() > 1 else 68.0)
	_panel(Rect2(x, 145, badge_width, 76), color, 12)
	_text(badge, x, 201, 45 if badge == "Other" else 50, INK, badge_width, HORIZONTAL_ALIGNMENT_CENTER)
	_text(name_text, x + badge_width + 20, 200, 48, WHITE)
	if selected:
		_panel(Rect2(x, 238, width, 7), color, 3)


func _draw_board() -> void:
	_panel(Rect2(0, 0, 840, 264), INK, 24)
	_panel(Rect2(6, 6, 828, 252), MINT, 20)
	_panel(Rect2(11, 11, 818, 242), INK, 15)
	_panel(Rect2(32, 29, 99, 70), MINT, 11)
	_text("J%d" % (_stop + 1), 32, 81, 46, INK, 99, HORIZONTAL_ALIGNMENT_CENTER)
	_text(Route.gate_name(_stop).to_upper(), 160, 83, 52, WHITE)
	_text("%d m" % _metres, 574, 81, 46, MINT, 226, HORIZONTAL_ALIGNMENT_RIGHT)
	_face.draw_line(Vector2(32, 120), Vector2(808, 120), Color("#547378"), 3)
	if _stop >= Route.JUNCTIONS.size():
		var index := _stop - Route.JUNCTIONS.size()
		var f: Vector4i = Route.FORKS[index]
		var side := Route.Branch.FORGE + index
		var selected := _lane >= f.z and _lane <= f.w
		_choice(36, 370, "%d–%d" % [f.z, f.w], Route.BRANCH_NAMES[side], side, selected)
		_choice(442, 355, "Other", "Main", Route.Branch.HARBOR, not selected)
	elif _on_loop:
		_choice(36, 355, str(Route.LEAVE_LANE), "Harbor", Route.Branch.HARBOR, _lane == Route.LEAVE_LANE)
		_choice(437, 365, "Other", "Loop", Route.Branch.LOOP, _lane != Route.LEAVE_LANE)
	elif _stop == 2:
		_choice(36, 355, str(Route.JOIN_LANE), "Loop", Route.Branch.LOOP, _lane == Route.JOIN_LANE)
		_choice(437, 365, "Other", "Harbor", Route.Branch.HARBOR, _lane != Route.JOIN_LANE)
	else:
		var side := Route.Branch.GARDENS if _stop == 0 else Route.Branch.SKYLINE
		_choice(36, 372, "5–6" if _stop == 0 else "2–4", Route.STOPS[_stop], side, Route.lane_destination(_lane) == side)
		if _roundabout:
			_choice(486, 310, str(Route.JOIN_LANE), "Loop", Route.Branch.LOOP, _lane == Route.JOIN_LANE)
		else:
			_choice(437, 365, "Other", "Harbor", Route.Branch.HARBOR, Route.lane_destination(_lane) != side)
