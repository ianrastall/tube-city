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
var _track: Control
var _distance_text: Label
var _boost_label: Label
var _phase_note := ""
var _best_times := ConfigFile.new()
var _recorded := false
var _root: Control
var _scores: Array[Label] = []
var _line: Label
var _map: Control
var _map_distance := 0.0
var _map_target := -1
var _map_leg := 0
var _navigation: Label
var _pickup: Label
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
	if FileAccess.file_exists("user://best_times.cfg"):
		_best_times.load("user://best_times.cfg")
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

	_distance_text = _label("", 15, INK)
	stats_card.get_child(0).add_child(_distance_text)
	_track = Control.new()
	_track.custom_minimum_size = Vector2(282, 43)
	_track.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_track.draw.connect(_draw_track)
	stats_card.get_child(0).add_child(_track)
	_boost_label = _label("", 15, Route.PILL_COLORS[Route.Pill.BOOST])
	stats_card.get_child(0).add_child(_boost_label)
	_boost_label.hide()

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

	_pickup = _label("", 16, MUTED)
	route_content.add_child(_pickup)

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


func _draw_track() -> void:
	var rider := race.riders[0]
	var font := _line.get_theme_default_font()
	var width := _track.size.x - 12.0
	var course := rider.route
	var count := course.leg_count
	var span := width / count
	for i in count:
		var x := 6.0 + span * i
		var tint: Color = Route.LIGHTS[0 if i == 0 else i + 3]
		_track.draw_rect(Rect2(x, 10, span - 2, 4), tint.darkened(0.4))
		if course.tour:
			var name_text: String = Route.LEG_NAMES[i] if count > 1 else "Harbor    ·    Foundry    ·    Glacier    ·    Aurora"
			_track.draw_string(font, Vector2(x, 43), name_text, HORIZONTAL_ALIGNMENT_CENTER, span, 10, tint)
	# Offset overlapping markers so the entire pack stays visible.
	var placed: Array[Vector2] = []
	for i in race.riders.size():
		var other := race.riders[i]
		var progress := clampf(race.progress(other) / course.finish, 0.0, 1.0)
		var point := Vector2(6.0 + progress * width, 12.0)
		for offset in [0, -9, 9, 17]:
			point.y = 12.0 + offset
			if placed.all(func(p): return p.distance_squared_to(point) >= 64.0):
				break
		placed.append(point)
		_track.draw_circle(point, 5, Color("#0d202b"), true, -1, true)
		_track.draw_circle(point, 4 if i == 0 else 3, INK if i == 0 else Race.COLORS[i], true, -1, true)


func _update_race(ride: Ride) -> void:
	var positions := race.order()
	var place := positions.find(0) + 1
	var racing := ride.phase != Ride.Phase.READY
	var course := ride.route
	var district := course.area_at(ride.distance)
	var leg := mini(Route.leg_at(ride.distance), course.leg_count - 1)
	if ride.branch == Route.Branch.LOOP and leg == 0:
		district = 0
	_line.text = course.course_name
	if racing and course.tour:
		var area: String = Route.DISTRICTS[district]
		if ride.branch == Route.Branch.LOOP:
			area += " loop"
		_line.text = "Leg %d / %d    ·    %s" % [leg + 1, course.leg_count, area] if course.leg_count > 1 else "City Dash   /   " + area
	_line.add_theme_color_override("font_color", Route.LIGHTS[district])
	_distance_text.text = "%d junctions    ·    %.2f km" % [course.leg_count * Route.GATES, course.finish / 1000.0] if course.tour else "Harbor Terminal    ·    1.57 km"
	if racing:
		_distance_text.text = "Loop   ·   %.2f km ridden" % (ride.ring_metres / 1000.0) if ride.branch == Route.Branch.LOOP else "%.2f  /  %.2f km" % [ride.distance / 1000.0, course.finish / 1000.0]
	_track.visible = course.tour or racing
	_track.queue_redraw()
	_boost_label.visible = ride.boost_left > 0.0 and racing and ride.phase != Ride.Phase.FINISHED
	if _boost_label.visible:
		_boost_label.text = "BOOST     +0.8×     %.1f s" % ride.boost_left
	_position.text = "POSITION   %d / 4" % place if racing else "TUBE CITY"
	_timing.visible = racing
	_timing.text = Race.clock_text(ride.seconds)
	_count.visible = ride.phase == Ride.Phase.COUNTDOWN or (ride.phase == Ride.Phase.RIDING and ride.seconds < 0.65)
	_count.text = str(ceili(race.countdown)) if race.countdown > 0.0 else "GO"
	if ride.phase == Ride.Phase.FINISHED:
		_heading.text = ["1st", "2nd", "3rd", "4th"][place - 1] + " at Harbor Terminal"
		if not _recorded:
			_recorded = true
			var best := float(_best_times.get_value("times", course.record_key, INF))
			_phase_note = "Best   " + Race.clock_text(minf(best, ride.seconds))
			if ride.seconds < best and DisplayServer.get_name() != "headless":
				_best_times.set_value("times", course.record_key, ride.seconds)
				if _best_times.save("user://best_times.cfg") == OK:
					_phase_note = "Personal best   " + Race.clock_text(ride.seconds)
		var lines := PackedStringArray()
		for i in positions.size():
			var index: int = positions[i]
			var racer := race.riders[index]
			var time := Race.clock_text(racer.seconds) if racer.phase == Ride.Phase.FINISHED else "Racing"
			lines.append("%d    %s    ·    %s" % [i + 1, Race.NAMES[index], time])
		var via: String = "Loop" if ride.used_loop else Route.BRANCH_NAMES[ride.chosen_branch]
		_description.text = "\n".join(lines) + "\n\nVia %s   ·   %d points" % [via, floori(ride.score)] + "\n" + _phase_note


