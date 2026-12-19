#version 330 core
out vec4 FragColor;
in vec2 TexCoords;
uniform sampler2D image;
in int stepNo;
in vec3 targetColor
uniform int colorStep

void main(){
     FragColor = vec4(texture(image, TexCoords.x, TexCoords.y), 1);

     if (stepNo == 0){
          FragColor.r += min(colorStep * red, targetColor.r);
     }

     else if (stepNo == 1){
          FragColor.b += min(colorStep * blue, targetColor.b);
     }

     else if (stepNo == 2){
          FragColor.g += min(colorStep * green, targetColor.g);
     }
}