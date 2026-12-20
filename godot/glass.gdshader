shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never, fog_disabled;

uniform int selected_lane = 0;
uniform vec3 glass_color : source_color = vec3(0.29, 0.43, 0.46);
uniform vec3 metal_color : source_color = vec3(0.53, 0.66, 0.66);

float stripe(float value, float period, float width) {
	float d = abs(fract(value / period + 0.5) - 0.5) * period;
	float aa = min(max(fwidth(value), 0.001), width * 2.0);
	return 1.0 - smoothstep(width, width + aa, d);
}

void fragment() {
	float around = UV.x * 8.0;
	float lane = mod(floor(around + 0.5), 8.0);
	float picked = float(int(lane) == selected_lane);
	float border = stripe(around + 0.5, 1.0, 0.013);
	float center = stripe(around, 1.0, 0.015) * (0.26 + 0.28 * picked);
	float rib = max(stripe(UV.y, 12.0, 0.062) * 0.48, stripe(UV.y, 48.0, 0.14) * 0.8);
	float from_center = abs(fract(around + 0.5) - 0.5);
	float dash = stripe(UV.y - from_center * 5.5, 9.0, 0.22) * (1.0 - smoothstep(0.23, 0.28, from_center));
	float guide = dash * UV2.x;
	float gate = UV2.y * max(stripe(UV.y, 6.0, 0.45), 0.5 * border);
	float shade = 0.9 + 0.1 * cos(around * 0.785398);
	vec3 tint = mix(glass_color, COLOR.rgb, 0.40 + 0.32 * picked) * shade;
	vec3 rail = mix(metal_color, COLOR.rgb, 0.35 + 0.32 * picked);
	ALBEDO = mix(mix(tint, rail, max(border * 0.7, center)), metal_color, rib);
	ALBEDO = mix(ALBEDO, COLOR.rgb, guide);
	ALBEDO = mix(ALBEDO, mix(COLOR.rgb, vec3(1.0), 0.36), gate);
	ALPHA = max(COLOR.a + 0.08 * picked, max(border * (0.52 + 0.14 * picked), max(center, max(rib, max(guide * 0.84, gate)))));
}
