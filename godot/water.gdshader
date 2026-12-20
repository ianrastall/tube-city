shader_type spatial;
render_mode unshaded;

varying vec3 world_position;

void vertex() {
	world_position = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
}

void fragment() {
	vec2 p = world_position.xz;
	float wave = sin(p.x * 0.22 + p.y * 0.63 + TIME * 0.82);
	wave += sin(p.x * -0.09 + p.y * 1.07 - TIME * 0.64) * 0.6;
	wave += sin(p.x * 0.14 + p.y * 0.23 + TIME * 0.53) * 0.6;
	float ripple = smoothstep(0.8, 2.15, wave);
	float distance_fade = smoothstep(140.0, 550.0, distance(world_position, CAMERA_POSITION_WORLD));
	ALBEDO = mix(vec3(0.14, 0.26, 0.29), vec3(0.32, 0.47, 0.48), ripple * (1.0 - distance_fade) * 0.6);
}
