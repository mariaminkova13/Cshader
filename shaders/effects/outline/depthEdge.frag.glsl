#version 330 core
in vec2 TexCoords;
out vec4 FragColor;

uniform sampler2D depthTexture;
uniform vec2 resolution;
uniform float depthEdgeThreshold;
uniform vec2 nearFar;

float LinearizeDepth(float depth)
{
    float near = nearFar.x;
    float far = nearFar.y;
    float z = depth * 2.0 - 1.0; // back to NDC
    return (2.0 * near * far) / (far + near - z * (far - near));
}

float SampleLinearDepth(vec2 uv)
{
    return LinearizeDepth(texture(depthTexture, uv).r);
}

void main()
{
    vec2 texel = 1.0 / resolution;

    float center = SampleLinearDepth(TexCoords);
    float right  = SampleLinearDepth(TexCoords + vec2( texel.x, 0.0));
    float left   = SampleLinearDepth(TexCoords + vec2(-texel.x, 0.0));
    float up     = SampleLinearDepth(TexCoords + vec2(0.0,  texel.y));
    float down   = SampleLinearDepth(TexCoords + vec2(0.0, -texel.y));

    float diff = 0.0;
    diff = max(diff, abs(center - right));
    diff = max(diff, abs(center - left));
    diff = max(diff, abs(center - up));
    diff = max(diff, abs(center - down));
    float edge = diff / max(center, 1e-4);

    if (edge <= depthEdgeThreshold)
        discard;

    FragColor = vec4(1.0);
}
