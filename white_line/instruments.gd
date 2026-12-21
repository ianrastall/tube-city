extends Control

const Drive = preload("res://white_line/drive.gd")
const Route = preload("res://route.gd")
const WHITE := Color("#eff9ff")
const ICE := Color("#78eaff")
const BLUE := Color("#248cff")
const PALE := Color("#b0cef0")
const RED := Color("#ffaaa6")
const INK := Color("#04132bf2")
const EDGE := Color("#488ccc")
var drive: Drive
var body := SystemFont.new()
var title := FontVariation.new()
var digits := FontVariation.new()

func _ready() -> void:
	body.font_names = PackedStringArray(["Bahnschrift","Segoe UI","Arial"])
	body.font_weight = 500
	var bold := SystemFont.new()
	bold.font_names = body.font_names
	bold.font_weight = 700
	title.base_font = bold
	title.spacing_glyph = 2
	digits.base_font = bold
	digits.spacing_glyph = 1

func words(x: float,y: float,value: String,px: int,tint := WHITE,w := -1.0,font: Font = body) -> void:
	draw_string(font,Vector2(x,y),value,HORIZONTAL_ALIGNMENT_CENTER if w>0 else HORIZONTAL_ALIGNMENT_LEFT,w,px,tint)

func panel(x: float,y: float,w: float,h: float) -> void:
	var corners := PackedVector2Array([Vector2(x+14,y),Vector2(x+w,y),Vector2(x+w,y+h-14),
		Vector2(x+w-14,y+h),Vector2(x,y+h),Vector2(x,y+14),Vector2(x+14,y)])
	draw_colored_polygon(corners, INK)
	draw_polyline(corners,EDGE,1.6,true)
	draw_line(Vector2(x+15,y+1),Vector2(x+78,y+1),ICE,2.5,true)
	for i in 3:
		var p := Vector2(x+w-28-i*8,y+h-4)
		draw_line(p,p+Vector2(5,-8),BLUE.lightened(i*0.18),3,true)

func _draw() -> void:
	if not drive:
		return
	var mid := size.x*0.5
	var cy := size.y*0.5
	if drive.phase == Drive.Phase.GRID:
		panel(mid-212,24,424,92)
		words(mid-200,54,"TUBE CITY    /    0.8    /    100 LANES",15,ICE,400,title)
		words(mid-200,96,"THE WHITE LINE",36,WHITE,400,title)
		panel(mid-241,128,482,45)
		words(mid-230,157,"F    Start at 3,600 km/h       J    Preview junction",17,ICE,460,digits)
		var y := size.y-176
		panel(mid-460,y,920,151)
		words(mid-430,y+32,Drive.SERVICES[drive.service].to_upper(),18,ICE,-1,title)
		words(mid+276,y+32,"TAB    Change route",17,PALE)
		if drive.service == 3:
			words(mid-430,y+77,"3,000 km    /    800 m bore    /    3,600 km/h maximum",23)
		else:
			var x := mid-430
			for path in Drive.PLANS[drive.service]:
				draw_rect(Rect2(x,y+50,4,26),Drive.Network.COLORS[path])
				words(x+15,y+72,Drive.NAMES[path].to_upper(),21,WHITE,-1,digits)
				words(x+145,y+72,"%02d" % Drive.first_lane(path),22,ICE,-1,digits)
				x += 218
		draw_line(Vector2(mid-430,y+94),Vector2(mid+430,y+94),EDGE)
		words(mid-430,y+129,"↑ ↓   Speed     ← →   Steer     00–99   Lane     H   Hide panel",18,PALE)
		words(mid+140,y+129,"SPACE    Depart   /   " + _lane_text(),19,ICE)
		return
	if drive.phase == Drive.Phase.ARRIVED:
		panel(mid-310,cy-114,620,228)
		words(mid-300,cy-68,"HARBOR TERMINAL",23,ICE,600,title)
		var result := "Free drive" if drive.service == 3 else "%s    ·    %d / 4 stops" % [Drive.SERVICES[drive.service],drive.completed()]
		words(mid-300,cy-19,result,28,WHITE,600)
		words(mid-300,cy+22,"%.1f km     /     %d jumps     /     %d:%02d" % [drive.travelled/1000.0,drive.jumps,int(drive.seconds/60),int(drive.seconds)%60],20,PALE,600,digits)
		words(mid-300,cy+80,"SPACE    Return to departure",18,ICE,600)
	elif drive.phase == Drive.Phase.PAUSED:
		panel(mid-315,cy-76,630,152)
		words(mid-300,cy-29,"DRIVE PAUSED",25,ICE,600,title)
		words(mid-300,cy+10,"Space   Resume      R   Restart      M   Sound      F11   Full screen",18,WHITE,600)
		words(mid-300,cy+45,"↑ ↓   Speed     ← →   Steer     00–99   Lane     H   Panel",17,PALE,600)
	else:
		_sign()
	_load_panel()
	_dashboard()

