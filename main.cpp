#include <iostream>
#include <fstream>
#include <cstdio>

#include <glad.h>
#include <GLFW/glfw3.h>

#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cstdlib>
#include <ctime>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

unsigned int SCR_WIDTH, SCR_HEIGHT, lowResWidth, lowResHeight;
int unsigned pixelFBO, pixelColorTexture, pixelDepthTexture, ditherFBO, deditherFBO, deditheredTexture, ditheredTexture, stencilTexture;

unsigned int paniniFBO, paniniColorTexture, paniniDepthTexture;
unsigned int pingpongFBO[2], pingpongBuffer[2], bloomFBO, colorBuffers[2], bloomTexture, vhs1Texture, vhs1FBO, vhsSceneFBO;
unsigned int normalTexture;
// unsigned int raymarchFBO, raymarchColorTexture;
// unsigned int shadowFBO, shadowDepthTexture;
// const unsigned int SHADOW_WIDTH = 2048, SHADOW_HEIGHT = 2048;

#include <camera.h>
Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));
float lastX, lastY, yaw, pitch, currentFrame;
float deltaTime = 0.0f; // Time between current frame and last frame
float lastFrame = 0.0f; // Time of last frame

#include <windowStuff.h>
#include <shaderclass.h>
#include <shapes.h>
#include <config.h>
#include <fade.h>
#include <defs.h>
#include <materials.h>
//#include <textures.h>
// #include <models.h> todo wtf how to do this?

glm::vec3 lightPos(1.2f, 1.0f, 2.0f);

void makeTexture(const char *path)
{
     int width, height, nrChannels;
     unsigned char *data = stbi_load(path, &width, &height, &nrChannels, 0);
     if (data)
     {
          glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
          glGenerateMipmap(GL_TEXTURE_2D);
     }
     else
     {
          std::cout << "Failed to load texture" << std::endl;
     }
     stbi_image_free(data);
}

//TODO prevent overdraw with z-prepass or deferred rendering
//TODO ssao
//TODO IGN low step count raymarching (volumetric lighting)


