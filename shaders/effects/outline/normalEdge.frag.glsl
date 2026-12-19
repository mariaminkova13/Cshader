#version 330 core
in vec4 vertColor;
out vec4 FragColor;
in vec2 TexCoords;

uniform sampler2D normalTexture;
uniform sampler2D depthTexture;
uniform vec2 resolution;
uniform float normalEdgeThreshold;
uniform float fogDistance;
uniform float maxFog;
uniform vec2 nearFar;
float near = nearFar.x;
float far = nearFar.y;

uniform float innerOutlineMultiplier;

float LinearizeDepth(float depth)
{
    float z = depth * 2.0 - 1.0; // back to NDC
    return (2.0 * near * far) / (far + near - z * (far - near));
}

void main()
{
    vec2 texel = 1.0 / resolution;

    // skip background pixels
    float centerDepth = texture(depthTexture, TexCoords).r;
    if (centerDepth >= 0.9999)
    {
        FragColor = vec4(0.0);
        return;
    }

    vec3 center = texture(normalTexture, TexCoords).rgb;
    vec3 right  = texture(normalTexture, TexCoords + vec2( texel.x, 0.0)).rgb;
    vec3 left   = texture(normalTexture, TexCoords + vec2(-texel.x, 0.0)).rgb;
    vec3 up     = texture(normalTexture, TexCoords + vec2(0.0,  texel.y)).rgb;
    vec3 down   = texture(normalTexture, TexCoords + vec2(0.0, -texel.y)).rgb;

    float edge = 0.0;
    edge = max(edge, 1.0 - dot(center, right));
    edge = max(edge, 1.0 - dot(center, left));
    edge = max(edge, 1.0 - dot(center, up));
    edge = max(edge, 1.0 - dot(center, down));

    float alpha = smoothstep(normalEdgeThreshold, normalEdgeThreshold + 0.15, edge);
    float linearDepth = clamp(LinearizeDepth(centerDepth) / fogDistance, 0.0, maxFog);

    FragColor = vec4(0.05, 0.05, 0.05, alpha * innerOutlineMultiplier * (1-linearDepth));
    //FragColor = vec4(vec3(edge), 1.0);
    // FragColor = vec4(vec3(alpha), 1.0);
    // FragColor = vec4(vec3(linearDepth), 1.0);
}
