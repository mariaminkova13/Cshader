#version 330 core
out vec4 FragColor;
in vec2 TexCoords;
uniform sampler2D image;
in int stepNo;
uniform int colorStep;

void main(){
     FragColor = texture(image, TexCoords);

     if (stepNo == 0){
          FragColor.r = max(FragColor.r - colorStep, 0);
     }

     else if (stepNo == 1){
          FragColor.b = max(FragColor.b - colorStep, 0);
     }

     else if (stepNo == 2){
          FragColor.g = max(FragColor.g - colorStep, 0);
     }
}