#version 330 core
#define ANIMATE_NOISE 0
out vec4 fragColor;

uniform sampler2D image;
uniform sampler2D sceneDepth;
uniform sampler2D shadowMap;  // depth from the light's point of view

const int c_numRayMarchSteps = 8;

const float c_fogDensity = 0.1;
uniform vec3 c_fogColorLit;
uniform vec3 c_fogColorUnlit;

// how far to march when a ray hits nothing (background/sky), so fog still fades
// the horizon in instead of marching out to some arbitrarily huge distance
const float c_maxFogDist = 200.0;

uniform vec2 iResolution;
uniform int iFrame;

// real scene camera, mirrored from the rasterized pass so the raymarch matches what's on screen
uniform vec3 cameraPos;
uniform vec3 cameraFront;
uniform vec3 cameraRight;
uniform vec3 cameraUp;
uniform float camFovY; // vertical FOV, radians
uniform mat4 invViewProj; // inverse(projection * view), reconstructs world position from depth

// real scene light, mirrored from the point light used in lighting.frag.glsl
uniform vec3 lightPos;
uniform mat4 lightSpaceMatrix; // the light's projection * view, for shadow map lookups

float InterleavedGradientNoise(vec2 pixel, int frame)
{
    pixel += (float(frame) * 5.588238f);
    return fract(52.9829189f * fract(0.06711056f*float(pixel.x) + 0.00583715f*float(pixel.y)));
}

// reconstructs the world-space position the rasterizer drew at this pixel
vec3 WorldPosFromDepth(vec2 uv, float depth)
{
    vec4 ndc = vec4(uv * 2.0f - 1.0f, depth * 2.0f - 1.0f, 1.0f);
    vec4 worldPos = invViewProj * ndc;
    return worldPos.xyz / worldPos.w;
}

float bias = 0.0025;

// 1.0 if worldPos is lit by the light, 0.0 if it's in shadow
float ShadowFactor(vec3 worldPos)
{
    vec4 lightClip = lightSpaceMatrix * vec4(worldPos, 1.0f);
    vec3 lightNDC = lightClip.xyz / lightClip.w;
    vec3 shadowUV = lightNDC * 0.5f + 0.5f;

    if (shadowUV.x < 0.0f || shadowUV.x > 1.0f || shadowUV.y < 0.0f || shadowUV.y > 1.0f || shadowUV.z > 1.0f)
        return 1.0f; // outside the shadow map's frustum: assume lit

    float closestDepth = texture(shadowMap, shadowUV.xy).r;
    return (shadowUV.z - bias > closestDepth) ? 0.0f : 1.0f;
}

void main()
{
    // calculate the ray direction for this pixel from the real scene camera,
    // so the raymarched fog lines up with what's already on screen
    vec2 uv = gl_FragCoord.xy / iResolution.xy;
	float aspectRatio = iResolution.x / iResolution.y;
    vec2 ndc = uv * 2.0f - 1.0f;
    float tanHalfFovY = tan(camFovY * 0.5f);
    vec3 rayDir = normalize(cameraFront
        + cameraRight * (ndc.x * tanHalfFovY * aspectRatio)
        + cameraUp    * (ndc.y * tanHalfFovY));

    vec3 sceneColor = texture(image, uv).rgb;
    float depthSample = texture(sceneDepth, uv).r;

    // how far along the ray the real geometry is; capped when the ray hits nothing (sky)
    float rayHitTime = c_maxFogDist;
    if (depthSample < 0.9999f)
    {
        vec3 hitWorldPos = WorldPosFromDepth(uv, depthSample);
        rayHitTime = min(length(hitWorldPos - cameraPos), c_maxFogDist);
    }

    // offset the start of the ray between 0 and 1 ray marching steps, turning banding into noise
    int frame = 0;
    #if ANIMATE_NOISE
    	frame = iFrame % 64;
    #endif
    float startRayOffset = InterleavedGradientNoise(gl_FragCoord.xy, frame);

    // march toward the hit point, sampling the shadow map at each step to find
    // how much of the ray is in direct light
    float fogLitPercent = 0.0f;
    for (int i = 0; i < c_numRayMarchSteps; ++i)
    {
        vec3 testPos = cameraPos + rayDir * rayHitTime * ((float(i)+startRayOffset) / float(c_numRayMarchSteps));
        fogLitPercent = mix(fogLitPercent, ShadowFactor(testPos), 1.0f / float(i+1));
    }

    vec3 fogColor = mix(c_fogColorUnlit, c_fogColorLit, fogLitPercent);
    float absorb = exp(-rayHitTime * c_fogDensity);
    vec3 pixelColor = mix(fogColor, sceneColor, absorb);

    fragColor = vec4(pixelColor, 1.0);
}
