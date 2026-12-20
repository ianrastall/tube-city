shader_type spatial;

varying vec3 world_position;
varying vec3 world_normal;

void vertex() {
	world_position = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	world_normal = normalize(MODEL_NORMAL_MATRIX * NORMAL);
}

void fragment() {
	float use_x = step(abs(world_normal.x), abs(world_normal.z));
	float along = mix(world_position.z, world_position.x, use_x);
	vec2 cell = vec2(along / 2.3, world_position.y / 3.05);
	vec2 edge = abs(fract(cell) - 0.5);
	vec2 aa = clamp(fwidth(cell), vec2(0.015), vec2(0.4));
	vec2 opening = vec2(1.0) - smoothstep(vec2(0.27, 0.23), vec2(0.27, 0.23) + aa, edge);
	float windows = opening.x * opening.y * (1.0 - step(0.4, abs(world_normal.y)));
	float lit = step(0.64, fract(sin(dot(floor(cell), vec2(27.37, 13.17))) * 4375.14));
	float floors = smoothstep(0.42, 0.49, edge.y) * (1.0 - step(0.4, abs(world_normal.y)));
	ALBEDO = mix(COLOR.rgb * (1.0 - 0.18 * floors), vec3(0.11, 0.17, 0.20), windows * 0.72);
	EMISSION = mix(vec3(0.0), vec3(0.77, 0.51, 0.22), lit * windows * 0.6);
	ROUGHNESS = 0.82;
}
