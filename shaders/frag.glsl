// #version 330 core
// out vec4 FragColor;  
// in vec3 ourColor;

// uniform sampler2D texture1;
// uniform sampler2D texture2;
// in vec2 TexCoord;
  
// void main()
// {
//     float luminance = (ourColor.x * 0.299) + (ourColor.y * 0.587) + (ourColor.z * 0.114);
//     float luminanceSimple = (ourColor.x + ourColor.y + ourColor.z) / 3.0;

//     FragColor = vec4(luminance, luminance, luminance, 1.0);
//     FragColor = vec4(luminanceSimple, luminanceSimple, luminanceSimple, 1.0);
//      vec4 blendedTextures = mix(texture(texture1, TexCoord), texture(texture2, TexCoord), 0.2);
//     FragColor = mix(blendedTextures, vec4(ourColor, 1.0), 0.2);
// };

//if luminance above certain value, add to buffer to use for bloom

#version 330 core
layout (location = 0) out vec4 FragColor;
// layout (location = 1) out vec4 BrightOnlyBuffer;

in vec3 vertexColor;
uniform float gamma = 1.5;
uniform vec3 fogColor;

uniform vec2 nearFar;
float near = nearFar.x;
float far = nearFar.y;

uniform float fogDistance = 20.0; // world-space distance at which fog reaches fully opaque; raise to slow the fade

float LinearizeDepth(float depth)
{
    float z = depth * 2.0 - 1.0; // back to NDC
    return (2.0 * near * far) / (far + near - z * (far - near));
}

void main()
{
    FragColor = vec4(vertexColor, 1.0);
    FragColor.rgb = pow(FragColor.rgb, vec3(1.0/gamma)); //gamma correction

    //fog
    float depth = LinearizeDepth(gl_FragCoord.z);
    float fogFactor = clamp(depth / fogDistance, 0.0, 1.0);
    FragColor.rgb = mix(FragColor.rgb, fogColor, fogFactor);

    float luminance = (FragColor.r * 0.299) + (FragColor.g * 0.587) + (FragColor.b * 0.114);
}