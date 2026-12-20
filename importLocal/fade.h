#include <chrono>
#include <iostream>
#include <thread>
using namespace std;

#include <config.h>

unsigned int stepIn = 0;
unsigned int stepOut = 0;
const float colorStepSize = 1 / colorCount;
const unsigned int waitPerStep = (fadeDuration / (colorCount * 3)) / 2;

void sleep(int ms)
{
     this_thread::sleep_for(chrono::milliseconds(ms));
}

void nextStepOut()
{
     stepOut++;
     sleep(waitPerStep);
     // apply fade shader (step % 3) to fade buffer. pass the current fade buffer, color step size and target buffer.
     // update
     //  if fade buffer == black nextStepIn()
     nextStepOut();
}

void nextStepIn()
{
     stepIn++;
     sleep(waitPerStep);
     // apply fade shader (stepIn % 3) to fade buffer. pass the current fade buffer, color step size and target buffer.
     // update
     //  if fade buffer == target buffer return
     nextStepIn();
}

void doFade(){
     // create fade buffer = all black
     nextStepOut();
};

//also calculate color step size based on colorCount used in dithering
//apply dedithering separately after fade