#pragma once
#include <chrono>
#include <iostream>
#include <thread>
#include <algorithm>
#include <vector>
using namespace std;

#include <config.h>
#include <shaderclass.h>
#include <defs.h>

float colorStepSize = 1.0f / colorCount;
// const unsigned int waitPerStep = (fadeDuration / (colorCount * 3)) / 2;

Shader *fadeShader = nullptr;
int unsigned fadeTexture, fadeFBO;

void setupFade()
{
     fadeShader = new Shader("screen.vert.glsl", "fade.frag.glsl");
     fadeShader->use();
     fadeShader->setFloat("stepSize", colorStepSize);

     glGenFramebuffers(1, &fadeFBO);
     glBindFramebuffer(GL_FRAMEBUFFER, fadeFBO);

     glGenTextures(1, &fadeTexture);
     glBindTexture(GL_TEXTURE_2D, fadeTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lowResWidth, lowResHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, upscaleFilter);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, upscaleFilter);
     glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fadeTexture, 0);
}

unsigned int framesSinceStep = 0;
bool doingFade;
unsigned int framesBetweenSteps = 60;
unsigned int fadeStep = 0;
bool fadeOut;

bool isFadeBlack()
{
     std::vector<unsigned char> px(lowResWidth * lowResHeight * 3);
     glBindFramebuffer(GL_READ_FRAMEBUFFER, fadeFBO);
     glPixelStorei(GL_PACK_ALIGNMENT, 1); // RGB rows may not be 4-byte
         glReadPixels(0, 0, lowResWidth, lowResHeight, GL_RGB,
                      GL_UNSIGNED_BYTE, px.data());
     return std::all_of(px.begin(), px.end(), [](unsigned char c)
                        { return c == 0; });
}

void everyFrameFadeCheck()
{
     if (doingFade)
     {
          fadeShader->use();
          fadeShader->setInt("doingFade", 1);

          framesSinceStep++;

          if (framesSinceStep < framesBetweenSteps) return;

               fadeShader->use();
               fadeShader->setBool("fadeOut", true);
               if (fadeOut)
               {
                    if (isFadeBlack()) {
                         fadeOut = false;
                         fadeShader->use();
                         fadeShader->setInt("fadeOut", 0);
                    }
                    else {
                         fadeStep++;
                    }
                    fadeShader->use();
                    fadeShader->setInt("stepNo", fadeStep);
               }
               else
               {
                    if (fadeStep == 0)
                    {
                         doingFade = false;
                         fadeStep = 0;
                         framesSinceStep = 0;
                         return;
                    }

                    fadeStep--;
                    fadeShader->use();
                    fadeShader->setInt("stepMod3", fadeStep % 3);
               }
     }

     else
     {
          framesSinceStep = 0;
          fadeShader->use();
          fadeShader->setInt("doingFade", 0);
     }
}

void fadeRenderLoop(){
     everyFrameFadeCheck();

     fadeShader->use();
     glBindFramebuffer(GL_FRAMEBUFFER, fadeFBO);
     glViewport(0, 0, lowResWidth, lowResHeight);
     glClear(GL_COLOR_BUFFER_BIT);

     glActiveTexture(GL_TEXTURE0);
     glBindTexture(GL_TEXTURE_2D, ditheredTexture);
     glActiveTexture(GL_TEXTURE1);
     glBindTexture(GL_TEXTURE_2D, ditheredTexture);
     glActiveTexture(GL_TEXTURE0);
     RenderQuad();
}

void doFade(){
     doingFade = true;
     fadeOut = true;
     fadeShader->use();
     fadeShader->setInt("doingFade", 1);
     fadeShader->setInt("fadeOut", 1);
     fadeShader->setInt("image", 0);
     fadeShader->setInt("targetImage", 1);
};

//todo use deltatime and not frames since