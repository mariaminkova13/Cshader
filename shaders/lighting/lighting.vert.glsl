#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
out vec3 FragPos;
out vec3 vertexColor;
out vec3 Normal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec2 resolution;

uniform vec3 viewPos;

uniform vec3 ambientColor;
uniform float ambientBrightness;
uniform float jitter;

uniform bool gouraud_specular;
uniform bool gouraud_diffuse;

struct Light {
    vec3 position; 
    vec3 color;
    float constant;
    float linear;
    float quadratic;
}; 

struct Material {
    float specularStrength;
    vec4 specularColor;
    float shininess;
    vec3 objectColor;
};

#define MAX_MATERIALS 8
uniform Material materials[MAX_MATERIALS];
uniform int materialID;

uniform Light light;

vec4 snap_to_position(vec4 base_position)
{
	vec4 snapped_position = base_position;
	snapped_position.xyz = base_position.xyz / base_position.w;
	
	vec2 snap_resolution = floor(vec2(resolution) * (1.0 - jitter));
	snapped_position.x = floor(snap_resolution.x * snapped_position.x) / snap_resolution.x;
	snapped_position.y = floor(snap_resolution.y * snapped_position.y) / snap_resolution.y;
	
	snapped_position.xyz *= base_position.w;
	return snapped_position;
}

void main()
{
    gl_Position = snap_to_position(projection * view * model * vec4(aPos, 1.0));
    vec3 VertPos = vec3(model * vec4(aPos, 1.0));
    FragPos = VertPos;

    vec3 norm = normalize(mat3(transpose(inverse(model))) * aNormal);
    Normal = norm; //if comment this the specular becomes a subsurface scattering thing??

    vec3 lightDir = normalize(light.position - VertPos);  
    vec3 diffuse = max(dot(norm, lightDir), 0.0) * light.color;

    float distance = length(light.position - VertPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    //TODO fix ambient color. Lower opacity with mix()? to make shadows bluer use blending
    if (gouraud_diffuse) {
        diffuse *= attenuation;
        vertexColor = (diffuse + ambientBrightness) * materials[materialID].objectColor;
    }

    if (gouraud_specular){
        vec3 viewDir = normalize(viewPos - VertPos);
        vec3 reflectDir = reflect(-lightDir, norm);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), materials[materialID].shininess);
        vec3 specular = materials[materialID].specularStrength * spec * mix(light.color, materials[materialID].specularColor.rgb, materials[materialID].specularColor.a);
        specular *= attenuation;
        vertexColor.rgb += specular;
    }
}