extends CanvasLayer

signal action_pressed

const Route = preload("res://route.gd")
const Race = preload("res://race.gd")
const Ride = preload("res://ride.gd")
const LaneDisplay = preload("res://lane_display.gd")
const INK := Color("#eef1e9")
const MUTED := Color("#bdcfcd")
const ACCENT := Color("#9adbd1")

var race: Race
var _position: Label
var _count: Label
var _timing: Label
var _root: Control
var _scores: Array[Label] = []
var _line: Label
var _map: Control
var _map_distance := 0.0
var _map_target := -1
var _navigation: Label
var _route_card: PanelContainer
var _route_rows: Array[Label] = []
var _lanes: LaneDisplay
var _notice: Label
var _notice_card: PanelContainer
var _overlay: PanelContainer
var _heading: Label
var _description: Label
var _action: Button
var _shown_lane := -1
var _shown_branch := -1
var _shown_navigation := ""
var _shown_options := -1
var _shown_stats := Vector3i(-1, -1, -1)


func build() -> void:
	_root = Control.new()
	add_child(_root)
	_root.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	_root.mouse_filter = Control.MOUSE_FILTER_IGNORE

	var title_card := _panel(0, 0, Vector2(24, 23), Vector2(252, 0))
	var title := title_card.get_child(0) as VBoxContainer
	_position = _label("TUBE CITY", 26)
	title.add_child(_position)
	_line = _label("", 15, ACCENT)
	title.add_child(_line)
	_timing = _label("", 17)
	title.add_child(_timing)
	_timing.hide()
	_map = Control.new()
	_map.custom_minimum_size = Vector2(216, 132)
	_map.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_map.draw.connect(_draw_map)
	title.add_child(_map)

	var stats_card := _panel(1, 0, Vector2(-24, 23), Vector2(310, 0))
	var stats := HBoxContainer.new()
	stats.mouse_filter = Control.MOUSE_FILTER_IGNORE
	stats_card.get_child(0).add_child(stats)
	for name in ["SCORE", "SPEED", "MULTIPLIER"]:
		var column := VBoxContainer.new()
		column.mouse_filter = Control.MOUSE_FILTER_IGNORE
		column.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		column.add_theme_constant_override("separation", 2)
		column.add_child(_label(name, 12, MUTED))
		var value := _label("", 22)
		_scores.append(value)
		column.add_child(value)
		stats.add_child(column)

	_route_card = _panel(1, 1, Vector2(-24, -22), Vector2(310, 0))
	var route_content := _route_card.get_child(0) as VBoxContainer
	_navigation = _label("", 17)
	route_content.add_child(_navigation)
	var details := HBoxContainer.new()
	details.mouse_filter = Control.MOUSE_FILTER_IGNORE
	details.alignment = BoxContainer.ALIGNMENT_BEGIN
	details.add_theme_constant_override("separation", 10)
	route_content.add_child(details)
	_lanes = LaneDisplay.new()
	_lanes.custom_minimum_size = Vector2(125, 125)
	_lanes.mouse_filter = Control.MOUSE_FILTER_IGNORE
	details.add_child(_lanes)
	var roles := VBoxContainer.new()
	roles.mouse_filter = Control.MOUSE_FILTER_IGNORE
	roles.alignment = BoxContainer.ALIGNMENT_CENTER
	roles.add_theme_constant_override("separation", 7)
	details.add_child(roles)
	for line in ["Harbor  7, 0, 1", "Gardens  5, 6", "Skyline  2, 3, 4"]:
		var caption := _label(line, 14, MUTED)
		_route_rows.append(caption)
		roles.add_child(caption)

	_notice_card = _panel(0, 1, Vector2(24, -22), Vector2(252, 0))
	_notice = _label("", 18)
	_notice_card.get_child(0).add_child(_notice)
	_notice_card.hide()

	_count = _label("", 92)
	_root.add_child(_count)
	_count.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	_count.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_count.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	_count.add_theme_constant_override("outline_size", 15)
	_count.add_theme_color_override("font_outline_color", Color("#0c1c27"))
	_count.hide()
	_overlay = _panel(0, 0.5, Vector2(24, -144), Vector2(378, 0))
	var instructions := _overlay.get_child(0) as VBoxContainer
	instructions.add_theme_constant_override("separation", 12)
	_heading = _label("", 29)
	instructions.add_child(_heading)
	_description = _label("", 17, MUTED)
	instructions.add_child(_description)
	_action = Button.new()
	_action.focus_mode = Control.FOCUS_NONE
	_action.custom_minimum_size = Vector2(0, 40)
	_action.add_theme_font_size_override("font_size", 17)
	_action.add_theme_color_override("font_color", Color("#10272a"))
	_action.add_theme_color_override("font_hover_color", Color("#10272a"))
	_action.add_theme_color_override("font_pressed_color", Color("#10272a"))
	_action.add_theme_stylebox_override("normal", _style(ACCENT, ACCENT))
	_action.add_theme_stylebox_override("hover", _style(Color("#c0f2e4"), ACCENT))
	_action.add_theme_stylebox_override("pressed", _style(Color("#7fbeb4"), ACCENT))
	_action.pressed.connect(func() -> void: action_pressed.emit())
	instructions.add_child(_action)


