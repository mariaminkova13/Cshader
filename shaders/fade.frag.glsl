#version 330 core
out vec4 FragColor;
in vec2 TexCoords;
uniform sampler2D image;
uniform int stepNo;
uniform sampler2D targetImage;
uniform float stepSize;
uniform bool fadeOut;
uniform bool doingFade;
uniform int fadeMode;

uint MaxIndex(vec3 vec){
     // priority: r > g > b
     bool GgtR = vec.g > vec.r;
     bool BgtG = vec.b > vec.g;

     if (GgtR && BgtG) return 2u;
     if (GgtR && !BgtG) return 1u;
     if (!GgtR && BgtG){
          bool BgtR = vec.b > vec.r;
          if (BgtR) return 2u;
          else return 0u;
     }
     if (!GgtR && !BgtG) return 0u;
}

uint MinIndex(vec3 vec){
     // b > g > r priority
     bool GltR = vec.g <= vec.r;
     bool BltG = vec.b <= vec.g;

     if (GltR && BltG) return 2u;
     if (GltR && !BltG) return 1u;
     if (!GltR && BltG){
          bool BltR = vec.b <= vec.r;
          if (BltR) return 2u;
          else return 0u;
     }
     if (!GltR && !BltG) return 0u;
}

void priorityFade(){
     vec3 diff;

     if (fadeOut){
          diff = FragColor.rgb;
          for (int stepsLeft = stepNo; stepsLeft > 0; stepsLeft--){
               uint maxim = MaxIndex(diff);
               if (maxim == 0u) diff.r -= stepSize;
               else if (maxim == 1u) diff.g -= stepSize;
               else diff.b -= stepSize;
          }
          FragColor.rgb = diff;
     }

     else {
          diff = texture(targetImage, TexCoords).rgb;
          for (int stepsLeft = stepNo; stepsLeft > 0; stepsLeft--){
               uint maxim = MaxIndex(diff);
               if (maxim == 0u) diff.r = max(diff.r - stepSize, 0);
               else if (maxim == 1u) diff.g = max(diff.g - stepSize, 0);
               else diff.b = max(diff.b - stepSize, 0);
          }
          FragColor.rgb = abs(texture(targetImage, TexCoords).rgb - diff);
     }
}

void cyclicFade(){
     vec3 levels = vec3(floor(stepNo/3));

     if (fadeOut){
          if (stepNo % 3 == 1) levels.r += 1;
          else if (stepNo % 3 == 2) levels.rg += 1;

          FragColor.r = max(FragColor.r - (levels.r * stepSize), 0);
          FragColor.g = max(FragColor.g - (levels.g * stepSize), 0);
          FragColor.b = max(FragColor.b - (levels.b * stepSize), 0);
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

void main(){
     FragColor = texture(image, TexCoords);
     if (!doingFade) return;

     if (fadeMode == 0) priorityFade();
     else cyclicFade();
}