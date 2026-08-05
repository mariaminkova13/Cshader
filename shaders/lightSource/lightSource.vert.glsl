#version 330 core
in vec3 aPos;
out vec3 FragPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec2 resolution;

uniform float jitter;

vec4 snap_to_position(vec4 base_position)
{
	vec4 snapped_position = base_position;
	snapped_position.xyz = base_position.xyz / base_position.w;
	
	vec2 snap_resolution = floor(vec2(resolution) * (1.0 - jitter));
	snapped_position.x = floor(snap_resolution.x * snapped_position.x) / snap_resolution.x;
	snapped_position.y = floor(snap_resolution.y * snapped_position.y) / snap_resolution.y;
	
	snapped_position.xyz *= base_position.w;
	return snapped_position;
}

void main(){
    gl_Position = snap_to_position(projection * view * model * vec4(aPos, 1.0));
    vec3 VertPos = vec3(model * vec4(aPos, 1.0));
    FragPos = VertPos;
}