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
unsigned int pixelFBO, pixelColorTexture, pixelDepthTexture, ditherFBO, ditheredTexture;
unsigned int paniniFBO, paniniColorTexture, paniniDepthTexture;
unsigned int pingpongFBO[2], pingpongBuffer[2], hdrFBO, colorBuffers[2], hdrTexture, vhs1Texture, vhs1FBO, vhsSceneFBO;
unsigned int boxBlurFBO;
unsigned int normalTexture;

#include <camera.h>
Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));
float lastX, lastY, yaw, pitch, currentFrame;
float deltaTime = 0.0f; // Time between current frame and last frame
float lastFrame = 0.0f; // Time of last frame

#include <windowStuff.h>
#include <shaderclass.h>
#include <shapes.h>
#include <config.h>
// #include <models.h> todo wtf how to do this?

unsigned int quadVAO;
void RenderQuad()
{
     glBindVertexArray(quadVAO);
     glDrawArrays(GL_TRIANGLES, 0, 6);
}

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
     setWindowRounding();
     setIcon();
     playRandomSong();

     glEnable(GL_DEPTH_TEST);
     glEnable(GL_STENCIL_TEST);

     lightingShader = new Shader("vert.glsl", "frag.glsl");
     lightCubeShader = new Shader("vert.glsl", "lightSource-frag.glsl");
     Shader bloomShader("effects/screen.vert.glsl", "effects/bloom/bloom.frag.glsl");
     Shader gaussBlurShader("effects/screen.vert.glsl", "effects/bloom/blurGauss.frag.glsl");
     Shader bloomBlendShader("effects/screen.vert.glsl", "effects/bloom/bloomBlend.frag.glsl");
     // boxBlurShader = new Shader("effects/screen.vert.glsl", "effects/sharpen/blurBox.frag.glsl");
     vignetteShader = new Shader("effects/screen.vert.glsl", "effects/vig.frag.glsl");
     ditherShader = new Shader("effects/screen.vert.glsl", "effects/dither.frag.glsl");
     outlineShader = new Shader("effects/outline/outline.vert.glsl", "effects/outline/singleColor.frag.glsl");
     normalEdgeShader = new Shader("effects/screen.vert.glsl", "effects/outline/normalEdge.frag.glsl");
     vhsShader1 = new Shader("effects/screen.vert.glsl", "effects/vhs/vhs1.frag.glsl");
     vhsShader2 = new Shader("effects/screen.vert.glsl", "effects/vhs/vhs2.frag.glsl");
     paniniShader = new Shader("effects/screen.vert.glsl", "panini.frag.glsl");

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

     // texture
     unsigned int texture1, texture2;
     // texture 1
     glGenTextures(1, &texture1);
     glBindTexture(GL_TEXTURE_2D, texture1);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
     // load image, create texture and generate mipmaps
     int width, height, nrChannels;
     stbi_set_flip_vertically_on_load(true);
     unsigned char *data = stbi_load((exeDir + "/textures/container.jpg").c_str(), &width, &height, &nrChannels, 0);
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
     // texture 2
     glGenTextures(1, &texture2);
     glBindTexture(GL_TEXTURE_2D, texture2);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
     // load image, create texture and generate mipmaps
     data = stbi_load((exeDir + "/textures/awesomeface.png").c_str(), &width, &height, &nrChannels, 0);
     if (data)
     {
          glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
          glGenerateMipmap(GL_TEXTURE_2D);
     }
     else
     {
          std::cout << "Failed to load texture" << std::endl;
     }
     stbi_image_free(data);

     lightingShader->use();
     lightingShader->setVec3("fogColor", fogColor);
     lightingShader->setFloat("fogDistance", fogDistance);
     lightingShader->setFloat("maxFog", maxFog);
     setupMaterials();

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

     glGenFramebuffers(1, &pixelFBO);
     glBindFramebuffer(GL_FRAMEBUFFER, pixelFBO);

     // full resolution: panini needs to warp the scene before it gets pixelated
     glGenTextures(1, &pixelColorTexture);
     glBindTexture(GL_TEXTURE_2D, pixelColorTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
     GLint upscaleFilter = sharpUpscaleEnabled ? GL_NEAREST : GL_LINEAR;
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
     glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, pixelColorTexture, 0);

     // depth +stencil as a texture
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

     if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
          std::cout << "ERROR: pixel framebuffer is not complete!" << std::endl;

     glBindFramebuffer(GL_FRAMEBUFFER, 0);

     // panini warps the full-res scene above and downsamples it into this low-res
     // buffer in one pass (its anisotropic sampling doubles as the pixelation downscale)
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

     if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
          std::cout << "ERROR: panini framebuffer is not complete!" << std::endl;

     glBindFramebuffer(GL_FRAMEBUFFER, 0);

     glGenFramebuffers(1, &ditherFBO);
     glBindFramebuffer(GL_FRAMEBUFFER, ditherFBO);

     glGenTextures(1, &ditheredTexture);
     glBindTexture(GL_TEXTURE_2D, ditheredTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lowResWidth, lowResHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, upscaleFilter);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, upscaleFilter);
     glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, ditheredTexture, 0);

     glGenFramebuffers(1, &vhsSceneFBO);
     glBindFramebuffer(GL_FRAMEBUFFER, vhsSceneFBO);

     glGenTextures(1, &hdrTexture);
     glBindTexture(GL_TEXTURE_2D, hdrTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, upscaleFilter);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, upscaleFilter);
     glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, hdrTexture, 0);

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

     ditherShader->use();
     ditherShader->setInt("image", 0);
     ditherShader->setInt("colorCount", colorCount);
     ditherShader->setVec2("screenResolution", lowResWidth, lowResHeight);
     ditherShader->setFloat("ditherStrength", ditherStrength);
     ditherShader->setInt("bayerFactor", bayerFactor);
     ditherShader->setFloat("deditherStrength", deditherStrength);
     ditherShader->setBool("purpDitherStyle", purpDitherStyle);

     bloomShader.use();
     bloomShader.setInt("screenTexture", 0);

     gaussBlurShader.use();
     gaussBlurShader.setInt("image", 0);

     bloomBlendShader.use();
     bloomBlendShader.setInt("scene", 0);
     bloomBlendShader.setInt("bloomBlur", 1);

     // bloom: floating point framebuffer to hold the scene color + bright-pass extraction
     glGenFramebuffers(1, &hdrFBO);
     glBindFramebuffer(GL_FRAMEBUFFER, hdrFBO);
     glGenTextures(2, colorBuffers);
     for (unsigned int i = 0; i < 2; i++)
     {
          glBindTexture(GL_TEXTURE_2D, colorBuffers[i]);
          glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, lowResWidth, lowResHeight, 0, GL_RGBA, GL_FLOAT, NULL);
          GLint upscaleFilter = (i == 0 && sharpUpscaleEnabled) ? GL_NEAREST : GL_LINEAR;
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
     outlineShader->setFloat("outlineWidthPixels", outlineWidthPixels * pixelScale);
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

     paniniShader->use();
     paniniShader->setInt("screen_tex", 0);
     paniniShader->setInt("depth_tex", 1);
     paniniShader->setFloat("fov_deg", fov);
     paniniShader->setFloat("strength", paniniStrength);
     paniniShader->setFloat("fill", paniniFill);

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

     g_renderFrame = [&]()
     {
          // render the scene at full resolution so panini can warp it before
          // it gets pixelated down to lowResWidth/lowResHeight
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

          glActiveTexture(GL_TEXTURE0);
          glBindTexture(GL_TEXTURE_2D, texture1);
          glActiveTexture(GL_TEXTURE1);
          glBindTexture(GL_TEXTURE_2D, texture2);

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

          // write 1 into the stencil buffer wherever the objects are drawn
          glStencilFunc(GL_ALWAYS, 1, 0xFF);
          glStencilMask(0xFF);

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
          glStencilMask(0x00);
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
          glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
          glStencilMask(0x00);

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

          glDisable(GL_DEPTH_TEST);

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

          // warp everything
          paniniShader->use();
          glBindFramebuffer(GL_FRAMEBUFFER, paniniFBO);
          glViewport(0, 0, lowResWidth, lowResHeight);
          glClear(GL_COLOR_BUFFER_BIT);
          glActiveTexture(GL_TEXTURE0);
          glBindTexture(GL_TEXTURE_2D, pixelColorTexture);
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

          bloomShader.use();
          glActiveTexture(GL_TEXTURE0);
          glBindFramebuffer(GL_FRAMEBUFFER, hdrFBO);
          glViewport(0, 0, lowResWidth, lowResHeight);
          glClear(GL_COLOR_BUFFER_BIT);
          glBindTexture(GL_TEXTURE_2D, ditheredTexture);
          RenderQuad();

          // blur the bright-pass buffer back and forth across the ping-pong buffers
          bool horizontal = true, first_iteration = true;
          gaussBlurShader.use();
          for (unsigned int i = 0; i < bloomBlurIterations; i++)
          {
               glBindFramebuffer(GL_FRAMEBUFFER, pingpongFBO[horizontal]);
               gaussBlurShader.setInt("horizontal", horizontal);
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

          // boxBlurShader->use();
          // glActiveTexture(GL_TEXTURE0);
          // glBindFramebuffer(GL_FRAMEBUFFER, hdrFBO);
          // glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
          // glClear(GL_COLOR_BUFFER_BIT);
          // glBindTexture(GL_TEXTURE_2D, hdrTexture);

          // getDetailShader->use();

          if (doVHS)
          {
               vhsShader1->use();
               glActiveTexture(GL_TEXTURE0);
               glBindTexture(GL_TEXTURE_2D, hdrTexture);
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

     glDeleteVertexArrays(1, &cubeVAO);
     glDeleteVertexArrays(1, &lightCubeVAO);
     glDeleteVertexArrays(1, &sphereVAO);
     glDeleteBuffers(1, &VBO);
     glDeleteBuffers(1, &EBO);
     glDeleteBuffers(1, &sphereVBO);
     glDeleteBuffers(1, &sphereEBO);

     glDeleteVertexArrays(1, &quadVAO);
     glDeleteBuffers(1, &quadVBO);
     glDeleteFramebuffers(1, &pixelFBO);
     glDeleteTextures(1, &pixelColorTexture);
     glDeleteTextures(1, &pixelDepthTexture);
     glDeleteTextures(1, &normalTexture);

     glDeleteFramebuffers(1, &paniniFBO);
     glDeleteTextures(1, &paniniColorTexture);
     glDeleteTextures(1, &paniniDepthTexture);

     glDeleteFramebuffers(1, &ditherFBO);
     glDeleteTextures(1, &ditheredTexture);

     glDeleteFramebuffers(1, &hdrFBO);
     glDeleteTextures(2, colorBuffers);
     glDeleteFramebuffers(2, pingpongFBO);
     glDeleteTextures(2, pingpongBuffer);

     glDeleteFramebuffers(1, &vhsSceneFBO);
     glDeleteTextures(1, &hdrTexture);
     glDeleteTextures(1, &vhs1Texture);
     glDeleteFramebuffers(1, &vhs1FBO);

     mciSendStringW(L"close bgmusic", NULL, 0, NULL);

     ImGui_ImplOpenGL3_Shutdown();
     ImGui_ImplGlfw_Shutdown();
     // ImGui::DestroyContext(); FIXMR
     //TODO also clean up shaders

     glfwTerminate();
     return 0;
}