extends AudioStreamPlayer

const Route = preload("res://route.gd")
const Ride = preload("res://ride.gd")
var voice := ""
var last_call := ""
var _called := -1
var _speaking := false


func _ready() -> void:
	# One second with an exact number of cycles loops without a click.
	const RATE := 22050
	var samples := PackedByteArray()
	samples.resize(RATE * 2)
	for i in RATE:
		var phase := TAU * 74.0 * i / RATE
		var motor := sin(phase) + 0.23 * sin(2.0 * phase + 0.7) + 0.06 * sin(3.0 * phase)
		samples.encode_s16(i * 2, roundi(24000.0 * motor))
	var sound := AudioStreamWAV.new()
	sound.format = AudioStreamWAV.FORMAT_16_BITS
	sound.mix_rate = RATE
	sound.data = samples
	sound.loop_mode = AudioStreamWAV.LOOP_FORWARD
	sound.loop_end = RATE
	stream = sound
	if DisplayServer.has_feature(DisplayServer.FEATURE_TEXT_TO_SPEECH):
		for speaker in DisplayServer.tts_get_voices():
			if str(speaker.language).begins_with("en"):
				if voice.is_empty() or "Zira" in speaker.name:
					voice = speaker.id


func reset() -> void:
	stop()
	if not voice.is_empty() and _called != -1:
		DisplayServer.tts_stop()
	_speaking = false
	_called = -1
	last_call = ""


func update(ride: Ride) -> void:
	if ride.phase != Ride.Phase.RIDING:
		if playing or _speaking:
			reset()
		return
	var speed := ride.speed / Ride.BASE_SPEED
	pitch_scale = 0.5 * (1.0 + speed)
	volume_linear = (0.042 + 0.017 * speed) * smoothstep(0.0, 0.45, speed)
	if not playing:
		play()
	if _speaking:
		if DisplayServer.tts_is_speaking():
			volume_linear *= 0.55
	var loop := ride.branch == Route.Branch.LOOP
	if not loop and ride.branch != Route.Branch.HARBOR:
		_called = -1
		return
	var next := ride.route.next_gate(ride.distance, ride.branch)
	if next < 0 or (not ride.route.roundabout and next == 2):
		_called = -1
		return
	var key := next * 2 + int(loop)
	var remaining: float = Route.gate_mark(next) - ride.distance
	if _called == key or remaining > maxf(140.0, ride.speed * 5.5):
		return
	_called = key
	if not Route.ring_gate(next):
		var f: Vector4i = Route.FORKS[Route.fork_index(next)]
		last_call = "%s. Lanes %s and %s." % [Route.gate_name(next), Route.WORDS[f.z], Route.WORDS[f.w]]
	elif loop:
		last_call = Route.gate_name(next) + ". Lane seven for the main line."
	elif next >= Route.GATES:
		last_call = Route.gate_name(next) + ". Loop, lane one."
	elif not ride.route.roundabout:
		last_call = "Gardens, lanes five and six." if next == 0 else "Skyline, lanes two through four."
	else:
		last_call = ["Gardens, five and six. Loop, lane one.", "Skyline, two through four. Loop, lane one.", "Docks. Loop, lane one."][next]
	if not voice.is_empty() and remaining > ride.speed * 1.1:
		DisplayServer.tts_speak(last_call, voice, 84, 1.0, 1.22, 0, true)
		_speaking = true


func _exit_tree() -> void:
	reset()
