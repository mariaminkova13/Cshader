#pragma once

#include <shaderclass.h>

// config
int bloomBlurIterations = 10; // TODO affects performance so much
float sceneExposureMultiplier = 1.0;
unsigned int adjSpeed = 1.0;
glm::vec2 sceneExposureRange(0.2, 1.5);
float sceneExposure = 1.1;
float ambientBrightness = 0.2;
glm::vec3 fogColor(0.5f, 0.5f, 0.6f);
float fogDistance = 20.0;
float outlineWidthPixels = 1.5f;
int colorCount = 25;
float ditherStrength = 0.75;

const float sensitivity = 0.1f;

float pixelScale = 3;
bool sharpUpscaleEnabled = false;

float vigExtent = 0.2;
float vigIntensity = 10.0;

Shader *lightingShader = nullptr;

void setupMaterials(){
     lightingShader->setFloat("waxyThing.shininess", 2.0);
     lightingShader->setVec3("waxyThing.objectColor", 0.3f, 0.3f, 0.3f);
     lightingShader->setVec4("waxyThing.specularColor", 1.0, 1.0, 0.0, 0.5);
}