#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
out vec3 FragPos;
out vec3 vertexColor;
out vec3 Normal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

uniform vec3 ambientColor;
uniform float ambientBrightness;

struct Light {
    vec3 position; 
    vec3 color; 
	
    float constant;
    float linear;
    float quadratic;
}; 

struct Material {
    vec4 specularColor;
    float shininess;
    vec3 objectColor;
};

uniform Material waxyThing;
uniform Light light;

void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    vec3 VertPos = vec3(model * vec4(aPos, 1.0));
    FragPos = VertPos;

    vec3 norm = normalize(mat3(transpose(inverse(model))) * aNormal);
    Normal = norm;
    vec3 lightDir = normalize(light.position - VertPos);  

    vec3 diffuse = max(dot(norm, lightDir), 0.0) * light.color;

    float distance = length(light.position - VertPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    diffuse *= attenuation;

    //TODO fix ambient color. Lower opacity with mix()? to make shadows bluer use blending
    vertexColor = (diffuse + ambientBrightness) * waxyThing.objectColor;
}