func _preview_pickup(ride: Ride) -> void:
	_pickup.visible = ride.phase == Ride.Phase.RIDING
	if not _pickup.visible:
		return
	# Show what is reachable on this stretch. Don't suggest a lane across a fork.
	var limit := ride.distance + 250.0
	var gate := ride.route.next_gate(ride.distance, ride.branch)
	if gate >= 0:
		limit = minf(limit, Route.gate_mark(gate))
	var nearest := -1
	for i in ride.route.pills.size():
		var item: Vector4i = ride.route.pills[i]
		if item.y != ride.branch or ride.collected[i]:
			continue
		var mark := float(item.x)
		if ride.branch == Route.Branch.LOOP and Route.leg_at(mark) != Route.leg_at(ride.distance):
			continue
		if mark <= ride.distance and ride.branch == Route.Branch.LOOP:
			mark += Route.LAP
		if mark > ride.distance and mark <= limit:
			nearest = i
			limit = mark
	if nearest == -1:
		_pickup.text = "Choose your exit" if gate >= 0 and limit == Route.gate_mark(gate) else "Clear ahead"
		_pickup.add_theme_color_override("font_color", MUTED)
		return
	var target: Vector4i = ride.route.pills[nearest]
	_pickup.text = "%s    ·    Lane %d    ·    %d m" % [Route.PILL_NAMES[target.w], target.z, ceili(limit - ride.distance)]
	_pickup.add_theme_color_override("font_color", Route.PILL_COLORS[target.w])


func update_ride(ride: Ride) -> void:
	_update_race(ride)
	_preview_pickup(ride)
	var stats := Vector3i(floori(ride.score), roundi(ride.speed / Ride.BASE_SPEED * 10.0), ride.multiplier)
	if stats != _shown_stats:
		_scores[0].text = str(stats.x)
		_scores[1].text = "%.1f×" % (stats.y / 10.0)
		_scores[2].text = "%d×" % stats.z
		_shown_stats = stats

	var active := ride.branch == Route.Branch.LOOP or Route.ring_gate(ride.route.next_gate(ride.distance, ride.branch))
	_map.visible = active and ride.route.roundabout and ride.phase == Ride.Phase.RIDING
	if ride.route.roundabout and active:
		_update_exits(ride)
		return

	if ride.route.tour and ride.distance >= Route.JUNCTIONS[-1] and ride.branch != Route.Branch.SKYLINE:
		_tour_guide(ride)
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


func _tour_guide(ride: Ride) -> void:
	var next := ride.route.next_gate(ride.distance, ride.branch)
	var fork := Route.fork_index(next) if next >= 0 else -1
	if ride.branch >= Route.Branch.FORGE:
		var merge: int = Route.FORKS[ride.branch - Route.Branch.FORGE].y
		_navigation.text = "%s  ·  Merge in %d m" % [Route.BRANCH_NAMES[ride.branch], ceili(merge - ride.distance)]
	elif fork >= 0:
		_navigation.text = "J%d  ·  %s  ·  %d m" % [next + 1, Route.gate_name(next), ceili(Route.gate_mark(next) - ride.distance)]
	else:
		_navigation.text = "Harbor Terminal  ·  %d m" % ceili(ride.route.finish - ride.distance)
	_shown_navigation = ""
	var lane := ride.lane()
	var key := 100 + next + 100 * ride.route.area_at(ride.distance)
	if _shown_options == key and _shown_branch == ride.branch and lane == _shown_lane:
		return
	_shown_options = key
	_shown_branch = ride.branch
	_shown_lane = lane
	var colors: Array[Color] = []
	var main: Color = Route.LIGHTS[ride.route.area_at(ride.distance)]
	for number in Route.LANES:
		var path := Route.junction_path(ride.branch, number, next) if fork >= 0 else ride.branch
		colors.append(main if path == Route.Branch.HARBOR else Route.branch_color(path))
	_lanes.update_lanes(lane, colors)
	for row in _route_rows:
		row.hide()
	if fork >= 0:
		var f: Vector4i = Route.FORKS[fork]
		_route_rows[0].text = "%d–%d   %s" % [f.z, f.w, Route.gate_name(next)]
		_route_rows[1].text = "Other   Main"
		_route_rows[0].add_theme_color_override("font_color", Route.branch_color(Route.Branch.FORGE + fork))
		_route_rows[1].add_theme_color_override("font_color", main)
		_route_rows[0].show()
		_route_rows[1].show()


