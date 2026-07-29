#pragma once

// config
unsigned int bloomBlurIterations = 10; // TODO affects performance so much
float sceneExposureMultiplier = 1.0;
unsigned int adjSpeed = 1.0;
glm::vec2 sceneExposureRange(0.2, 1.5);
float sceneExposure = 1.1;
float ambientBrightness = 0.2;
glm::vec3 fogColor(0.5f, 0.5f, 0.6f);
float fogDistance = 20.0;
float outlineWidthPixels = 1.5f;

const float sensitivity = 0.1f;

float pixelScale = 2.5;
bool sharpUpscaleEnabled = false;