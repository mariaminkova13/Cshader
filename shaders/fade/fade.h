#include <chrono>
#include <iostream>
#include <thread>
using namespace std;

const int colorCount; //import this
const int waitLength; //import
unsigned int stepIn = 0;
unsigned int stepOut = 0;
const float colorStepSize = 1 / colorCount;
const unsigned int waitPerStep = (waitLength / (colorCount * 3)) / 2;
//wait time = fade length (for when perfect white) from settings / (values per channel * 3) / 2

void main(){
     // create fade buffer = all black
     nextStepOut();
};

void nextStepOut(){
     stepOut++;
     sleep(waitLength);
     // apply fade shader (step % 3) to fade buffer. pass the current fade buffer, color step size and target buffer.
     // update
     //  if fade buffer == black nextStepIn()
     nextStepOut();
}

void nextStepIn(){
     stepIn++;
     sleep(waitLength);
     // apply fade shader (stepIn % 3) to fade buffer. pass the current fade buffer, color step size and target buffer.
     // update
     //  if fade buffer == target buffer return
     nextStepIn();
}

void sleep(int ms){
     this_thread::sleep_for(chrono::milliseconds(ms));
}

//also calculate color step size based on colorCount used in dithering
//apply dedithering separately after fade