func _update_exits(ride: Ride) -> void:
	var on_loop := ride.branch == Route.Branch.LOOP
	var lane := ride.lane()
	var next := ride.route.next_gate(ride.distance, ride.branch)
	var wrap := next < 0
	_map_leg = Route.leg_at(ride.distance) if wrap else floori(float(next) / Route.GATES)
	if wrap:
		next = _map_leg * Route.GATES
	_map_distance = ride.distance - _map_leg * Route.LEG
	_map_target = Route.junction_path(ride.branch, lane, next)
	_map.queue_redraw()
	var remaining := ceili(Route.gate_mark(next) - ride.distance + (Route.LAP if wrap else 0.0))
	_navigation.text = "J%d  ·  %s  ·  %d m" % [next + 1, Route.gate_name(next), remaining]
	if _shown_lane == lane and _shown_options == 10 + next and _shown_branch == ride.branch:
		return
	_shown_lane = lane
	_shown_options = 10 + next
	_shown_branch = ride.branch
	var colors: Array[Color] = []
	for number in Route.LANES:
		colors.append(Route.BRANCH_COLORS[Route.junction_path(ride.branch, number, next)])
	_lanes.update_lanes(lane, colors)
	var labels := ["1   Join loop", ["5–6   Gardens", "2–4   Skyline", ""][mini(next, 2)], "Other   Main"]
	var paths := [Route.Branch.LOOP, Route.Branch.GARDENS if next == 0 else Route.Branch.SKYLINE, Route.Branch.HARBOR]
	if on_loop:
		labels = ["7   Exit to main", "", "Other   Stay on loop"]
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
		var out := Vector2.LEFT.rotated(Route.RINGS[_map_leg][i] / Route.RING_RADIUS)
		var point := CENTER + out * 56.0
		_map.draw_line(CENTER + out * RADIUS, point, INK, 2.0, true)
		_map.draw_circle(point, 8, INK, true, -1, true)
		_map.draw_string(font, point + Vector2(-9, 4), str(_map_leg * Route.GATES + i + 1), HORIZONTAL_ALIGNMENT_CENTER, 18, 11, Color("#10272a"))
	var direction := Vector2.LEFT.rotated(_map_distance / Route.RING_RADIUS)
	var craft := CENTER + direction * (RADIUS if _shown_branch == Route.Branch.LOOP else 56.0)
	_map.draw_circle(craft, 7, Color("#10272a"), true, -1, true)
	_map.draw_circle(craft, 5, INK, true, -1, true)
	var caption: String = "Loop" if _map_target == Route.Branch.LOOP else Route.BRANCH_NAMES[_map_target]
	if _map_target == Route.Branch.HARBOR and _map_leg > 0:
		caption = "Main"
	_map.draw_string(font, CENTER + Vector2(-38, -3), "LANE %d" % _shown_lane, HORIZONTAL_ALIGNMENT_CENTER, 76, 11, MUTED)
	_map.draw_string(font, CENTER + Vector2(-38, 15), caption, HORIZONTAL_ALIGNMENT_CENTER, 76, 15, INK)


func show_phase(ride: Ride) -> void:
	if ride.phase == Ride.Phase.READY:
		_recorded = false
	_map.visible = false
	_preview_pickup(ride)
	_overlay.visible = ride.phase not in [Ride.Phase.RIDING, Ride.Phase.COUNTDOWN]
	_update_race(ride)
	_route_card.visible = ride.phase != Ride.Phase.FINISHED
	_action.text = "Start race  [Space]"
	match ride.phase:
		Ride.Phase.READY:
			_heading.text = ride.route.course_name if ride.route.tour else "Race to Harbor"
			var guide := "Lane 1   Join the 3.6 km loop\nLane 7   Exit the loop to Harbor" if ride.route.roundabout else "Lanes 5–6   Gardens at J1\nLanes 2–4   Skyline at J2"
			var alternate: String = Route.COURSES[(int(ride.route.course) + 1) % Route.COURSES.size()]
			_description.text = "Beat three rivals to Harbor Terminal.\nGreen pills boost your speed.\n\n← / →   Roll a lane. Hold 2 or 3 for more.\n%s\n\nTab  %s    R  Restart    Esc  Pause" % [guide, alternate]
			if ride.route.tour:
				var length := "49.44 km   ·   54 junctions   ·   6 loops" if ride.route.leg_count > 1 else "8.24 km    ·    9 junctions    ·    1 loop"
				_description.text = "Race three rivals to Harbor Terminal.\n%s\n\n← / →   Roll a lane. Hold 2 or 3 for more.\nGreen builds speed. Gold boosts for 3 s.\nAt loop signs, 1 joins and 7 exits.\n\nTab  %s     R  Restart     Esc  Pause" % [length, alternate]
			if _best_times.has_section_key("times", ride.route.record_key):
				_description.text += "\nBest   " + Race.clock_text(_best_times.get_value("times", ride.route.record_key))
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
