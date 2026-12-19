unsigned int step = 0;
//wait time = fade length (for when perfect white) from settings / values per channel

void main(){
     // create fade buffer = all black
     nextStep();
};

void nextStep(){
     //wait time
     //apply fade shader (step % 3) to fade buffer. pass the current fade buffer, color step size and target buffer.
     //update
     // if fade buffer == target buffer return
     step++;
     nextStep();
}

//also calculate color step size based on colorCount used in dithering
//apply dedithering separately after fade