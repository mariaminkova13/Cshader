#version 330 core
out vec4 FragColor;

uniform vec3 fogColor;
uniform float ambientBrightness;
uniform vec2 nearFar;
float near = nearFar.x;
float far = nearFar.y;

uniform float fogDistance = 20.0; // world-space distance at which fog reaches fully opaque; raise to slow the fade
vec3 fogColorAdjusted = fogColor * min(ambientBrightness * 2.5, 0.8);

float LinearizeDepth(float depth)
{
    float z = depth * 2.0 - 1.0; // back to NDC
    return (2.0 * near * far) / (far + near - z * (far - near));
}

void main()
{
    FragColor = vec4(0.05, 0.05, 0.05, 0.5);

     //fog
    float fogFactor = clamp(LinearizeDepth(gl_FragCoord.z) / fogDistance, 0.0, 1.0);
    FragColor.rgb = mix(FragColor.rgb, fogColorAdjusted, fogFactor);
}