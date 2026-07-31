#version 330 core
out vec4 FragColor;
in vec2 TexCoords;

uniform float vigExtent;
uniform float vigOpacity;
uniform float vigIntensity; //TODO reverse direction


void main()
{
    vec2 uv = TexCoords;

    uv *= 1.0 - uv.yx; //vec2(1.0)- uv.yx; -> 1.-u.yx; Thanks FabriceNeyret !
    float vig = uv.x * uv.y * vigIntensity; // multiply with sth for intensity
    vig = pow(vig, vigExtent); // change pow for modifying the extend of the vignette
    FragColor = vec4(vec3(vig), 1.0);
}
