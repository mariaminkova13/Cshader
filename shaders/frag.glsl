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
out vec4 FragColor;

uniform vec3 objectColor;
uniform vec3 lightColor;
uniform float ambientStrength = 0.8;

void main()
{
    vec3 ambient = ambientStrength * lightColor;
    FragColor = vec4(ambient * objectColor, 1.0);

}