#version 330 core
out vec4 FragColor;
uniform sampler2D image;
in vec2 TexCoords;
uniform bool horizontal;
uniform vec2 screenResolution;
uniform int kernelDistanceMultiplier = 3;

float kernel[5] = float[](
    0.10, 0.15, 0.5, 0.15, 0.10
);

void main()
{
    vec2 texel = 1.0 / screenResolution;
    vec2 dir = horizontal ? vec2(1.0, 0.0): vec2(0.0, 1.0);
    
    vec3 sampleTex[5];
    for(int i = 0; i < 5; i++)
    {
        sampleTex[i] = texture(image, TexCoords + (dir * float(i - 2)) * texel * kernelDistanceMultiplier).rgb;
    }
    vec3 col = vec3(0.0);
    for(int i = 0; i < 5; i++)
        col += sampleTex[i] * kernel[i];
    
    FragColor = vec4(col, 1.0);
}