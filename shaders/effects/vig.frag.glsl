#version 330 core
out vec4 FragColor;
in vec2 TexCoords;

// uniform float vigExtent = 0.25;
// uniform float vigOpacity = 0.2;
// uniform float vigIntensity = 16.0;

uniform float vigExtent = 0.2;
uniform float vigOpacity = 0.01;
uniform float vigIntensity = 10.0;


void main()
{
    vec2 uv = TexCoords;

    uv *= 1.0 - uv.yx; //vec2(1.0)- uv.yx; -> 1.-u.yx; Thanks FabriceNeyret !
    float vig = uv.x * uv.y * vigIntensity; // multiply with sth for intensity
    vig = pow(vig, vigExtent); // change pow for modifying the extend of the vignette
    FragColor = vec4(vec3(vig), 1.0);
}
