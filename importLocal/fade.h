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

Shader *fadeShader = nullptr;
int unsigned fadeTexture, fadeFBO;

void setupFade()
{
     fadeShader = new Shader("screen.vert.glsl", "fade.frag.glsl");
     fadeShader->use();
     fadeShader->setInt("image", 0);
     fadeShader->setInt("targetImage", 1);

     glGenFramebuffers(1, &fadeFBO);
     glBindFramebuffer(GL_FRAMEBUFFER, fadeFBO);

     glGenTextures(1, &fadeTexture);
     glBindTexture(GL_TEXTURE_2D, fadeTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lowResWidth, lowResHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, upscaleFilter);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, upscaleFilter);
     glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fadeTexture, 0);
}

float msSinceStep = 0.0f;
bool doingFade = false;
int fadeStep = 0; // counts up from 0 in both directions
bool fadeOut = false;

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
          // the dither shader outputs colorCount levels per channel, i.e. colorCount - 1 steps.
          // each fade step moves one channel by one level
          const int totalSteps = (colorCount - 1) * 3;
          const float msPerStep = fadeDuration / 2.0f / totalSteps;

          msSinceStep += deltaTime * 1000.0f;

          if (msSinceStep >= msPerStep)
          {
               // several steps can be due in one frame
               int stepsDue = (int)(msSinceStep / msPerStep);
               msSinceStep -= stepsDue * msPerStep;

               // fadeFBO still holds the previous frame here
               if (fadeOut && (fadeStep >= totalSteps || (fadeStep > 0 && isFadeBlack())))
               {
                    fadeOut = false;
                    fadeStep = 0;
               }
               else if (!fadeOut && fadeStep >= totalSteps)
                    doingFade = false;
               else
                    fadeStep = std::min(fadeStep + stepsDue, totalSteps);
          }
     }

     fadeShader->use();
     fadeShader->setBool("doingFade", doingFade);
     fadeShader->setBool("fadeOut", fadeOut);
     fadeShader->setInt("stepNo", fadeStep);
     fadeShader->setFloat("stepSize", 1.0f / (colorCount - 1));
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
     if (doingFade) return;
     doingFade = true;
     fadeOut = true;
     fadeStep = 0;
     msSinceStep = 0.0f;
};
