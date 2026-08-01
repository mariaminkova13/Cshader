//if luminance above certain value, add to buffer to use for bloom

#version 460
layout (location = 0) out vec4 FragColor;
layout (location = 1) out vec4 NormalColor;
in vec3 FragPos;
in vec3 Normal;
in vec3 vertexColor;

uniform vec3 viewPos;

uniform vec3 fogColor;
uniform float ambientBrightness;
uniform vec2 nearFar;
float near = nearFar.x;
float far = nearFar.y;
uniform float fogDistance;
uniform float maxFog;

vec3 fogColorAdjusted = fogColor * min(ambientBrightness * 4.5, 1.1);

float LinearizeDepth(float depth)
{
    float z = depth * 2.0 - 1.0; // back to NDC
    return (2.0 * near * far) / (far + near - z * (far - near));
}

struct Material {
    float specularStrength;
    vec4 specularColor;
    float shininess;
    vec3 objectColor;
}; 

struct Light {
    vec3 position; 
    vec3 color;
    float constant;
    float linear;
    float quadratic;
}; 

uniform Material waxyThing;
uniform Light light;

void main()
{
    FragColor = vec4(vertexColor, 1.0);

    // flat, per-triangle normal from screen-space derivatives of world position --
    // discontinuous exactly at face boundaries, unlike the smooth vertex normal
    // below, so the normal-edge outline pass gets real edges to detect instead of
    // the continuous gradient a rounded/smoothed normal would produce
    vec3 faceNormal = normalize(cross(dFdx(FragPos), dFdy(FragPos)));
    NormalColor = vec4(faceNormal, 1.0);

    //specular
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(light.position - FragPos);
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), waxyThing.shininess);
    vec3 specular = waxyThing.specularStrength * spec * mix(light.color, waxyThing.specularColor.rgb, waxyThing.specularColor.a);

    float distance = length(light.position - FragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));
    specular *= attenuation;

    FragColor.rgb += specular;
    // float sheen = pow(1 - cos(direction), 5); //sheen for very grazing angles. make this vary by material
    //https://www.youtube.com/watch?v=KkOkx0FiHDA 26:46
    //TODO anisotropic specular
    // float sheen = 0.0;
    // FragColor.rgb = FragColor.rgb + sheen;

    //fog
    float fogFactor = clamp(LinearizeDepth(gl_FragCoord.z) / fogDistance, 0.0, maxFog);
    FragColor.rgb = mix(FragColor.rgb, fogColorAdjusted, fogFactor);
}