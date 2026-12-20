extends Node3D

const Route = preload("res://route.gd")
const Ride = preload("res://ride.gd")
const Tube = preload("res://tube.gd")
const Scenery = preload("res://harbor_scenery.gd")
const Hud = preload("res://hud.gd")

var _scenery := Scenery.new()
var _route := Route.new()
var _ride := Ride.new(_route)
var _tube := Tube.new()
var _race := preload("res://race.gd").new()
var _hud := Hud.new()
var _camera := Camera3D.new()
var _sign := preload("res://junction_sign.gd").new()
var _motor := preload("res://ride_sound.gd").new()
var _chime := AudioStreamPlayer.new()
var _tones: Array[AudioStreamWAV] = []
var _junction_chime: AudioStreamWAV
var _displayed_lane := 0
var _notice_left := 0.0
var _hud_left := 0.0
var _arrival_seconds := 0.0
var _leg_start := 0.0


func _ready() -> void:
	get_window().min_size = Vector2i(854, 480)
	get_window().focus_exited.connect(_pause_on_focus_loss)
	_build_track()
	add_child(_camera)
	add_child(_sign)
	_camera.current = true
	_camera.fov = 71.0
	_camera.near = 0.06
	_camera.far = 980.0
	_build_cockpit()
	add_child(_motor)
	add_child(_chime)
	_tones = [
		_tone(520.0, 790.0), _tone(520.0, 360.0), _tone(650.0, 965.0), _tone(470.0, 470.0),
		_tone(420.0, 1320.0, 0.32)]
	_junction_chime = _tone(280.0, 440.0, 0.36)
	add_child(_race)
	_race.reset(_ride)
	_hud.race = _race
	add_child(_hud)
	_hud.build()
	_hud.action_pressed.connect(_action)
	_hud.update_ride(_ride)
	_hud.show_phase(_ride)
	_draw_camera(1.0)


func _build_track() -> void:
	add_child(_scenery)
	_scenery.build(_route)
	add_child(_tube)
	_tube.build(_route)


func _switch_course() -> void:
	_scenery.queue_free()
	_tube.queue_free()
	_route = Route.new((int(_route.course) + 1) % Route.COURSES.size())
	_scenery = Scenery.new()
	_tube = Tube.new()
	_build_track()
	_restart()


func _physics_process(delta: float) -> void:
	var beat := ceili(_race.countdown)
	var starting := _ride.phase == Ride.Phase.COUNTDOWN
	_race.tick(delta)
	if starting:
		if beat != ceili(_race.countdown):
			_start_tone()
		return
	var previous_branch := _ride.branch
	var previous_phase := _ride.phase
	var collected := _ride.tick(delta)
	if collected >= 0:
		var item: Vector4i = _route.pills[collected]
		_tube.collect(collected)
		var detail := "%s  ·  %.1f× speed" % [Route.PILL_NAMES[item.w], _ride.speed_level]
		if item.w == Route.Pill.BOOST:
			detail = "Boost   +0.8×   ·   3 seconds"
		if item.w == Route.Pill.POINTS:
			detail = "Points  ·  %d× multiplier" % _ride.multiplier
		_notify(detail, Route.PILL_COLORS[item.w], _tones[item.w])
	elif previous_branch != _ride.branch:
		var detail := "Taking %s" % Route.BRANCH_NAMES[_ride.branch]
		if _ride.branch == Route.Branch.LOOP:
			detail = "Joining the %s loop" % Route.LEG_NAMES[Route.leg_at(_ride.distance)]
		if _ride.branch == Route.Branch.HARBOR:
			detail = "Back on the main line" if _ride.distance > Route.FINISH else "Rejoined Harbor"
		_notify(detail, Route.branch_color(_ride.branch), _junction_chime)
		_hud_left = 0.0
	elif _route.tour and _ride.branch != Route.Branch.LOOP:
		var district := _route.area_at(_ride.distance)
		if district > 0 and _ride.crossed(Route.SECTORS[district]):
			var message := "Entering " + str(Route.DISTRICTS[district])
			if district >= 4:
				var split := _race.clock_text(_ride.seconds - _leg_start)
				_leg_start = _ride.seconds
				message = "%s   ·   Leg %d in %s" % [message, Route.leg_at(_ride.distance), split]
			_notify(message, Route.LIGHTS[district], _junction_chime)
		elif _ride.crossed(_route.finish - 500):
			_notify("Final 500 m", Hud.ACCENT, _junction_chime)
	var lane := _ride.lane()
	if lane != _displayed_lane:
		_tube.select_lane(lane)
		_displayed_lane = lane
		_hud_left = 0.0
	if previous_phase != _ride.phase:
		_hud.show_phase(_ride)
		_hud.hide_notice()
		_hud_left = 0.0


func _process(delta: float) -> void:
	_tube.prepare(_ride.distance)
	_motor.update(_ride)
	if _ride.phase == Ride.Phase.FINISHED:
		_arrival_seconds += delta
	if _ride.phase == Ride.Phase.RIDING or _ride.phase == Ride.Phase.FINISHED:
		var fraction := Engine.get_physics_interpolation_fraction() if _ride.phase == Ride.Phase.RIDING else 1.0
		_draw_camera(fraction)
		_race.draw_riders(fraction)
	_notice_left -= delta
	if _notice_left <= 0.0 and _notice_left + delta > 0.0:
		_hud.hide_notice()
	_hud_left -= delta
	if _hud_left <= 0.0:
		_hud.update_ride(_ride)
		_hud_left = 0.08


