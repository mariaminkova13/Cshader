#pragma once
#include <iostream>
#include <thread>
#include <algorithm>
#include <vector>
using namespace std;

#include <config.h>
#include <shaderclass.h>
#include <defs.h>

float colorStepSize = 1.0f / colorCount;

Shader *fadeShader = nullptr;
int unsigned fadeTexture, fadeFBO;

void setupFade()
{
     fadeShader = new Shader("screen.vert.glsl", "fade.frag.glsl");
     fadeShader->use();
     fadeShader->setFloat("stepSize", colorStepSize);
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
     glReadPixels(0, 0, lowResWidth, lowResHeight, GL_RGB, GL_UNSIGNED_BYTE, px.data());
     return std::all_of(px.begin(), px.end(), [](unsigned char c)
                        { return c == 0; });
}

float msPerStep = (fadeDuration / (colorCount * 3)) / 2;

void everyFrameFadeCheck()
{
     if (doingFade)
     {
          fadeShader->use();
          fadeShader->setInt("doingFade", 1);
          msSinceStep += deltaTime * 1000.0f;

          //std::cout << "frame check since Step: " << msSinceStep << " per step: " << msPerStep << std::endl;

          if (msSinceStep < msPerStep) return;

          int stepsDue = (int)(msSinceStep / msPerStep);
          msSinceStep -= stepsDue * msPerStep;
          fadeStep += stepsDue;

          if (fadeOut)
          {
               std::cout << "frame check - doing fade out step " << fadeStep << std::endl;
               fadeShader->use();
               fadeShader->setBool("fadeOut", true);
               fadeShader->setInt("stepNo", fadeStep);
               if (isFadeBlack())
               {
                    fadeOut = false;
                    fadeStep = 0;
                    fadeShader->use();
                    fadeShader->setBool("fadeOut", false);
                    fadeShader->setInt("stepNo", 0);
               }
          }
          else
          {
               std::cout << "frame check - doing fade in step " << fadeStep << std::endl;
               fadeShader->use();
               fadeShader->setInt("stepNo", fadeStep);
               fadeShader->setBool("fadeOut", false);
          }
     }

     else
     {
          msSinceStep = 0;
          fadeShader->use();
          fadeShader->setInt("doingFade", 0);
     }

     if (doingFade && !fadeOut && fadeStep >= colorCount * 3){
          doingFade = false;
          fadeShader->use();
          fadeShader->setInt("doingFade", 0);
          fadeShader->setInt("stepNo", 0);
          fadeStep = 0;
          msSinceStep = 0;
     }
}

void fadeRenderLoop()
{
     everyFrameFadeCheck();

     fadeShader->use();
     glBindFramebuffer(GL_FRAMEBUFFER, fadeFBO);
     glViewport(0, 0, lowResWidth, lowResHeight);

     glActiveTexture(GL_TEXTURE0);
     glBindTexture(GL_TEXTURE_2D, ditheredTexture);
     glActiveTexture(GL_TEXTURE1);
     glBindTexture(GL_TEXTURE_2D, ditheredTexture);
     glActiveTexture(GL_TEXTURE0);

     glClear(GL_COLOR_BUFFER_BIT);

     RenderQuad();
}

void doFade()
{
     if (doingFade) return;
     std::cout << "Button doFade clicked! " << fadeStep << std::endl;
     doingFade = true;
     fadeStep = 0;
     fadeOut = true;
     fadeShader->use();
     fadeShader->setInt("doingFade", 1);
     fadeShader->setBool("fadeOut", true);
     fadeShader->setInt("image", 0);
     fadeShader->setInt("targetImage", 1);
     fadeShader->setInt("stepNo", 0);
};