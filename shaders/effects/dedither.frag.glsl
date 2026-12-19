#version 330 core

out vec4 FragColor;
in vec2 TexCoords;
uniform sampler2D image;
uniform float deditherStrength;
uniform int colorCount;
uniform vec2 screenResolution;
vec3 color = texture(image, TexCoords).rgb;
vec2 texel_size = 1 / screenResolution;

vec2 neighbor_offsets[8] = vec2[](
        vec2(-1.0, -1.0), vec2(0.0, -1.0), vec2(1.0, -1.0),
        vec2(-1.0,  0.0),                   vec2(1.0,  0.0),
        vec2(-1.0,  1.0), vec2(0.0,  1.0), vec2(1.0,  1.0) 
);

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

void main(){
     vec3 neighbors[8];
     for (int i = 0; i < 8; i++) {
        vec2 neighbor_uv = TexCoords + neighbor_offsets[i] * texel_size;
		
        if (all(greaterThanEqual(neighbor_uv, vec2(0.0))) && all(lessThanEqual(neighbor_uv, vec2(1.0)))) {
            neighbors[i] = texture(image, neighbor_uv).rgb;
        } else {
            neighbors[i] = color;
        };
     };

     vec3 deditheredColor = reconstruct_color_optimized(texture(image, TexCoords).rgb, neighbors, deditherStrength);
     FragColor = vec4(clamp(deditheredColor, 0.0, 1.0), 1.0);
}