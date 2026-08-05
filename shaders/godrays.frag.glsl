#version 330 core
out vec4 fragColor;
uniform sampler2D occlusionTexture;
uniform vec2 screenSpaceLightPos;
in vec2 TexCoords;

uniform float density;
uniform float weight;
uniform float decay;
uniform float exposure;
uniform int numSamples;

void main(){

    vec3 sceneColor = texture2D(occlusionTexture, TexCoords).rgb;

	vec2 deltaTextCoord = vec2( TexCoords - screenSpaceLightPos );
	deltaTextCoord *= (1.0 /  float(numSamples)) * density;
	float illuminationDecay = 1.0;

	vec3 rays = vec3(0.0);
	vec2 textCoo = TexCoords;
	for(int i=0; i < numSamples; i++){
		textCoo -= deltaTextCoord;
		vec3 samp = texture2D(occlusionTexture, textCoo).xyz;
		samp *= illuminationDecay * weight;
		rays += samp;
		illuminationDecay *= decay;
	}

	fragColor = vec4(sceneColor + rays * exposure, 1.0);
}