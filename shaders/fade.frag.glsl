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

     vec3 levels = vec3(floor(stepNo/3));

     if (fadeOut){
          if (stepNo % 3 == 1) levels.r += 1;
          else if (stepNo % 3 == 2) levels.rg += 1;

          FragColor.r = max(FragColor.r -= (levels.r * stepSize), 0);
          FragColor.g = max(FragColor.g -= (levels.g * stepSize), 0);
          FragColor.b = max(FragColor.b -= (levels.b * stepSize), 0);
     }
     else{
          if (stepNo % 3 == 1) levels.b += 1;
          else if (stepNo % 3 == 2) levels.gb += 1;

          vec4 targetColor = texture(targetImage, TexCoords);

          FragColor.r = min(levels.r * stepSize, targetColor.r);
          FragColor.g = min(levels.g * stepSize, targetColor.g);
          FragColor.b = min(levels.b * stepSize, targetColor.b);
     }
}
