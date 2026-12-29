#pragma once
#include <glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include <shaderclass.h>

Shader *outlineShader = nullptr;
Shader *normalEdgeShader = nullptr;
Shader *ditherShader = nullptr;
Shader *deditherShader = nullptr;
Shader *vignetteShader = nullptr;
Shader *lightCubeShader = nullptr;
Shader *blurShader = nullptr;
Shader *vhsShader1 = nullptr;
Shader *vhsShader2 = nullptr;
// Shader *raymarchShader = nullptr;
Shader *paniniShader = nullptr;
// Shader *shadowDepthShader = nullptr;
Shader *depthEdgeShader = nullptr;
Shader *lightingShader = nullptr;

unsigned int quadVAO;

GLint upscaleFilter;

float colorStepSize;
float msPerStep;

    void
    RenderQuad()
{
     glBindVertexArray(quadVAO);
     glDrawArrays(GL_TRIANGLES, 0, 6);
}