func _update_race(ride: Ride) -> void:
	var positions := race.order()
	var place := positions.find(0) + 1
	var racing := ride.phase != Ride.Phase.READY
	_position.text = "POSITION   %d / 4" % place if racing else "TUBE CITY"
	_timing.visible = racing
	_timing.text = Race.clock_text(ride.seconds)
	_count.visible = ride.phase == Ride.Phase.COUNTDOWN or (ride.phase == Ride.Phase.RIDING and ride.seconds < 0.65)
	_count.text = str(ceili(race.countdown)) if race.countdown > 0.0 else "GO"
	if ride.phase == Ride.Phase.FINISHED:
		_heading.text = ["1st", "2nd", "3rd", "4th"][place - 1] + " at Harbor Terminal"
		var lines := PackedStringArray()
		for i in positions.size():
			var index: int = positions[i]
			var racer := race.riders[index]
			var time := Race.clock_text(racer.seconds) if racer.phase == Ride.Phase.FINISHED else "Racing"
			lines.append("%d    %s    ·    %s" % [i + 1, Race.NAMES[index], time])
		var via: String = "Loop" if ride.used_loop else Route.BRANCH_NAMES[ride.chosen_branch]
		_description.text = "\n".join(lines) + "\n\nVia %s   ·   %d points" % [via, floori(ride.score)]


func update_ride(ride: Ride) -> void:
	_update_race(ride)
	var stats := Vector3i(floori(ride.score), roundi(ride.speed / Ride.BASE_SPEED * 10.0), ride.multiplier)
	if stats != _shown_stats:
		_scores[0].text = str(stats.x)
		_scores[1].text = "%.1f×" % (stats.y / 10.0)
		_scores[2].text = "%d×" % stats.z
		_shown_stats = stats

	var active := ride.branch == Route.Branch.LOOP or (ride.branch == Route.Branch.HARBOR and Route.next_junction(ride.distance) >= 0)
	_map.visible = active and ride.route.roundabout and ride.phase == Ride.Phase.RIDING
	if ride.route.roundabout and active:
		_update_exits(ride)
		return

	var navigation: String
	var options := 0
	if ride.distance < Route.GARDENS_IN:
		navigation = "Gardens entrance  ·  %d m" % ceili(Route.GARDENS_IN - ride.distance)
		options = 3
	elif ride.branch == Route.Branch.GARDENS:
		navigation = "Gardens  ·  Merge in %d m" % ceili(Route.GARDENS_OUT - ride.distance)
	elif ride.distance < Route.SKYLINE_IN:
		navigation = "Skyline entrance  ·  %d m" % ceili(Route.SKYLINE_IN - ride.distance)
		options = 1
	elif ride.branch == Route.Branch.SKYLINE:
		navigation = "Skyline  ·  Merge in %d m" % ceili(Route.SKYLINE_OUT - ride.distance)
	else:
		navigation = "Harbor terminal  ·  %d m" % ceili(Route.FINISH - ride.distance)
	if navigation != _shown_navigation:
		_navigation.text = navigation
		_shown_navigation = navigation
	var lane := ride.lane()
	if lane != _shown_lane or options != _shown_options or _shown_branch != ride.branch:
		_shown_branch = ride.branch
		var colors: Array[Color] = []
		for number in range(Route.LANES):
			var branch := Route.lane_destination(number)
			var highlighted := (branch == Route.Branch.GARDENS and (options & 2) != 0) or (branch == Route.Branch.SKYLINE and (options & 1) != 0)
			colors.append(Route.BRANCH_COLORS[branch if highlighted else ride.branch])
		_lanes.update_lanes(lane, colors)
		_route_rows[0].visible = options > 0
		_route_rows[1].visible = (options & 2) != 0
		_route_rows[2].visible = (options & 1) != 0
		if options == 1:
			_route_rows[0].text = "Stay on Harbor\nAny other lane"
		else:
			_route_rows[0].text = "Harbor  7, 0, 1"
		_route_rows[1].text = "Gardens  5, 6"
		_route_rows[2].text = "Skyline later  2, 3, 4" if options == 3 else "Skyline  2, 3, 4"
		for branch in _route_rows.size():
			_route_rows[branch].add_theme_color_override("font_color", Route.BRANCH_COLORS[branch])
		_shown_lane = lane
		_shown_options = options