func _load_panel() -> void:
	var mode := drive.governing if drive.governing != "" else "CRUISE"
	if drive.flight >= 0:
		mode = "JET FLIGHT" if drive.in_gap() else ("COIL GUIDE" if drive.progress < 0.5 else "CAPTURE")
	elif mode == "CRUISE" and drive.forward_accel > 0.05:
		mode = "ACCELERATING"
	elif mode == "CRUISE" and drive.forward_accel < -0.05:
		mode = "BRAKING"
	panel(22,22,300,104)
	words(42,53,mode,14,ICE,-1,title)
	words(196,53,"SET %03d" % roundi(drive.cruise*3.6),15,PALE,106,digits)
	words(42,89,"%.1f kN" % (drive.thrust.length()/1000.0),23,WHITE,-1,digits)
	words(196,89,"%.2f g" % drive.felt_g(),23,WHITE,106,digits)
	draw_rect(Rect2(42,105,260,4),EDGE.darkened(.55))
	var fraction := drive.thrust.length()/Drive.THRUST_RATING
	draw_rect(Rect2(42,105,260*minf(1.0,fraction),4),ICE if fraction <= 1.0 else RED)
	if drive.flight >= 0:
		var cross_force := drive.acceleration.dot(drive.shift.normalized())*Drive.MASS/1000.0
		panel(22,136,300,80)
		words(42,165,"CROSS FORCE",14,PALE,-1,title)
		words(185,166,"%+.2f kN" % cross_force,18,ICE,120,digits)
		var jets := drive.jet_force.length()/maxf(1.0,drive.thrust.length())
		words(42,195,"COILS",13,PALE,-1,title)
		words(263,195,"JETS",13,ICE,-1,title)
		draw_rect(Rect2(106,184,144,9),BLUE)
		draw_rect(Rect2(250-144*jets,184,144*jets,9),ICE)
	if drive.notice_left > 0 and drive.flight < 0:
		panel(22,136,300,46)
		words(25,165,drive.notice.to_upper(),16,ICE,294,title)

func _lane_text() -> String:
	if not drive.entry.is_empty():
		return drive.entry + "_"
	if drive.target != drive.lane():
		return "%02d → %02d" % [drive.lane(),drive.target]
	return "%02d" % drive.lane()

func _exit(x: float,y: float,path: int,selected: bool,stay := false) -> void:
	var tint: Color = Drive.Network.COLORS[path]
	if selected:
		draw_rect(Rect2(x+12,y-23,303,30),Color("#12468a"))
		words(x+282,y,"◀",18,ICE)
	draw_rect(Rect2(x+16,y-19,5,22),tint)
	words(x+33,y,"Other" if stay else Drive.lane_range(path),19,WHITE,-1,digits)
	words(x+145,y,Drive.NAMES[path],20,tint.lightened(.47))