func _unhandled_key_input(event: InputEvent) -> void:
	var key := event as InputEventKey
	if key == null or not key.pressed or key.echo:
		return
	var code := key.physical_keycode if key.physical_keycode != 0 else key.keycode
	match code:
		KEY_TAB:
			if _ride.phase == Ride.Phase.READY:
				_switch_course()
		KEY_SPACE:
			_action()
		KEY_ESCAPE:
			if _ride.phase in [Ride.Phase.RIDING, Ride.Phase.PAUSED, Ride.Phase.COUNTDOWN]:
				_action()
		KEY_R:
			_restart()
		KEY_F11:
			var window := get_window()
			window.mode = Window.MODE_WINDOWED if window.mode == Window.MODE_FULLSCREEN else Window.MODE_FULLSCREEN
		KEY_LEFT, KEY_RIGHT:
			if _ride.phase == Ride.Phase.RIDING:
				var lanes := 1
				if Input.is_physical_key_pressed(KEY_3) or Input.is_physical_key_pressed(KEY_KP_3):
					lanes = 3
				elif Input.is_physical_key_pressed(KEY_2) or Input.is_physical_key_pressed(KEY_KP_2):
					lanes = 2
				_ride.roll(-1 if code == KEY_LEFT else 1, lanes)
		_:
			return
	get_viewport().set_input_as_handled()


func _action() -> void:
	match _ride.phase:
		Ride.Phase.READY, Ride.Phase.FINISHED:
			if _ride.phase == Ride.Phase.FINISHED:
				_restart()
			_ride.phase = Ride.Phase.COUNTDOWN
			_start_tone()
		Ride.Phase.PAUSED:
			_ride.phase = Ride.Phase.COUNTDOWN if _race.countdown > 0 else Ride.Phase.RIDING
		Ride.Phase.RIDING, Ride.Phase.COUNTDOWN:
			_pause_on_focus_loss()
	_hud.show_phase(_ride)


func _start_tone() -> void:
	_chime.stream = _tones[0] if _race.countdown > 0 else _tones[2]
	_chime.play()
	_hud_left = 0.0


func _pause_on_focus_loss() -> void:
	if _ride.phase in [Ride.Phase.RIDING, Ride.Phase.COUNTDOWN]:
		_ride.phase = Ride.Phase.PAUSED
		_hud.show_phase(_ride)


func _restart() -> void:
	_ride = Ride.new(_route)
	_race.reset(_ride)
	_displayed_lane = 0
	_arrival_seconds = 0.0
	_leg_start = 0.0
	_tube.select_lane(0)
	_tube.reset_pills()
	_tube.prepare(0.0)
	_notice_left = 0.0
	_motor.reset()
	_chime.stop()
	_hud.hide_notice()
	_hud.update_ride(_ride)
	_hud.show_phase(_ride)
	_draw_camera(1.0)


func _draw_camera(fraction: float) -> void:
	var distance := lerpf(_ride.previous_distance, _ride.distance, fraction)
	var angle := lerpf(_ride.previous_angle, _ride.angle, fraction)
	if _ride.phase == Ride.Phase.FINISHED:
		angle = lerp_angle(angle, 0.0, smoothstep(0.0, 0.85, _arrival_seconds))
		if _route.tour:
			# Coast into the station after the race clock has stopped.
			var t := minf(1.0, _arrival_seconds * _ride.finish_speed / (2.0 * Route.RUNOUT))
			distance += Route.RUNOUT * t * (2.0 - t)
	_sign.follow(_ride, distance, angle)
	var frame := _route.frame(distance, _ride.branch)
	var outward := Route.radial(frame.basis, angle)
	var forward := -frame.basis.z
	var up := -outward
	_camera.transform = Transform3D(Basis(forward.cross(up), up, -forward), frame.origin + outward * 2.40)


func _notify(message: String, color: Color, audio: AudioStreamWAV) -> void:
	_hud.show_notice(message, color)
	_notice_left = 2.9
	_chime.stream = audio
	_chime.play()


func _tone(start_hz: float, end_hz: float, duration := 0.22) -> AudioStreamWAV:
	const RATE := 22050
	var samples := int(RATE * duration)
	var data := PackedByteArray()
	data.resize(samples * 2)
	var phase := 0.0
	for i in samples:
		var t := float(i) / samples
		phase += TAU * lerpf(start_hz, end_hz, t) / RATE
		var envelope := smoothstep(0.0, 0.085, t) * pow(1.0 - t, 1.6)
		data.encode_s16(i * 2, int((sin(phase) + 0.16 * sin(2.0 * phase)) * envelope * 5000.0))
	var tone := AudioStreamWAV.new()
	tone.format = AudioStreamWAV.FORMAT_16_BITS
	tone.mix_rate = RATE
	tone.data = data
	return tone


func _build_cockpit() -> void:
	var shell := StandardMaterial3D.new()
	shell.albedo_color = Color("#263c43")
	shell.roughness = 0.52
	var stripe := StandardMaterial3D.new()
	stripe.albedo_color = Color("#8ee7d3")
	stripe.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	_cockpit_box(Vector3(0.0, -1.15, -1.58), Vector3(1.14, 0.42, 1.26), shell)
	_cockpit_box(Vector3(0.0, -0.927, -1.79), Vector3(0.075, 0.027, 0.54), stripe)


func _cockpit_box(point: Vector3, size: Vector3, material: Material) -> void:
	var mesh := BoxMesh.new()
	mesh.size = size
	mesh.material = material
	var part := MeshInstance3D.new()
	part.mesh = mesh
	part.position = point
	part.rotation_degrees.x = -13.0
	part.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	_camera.add_child(part)
