shader_type spatial;
// Displaces the surface with travelling waves and adds a rim glow.

uniform vec4 base_color : source_color = vec4(0.35, 0.55, 1.0, 1.0);
uniform vec4 rim_color : source_color = vec4(0.6, 1.0, 0.9, 1.0);
uniform float wobble_amount : hint_range(0.0, 0.5) = 0.08;
uniform float wobble_speed = 2.0;
uniform float wobble_frequency = 7.0;

varying float wave;

void vertex() {
	float phase = TIME * wobble_speed;
	wave = sin(VERTEX.y * wobble_frequency + phase) * cos(VERTEX.x * wobble_frequency + phase * 0.7);
	VERTEX += NORMAL * wave * wobble_amount;
}

void fragment() {
	float rim = pow(1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0), 3.0);
	ALBEDO = mix(base_color.rgb, rim_color.rgb, 0.25 + 0.25 * wave);
	ROUGHNESS = 0.35;
	METALLIC = 0.1;
	EMISSION = rim_color.rgb * rim * 0.8;
}
