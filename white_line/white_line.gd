extends Node3D

const Drive = preload("res://white_line/drive.gd")
const Instruments = preload("res://white_line/instruments.gd")
const STEP := 1.0 / 120.0

const Network = preload("res://white_line/network.gd")
const Works = preload("res://white_line/works.gd")

var route := Network.new()
var drive := Drive.new(route)
var preview := Drive.new(route)
var tube := Works.new()
var camera := Camera3D.new()
var display := Instruments.new()
var motor := AudioStreamPlayer.new()
var elapsed := 0.0
var held_time := 0.0
var speed_time := 0.0
var hide_panel := false
var muted := false


func _ready() -> void:
	preview.speed = Drive.DEFAULT_CRUISE
	preview._launch(0)
	preview.progress = Network.RELEASE - 700.0/Network.LENGTH
	preview.distance = route.links[0].mark+preview.progress*Network.SPAN
	preview._guide_motion()
	get_window().min_size = Vector2i(854,480)
	get_window().focus_exited.connect(_pause)
	add_child(tube)
	tube.build(route)
	add_child(camera)
	camera.near = 0.18
	camera.far = Works.FAR
	camera.fov = 72.0
	camera.environment = Environment.new()
	camera.environment.background_mode = Environment.BG_COLOR
	camera.environment.background_color = Color("#413a32")
	add_child(motor)
	motor.stream = _engine()
	motor.volume_db = -80.0
	var canvas := CanvasLayer.new()
	add_child(canvas)
	canvas.add_child(display)
	display.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	_refresh()

func _engine() -> AudioStreamWAV:
	var data := PackedByteArray()
	data.resize(44100)
	for i in 22050:
		var t := TAU * i / 22050.0
		var hum := sin(52*t) + 0.25*sin(104*t + sin(2*t)*0.24) + 0.1*sin(157*t)
		data.encode_s16(i*2, int(16000.0*hum))
	var tone := AudioStreamWAV.new()
	tone.format = AudioStreamWAV.FORMAT_16_BITS
	tone.mix_rate = 22050
	tone.loop_mode = AudioStreamWAV.LOOP_FORWARD
	tone.loop_end = 22050
	tone.data = data
	return tone

func _pause() -> void:
	if drive.phase == Drive.Phase.MOVING:
		drive.phase = Drive.Phase.PAUSED
		_refresh()

func _unhandled_key_input(event: InputEvent) -> void:
	var key := event as InputEventKey
	if key == null or not key.pressed or key.echo:
		return
	var code := key.physical_keycode if key.physical_keycode else key.keycode
	var active := drive.phase in [Drive.Phase.GRID, Drive.Phase.MOVING]
	match code:
		KEY_SPACE, KEY_ESCAPE:
			if drive.phase == Drive.Phase.MOVING:
				_pause()
			elif drive.phase == Drive.Phase.ARRIVED:
				drive = Drive.new(route, drive.service)
			elif code == KEY_SPACE or drive.phase == Drive.Phase.PAUSED:
				drive.start()
		KEY_TAB:
			if drive.phase == Drive.Phase.GRID:
				drive.service = (drive.service + 1) % Drive.SERVICES.size()
		KEY_R:
			drive = Drive.new(route, drive.service)
		KEY_J:
			if drive.phase == Drive.Phase.GRID:
				_gardens_approach()
		KEY_F:
			if drive.phase == Drive.Phase.GRID:
				drive.start()
				drive.speed = Drive.SPEED_MAX
				drive.cruise = Drive.SPEED_MAX
				drive._motion(Vector3.FORWARD*drive.speed,Vector3.ZERO)
		KEY_UP, KEY_DOWN:
			if active:
				if drive.phase == Drive.Phase.GRID and code == KEY_UP:
					drive.start()
				else:
					_change_speed(1 if code == KEY_UP else -1)
				speed_time = 0.27
		KEY_LEFT, KEY_RIGHT:
			if active:
				drive.steer(1 if code == KEY_RIGHT else -1)
				held_time = 0.22
		KEY_ENTER, KEY_KP_ENTER:
			if active:
				drive.confirm()
		KEY_BACKSPACE:
			drive.entry = ""
		KEY_H:
			hide_panel = not hide_panel
		KEY_M:
			muted = not muted
		KEY_F11:
			var win := get_window()
			win.mode = Window.MODE_WINDOWED if win.mode == Window.MODE_FULLSCREEN else Window.MODE_FULLSCREEN
		_:
			if active and code >= KEY_0 and code <= KEY_9:
				drive.digit(code - KEY_0)
			elif active and code >= KEY_KP_0 and code <= KEY_KP_9:
				drive.digit(code - KEY_KP_0)
	_refresh()

func _gardens_approach() -> void:
	# Start inside the first split with the correct tangent and load. J can
	# also preview another opening if the driver typed a lane at departure.
	drive.confirm()
	var lane := drive.target if drive.lane_selected else 75
	drive = Drive.new(route,drive.service)
	drive.target = lane
	drive.position = lane
	drive.speed = Drive.DEFAULT_CRUISE
	drive.start()
	drive.aligned = true
	drive._launch(0)
	drive.progress = Network.RELEASE-8500.0/Network.LENGTH
	drive.distance = route.links[0].mark+drive.progress*Network.SPAN
	drive._guide_motion()

func _change_speed(direction: int) -> void:
	drive.cruise = clampf(drive.cruise + direction*Drive.SPEED_STEP, 0.0, Drive.SPEED_MAX)

func _process(dt: float) -> void:
	if drive.phase == Drive.Phase.MOVING:
		held_time -= dt
		speed_time -= dt
		var turn := int(Input.is_physical_key_pressed(KEY_RIGHT)) - int(Input.is_physical_key_pressed(KEY_LEFT))
		var power := int(Input.is_physical_key_pressed(KEY_UP)) - int(Input.is_physical_key_pressed(KEY_DOWN))
		if turn != 0 and held_time <= 0:
			drive.steer(turn)
			held_time = 0.35
		if power != 0 and speed_time <= 0:
			_change_speed(power)
			speed_time = 0.10
	elapsed += minf(dt, 0.12)
	while elapsed >= STEP:
		drive.advance(STEP)
		elapsed -= STEP
	_refresh()

func _refresh() -> void:
	var view := preview if drive.phase == Drive.Phase.GRID else drive
	var pose := view.pose(view.distance)
	tube.follow(view)
	pose.basis = pose.basis.rotated(pose.basis.x, deg_to_rad(11.0))
	camera.transform = pose
	display.drive = drive
	display.visible = not hide_panel or drive.phase != Drive.Phase.MOVING or not drive.entry.is_empty()
	display.queue_redraw()
	var powered := drive.phase == Drive.Phase.MOVING and not muted
	if powered and not motor.playing:
		motor.play()
	elif not powered and motor.playing:
		motor.stop()
	var motion := drive.velocity.length()
	motor.volume_linear = (0.075 + motion*0.000065)*minf(motion/32.0,1.0) if powered else 0.0
	motor.pitch_scale = 0.80 + motion/1020.0