func _update_exits(ride: Ride) -> void:
	var on_loop := ride.branch == Route.Branch.LOOP
	var lane := ride.lane()
	var next := Route.next_junction(ride.distance)
	var wrap := next < 0
	if wrap:
		next = 0
	_map_distance = ride.distance
	_map_target = Route.junction_path(ride.branch, lane, next)
	_map.queue_redraw()
	var remaining := ceili(Route.JUNCTIONS[next] - ride.distance + (Route.LAP if wrap else 0.0))
	_navigation.text = "%s  ·  %s  ·  %d m" % ["Loop" if on_loop else "Harbor", Route.STOPS[next], remaining]
	_shown_navigation = ""
	if _shown_lane == lane and _shown_options == 10 + next and _shown_branch == ride.branch:
		return
	_shown_lane = lane
	_shown_options = 10 + next
	_shown_branch = ride.branch
	var colors: Array[Color] = []
	for number in Route.LANES:
		colors.append(Route.BRANCH_COLORS[Route.junction_path(ride.branch, number, next)])
	_lanes.update_lanes(lane, colors)
	var labels := ["1   Join loop", ["5–6   Gardens", "2–4   Skyline", ""][next], "Other   Harbor"]
	var paths := [Route.Branch.LOOP, Route.Branch.GARDENS if next == 0 else Route.Branch.SKYLINE, Route.Branch.HARBOR]
	if on_loop:
		labels = ["7   Exit to Harbor", "", "Other   Stay on loop"]
		paths = [Route.Branch.HARBOR, Route.Branch.LOOP, Route.Branch.LOOP]
	for i in 3:
		_route_rows[i].visible = labels[i] != ""
		_route_rows[i].text = labels[i]
		_route_rows[i].add_theme_color_override("font_color", Route.BRANCH_COLORS[paths[i]])


func _draw_map() -> void:
	const CENTER := Vector2(110, 65)
	const RADIUS := 44.0
	var font := _line.get_theme_default_font()
	var rail := Color("#6c868d")
	_map.draw_arc(CENTER, RADIUS, 0, TAU, 96, ACCENT, 2.5, true)
	_map.draw_arc(CENTER, 56, PI, PI + Route.FINISH / Route.RING_RADIUS, 64, rail, 3.0, true)
	for i in Route.JUNCTIONS.size():
		var out := Vector2.LEFT.rotated(Route.JUNCTIONS[i] / Route.RING_RADIUS)
		var point := CENTER + out * 56.0
		_map.draw_line(CENTER + out * RADIUS, point, INK, 2.0, true)
		_map.draw_circle(point, 8, INK, true, -1, true)
		_map.draw_string(font, point + Vector2(-4, 4), str(i + 1), HORIZONTAL_ALIGNMENT_LEFT, -1, 12, Color("#10272a"))
	var direction := Vector2.LEFT.rotated(_map_distance / Route.RING_RADIUS)
	var craft := CENTER + direction * (RADIUS if _shown_branch == Route.Branch.LOOP else 56.0)
	_map.draw_circle(craft, 7, Color("#10272a"), true, -1, true)
	_map.draw_circle(craft, 5, INK, true, -1, true)
	var caption: String = "Loop" if _map_target == Route.Branch.LOOP else Route.BRANCH_NAMES[_map_target]
	_map.draw_string(font, CENTER + Vector2(-38, -3), "LANE %d" % _shown_lane, HORIZONTAL_ALIGNMENT_CENTER, 76, 11, MUTED)
	_map.draw_string(font, CENTER + Vector2(-38, 15), caption, HORIZONTAL_ALIGNMENT_CENTER, 76, 15, INK)


