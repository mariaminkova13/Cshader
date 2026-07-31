#version 330 core
out vec4 FragColor;
in vec2 TexCoords;
uniform sampler2D image;

uniform int colorCount;
uniform float ditherStrength;
uniform vec2 screenResolution;

uniform bool purpDitherStyle;
uniform float deditherStrength = 1.0;

const int bayerMatrix_2[4] = int[4](
    0, 2, 3, 1
);

const int bayerMatrix_4_purp[16] = int[16](
    0, 4, 1, 5,
    4, 0, 5, 1,
    3, 7, 2, 6,
    7, 3, 6, 2
);

const int bayerMatrix_4[16] = int[16](
    0, 8, 2, 10,
    12, 4, 14, 6,
    3, 11, 1, 9,
    15, 7, 13, 5
);

const int bayerMatrix_8[64] = int[64](
     0, 32,  8, 40,  2, 34, 10, 42,
    48, 16, 56, 24, 50, 18, 58, 26,
    12, 44,  4, 36, 14, 46,  6, 38,
    60, 28, 52, 20, 62, 30, 54, 22,
     3, 35, 11, 43,  1, 33,  9, 41,
    51, 19, 59, 27, 49, 17, 57, 25,
    15, 47,  7, 39, 13, 45,  5, 37,
    63, 31, 55, 23, 61, 29, 53, 21
);

const int bayerMatrix_16[256] = int[256](
0, 128, 32, 160, 8, 136, 40, 168, 2, 130, 34, 162, 10, 138, 42, 170,
192, 64, 224, 96, 200, 72, 232, 104, 194, 66, 226, 98, 202, 74, 234, 106,
48, 176, 16, 144, 56, 184, 24, 152, 50, 178, 18, 146, 58, 186, 26, 154,
240, 112, 208, 80, 248, 120, 216, 88, 242, 114, 210, 82, 250, 122, 218, 90,
12, 140, 44, 172, 4, 132, 36, 164, 14, 142, 46, 174, 6, 134, 38, 166,
204, 76, 236, 108, 196, 68, 228, 100, 206, 78, 238, 110, 198, 70, 230, 102,
60, 188, 28, 156, 52, 180, 20, 148, 62, 190, 30, 158, 54, 182, 22, 150,
252, 124, 220, 92, 244, 116, 212, 84, 254, 126, 222, 94, 246, 118, 214, 86, 
3, 131, 35, 163, 11, 139, 43, 171, 1, 129, 33, 161, 9, 137, 41, 169,
195, 67, 227, 99, 203, 75, 235, 107, 193, 65, 225, 97, 201, 73, 233, 105,
51, 179, 19, 147, 59, 187, 27, 155, 49, 177, 17, 145, 57, 185, 25, 153,
243, 115, 211, 83, 251, 123, 219, 91, 241, 113, 209, 81, 249, 121, 217, 89,
15, 143, 47, 175, 7, 135, 39, 167, 13, 141, 45, 173, 5, 133, 37, 165,
207, 79, 239, 111, 199, 71, 231, 103, 205, 77, 237, 109, 197, 69, 229, 101,
63, 191, 31, 159, 55, 183, 23, 151, 61, 189, 29, 157, 53, 181, 21, 149,
255, 127, 223, 95, 247, 119, 215, 87, 253, 125, 221, 93, 245, 117, 213, 85
);

uniform int bayerFactor = 2;

int get_bayer_size() {
    if (purpDitherStyle) return 4;
    else return int(pow(2.0, float(bayerFactor)));
}

int get_bayer_value(int bayerSize, int index) {
    if (purpDitherStyle) return bayerMatrix_4_purp[index];
    else if (bayerSize == 2) return bayerMatrix_2[index];
    else if (bayerSize == 4) return bayerMatrix_4[index];
    else if (bayerSize == 8) return bayerMatrix_8[index];
    else if (bayerSize == 16) return bayerMatrix_16[index];
}

