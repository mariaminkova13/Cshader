//if luminance above certain value, add to buffer to use for bloom

#version 330 core

#define PI 3.141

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

uniform bool gouraud_specular;
uniform bool gouraud_diffuse;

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

#define MAX_MATERIALS 8
uniform Material materials[MAX_MATERIALS];
uniform int materialID;
uniform int objectID;

uniform Light light;

float RadianToFloat(float r){
  return (1+r)/2;
};

struct SRayHitInfo
{
    float dist;
    vec3 normal;
    vec3 diffuse;
};

float ShadowTerm;

// bool RayVsSphere(in vec3 rayPos, in vec3 rayDir, inout SRayHitInfo info, in vec4 spherePos)
// {
// 	//get the vector from the center of this sphere to where the ray begins.
// 	vec3 m = rayPos - sphere.xyz;

//     //get the dot product of the above vector and the ray's vector
// 	float b = dot(m, rayDir);

// 	float c = dot(m, m) - sphere.w * sphere.w;

// 	//exit if r's origin outside s (c > 0) and r pointing away from s (b > 0)
// 	if(c > 0.0 && b > 0.0) return false;

// 	//calculate discriminant
// 	float discr = b * b - c;

// 	//a negative discriminant corresponds to ray missing sphere
// 	if(discr < 0.0) return false;
    
// 	//ray now found to intersect sphere, compute smallest t value of intersection
//     bool fromInside = false;
// 	float dist = -b - sqrt(discr);
//     if (dist < 0.0f)
//     {
//         fromInside = true;
//         dist = -b + sqrt(discr);
//     }
    
// 	if (dist > 0.0f && dist < info.dist)
//     {
//         info.dist = dist;        
//         info.normal = normalize((rayPos+rayDir*dist) - sphere.xyz) * (fromInside ? -1.0f : 1.0f);    
//         return true;
//     }
    
//     return false;
// }

// vec3 GetColorForRay()
// {
//     // trace primary ray
// 	SRayHitInfo hitInfo = RayVsScene(rayPos, rayDir);
    
//     // set the hitDistance out parameter
//     hitDistance = hitInfo.dist;
    
//     if (hitInfo.dist == c_rayMaxDist)
//         return texture(iChannel0, rayDir).rgb;
    
//     // trace shadow ray
//     vec3 hitPos = rayPos + rayDir * hitInfo.dist;
//     hitPos += hitInfo.normal * c_hitNormalNudge;
//     SRayHitInfo shadowHitInfo = RayVsScene(hitPos, c_lightDir);
//     shadowTerm = (shadowHitInfo.dist == c_rayMaxDist) ? 1.0f : 0.0f;
// }

void main()
{
    FragColor = vec4(vertexColor, 1.0);

    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(light.position - FragPos);

    float distance = length(light.position - FragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    vec3 faceNormal = normalize(cross(dFdx(FragPos), dFdy(FragPos)));
    NormalColor = vec4(faceNormal, 1.0);

    if (!gouraud_diffuse) {
        vec3 diffuse = max(dot(norm, lightDir), 0.0) * light.color;
        diffuse *= attenuation;
        FragColor = vec4((diffuse + ambientBrightness) * materials[materialID].objectColor, 1.0);
    }

    //specular
    if (!gouraud_specular){
        vec3 viewDir = normalize(viewPos - FragPos);
        vec3 reflectDir = reflect(-lightDir, norm);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), materials[materialID].shininess);
        vec3 specular = materials[materialID].specularStrength * spec * mix(light.color, materials[materialID].specularColor.rgb, materials[materialID].specularColor.a);
        specular *= attenuation;
        FragColor.rgb += specular;
    }

    // FragColor *= shadowTerm;

    // float sheen = pow(1 - cos(direction), 5); //sheen for very grazing angles. make this vary by material
    //https://www.youtube.com/watch?v=KkOkx0FiHDA 26:46
    //TODO anisotropic specular
    // float sheen = 0.0;
    // FragColor.rgb = FragColor.rgb + sheen;

    // float fresnel = pow(clamp(1. - dot(norm, -lightDir), 0., 1.), 5.);
    // float fresnelFactor = RadianToFloat(dot(-lightDir, viewDir));
    // FragColor.rgb = FragColor.rgb + ((fresnel) * light.color);

    //fog
    float fogFactor = clamp(LinearizeDepth(gl_FragCoord.z) / fogDistance, 0.0, maxFog);
    FragColor.rgb = mix(FragColor.rgb, fogColorAdjusted, fogFactor);
}