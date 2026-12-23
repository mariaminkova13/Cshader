#version 330 core
out vec4 FragColor;
in vec2 TexCoords;
uniform sampler2D image;
uniform int stepNo;
uniform sampler2D targetImage;
uniform float stepSize;
uniform bool fadeOut;
uniform bool doingFade;

void main(){
     FragColor = texture(image, TexCoords);
     if (!doingFade) return;

     vec3 levels = vec3(stepNo / 3, (stepNo + 1) / 3, (stepNo + 2) / 3) * stepSize;

     if (fadeOut) {
          FragColor.rgb = max(FragColor.rgb - levels, 0.0);
     }
     else {
          FragColor.rgb = min(levels, texture(targetImage, TexCoords).rgb);
     }
}
