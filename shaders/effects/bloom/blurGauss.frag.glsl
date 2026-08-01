#version 330 core
out vec4 FragColor;
  //TODO: custom radius?
in vec2 TexCoords;

uniform sampler2D image;

uniform bool horizontal;

// normalized discrete Gaussian, sigma = 4.0, truncated at 2 sigma (9 taps),
// pre-paired into single bilinear-filtered fetches: each pair of adjacent taps
// is replaced by one texture() call sampled at the weighted midpoint between
// them, since GL_LINEAR filtering already blends the two texels in hardware —
// same result as 17 discrete samples per direction, for only 9 texture fetches
const float centerWeight = 0.103154;
const int pairCount = 4;
const float pairOffset[4] = float[](1.476624, 3.445563, 5.414987, 7.384866);
const float pairWeight[4] = float[](0.191004, 0.140421, 0.080714, 0.036268);

void main()
{             
    vec2 tex_offset = 1.0 / textureSize(image, 0); // gets size of single texel
    vec3 result = texture(image, TexCoords).rgb * centerWeight; // current fragment's contribution

    vec2 dir = horizontal ? vec2(1.0, 0.0) : vec2(0.0, 1.0);
    for (int i = 0; i < pairCount; ++i)
        {
        vec2 sampleOffset = dir * tex_offset * pairOffset[i];
        result += texture(image, TexCoords + sampleOffset).rgb * pairWeight[i];
        result += texture(image, TexCoords - sampleOffset).rgb * pairWeight[i];
        }

    FragColor = vec4(result, 1.0);
}