#version 330 core
layout (location = 0) out vec4 FragColor;
in vec2 TexCoords;

//TODO: save depth texture before screen shader and then pass here

uniform sampler2D screenTexture;
const float offset = 1.0 / 300.0;

void main()
{
    FragColor = texture(screenTexture, TexCoords);
    //  FragColor = vec4(vec3(1.0 - texture(screenTexture, TexCoords)), 1.0); //TODO applied after vigmette why

    //sharpen kernel

    // float sharpenKernel[9] = float[](
    //     -1, -1, -1,
    //     -1,  9, -1,
    //     -1, -1, -1
    // );
    
    // vec3 sampleTex[9];
    // for(int i = 0; i < 9; i++)
    // {
    //     sampleTex[i] = vec3(texture(screenTexture, TexCoords.st + offsets[i]));
    // };
    // vec3 col = vec3(0.0);
    // for(int i = 0; i < 9; i++)
    // {
    //     col += sampleTex[i] * sharpenKernel[i];
    // }
    
    // FragColor = vec4(col, 1.0);

    // float depth = texture(depthTexture, TexCoords).r;
    // float linearDepth = LinearizeDepth(depth) / far; // normalize to 0-1 for display
    // FragColor = vec4(vec3(linearDepth), 1.0);
}
