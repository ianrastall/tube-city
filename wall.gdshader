shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_opaque;

uniform int selected_lane = 0;
uniform float finish_mark;
uniform vec3 entries;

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

	// The integer district and a fractional gate strength share the second UV.
	float zone = floor(UV2.y * 0.5 + 0.01);
	float gate = UV2.y - zone * 2.0;
	if (zone == 1.0) {
		// Foundry: copper plates, diagonal vents and twin furnace slots.
		float vent = band(repeat_dist(s + 3.4*x, 1.5), 0.33, ds + 3.4*dx);
		float apron = band(x - 0.245, 0.05, dx) * band(bay - 3.0, 2.1, ds);
		panel += vec3(0.067,0.016,0.004) * (1.0 + glow);
		panel = mix(panel, vec3(0.035,0.023,0.024) + vec3(0.57,0.26,0.07)*vent, apron);
		panel += vec3(0.98,0.44,0.1) * band(x - 0.36, 0.019, dx) * band(bay - 2.8, 1.3, ds);
	} else if (zone == 2.0) {
		// Glacier: interlocking ice facets and long blue running lights.
		float facet = repeat_dist(s + 12.0*x, 6.0);
		panel += vec3(0.025,0.15,0.22) * (0.28 + 0.72 * facet / 3.0);
		panel += vec3(0.16,0.37,0.47) * band(facet, 0.055, ds + 12.0*dx);
		panel += vec3(0.37,0.85,1.0) * band(x - 0.37, 0.018, dx) * band(bay - 3.0, 2.6, ds);
	} else if (zone == 3.0) {
		// Aurora: counter-winding ribbons of light.
		float violet = repeat_dist(u + s/68.0, 2.0);
		float rose = repeat_dist(u - s/96.0, 2.0);
		panel += vec3(0.11,0.01,0.17);
		panel += vec3(0.18,0.44,0.95) * (0.5 * exp(-violet*6.0) + 0.62 * band(violet,0.022,dx+ds/68.0));
		panel += vec3(0.98,0.19,0.55) * (0.44 * exp(-rose*7.0) + 0.65 * band(rose,0.027,dx+ds/96.0));
	} else if (zone == 4.0) {
		// Delta: luminous green channels that split at each rib.
		float weave = x - 0.20 - 0.11 * cos(s * 0.1309 + lane * 1.57);
		panel += vec3(0.0,0.12,0.06) + vec3(0.1,0.87,0.42) *
			(0.72 * band(weave,0.021,dx+ds*0.015) + 0.4 * exp(-abs(weave)*16.0));
	} else if (zone == 5.0) {
		// Magma: broad black plates over banks of ember lights.
		float vent = band(bay - 3.0, 2.35, ds) * band(x - 0.23, 0.062, dx);
		panel += vec3(0.15,0.01,0.01) + vec3(0.92,0.19,0.035) *
			(vent * (0.35 + 0.65 * band(repeat_dist(s,1.5),0.48,ds)) + 0.38 * glow);
	} else if (zone == 6.0) {
		// Reef: alternating turquoise and coral currents.
		float wave = repeat_dist(u + 0.64 * sin(s / 14.0), 2.0);
		panel += vec3(0.0,0.055,0.15) + vec3(0.06,0.64,0.78) * exp(-wave*3.5);
		panel += vec3(0.94,0.25,0.22) * band(wave - 0.72,0.028,dx+0.05*ds);
	} else if (zone == 7.0) {
		// Summit: stepped gold ridges over indigo.
		float peak = repeat_dist(s + 10.0*x, 24.0);
		panel += vec3(0.045,0.025,0.135) + vec3(1.0,0.71,0.21) *
			(0.80 * band(peak,0.26,ds+dx*10.0) + 0.34 * band(peak-1.0,0.15,ds+dx*10.0));
	} else if (zone == 8.0) {
		// Metro: staggered window lights and paired express rails.
		float tile = repeat_dist(s + lane*4.0, 16.0);
		panel += vec3(0.11,0.014,0.08) + vec3(0.95,0.15,0.44) * band(x-0.36,0.019,dx);
		panel += vec3(0.52,0.64,0.93) * band(tile-3.1,2.2,ds) * band(x-0.235,0.042,dx);
	}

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
	panel += accent * gate * band(repeat_dist(s, 6.0), 0.28, ds);
	if (zone > 0.0) {
		float entry = s - (zone >= 4.0 ? (zone - 3.0) * 8240.0 : entries[clamp(int(zone) - 1, 0, 2)]);
		panel += (accent + vec3(0.22)) * band(abs(entry - 3.0) - 2.0, 0.38, ds);
		if (abs(s - finish_mark) < 12.0) {
			float checker = mod(floor(u * 4.0) + floor(s * 1.5), 2.0);
			panel = mix(panel, vec3(0.04 + 0.84 * checker), band(s - finish_mark, 2.0, ds));
		}
	}
	ALBEDO = mix(vec3(0.09, 0.17, 0.21), panel, fade);
}