int main()
{
     srand(time(0));

     initGlfw();
     initImGui();

     #ifdef _WIN32
          setWindowRounding();
          setIcon();
     #endif

     playRandomSong();
    //makeTextures();

     glEnable(GL_DEPTH_TEST);

     if (worldOutline){
          glEnable(GL_STENCIL_TEST);
     }

     lightingShader = new Shader("lighting/lighting.vert.glsl", "lighting/lighting.frag.glsl");
     lightCubeShader = new Shader("lightSource/lightSource.vert.glsl", "lightSource/lightSource.frag.glsl");
     Shader bloomShader("screen.vert.glsl", "effects/bloom/bloom.frag.glsl");
     blurShader = new Shader("screen.vert.glsl", "effects/bloom/blurBox.frag.glsl");
     Shader bloomBlendShader("screen.vert.glsl", "effects/bloom/bloomBlend.frag.glsl");
     vignetteShader = new Shader("screen.vert.glsl", "effects/vig.frag.glsl");
     ditherShader = new Shader("screen.vert.glsl", "effects/dither.frag.glsl");
     deditherShader = new Shader("screen.vert.glsl", "effects/dedither.frag.glsl");
     outlineShader = new Shader("effects/outline/outline.vert.glsl", "effects/outline/singleColor.frag.glsl");
     normalEdgeShader = new Shader("screen.vert.glsl", "effects/outline/normalEdge.frag.glsl");
     vhsShader1 = new Shader("screen.vert.glsl", "effects/vhs/vhs1.frag.glsl");
     vhsShader2 = new Shader("screen.vert.glsl", "effects/vhs/vhs2.frag.glsl");
     paniniShader = new Shader("screen.vert.glsl", "panini.frag.glsl");
     depthEdgeShader = new Shader("screen.vert.glsl", "effects/outline/depthEdge.frag.glsl");
     // raymarchShader = new Shader("screen.vert.glsl", "raymarch.frag.glsl");
     // shadowDepthShader = new Shader("shadowDepth.vert.glsl", "shadowDepth.frag.glsl");

     glm::vec3 cubePositions[] = {
         glm::vec3(0.0f, 0.0f, -2.0f),
         glm::vec3(2.0f, 5.0f, -15.0f),
         glm::vec3(-1.5f, -2.2f, -2.5f),
         glm::vec3(-3.8f, -2.0f, -12.3f),
         glm::vec3(2.4f, -0.4f, -3.5f),
         glm::vec3(-1.7f, 3.0f, -7.5f),
         glm::vec3(1.3f, -2.0f, -2.5f),
         glm::vec3(1.5f, 2.0f, -2.5f),
         glm::vec3(1.5f, 0.2f, -1.5f),
         glm::vec3(-1.3f, 1.0f, -1.5f)};

     unsigned int VBO, cubeVAO, EBO;
     glGenVertexArrays(1, &cubeVAO);
     glGenBuffers(1, &VBO);
     glGenBuffers(1, &EBO);

     // upload vertex + index data
     glBindBuffer(GL_ARRAY_BUFFER, VBO);
     glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVertices), cubeVertices, GL_STATIC_DRAW);

     // cubeVAO
     glBindVertexArray(cubeVAO);
     glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
     glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(cubeIndices), cubeIndices, GL_STATIC_DRAW);
     glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)0);
     glEnableVertexAttribArray(0);
     glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)(3 * sizeof(float)));
     glEnableVertexAttribArray(1);

     // lightCubeVAO — same VBO, same position attrib
     unsigned int lightCubeVAO;
     glGenVertexArrays(1, &lightCubeVAO);
     glBindVertexArray(lightCubeVAO);
     glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)0);
     glEnableVertexAttribArray(0);
     glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);

     glBindBuffer(GL_ARRAY_BUFFER, 0);
     glBindVertexArray(0);

     // sphere
     GenerateSphere(0.5f, 12, 12);

     unsigned int sphereVAO, sphereVBO, sphereNormalVBO, sphereEBO;
     glGenVertexArrays(1, &sphereVAO);
     glGenBuffers(1, &sphereVBO);
     glGenBuffers(1, &sphereNormalVBO);
     glGenBuffers(1, &sphereEBO);

     glBindVertexArray(sphereVAO);

     glBindBuffer(GL_ARRAY_BUFFER, sphereVBO);
     glBufferData(GL_ARRAY_BUFFER, sphereVertices.size() * sizeof(glm::vec3), sphereVertices.data(), GL_STATIC_DRAW);
     glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void *)0);
     glEnableVertexAttribArray(0);

     glBindBuffer(GL_ARRAY_BUFFER, sphereNormalVBO);
     glBufferData(GL_ARRAY_BUFFER, sphereNormals.size() * sizeof(glm::vec3), sphereNormals.data(), GL_STATIC_DRAW);
     glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void *)0);
     glEnableVertexAttribArray(1);

     glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sphereEBO);
     glBufferData(GL_ELEMENT_ARRAY_BUFFER, sphereIndices.size() * sizeof(unsigned int), sphereIndices.data(), GL_STATIC_DRAW);

     glBindBuffer(GL_ARRAY_BUFFER, 0);
     glBindVertexArray(0);

     lightingShader->use();
     lightingShader->setVec3("fogColor", fogColor);
     lightingShader->setFloat("fogDistance", fogDistance);
     lightingShader->setFloat("maxFog", maxFog);
     setupMaterials();
     lightingShader->setInt("materialID", MAT_WAXY);

     const float frustrumNear = 0.1f;
     const float frustrumFar = 100.0f;
     lightingShader->setVec2("nearFar", frustrumNear, frustrumFar);

     glUniform1i(glGetUniformLocation(lightingShader->ID, "texture1"), 0);
     lightingShader->setInt("texture2", 1);

     // glm::vec3 lightColor(0.8f, 0.75f, 0.663f);
     glm::vec3 lightColor(2.0f, 2.0f, 2.0f);
     lightingShader->setVec3("objectColor", 0.3f, 0.3f, 0.3f);
     lightingShader->setVec3("ambientColor", 0.0f, 0.0f, 1.0f);
     lightingShader->setFloat("ambientBrightness", ambientBrightness);
     lightingShader->setVec3("light.color", lightColor);
     lightingShader->setVec3("light.position", lightPos);
     lightingShader->setFloat("light.constant", 1.0f);
     lightingShader->setFloat("light.linear", 0.09f);
     lightingShader->setFloat("light.quadratic", 0.032f);
     lightingShader->setFloat("jitter", jitter);
     lightingShader->setVec2("resolution", SCR_WIDTH, SCR_HEIGHT);
     lightingShader->setBool("gouraud_specular", gouraudSpecular);
     lightingShader->setBool("gouraud_diffuse", gouraudDiffuse);

     lightCubeShader->use();
     lightCubeShader->setVec3("lightColor", lightColor);
     lightCubeShader->setFloat("jitter", jitter);
     lightCubeShader->setVec2("resolution", SCR_WIDTH, SCR_HEIGHT);

     float quadVertices[] = {
          // positions   // texCoords
          -1.0f, 1.0f, 0.0f, 1.0f,
          -1.0f, -1.0f, 0.0f, 0.0f,
          1.0f, -1.0f, 1.0f, 0.0f,

          -1.0f, 1.0f, 0.0f, 1.0f,
          1.0f, -1.0f, 1.0f, 0.0f,
          1.0f, 1.0f, 1.0f, 1.0f};

     unsigned int quadVBO;
     glGenVertexArrays(1, &quadVAO);
     glGenBuffers(1, &quadVBO);
     glBindVertexArray(quadVAO);
     glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
     glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
     glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)0);
     glEnableVertexAttribArray(0);
     glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)(2 * sizeof(float)));
     glEnableVertexAttribArray(1);
     glBindVertexArray(0);

     upscaleFilter = sharpUpscaleEnabled ? GL_NEAREST : GL_LINEAR;

     glGenFramebuffers(1, &pixelFBO);
     glBindFramebuffer(GL_FRAMEBUFFER, pixelFBO);

     // full resolution: panini needs to warp the scene before it gets pixelated
     glGenTextures(1, &pixelColorTexture);
     glBindTexture(GL_TEXTURE_2D, pixelColorTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
     glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, pixelColorTexture, 0);
     
     // depth + stencil as a texture
     glGenTextures(1, &pixelDepthTexture);
     glBindTexture(GL_TEXTURE_2D, pixelDepthTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH24_STENCIL8, SCR_WIDTH, SCR_HEIGHT, 0, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8, NULL);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
     glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_TEXTURE_2D, pixelDepthTexture, 0);


     // world-space normals
     glGenTextures(1, &normalTexture);
     glBindTexture(GL_TEXTURE_2D, normalTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGB, GL_FLOAT, NULL);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
     glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, normalTexture, 0);

     glBindFramebuffer(GL_FRAMEBUFFER, 0);

     // runs at low-res, before panini: its depth-buffer/shadow-map lookups still sample
     // the full-res, undistorted source textures (UV lookups don't care about the target's
     // own resolution), but rendering the output at low-res makes the IGN dither pattern
     // read as chunky pixel-art grain instead of being smoothed away by panini's downsample
     // glGenFramebuffers(1, &raymarchFBO);
     // glBindFramebuffer(GL_FRAMEBUFFER, raymarchFBO);

     // glGenTextures(1, &raymarchColorTexture);
     // glBindTexture(GL_TEXTURE_2D, raymarchColorTexture);
     // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, upscaleFilter);
     // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, upscaleFilter);
     // glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lowResWidth, lowResHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
     // glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, raymarchColorTexture, 0);

     glBindFramebuffer(GL_FRAMEBUFFER, 0);

     // depth-only render from the light's point of view, for the raymarch fog's shadow test
     // glGenFramebuffers(1, &shadowFBO);
     // glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);

     // glGenTextures(1, &shadowDepthTexture);
     // glBindTexture(GL_TEXTURE_2D, shadowDepthTexture);
     // glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
     // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
     // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
     // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
     // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
     // float shadowBorderColor[] = {1.0f, 1.0f, 1.0f, 1.0f}; // outside the frustum reads as max depth (never occluding)
     // glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, shadowBorderColor);
     // glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowDepthTexture, 0);
     // glDrawBuffer(GL_NONE);
     // glReadBuffer(GL_NONE);

     glBindFramebuffer(GL_FRAMEBUFFER, 0);

     // panini warps the full-res scene above and downsamples it
     // in one pass (its anisotropic sampling doubles as the pixelation downscale)
     glGenFramebuffers(1, &paniniFBO);
     glBindFramebuffer(GL_FRAMEBUFFER, paniniFBO);

     glGenTextures(1, &paniniColorTexture);
     glBindTexture(GL_TEXTURE_2D, paniniColorTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lowResWidth, lowResHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, upscaleFilter);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, upscaleFilter);
     glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, paniniColorTexture, 0);

     // depth needs to go through the same warp as color, or VHS's depth-based blend
     // ends up sampling depth and color from different points on screen
     glGenTextures(1, &paniniDepthTexture);
     glBindTexture(GL_TEXTURE_2D, paniniDepthTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, lowResWidth, lowResHeight, 0, GL_RED, GL_FLOAT, NULL);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
     glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, paniniDepthTexture, 0);

     unsigned int paniniAttachments[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
     glDrawBuffers(2, paniniAttachments);

     glBindFramebuffer(GL_FRAMEBUFFER, 0);

     glGenFramebuffers(1, &ditherFBO);
     glBindFramebuffer(GL_FRAMEBUFFER, ditherFBO);

     glGenTextures(1, &ditheredTexture);
     glBindTexture(GL_TEXTURE_2D, ditheredTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lowResWidth, lowResHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, upscaleFilter);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, upscaleFilter);
     glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, ditheredTexture, 0);

     glGenFramebuffers(1, &deditherFBO);
     glBindFramebuffer(GL_FRAMEBUFFER, deditherFBO);

     glGenTextures(1, &deditheredTexture);
     glBindTexture(GL_TEXTURE_2D, deditheredTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lowResWidth, lowResHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, upscaleFilter);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, upscaleFilter);
     glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, deditheredTexture, 0);

     glGenFramebuffers(1, &vhsSceneFBO);
     glBindFramebuffer(GL_FRAMEBUFFER, vhsSceneFBO);

     glGenTextures(1, &bloomTexture);
     glBindTexture(GL_TEXTURE_2D, bloomTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, upscaleFilter);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, upscaleFilter);
     glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, bloomTexture, 0);

     glGenFramebuffers(1, &vhs1FBO);
     glBindFramebuffer(GL_FRAMEBUFFER, vhs1FBO);

     glGenTextures(1, &vhs1Texture);
     glBindTexture(GL_TEXTURE_2D, vhs1Texture);
     // RGBA16F, not an 8-bit UNORM format. this important.
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, upscaleFilter);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, upscaleFilter);
     glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, vhs1Texture, 0);

     glBindFramebuffer(GL_FRAMEBUFFER, 0);

     glEnable(GL_DEPTH_TEST);
     glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

     glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

     // raymarchShader->use();
     // raymarchShader->setInt("image", 0);
     // raymarchShader->setInt("sceneDepth", 1);
     // raymarchShader->setInt("shadowMap", 2);
     // raymarchShader->setVec3("c_fogColorLit", fogColor);
     // raymarchShader->setVec2("iResolution", lowResWidth, lowResHeight);
     // raymarchShader->setVec3("c_fogColorUnlit", ambientBrightness, ambientBrightness, ambientBrightness);

     ditherShader->use();
     ditherShader->setInt("image", 0);
     ditherShader->setInt("colorCount", colorCount);
     ditherShader->setVec2("screenResolution", lowResWidth, lowResHeight);
     ditherShader->setFloat("ditherStrength", ditherStrength);
     ditherShader->setInt("bayerFactor", bayerFactor);
     ditherShader->setBool("purpDitherStyle", purpDitherStyle);

     deditherShader->use();
     deditherShader->setInt("colorCount", colorCount);
     deditherShader->setVec2("screenResolution", lowResWidth, lowResHeight);
     deditherShader->setFloat("deditherStrength", deditherStrength);

     bloomShader.use();
     bloomShader.setInt("screenTexture", 0);

     blurShader->use();
     blurShader->setVec2("screenResolution", lowResWidth, lowResHeight);
     blurShader->setInt("kernelDistanceMultiplier", kernelDistanceMultiplier);

     bloomBlendShader.use();
     bloomBlendShader.setInt("scene", 0);
     bloomBlendShader.setInt("bloomBlur", 1);

     // bloom: floating point framebuffer to hold the scene color + bright-pass extraction
     glGenFramebuffers(1, &bloomFBO);
     glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO);
     glGenTextures(2, colorBuffers);
     for (unsigned int i = 0; i < 2; i++)
     {
          glBindTexture(GL_TEXTURE_2D, colorBuffers[i]);
          glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, lowResWidth, lowResHeight, 0, GL_RGBA, GL_FLOAT, NULL);
          upscaleFilter = (i == 0 && sharpUpscaleEnabled) ? GL_NEAREST : GL_LINEAR;
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, upscaleFilter);
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, upscaleFilter);
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
          // attach texture to framebuffer
          glFramebufferTexture2D(
              GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, GL_TEXTURE_2D, colorBuffers[i], 0);
     }
     unsigned int attachments[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
     glDrawBuffers(2, attachments);

     if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
          std::cout << "ERROR: hdr framebuffer is not complete!" << std::endl;

     // bloom: ping-pong framebuffers used to blur the bright-pass buffer
     glGenFramebuffers(2, pingpongFBO);
     glGenTextures(2, pingpongBuffer);
     for (unsigned int i = 0; i < 2; i++)
     {
          glBindFramebuffer(GL_FRAMEBUFFER, pingpongFBO[i]);
          glBindTexture(GL_TEXTURE_2D, pingpongBuffer[i]);
          glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, lowResWidth, lowResHeight, 0, GL_RGBA, GL_FLOAT, NULL);
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
          glFramebufferTexture2D(
              GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, pingpongBuffer[i], 0);

          if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
               std::cout << "ERROR: pingpong framebuffer is not complete!" << std::endl;
     }
     glBindFramebuffer(GL_FRAMEBUFFER, 0);

     outlineShader->use();
     outlineShader->setFloat("outlineWidthPixels", outlineWidthPixels);
     outlineShader->setVec2("viewportSize", glm::vec2((float)SCR_WIDTH, (float)SCR_HEIGHT));
     outlineShader->setVec2("nearFar", frustrumNear, frustrumFar);
     outlineShader->setVec3("fogColor", fogColor);
     outlineShader->setFloat("ambientBrightness", ambientBrightness);
     outlineShader->setFloat("fogDistance", fogDistance);
     outlineShader->setFloat("maxFog", maxFog);
     outlineShader->setFloat("jitter", jitter);
     outlineShader->setVec2("resolution", lowResWidth, lowResHeight);

     normalEdgeShader->use();
     normalEdgeShader->setInt("normalTexture", 0);
     normalEdgeShader->setInt("depthTexture", 1);
     normalEdgeShader->setVec2("resolution", SCR_WIDTH, SCR_HEIGHT);
     normalEdgeShader->setFloat("normalEdgeThreshold", normalEdgeThreshold);
     normalEdgeShader->setFloat("fogDistance", fogDistance);
     normalEdgeShader->setFloat("maxFog", maxFog);
     normalEdgeShader->setVec2("nearFar", frustrumNear, frustrumFar);
     normalEdgeShader->setFloat("innerOutlineMultiplier", innerOutlineMultiplier);

     glStencilMask(0xFF);
     glStencilFunc(GL_ALWAYS, 1, 0xFF);
     glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
     glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
     glDisable(GL_DEPTH_TEST);
     depthEdgeShader->use();
     depthEdgeShader->setInt("depthTexture", 1);
     depthEdgeShader->setVec2("resolution", SCR_WIDTH, SCR_HEIGHT);
     depthEdgeShader->setVec2("nearFar", frustrumNear, frustrumFar);
     depthEdgeShader->setFloat("depthEdgeThreshold", depthEdgeThreshold);
     glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

     paniniShader->use();
     paniniShader->setInt("screen_tex", 0);
     paniniShader->setInt("depth_tex", 1);
     paniniShader->setFloat("fov_deg", fov);
     paniniShader->setFloat("strength", paniniStrength);
     paniniShader->setFloat("fill", paniniFill);
     paniniShader->setFloat("panini_s", panini_s);

     vignetteShader->use();
     vignetteShader->setFloat("vigExtent", vigExtent);
     vignetteShader->setFloat("vigIntensity", vigIntensity);

     vhsShader1->use();
     vhsShader1->setInt("image", 0);
     vhsShader1->setInt("depthTexture", 1);
     vhsShader1->setVec2("screenResolution", SCR_WIDTH, SCR_HEIGHT);
     vhsShader1->setVec2("nearFar", frustrumNear, frustrumFar);
     vhsShader1->setFloat("vhsBlendDistance", vhsBlendDistance);
     vhsShader1->setFloat("vhsMinDistance", vhsMinDistance);

     vhsShader2->use();
     vhsShader2->setInt("image", 0);
     vhsShader2->setInt("depthTexture", 1);
     vhsShader1->setVec2("nearFar", frustrumNear, frustrumFar);
     vhsShader2->setVec2("screenResolution", SCR_WIDTH, SCR_HEIGHT);
     vhsShader2->setFloat("vhsBlendDistance", vhsBlendDistance);
     vhsShader2->setFloat("vhsMinDistance", vhsMinDistance);

     setupFade();

     g_renderFrame = [&]()
     {
          glBindFramebuffer(GL_FRAMEBUFFER, pixelFBO);
          glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
          glEnable(GL_DEPTH_TEST);
          glClearColor(0.286f, 0.369f, 0.361f, 1.0f); // bgcolor
          glClearColor(0.31f, 0.49f, 0.463f, 1.0f);
          //  glClearColor(0.0f, 0.0f, 0.0f, 1.0f); // bgcolor
          // TODO make the ambient light based on this
          unsigned int pixelAttachmentsBoth[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
          glDrawBuffers(2, pixelAttachmentsBoth);
          glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

         // bindTextures();

          lightingShader->use();

          glm::mat4 view = camera.GetViewMatrix();
          glm::mat4 model = glm::mat4(1.0f);

          glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), static_cast<float>(SCR_WIDTH) / static_cast<float>(SCR_HEIGHT), frustrumNear, frustrumFar);
 
          int modelLoc = glGetUniformLocation(lightingShader->ID, "model");
          glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
          int viewLoc = glGetUniformLocation(lightingShader->ID, "view");
          glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
          int projectionLoc = glGetUniformLocation(lightingShader->ID, "projection");
          glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

          lightingShader->setVec3("viewPos", camera.Position);

          // if (worldOutline){
          //      glStencilMask(0xFF);
          //      glStencilFunc(GL_ALWAYS, 1, 0xFF);
          //      glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
          //      glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
          //      glDisable(GL_DEPTH_TEST);
          // }

          glBindVertexArray(cubeVAO);

          //the 10 cubes
          glm::mat4 cubeModels[10];
          for (unsigned int i = 0; i < 10; i++)
          {
               glm::mat4 model = glm::mat4(1.0f);
               model = glm::translate(model, cubePositions[i]);
               float angle = 20.0f * i + (float)glfwGetTime() * 50.0f;
               model = glm::rotate(model, glm::radians(angle), glm::vec3(1.0f, 0.3f, 0.5f));
               cubeModels[i] = model;
               lightingShader->setMat4("model", model);

               glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
          }
          // glBindVertexArray(0);

          // sphere
          glBindVertexArray(sphereVAO);
          model = glm::mat4(1.0f);
          model = glm::translate(model, glm::vec3(1.0f, 0.0f, 0.0f));
          model = glm::rotate(model, glm::radians(20.0f + (float)glfwGetTime() * 50.0f), glm::vec3(1.0f, 0.3f, 0.5f));
          glm::mat4 sphereModel = model;
          lightingShader->setMat4("model", model);

          glDrawElements(GL_TRIANGLES, (GLsizei)sphereIndices.size(), GL_UNSIGNED_INT, 0);

          //single color attachment for outline normals and depth
          glDrawBuffers(1, pixelAttachmentsBoth);

          // don't let lightcube write to the stencil buffer
          if (worldOutline){
               glStencilMask(0x00);
          }

          lightCubeShader->use();
          lightCubeShader->setMat4("projection", projection);
          lightCubeShader->setMat4("view", view);
          model = glm::mat4(1.0f);
          model = glm::translate(model, lightPos);
          model = glm::scale(model, glm::vec3(0.2f)); // a smaller cube
          lightCubeShader->setMat4("model", model);

          glBindVertexArray(lightCubeVAO);
          glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);

          // only where does not already hold this frame's silhouette
          if (worldOutline){
               glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
               glStencilMask(0x00);
          }

          //ssao
          // glGenTextures(1, &gPosition);
          // glBindTexture(GL_TEXTURE_2D, gPosition);
          // glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
          // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
          // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
          // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
          // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
          // std::uniform_real_distribution<float> randomFloats(0.0, 1.0); // random floats between [0.0, 1.0]
          // std::default_random_engine generator;
          // std::vector<glm::vec3> ssaoKernel;
          // for (unsigned int i = 0; i < 64; ++i)
          // {
          //      glm::vec3 sample(
          //          randomFloats(generator) * 2.0 - 1.0,
          //          randomFloats(generator) * 2.0 - 1.0,
          //          randomFloats(generator));
          //      sample = glm::normalize(sample);
          //      sample *= randomFloats(generator);
          //      ssaoKernel.push_back(sample);
          // }

          if (worldOutline) //todo make thhis depth-based instead, with blank background having infinite depth
          {
               outlineShader->use();
               outlineShader->setMat4("view", view);
               outlineShader->setMat4("projection", projection);

               glBindVertexArray(cubeVAO);
               for (unsigned int i = 0; i < 10; i++)
               {
                    outlineShader->setMat4("model", cubeModels[i]);
                    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
               }

               glBindVertexArray(sphereVAO);
               outlineShader->setMat4("model", sphereModel);
               glDrawElements(GL_TRIANGLES, (GLsizei)sphereIndices.size(), GL_UNSIGNED_INT, 0);

               glStencilMask(0xFF);
               glStencilFunc(GL_ALWAYS, 1, 0xFF);
          }

          glDisable(GL_DEPTH_TEST);
          glEnable(GL_CULL_FACE); //TODO does this work?

          unsigned int pixelAttachmentColorOnly[1] = {GL_COLOR_ATTACHMENT0};
          glDrawBuffers(1, pixelAttachmentColorOnly);
          glEnable(GL_BLEND);
          glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
          normalEdgeShader->use();
          glActiveTexture(GL_TEXTURE0);
          glBindTexture(GL_TEXTURE_2D, normalTexture);
          glActiveTexture(GL_TEXTURE1);
          glBindTexture(GL_TEXTURE_2D, pixelDepthTexture);
          RenderQuad();
          glDisable(GL_BLEND);

          // ---- shadow map: depth from the light's POV, feeds the raymarch fog's occlusion test ----
          // glm::mat4 lightProjection = glm::perspective(glm::radians(90.0f), 1.0f, 0.5f, 25.0f);
          // glm::mat4 lightView = glm::lookAt(lightPos, glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
          // glm::mat4 lightSpaceMatrix = lightProjection * lightView;

          // shadowDepthShader->use();
          // shadowDepthShader->setMat4("lightSpaceMatrix", lightSpaceMatrix);
          // glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
          // glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
          // glClear(GL_DEPTH_BUFFER_BIT);
          // glEnable(GL_DEPTH_TEST);
          // glEnable(GL_CULL_FACE);
          // glCullFace(GL_FRONT); // reduces shadow acne on the casters themselves

          // glBindVertexArray(cubeVAO);
          // for (unsigned int i = 0; i < 10; i++)
          // {
          //      shadowDepthShader->setMat4("model", cubeModels[i]);
          //      glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
          // }

          // glBindVertexArray(sphereVAO);
          // shadowDepthShader->setMat4("model", sphereModel);
          // glDrawElements(GL_TRIANGLES, (GLsizei)sphereIndices.size(), GL_UNSIGNED_INT, 0);

          // glCullFace(GL_BACK);
          // glDisable(GL_CULL_FACE);
          // glDisable(GL_DEPTH_TEST);

          // ---- raymarch fog: full-res, undistorted camera space, before panini warps anything ----
          // raymarchShader->use();
          // raymarchShader->setVec3("cameraPos", camera.Position);
          // raymarchShader->setVec3("cameraFront", camera.Front);
          // raymarchShader->setVec3("cameraRight", camera.Right);
          // raymarchShader->setVec3("cameraUp", camera.Up);
          // raymarchShader->setFloat("camFovY", glm::radians(camera.Zoom));
          // raymarchShader->setMat4("invViewProj", glm::inverse(projection * view));
          // raymarchShader->setVec3("lightPos", lightPos);
          // raymarchShader->setMat4("lightSpaceMatrix", lightSpaceMatrix);
          // raymarchShader->setInt("iFrame", raymarchFrame++);
          // glBindFramebuffer(GL_FRAMEBUFFER, raymarchFBO);
          // glViewport(0, 0, lowResWidth, lowResHeight);
          // glClear(GL_COLOR_BUFFER_BIT);
          // glActiveTexture(GL_TEXTURE0);
          // glBindTexture(GL_TEXTURE_2D, pixelColorTexture);
          // glActiveTexture(GL_TEXTURE1);
          // glBindTexture(GL_TEXTURE_2D, pixelDepthTexture);
          // glActiveTexture(GL_TEXTURE2);
          // glBindTexture(GL_TEXTURE_2D, shadowDepthTexture);
          // RenderQuad();

          // warp everything
          paniniShader->use();
          glBindFramebuffer(GL_FRAMEBUFFER, paniniFBO);
          glViewport(0, 0, lowResWidth, lowResHeight);
          glClear(GL_COLOR_BUFFER_BIT);
          glActiveTexture(GL_TEXTURE0);
          // glBindTexture(GL_TEXTURE_2D, raymarchColorTexture);
          glBindTexture(GL_TEXTURE_2D, pixelColorTexture); //to replace raymarch texture
          glActiveTexture(GL_TEXTURE1);
          glBindTexture(GL_TEXTURE_2D, pixelDepthTexture);
          RenderQuad();

          ditherShader->use();
          glActiveTexture(GL_TEXTURE0);
          glBindFramebuffer(GL_FRAMEBUFFER, ditherFBO);
          glViewport(0, 0, lowResWidth, lowResHeight);
          glClear(GL_COLOR_BUFFER_BIT);
          glBindTexture(GL_TEXTURE_2D, paniniColorTexture);
          RenderQuad();

          fadeRenderLoop();

          deditherShader->use();
          glActiveTexture(GL_TEXTURE0);
          glBindFramebuffer(GL_FRAMEBUFFER, deditherFBO);
          glViewport(0, 0, lowResWidth, lowResHeight);
          glClear(GL_COLOR_BUFFER_BIT);
          glBindTexture(GL_TEXTURE_2D, fadeTexture);
          RenderQuad();

          bloomShader.use();
          glActiveTexture(GL_TEXTURE0);
          glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO);
          glViewport(0, 0, lowResWidth, lowResHeight);
          glClear(GL_COLOR_BUFFER_BIT);
          glBindTexture(GL_TEXTURE_2D, deditheredTexture);
          RenderQuad();

          bool horizontal = true, first_iteration = true;
          blurShader->use();
          for (unsigned int i = 0; i < bloomBlurIterations; i++)
          {
               glBindFramebuffer(GL_FRAMEBUFFER, pingpongFBO[horizontal]);
               blurShader->setInt("horizontal", horizontal);
               glBindTexture(
                   GL_TEXTURE_2D, first_iteration ? colorBuffers[1] : pingpongBuffer[!horizontal]);
               RenderQuad();
               horizontal = !horizontal;
               if (first_iteration)
                    first_iteration = false;
          }

          glBindFramebuffer(GL_FRAMEBUFFER, vhsSceneFBO);
          glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
          glClear(GL_COLOR_BUFFER_BIT);

          // slow eye adaptation FIXME
          // glActiveTexture(GL_TEXTURE0);
          // glBindTexture(GL_TEXTURE_2D, colorBuffers[0]);

          // glGenerateMipmap(GL_TEXTURE_2D); // Generate mipmaps every frame
          // glm::vec3 luminescence;
          // glGetTexImage(GL_TEXTURE_2D, 10, GL_RGB, GL_FLOAT, &luminescence);                                // Read the value from the lowest mip level
          // const float lum = 0.2126f * luminescence.r + 0.7152f * luminescence.g + 0.0722f * luminescence.b; // Calculate a weighted average

          // const float adjSpeed = 0.05f;
          // sceneExposure = glm::mix(sceneExposure, 0.5f / lum * sceneExposureMultiplier, adjSpeed); // Gradually adjust the exposure
          // sceneExposure = glm::clamp(sceneExposure, sceneExposureRange.x, sceneExposureRange.y);  // Don't let it go over or under a specified min/max range

          bloomBlendShader.use();
          bloomBlendShader.setFloat("uExposure", sceneExposure);
          glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
          glActiveTexture(GL_TEXTURE0);
          glBindTexture(GL_TEXTURE_2D, colorBuffers[0]);
          glActiveTexture(GL_TEXTURE1);
          glBindTexture(GL_TEXTURE_2D, pingpongBuffer[!horizontal]);
          RenderQuad();

          if (doVHS)
          {
               vhsShader1->use();
               glActiveTexture(GL_TEXTURE0);
               glBindTexture(GL_TEXTURE_2D, bloomTexture);
               glActiveTexture(GL_TEXTURE1);
               // warped depth
               glBindTexture(GL_TEXTURE_2D, paniniDepthTexture);
               glBindFramebuffer(GL_FRAMEBUFFER, vhs1FBO);
               glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
               glClear(GL_COLOR_BUFFER_BIT);
               RenderQuad();

               vhsShader2->use();
               glActiveTexture(GL_TEXTURE0);
               glBindFramebuffer(GL_FRAMEBUFFER, 0);
               glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
               glClear(GL_COLOR_BUFFER_BIT);
               glBindTexture(GL_TEXTURE_2D, vhs1Texture);
               RenderQuad();
          }
          else
          {
               glBindFramebuffer(GL_READ_FRAMEBUFFER, vhsSceneFBO);
               glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
               glBlitFramebuffer(0, 0, SCR_WIDTH, SCR_HEIGHT, 0, 0, SCR_WIDTH, SCR_HEIGHT, GL_COLOR_BUFFER_BIT, GL_NEAREST);
               glBindFramebuffer(GL_FRAMEBUFFER, 0);
          }

          // vignette
          vignetteShader->use();
          glEnable(GL_DITHER);
          glEnable(GL_BLEND);
          glBlendFunc(GL_DST_COLOR, GL_ZERO);
          glDrawArrays(GL_TRIANGLES, 0, 6);
          glDisable(GL_BLEND);

          doImGui();
     };

     while (!glfwWindowShouldClose(window))
     {
          currentFrame = (float)glfwGetTime();
          deltaTime = currentFrame - lastFrame;
          lastFrame = currentFrame;

          processInput(window);
          if (SCR_WIDTH != 0 && SCR_HEIGHT != 0)
          {
               g_renderFrame();
               glfwSwapBuffers(window);
          }
          glfwPollEvents();
     }

     // clean up
     g_renderFrame = nullptr;

     mciSendStringW(L"close bgmusic", NULL, 0, NULL);

     ImGui_ImplOpenGL3_Shutdown();
     ImGui_ImplGlfw_Shutdown();
     //ImGui::DestroyContext();

     glfwTerminate();
     return 0;
}