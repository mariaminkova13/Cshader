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

     int stepMod3 = stepNo % 3;
     FragColor.rgb = vec3(stepSize * floor(stepNo / 3));

     if (fadeOut) {
          if (stepMod3 == 1) FragColor.g = max(FragColor.g - stepSize, 0);
          else if (stepMod3 == 2) FragColor.r = max(FragColor.r - stepSize, 0);
     }

     else{
          vec4 targetColor = texture(targetImage, TexCoords);
          if (stepMod3 == 0) FragColor.r = FragColor.r = min(FragColor.r + stepSize, targetColor.r);
          if (stepMod3 == 1) FragColor.g = min(FragColor.g + stepSize, targetColor.g);
          else if (stepMod3 == 2) FragColor.b = min(FragColor.b + stepSize, targetColor.b);
     }
}