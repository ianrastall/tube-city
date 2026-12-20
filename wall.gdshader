shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_opaque;

uniform int selected_lane = 0;

// Analytic coverage keeps the fine lights from flickering as the tube recedes.
float band(float value, float width, float aa) {
	return (1.0 - smoothstep(width - aa, width + aa, abs(value))) * min(1.0, width / aa);
}

float repeat_dist(float value, float period) {
	return abs(fract(value / period + 0.5) - 0.5) * period;
}

void fragment() {
	// Only remove the interior partitions at forks. The wall itself stays opaque.
	if (COLOR.a < 0.481) { discard; }
	float u = UV.x * 8.0;
	float s = UV.y;
	float lane = mod(floor(u + 0.5), 8.0);
	float picked = float(int(lane) == selected_lane);
	float x = abs(fract(u + 0.5) - 0.5);
	float edge = 0.5 - x;
	float dx = max(0.0001, fwidth(u) * 0.62);
	float ds = max(0.001, fwidth(s) * 0.62);
	float bay = repeat_dist(s, 12.0);
	float frame = repeat_dist(s, 48.0);
	float glow = exp(-bay * 0.82);
	float fade = 1.0 - smoothstep(28.0, 115.0, -VERTEX.z);
	vec3 accent = mix(COLOR.rgb, vec3(0.21, 0.98, 0.88), 0.62 * picked);
	vec3 base = vec3(0.035, 0.067, 0.102);
	vec3 panel = base + COLOR.rgb * (0.13 + 0.12 * picked + 0.1 * UV2.x);
	panel *= 0.66 + 0.29 * glow + 0.1 * cos(x * 6.28318);
	panel *= 1.0 - 0.42 * band(bay, 0.07, ds);
	panel += vec3(0.07, 0.10, 0.12) * band(bay - 0.125, 0.028, ds);
	panel *= 1.0 - 0.50 * band(x - 0.305, 0.005, dx);
	panel += accent * (0.26 + 0.25 * picked) * band(x - 0.322, 0.006, dx);

	// Recessed service channels, continuous twin guide rails and segmented luminaires.
	panel = mix(panel, vec3(0.009, 0.020, 0.032), band(edge, 0.079, dx));
	float rail = band(edge - 0.077, 0.009, dx);
	float light = band(edge, 0.023, dx) * band(bay - 3.25, 1.72, ds);
	panel += accent * (0.32 + 0.58 * picked) * rail;
	panel += (0.8 * accent + vec3(0.27)) * light;
	panel += accent * exp(-edge * 12.0) * band(bay - 3.25, 2.0, ds) * 0.2;
	float ribs = band(frame, 0.35, ds);
	panel = mix(panel, vec3(0.014, 0.026, 0.043), ribs);
	panel += accent * band(frame - 0.29, 0.058, ds) * 0.87;
	panel += accent * exp(-frame * 1.55) * 0.24;

	// Mark the selected lane and the approaching exit through bends.
	float arrow = band(repeat_dist(s + x * 4.5, 8.0), 0.23, ds + dx * 4.5) * band(x, 0.215, dx);
	panel += COLOR.rgb * (0.10 * picked + UV2.x * 0.95) * arrow;
	panel += accent * UV2.y * band(repeat_dist(s, 6.0), 0.28, ds);
	ALBEDO = mix(vec3(0.09, 0.17, 0.21), panel, fade);
}
