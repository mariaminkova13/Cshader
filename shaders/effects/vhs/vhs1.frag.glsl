#version 330 core
out vec4 fragColor;
in vec2 TexCoords;

uniform sampler2D image;
uniform sampler2D depthTexture;
uniform vec2 screenResolution;
uniform vec2 nearFar;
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

const vec2 blurAmount = vec2(0.0);

mat3 rgb2yiq = mat3(0.299, 0.596, 0.211,
                        0.587, -0.274, -0.523,
                        0.114, -0.322, 0.312);

mat3 yiq2rgb = mat3(1, 1, 1,
                        0.956, -0.272, -1.106,
                        0.621, -0.647, 1.703);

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
    vec4 offset = c + vec4 (xcubic.yw, ycubic.yw) / s;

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

float LinearizeDepth(float depth)
{
    float near = nearFar.x;
    float far = nearFar.y;
    float z = depth * 2.0 - 1.0; // back to NDC
    return (2.0 * near * far) / (far + near - z * (far - near));
}

// Downsample buffer A and convert to YIQ color space


vec3 downsampleVideo(vec2 uv, vec2 pixelSize, ivec2 samples)
{
    //return texture(VIDEO_TEXTURE, uv).rgb * rgb2yiq;

    vec2 uvStart = uv - pixelSize / 2.0;
    vec2 uvEnd = uv + pixelSize;
    
    vec3 centerColor = texture(image, uv).rgb;

    vec3 result = vec3(0.0, 0.0, 0.0);
    for (int i_u = 0; i_u < samples.x; i_u++)
    {
        float u = mix(uvStart.x, uvEnd.x, float(i_u) / float(samples.x));

        for (int i_v = 0; i_v < samples.y; i_v++)
        {
            float v = mix(uvStart.y, uvEnd.y, float(i_v) / float(samples.y));

            vec2 sampleUV = vec2(u, v);
            float tapDepth = LinearizeDepth(texture(depthTexture, sampleUV).r);
            result += (tapDepth < vhsMinDistance) ? centerColor : texture(image, sampleUV).rgb;
        }
    }

    return (result / float(samples.x * samples.y)) * rgb2yiq;
}

vec3 downsampleVideo(vec2 TexCoords, vec2 downsampledRes)
{
    vec2 uv = TexCoords;
    vec2 pixelSize = 1.0 / downsampledRes;
    ivec2 samples = ivec2(8, 3);

    pixelSize *= 1.0 + blurAmount; // Slight box blur to avoid aliasing

    return downsampleVideo(uv, pixelSize, samples);
}

vec2 rotate(vec2 v, float a)
{
	float s = sin(a);
	float c = cos(a);
	mat2 m = mat2(c, -s, s, c);
	return m * v;
}

void main()
{
    // depthFactor is 0 up to vhsMinDistance, ramps between
    // vhsMinDistance and vhsMaxDistance, and is 1 past vhsMaxDistance
    float sceneDepth = LinearizeDepth(texture(depthTexture, TexCoords).r);
    float depthFactor = clamp((sceneDepth - vhsMinDistance) / max(vhsMaxDistance - vhsMinDistance, 0.001), 0.0, 1.0);

    if (sceneDepth >= vhsMinDistance){
        vec2 resLuminance = mix(vec2(screenResolution), min(maxResLuminance, vec2(screenResolution)), depthFactor);
        vec2 resChroma = mix(vec2(screenResolution), min(maxResChroma, vec2(screenResolution)), depthFactor);

        float luminance = downsampleVideo(TexCoords, resLuminance).r;
        vec2 chroma = downsampleVideo(TexCoords, resChroma).gb;

        fragColor = vec4(luminance, chroma, 1);
    }

    else {
        fragColor = vec4(texture(image, TexCoords).rgb * rgb2yiq, 1);
    }
}