func _sign() -> void:
	var x := size.x-356
	if drive.flight >= 0:
		panel(x,22,334,104)
		var state := "TO LAUNCH" if drive.progress < Drive.Network.RELEASE else ("OPEN GAP" if drive.in_gap() else "TO LINE")
		var left := drive.phase_left()
		var eta := left*drive.stretch_at(drive.progress)/maxf(1.0,drive.speed)
		words(x+20,53,state,15,ICE,-1,title)
		words(x+194,53,"%.2f km" % (left*0.001),16,PALE,120,digits)
		words(x+20,90,Drive.NAMES[drive.arrival].to_upper(),23,WHITE,-1,title)
		words(x+194,90,"%.1f s" % eta if drive.speed >= 1.0 else "HOLD",20,ICE,120,digits)
		draw_rect(Rect2(x+20,105,290,4),EDGE.darkened(.55))
		draw_rect(Rect2(x+20,105,290*drive.progress,4),ICE)
		for edge in [Drive.Network.RELEASE,Drive.Network.CATCH]:
			draw_rect(Rect2(x+20+290*edge,101,2,12),WHITE)
		return
	var next := drive.gate()
	var exits := drive.choices(next)
	panel(x,22,334,93+exits.size()*34)
	if next < 0:
		var last: bool = drive.segment().link < 0
		var left: float = (Drive.Network.FINISH if last else drive.segment().end) - drive.distance
		words(x+20,58,"HARBOR TERMINAL" if last else Drive.NAMES[drive.branch].to_upper(),20,ICE,-1,title)
		words(x+20,91,("Arrival" if last else "Main line guide") + " in %.1f km" % (left*Drive.SCALE/1000.0),18)
		return
	var km := drive.remaining(next)*Drive.SCALE/1000.0
	var chosen := drive.destination(next,drive.lane())
	words(x+19,55,"J%02d   %s" % [next+1,Route.gate_name(next).to_upper()],19,ICE,-1,title)
	words(x+215,55,"%.1f km" % km,18,WHITE,105,digits)
	var y := 92
	for path in exits:
		_exit(x,y,path,chosen==path)
		y += 34
	_exit(x,y,drive.branch,chosen==drive.branch,true)

func _dashboard() -> void:
	var y := size.y-102
	var mid := size.x*.5
	panel(mid-490,y,980,82)
	words(mid-465,y+25,"KM/H",14,PALE,-1,title)
	words(mid-465,y+59,"%03d" % roundi(drive.velocity.length()*3.6),31,WHITE,-1,digits)
	for i in 16:
		draw_rect(Rect2(mid-465+i*7,y+67,5,4),ICE if drive.velocity.length()/Drive.SPEED_MAX*16>i else EDGE.darkened(.55))
	words(mid-325,y+25,"LANE",14,PALE,-1,title)
	words(mid-325,y+60,_lane_text(),27,ICE,-1,digits)
	draw_line(Vector2(mid-185,y+13),Vector2(mid-185,y+69),EDGE)
	if drive.service == 3:
		words(mid-157,y+34,Drive.NAMES[drive.branch].to_upper() + "    /    FREE DRIVE",19,WHITE,-1,title)
		words(mid-157,y+63,"%.1f km travelled     ·     %d jumps" % [drive.travelled/1000.0,drive.jumps],18,ICE)
		return
	var x := mid-156
	for path in Drive.PLANS[drive.service]:
		var state := drive.status(path)
		var tint := ICE if state == 1 else (RED if state == -1 else PALE)
		if path == drive.next_stop():
			tint = WHITE
			draw_line(Vector2(x,y+71),Vector2(x+118,y+71),ICE,2.0)
		var caption := "Visited" if state == 1 else ("Missed" if state == -1 else "Lane %02d" % Drive.first_lane(path))
		if drive.flight >= 0 and drive.arrival == path and state == 0:
			caption = "Inbound"
		draw_rect(Rect2(x,y+19,4,17),Drive.Network.COLORS[path])
		words(x+11,y+34,Drive.NAMES[path].to_upper(),18,tint,-1,digits)
		words(x,y+59,caption,17,tint)
		x += 158
