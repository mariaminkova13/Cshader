#version 330 core
out vec4 FragColor;
in vec2 TexCoords;
uniform sampler2D image;
uniform int stepMod3;
uniform sampler2D targetImage;
uniform int stepSize;
uniform bool fadeOut;
uniform bool doingFade;

void main(){
     FragColor = texture(image, TexCoords);
     if (!doingFade) return;

     if (fadeOut) {
          if (stepMod3 == 0) FragColor.b = FragColor.b = max(FragColor.b - stepSize, 0);
          else if (stepMod3 == 1) FragColor.g = max(FragColor.g - stepSize, 0);
          else if (stepMod3 == 2) FragColor.r = max(FragColor.r - stepSize, 0);
     }

     else{
          vec4 targetColor = texture(targetImage, TexCoords);
          if (stepMod3 == 0) FragColor.r = FragColor.r = min(FragColor.r + stepSize, targetColor.r);
          else if (stepMod3 == 1) FragColor.g = min(FragColor.g + stepSize, targetColor.g);
          else if (stepMod3 == 2) FragColor.b = min(FragColor.b + stepSize, targetColor.b);
     }
}