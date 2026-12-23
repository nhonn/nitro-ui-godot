shader_type spatial;
// An antialiased world-space grid that fades with distance.

uniform vec4 ground_color : source_color = vec4(0.07, 0.09, 0.15, 1.0);
uniform vec4 line_color : source_color = vec4(0.3, 0.45, 0.8, 1.0);
uniform float cell_size = 1.0;

varying vec2 world_position;

void vertex() {
	world_position = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xz;
}

void fragment() {
	vec2 cell = world_position / cell_size;
	vec2 line = abs(fract(cell - 0.5) - 0.5) / max(fwidth(cell), vec2(0.0001));
	float strength = 1.0 - clamp(min(line.x, line.y), 0.0, 1.0);
	float fade = 1.0 - smoothstep(4.0, 12.0, length(world_position));
	ALBEDO = mix(ground_color.rgb, line_color.rgb, strength * fade);
	ROUGHNESS = 0.9;
}
