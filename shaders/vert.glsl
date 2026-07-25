#version 330 core
layout (location = 0) in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

uniform vec3 objectColor;
uniform vec3 lightColor;
uniform vec3 lightPos;
uniform float ambientBrightness = 0.5;

out vec3 vertexColor;

void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    vec3 FragPos = vec3(model * vec4(aPos, 1.0));

    vec3 norm = normalize(mat3(transpose(inverse(model))) * normalize(aPos));
    vec3 lightDir = normalize(lightPos - FragPos);  

    vec3 diffuse = max(dot(norm, lightDir), 0.0) * lightColor;
    vec3 ambient = ambientBrightness * lightColor;
    vertexColor = (ambient + diffuse) * objectColor;
}