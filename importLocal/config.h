#pragma once

#include <shaderclass.h>

// config
int bloomBlurIterations = 10;
int kernelDistanceMultiplier = 3;

float sceneExposureMultiplier = 1.0;
unsigned int adjSpeed = 1.0;
glm::vec2 sceneExposureRange(0.2, 1.5);
float sceneExposure = 1.1;
float ambientBrightness = 0.15;
glm::vec3 fogColor(0.5f, 0.5f, 0.6f);
float fogDistance = 20.0;
float outlineWidthPixels = 1.0f;
float normalEdgeThreshold = 0.25f;
float depthEdgeThreshold = 0.25f;
int colorCount = 16;
float ditherStrength = 1.0;
float deditherStrength = 0.5;
float jitter = 0.25;

float paniniStrength = 0.7;
float paniniFill = 1.0;
float fov = 150;
float panini_s = 0;

bool worldOutline = true;

const float sensitivity = 0.1f;
float maxFog = 0.75;

bool jpeg = true;

float vhsMinDistance = 30.0;
float vhsBlendDistance = 20.0;

float innerOutlineMultiplier = 0.25;

float pixelScale = 2;
bool sharpUpscaleEnabled = true;
bool doVHS = false;

float vigExtent = 0.2;
float vigIntensity = 10.0;

int bayerFactor = 4;
bool purpDitherStyle = false;

bool gouraudSpecular = false;
bool gouraudDiffuse = true;

Shader *lightingShader = nullptr;

void setupMaterials(){
     lightingShader->setFloat("waxyThing.shininess", 2.0);
     lightingShader->setFloat("waxyThing.specularStrength", 0.3);
     lightingShader->setVec3("waxyThing.objectColor", 0.3f, 0.3f, 0.3f);
     lightingShader->setVec4("waxyThing.specularColor", 1.0, 1.0, 0.0, 0.5);
}

int fadeDuration = 10000;

int fadeMode = 1;