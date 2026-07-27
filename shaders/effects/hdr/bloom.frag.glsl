#version 330 core
layout (location = 0) out vec4 FragColor;
layout (location = 1) out vec4 BrightColor;
in vec2 TexCoords;
uniform sampler2D screenTexture;

const float offset = 1.0 / 300.0;

//TODO: have pixel shader not downscale but just create blocks, so that bloom can be smooth
//TODO: HDR

void main(){
     FragColor = texture(screenTexture, TexCoords);
     float luminance = (FragColor.r * 0.299) + (FragColor.g * 0.587) + (FragColor.b * 0.114);
    if(luminance > 0.75)
        BrightColor = vec4(FragColor.rgb, 1.0);
    else
        BrightColor = vec4(0.0, 0.0, 0.0, 1.0);
}