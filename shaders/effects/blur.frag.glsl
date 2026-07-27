#version 330 core
out vec4 FragColor;
  //TODO: custom radius?
in vec2 TexCoords;

uniform sampler2D image;
  
uniform bool horizontal;
uniform float gaussWeight[5] = float[] (0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216);
int radius = gaussWeight.length();

void main()
{             
    vec2 tex_offset = 1.0 / textureSize(image, 0); // gets size of single texel
    vec3 result = texture(image, TexCoords).rgb * gaussWeight[0]; // current fragment's contribution
    if(horizontal)
    {
        for(int i = 1; i < radius; ++i)
        {
            result += texture(image, TexCoords + vec2(tex_offset.x * i, 0.0)).rgb * gaussWeight[i];
            result += texture(image, TexCoords - vec2(tex_offset.x * i, 0.0)).rgb * gaussWeight[i];
        }
    }
    else
    {
        for(int i = 1; i < radius; ++i)
        {
            result += texture(image, TexCoords + vec2(0.0, tex_offset.y * i)).rgb * gaussWeight[i];
            result += texture(image, TexCoords - vec2(0.0, tex_offset.y * i)).rgb * gaussWeight[i];
        }
    }
    FragColor = vec4(result, 1.0);
}