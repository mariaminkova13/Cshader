#version 330 core
layout (location = 0) in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

uniform sampler2D depthTexture;

uniform vec2 resolution;
uniform float jitter;

uniform vec2 viewportSize;
uniform float outlineWidthPixels;
//todo outline objects (based on high enough contrast in depth buffer?)
//todo outline inner edges based on high enough contrast in normals buffer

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

void main()
{
    // these shapes are centered on their local origin, so the position direction doubles as the outward expansion direction
    vec3 expandDir = normalize(aPos);

    mat4 modelView = view * model;
    vec4 clipPos = projection * modelView * vec4(aPos, 1.0);

    vec3 viewNormal = normalize(mat3(modelView) * expandDir);
    vec2 screenDir = (projection * vec4(viewNormal, 0.0)).xy;
    // near silhouette edges facing straight at/away from the camera, screenDir
    // can collapse to ~0; normalizing that would produce NaN and blow up the vertex position, so just skip the push for those vertices instead
    vec2 screenNormal = (dot(screenDir, screenDir) > 1e-10) ? normalize(screenDir) : vec2(0.0);

    // push the silhouette outward by a constant number of pixels: multiplying
    // by clipPos.w cancels out the perspective divide, so the outline stays
    // the same width on screen no matter the distance or object size, and
    // never shrinks below a pixel at the low-res render target
    clipPos.xy += screenNormal * outlineWidthPixels * (2.0 / viewportSize) * clipPos.w;

    gl_Position = snap_to_position(clipPos);
}
