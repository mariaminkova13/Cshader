#version 330 core
out vec4 FragColor;
in vec2 TexCoords;
uniform sampler2D image;
in int stepNo;
uniform sampler2D targetImage;
uniform int colorStep;

void main(){
     FragColor = texture(image, TexCoords);
     vec4 targetColor = texture(targetImage, TexCoords);

     if (stepNo == 0){
          FragColor.r = min(FragColor.r + colorStep, targetColor.r);
     }

     else if (stepNo == 1){
          FragColor.b = min(FragColor.b + colorStep, targetColor.b);
     }

     else if (stepNo == 2){
          FragColor.g = min(FragColor.g + colorStep, targetColor.g);
     }
}