float get_bayer_threshold(vec2 screen_pos) {
    int bayerSize = get_bayer_size();
    int x = int(floor(screen_pos.x)) % bayerSize;
    int y = int(floor(screen_pos.y)) % bayerSize;

    int matrixItem = get_bayer_value(bayerSize, y * bayerSize + x);

    if (purpDitherStyle) return matrixItem / ((pow(bayerSize, 2) / 2) - 1);
    else return float(matrixItem) / (pow(float(bayerSize), 2.0) - 1.0);
}

float quantize_channel(float value, float threshold) {
    float max_value = colorCount - 1;
    float dither_amount = (threshold - 0.5) * ditherStrength / max_value;
    float dithered_value = clamp(value + dither_amount, 0.0, 1.0);
    return floor(dithered_value * max_value) / max_value; //round instead of floor?
}

vec3 get_dithered_color_at_uv(sampler2D tex, vec2 uv) {
    vec4 color = texture(tex, uv);

    vec2 screenPos = uv * screenResolution;
    float bayer_threshold = get_bayer_threshold(screenPos);

    vec3 quantized_color;
    quantized_color.r = quantize_channel(color.r, bayer_threshold);
    quantized_color.g = quantize_channel(color.g, bayer_threshold);
    quantized_color.b = quantize_channel(color.b, bayer_threshold);

    return quantized_color;
}

vec3 reconstruct_color_optimized(vec3 center_color, vec3 neighbors[8], float strength) {
    float max_value = float(colorCount - 1);
    vec3 reconstructed = vec3(0.0);

    float level_tolerance = mix(0.5, 2.0, strength);

    for (int channel = 0; channel < 3; channel++) {
        // Extract current channel value
        float center_val = (channel == 0) ? center_color.r :
                          (channel == 1) ? center_color.g : center_color.b;

        float sum = center_val;
        float count = 1.0;

        for (int i = 0; i < 8; i++) {
            float neighbor_val = (channel == 0) ? neighbors[i].r :
                                (channel == 1) ? neighbors[i].g : neighbors[i].b;

            // Calculate quantization levels
            float center_level = floor(center_val * max_value);
            float neighbor_level = floor(neighbor_val * max_value);

            if (abs(center_level - neighbor_level) <= level_tolerance) {
                sum += neighbor_val * strength;
                count += strength;
            }
        }

        float averaged = sum / count;

        if (channel == 0) reconstructed.r = averaged;
        else if (channel == 1) reconstructed.g = averaged;
        else reconstructed.b = averaged;
    }

    return mix(center_color, reconstructed, strength);
}

vec3 get_processed_color_at_uv(sampler2D tex, vec2 uv, vec2 texel_size) {
	
    vec3 dithered_color = get_dithered_color_at_uv(tex, uv);
	
    vec2 neighbor_offsets[8] = vec2[](
        vec2(-1.0, -1.0), vec2(0.0, -1.0), vec2(1.0, -1.0),
        vec2(-1.0,  0.0),                   vec2(1.0,  0.0),
        vec2(-1.0,  1.0), vec2(0.0,  1.0), vec2(1.0,  1.0) 
    );

    vec3 neighbors[8];
    for (int i = 0; i < 8; i++) {
        vec2 neighbor_uv = uv + neighbor_offsets[i] * texel_size;
		
        if (all(greaterThanEqual(neighbor_uv, vec2(0.0))) && all(lessThanEqual(neighbor_uv, vec2(1.0)))) {
            neighbors[i] = get_dithered_color_at_uv(tex, neighbor_uv);
        } else {
            neighbors[i] = dithered_color;
        }
    }
	
    vec3 dedithered_color = reconstruct_color_optimized(dithered_color, neighbors, deditherStrength);
    return clamp(dedithered_color, 0.0, 1.0);
}

void main(){
    vec3 result = get_processed_color_at_uv(image, TexCoords, 1 / screenResolution);
    FragColor = vec4(result, 1.0);
}