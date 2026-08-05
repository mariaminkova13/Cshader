#version 330 core
layout (location = 0) out vec4 FragColor;
layout (location = 1) out vec4 BrightColor;
in vec2 TexCoords;
uniform sampler2D screenTexture;

const float offset = 1.0 / 300.0;
float minLum = 0.6;

void main(){
     FragColor = texture(screenTexture, TexCoords);
     float luminance = (FragColor.r * 0.299) + (FragColor.g * 0.587) + (FragColor.b * 0.114);
    if(luminance > minLum) //TODO whole screen is darkened why
        BrightColor = vec4(FragColor.rgb, 1.0);
    else
        BrightColor = vec4(0.0, 0.0, 0.0, 1.0);
}