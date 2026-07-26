#version 330 core
layout (location = 0) out vec4 FragColor;
layout (location = 1) out vec4 BrightOnlyBuffer;
in vec2 TexCoords;

//TODO: save depth texture before screen shader and then pass here

uniform sampler2D screenTexture;
uniform sampler2D depthTexture;
const float offset = 1.0 / 300.0;

uniform vec2 nearFar;
float near = nearFar.x;
float far = nearFar.y;

float LinearizeDepth(float depth)
{
    float z = depth * 2.0 - 1.0; // back to NDC
    return (2.0 * near * far) / (far + near - z * (far - near));
}

void main()
{
    FragColor = texture(screenTexture, TexCoords);
    //  FragColor = vec4(vec3(1.0 - texture(screenTexture, TexCoords)), 1.0); //TODO applied after vigmette why

    //sharpen kernel
    vec2 offsets[9] = vec2[](
        vec2(-offset,  offset), // top-left
        vec2( 0.0f,    offset), // top-center
        vec2( offset,  offset), // top-right
        vec2(-offset,  0.0f),   // center-left
        vec2( 0.0f,    0.0f),   // center-center
        vec2( offset,  0.0f),   // center-right
        vec2(-offset, -offset), // bottom-left
        vec2( 0.0f,   -offset), // bottom-center
        vec2( offset, -offset)  // bottom-right    
    );

    float kernel[9] = float[](
        -1, -1, -1,
        -1,  9, -1,
        -1, -1, -1
    );
    
    vec3 sampleTex[9];
    for(int i = 0; i < 9; i++)
    {
        sampleTex[i] = vec3(texture(screenTexture, TexCoords.st + offsets[i]));
    };
    vec3 col = vec3(0.0);
    for(int i = 0; i < 9; i++)
    {
        col += sampleTex[i] * kernel[i];
    }
    
    FragColor = vec4(col, 1.0);

    // float depth = texture(depthTexture, TexCoords).r;
    // float linearDepth = LinearizeDepth(depth) / far; // normalize to 0-1 for display
    // FragColor = vec4(vec3(linearDepth), 1.0);

    //bloom
    float luminance = (FragColor.r * 0.299) + (FragColor.g * 0.587) + (FragColor.b * 0.114);
    //blur it
    float blurKernel[9] = float[](
    1.0 / 16, 2.0 / 16, 1.0 / 16,
    2.0 / 16, 4.0 / 16, 2.0 / 16,
    1.0 / 16, 2.0 / 16, 1.0 / 16  
);
}
