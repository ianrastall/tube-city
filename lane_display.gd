extends Control

const Route = preload("res://route.gd")

var _lane := 0
var _colors: Array[Color] = []


func update_lanes(lane: int, colors: Array[Color]) -> void:
	_lane = lane
	_colors = colors
	queue_redraw()


func _draw() -> void:
	var center := size * 0.5
	var font := get_theme_default_font()
	draw_arc(center, 45.0, 0, TAU, 64, Color("#667e85"), 1.0, true)
	for lane in range(Route.LANES):
		var angle := lane * Route.LANE_ANGLE
		var point := center + 45.0 * Vector2(sin(angle), cos(angle))
		var color := _colors[lane] if lane < _colors.size() else Color("#92acbf")
		if lane == _lane:
			draw_circle(point, 14.0, Color("#f2f4e8"), true, -1, true)
		draw_circle(point, 11.0, color, true, -1, true)
		var text := str(lane)
		draw_string(font, point + Vector2(-font.get_string_size(text, HORIZONTAL_ALIGNMENT_LEFT, -1, 12).x * 0.5, 4.0), text, HORIZONTAL_ALIGNMENT_LEFT, -1, 12, Color("#101d23"))
	var label := "LANE %d" % _lane
	var width := font.get_string_size(label, HORIZONTAL_ALIGNMENT_LEFT, -1, 13).x
	draw_string(font, center + Vector2(-width * 0.5, 5.0), label, HORIZONTAL_ALIGNMENT_LEFT, -1, 13, Color("#dce7e1"))
