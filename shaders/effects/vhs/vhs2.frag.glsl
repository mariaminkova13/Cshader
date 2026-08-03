#version 330 core
out vec4 fragColor;
in vec2 TexCoords;

uniform vec2 nearFar;
uniform sampler2D depthTexture;
uniform sampler2D image;
uniform vec2 screenResolution; 
uniform float vhsBlendDistance;
uniform float vhsMinDistance;

float vhsMaxDistance = vhsBlendDistance + vhsBlendDistance;

#define NTSC 0
#define PAL 1

// Effect params
#define VIDEO_STANDARD PAL

#if VIDEO_STANDARD == NTSC
    const vec2 maxResLuminance = vec2(333.0, 480.0);
    const vec2 maxResChroma = vec2(40.0, 480.0);
#elif VIDEO_STANDARD == PAL
    const vec2 maxResLuminance = vec2(335.0, 576.0);
    const vec2 maxResChroma = vec2(40.0, 240.0);
#endif

float offsetMultiplier;

// End effect params

mat3 rgb2yiq = mat3(0.299, 0.596, 0.211,
                        0.587, -0.274, -0.523,
                        0.114, -0.322, 0.312);

mat3 yiq2rgb = mat3(1, 1, 1,
                        0.956, -0.272, -1.106,
                        0.621, -0.647, 1.703);

float LinearizeDepth(float depth)
{
    float near = nearFar.x;
    float far = nearFar.y;
    float z = depth * 2.0 - 1.0; // back to NDC
    return (2.0 * near * far) / (far + near - z * (far - near));
}

vec4 cubic(float v)
{
    vec4 n = vec4(1.0, 2.0, 3.0, 4.0) - v;
    vec4 s = n * n * n;
    float x = s.x;
    float y = s.y - 4.0 * s.x;
    float z = s.z - 4.0 * s.y + 6.0 * s.x;
    float w = 6.0 - x - y - z;
    return vec4(x, y, z, w) * (1.0/6.0);
}

vec4 textureBicubic(sampler2D sampler, vec2 texCoords)
{

    vec2 texSize = vec2(textureSize(sampler, 0));
    vec2 invTexSize = vec2(1.0) / texSize;

    texCoords = texCoords * texSize - 0.5;

    vec2 fxy = fract(texCoords);
    texCoords -= fxy;

    vec4 xcubic = cubic(fxy.x);
    vec4 ycubic = cubic(fxy.y);

    vec4 c = texCoords.xxyy + vec2 (-0.5, +1.5).xyxy;

    vec4 s = vec4(xcubic.xz + xcubic.yw, ycubic.xz + ycubic.yw);
    vec4 offset = c + (vec4(xcubic.yw, ycubic.yw) * offsetMultiplier) / s;

    offset *= invTexSize.xxyy;

    vec4 sample0 = texture(sampler, offset.xz);
    vec4 sample1 = texture(sampler, offset.yz);
    vec4 sample2 = texture(sampler, offset.xw);
    vec4 sample3 = texture(sampler, offset.yw);

    float sx = s.x / (s.x + s.y);
    float sy = s.z / (s.z + s.w);

    return mix(
       mix(sample3, sample2, sx), mix(sample1, sample0, sx), sy);
}

void main(){
    float sceneDepth = LinearizeDepth(texture(depthTexture, TexCoords).r);
    float depthFactor = clamp((sceneDepth - vhsMinDistance) / max(vhsMaxDistance - vhsMinDistance, 0.001), 0.0, 1.0);

    if (sceneDepth >= vhsMinDistance){
        offsetMultiplier = clamp(pow(depthFactor, 2.0), 0, 1);
        float luminance = textureBicubic(image, TexCoords).x;
        vec2 chroma = textureBicubic(image, TexCoords).yz;
        vec3 result = vec3(luminance, chroma) * yiq2rgb;
        fragColor = vec4(result, 1);
    }

    else {
        vec3 result = texture(image, TexCoords).xyz * yiq2rgb;
        fragColor = vec4(result, 1);
    }
}