func show_phase(ride: Ride) -> void:
	_line.text = "Harbor race   /   Loop open" if ride.route.roundabout else "Harbor race   /   Classic"
	_map.visible = false
	_overlay.visible = ride.phase not in [Ride.Phase.RIDING, Ride.Phase.COUNTDOWN]
	_update_race(ride)
	_route_card.visible = ride.phase != Ride.Phase.FINISHED
	_action.text = "Start race  [Space]"
	match ride.phase:
		Ride.Phase.READY:
			_heading.text = "Race to Harbor"
			var guide := "Lane 1   Join the 3.6 km loop\nLane 7   Exit the loop to Harbor" if ride.route.roundabout else "Lanes 5–6   Gardens at J1\nLanes 2–4   Skyline at J2"
			var alternate := "Classic" if ride.route.roundabout else "Loop course"
			_description.text = "Beat three rivals to Harbor Terminal.\nGreen pills boost your speed.\n\n← / →   Roll a lane. Hold 2 or 3 for more.\n%s\n\nTab  %s    R  Restart    Esc  Pause" % [guide, alternate]
		Ride.Phase.PAUSED:
			_heading.text = "Ride paused"
			_description.text = "Space or Esc to resume.\nR to return to departure."
			_action.text = "Resume  [Space]"
		Ride.Phase.FINISHED:
			_action.text = "Race again  [Space]"


func show_notice(message: String, color: Color) -> void:
	_notice.text = message
	_notice.add_theme_color_override("font_color", color)
	_notice_card.show()


func hide_notice() -> void:
	_notice_card.hide()


func _panel(horizontal: float, vertical: float, offset: Vector2, minimum: Vector2) -> PanelContainer:
	var panel := PanelContainer.new()
	panel.mouse_filter = Control.MOUSE_FILTER_IGNORE
	panel.add_theme_stylebox_override("panel", _style(Color("#111f25e8"), Color("#6c90917c")))
	panel.custom_minimum_size = minimum
	_root.add_child(panel)
	panel.anchor_left = horizontal
	panel.anchor_right = horizontal
	panel.anchor_top = vertical
	panel.anchor_bottom = vertical
	panel.grow_horizontal = Control.GROW_DIRECTION_BEGIN if horizontal == 1.0 else Control.GROW_DIRECTION_END
	panel.grow_vertical = Control.GROW_DIRECTION_BEGIN if vertical == 1.0 else Control.GROW_DIRECTION_END
	panel.offset_left = offset.x - minimum.x * horizontal
	panel.offset_right = offset.x + minimum.x * (1.0 - horizontal)
	panel.offset_top = offset.y
	panel.offset_bottom = offset.y
	var stack := VBoxContainer.new()
	stack.mouse_filter = Control.MOUSE_FILTER_IGNORE
	stack.add_theme_constant_override("separation", 3)
	panel.add_child(stack)
	return panel


func _label(value: String, font_size: int, color := INK) -> Label:
	var label := Label.new()
	label.text = value
	label.add_theme_font_size_override("font_size", font_size)
	label.add_theme_color_override("font_color", color)
	label.mouse_filter = Control.MOUSE_FILTER_IGNORE
	return label


func _style(fill: Color, edge: Color) -> StyleBoxFlat:
	var style := StyleBoxFlat.new()
	style.bg_color = fill
	style.border_color = edge
	style.set_border_width_all(1)
	style.set_corner_radius_all(6)
	style.content_margin_left = 15.0
	style.content_margin_right = 15.0
	style.content_margin_top = 11.0
	style.content_margin_bottom = 11.0
	return style
