#version 330 core
layout (location = 0) in vec3 aPos;
out vec3 vertexColor;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

uniform vec3 objectColor;
uniform vec3 lightColor;
uniform vec3 ambientColor;
uniform float ambientBrightness = 0.25;

struct Light {
    vec3 position;  
	
    float constant;
    float linear;
    float quadratic;
}; 

uniform Light light;

void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    vec3 FragPos = vec3(model * vec4(aPos, 1.0));

    vec3 norm = normalize(mat3(transpose(inverse(model))) * normalize(aPos));
    vec3 lightDir = normalize(light.position - FragPos);  

    vec3 diffuse = max(dot(norm, lightDir), 0.0) * lightColor;

    float distance = length(light.position - FragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    diffuse *= attenuation;

    //TODO fix ambient color. Lower opacity with mix()? to make shadows bluer use blending
    vertexColor = (diffuse + ambientBrightness) * objectColor;
}