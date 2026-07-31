#version 330 core
out vec4 FragColor;
in vec2 TexCoords;
uniform sampler2D image;

// uniform float bitDepth;
// float colorCount = pow(2, bitDepth);
uniform int colorCount;
uniform float ditherStrength;
uniform vec2 screenResolution;

const mat4 bayerMatrix_4 = mat4(
    vec4( 0.0,  4.0,  1.0,  5.0),
    vec4( 4.0,  0.0,  5.0,  1.0),
    vec4( 3.0,  7.0,  2.0,  6.0),
    vec4( 7.0,  3.0,  6.0,  2.0)
);

float get_bayer_threshold(vec2 screen_pos) {
    int x = int(floor(screen_pos.x)) % 4;
    int y = int(floor(screen_pos.y)) % 4;

    return bayerMatrix_4[y][x] / 7.0;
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

void main(){
     vec3 result = get_dithered_color_at_uv(image, TexCoords);

     FragColor = vec4(result, 1.0);
}