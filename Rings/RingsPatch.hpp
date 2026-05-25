#ifndef __RingsPatch_hpp__
#define __RingsPatch_hpp__


/**
AUTHOR:
    (c) 2015 Emilie Gillet
    (c) 2026 Fredrik Fagerholm
    Derived from "rings" by Emilie Gillet (emilie.o.gillet@gmail.com), Mutable Instruments, 2019.
    Licensed under the MIT License
    https://github.com/pichenettes/eurorack/tree/master/rings

LICENSE:
    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:
    
    The above copyright notice and this permission notice shall be included in
    all copies or substantial portions of the Software.
    
    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
    THE SOFTWARE.
    
    See http://creativecommons.org/licenses/MIT/ for more information.
DESCRIPTION:
    Port of the Mutable Instruments Rings Resonator model to Befaco Lich.
    
    Parameters:
        Knob A:     Pitch
        Knob B:     Structure
        Knob C:     Brightness
        Knob D:     Damping
        Button 1 (GATE 1):   Exitation (Noise burst)
*/

#include "Patch.h"
#include "VoltsPerOctave.h"

#include "rings/dsp/resonator.h"
#include "stmlib/dsp/dsp.h"

using namespace rings;

class RingsPatch : public Patch
{
private:
    Resonator* resonator;
    VoltsPerOctave hz;
    float sr;
    bool buttonstateA;
public:
    RingsPatch()
    {
        resonator = new Resonator();
        sr = getSampleRate();
        // Initialize the resonator
        resonator->Init();
        // Default params
        resonator->set_frequency(220.0f / sr);
        resonator->set_structure(0.5f);
        resonator->set_brightness(0.5f);
        resonator->set_damping(0.5f);
        // Set parameter names
        registerParameter(PARAMETER_A, "Pitch");
        registerParameter(PARAMETER_B, "Structure");
        registerParameter(PARAMETER_C, "Brightness");
        registerParameter(PARAMETER_D, "Damping");

        buttonstateA = false;
    }
    ~RingsPatch()
    {
        delete resonator;
    }

    void processAudio(AudioBuffer &buffer) override
    {
        float tune = getParameterValue(PARAMETER_A) * 8.0 - 4.0;
        float structure = getParameterValue(PARAMETER_C);
        float brightness = getParameterValue(PARAMETER_D);
        float damping = getParameterValue(PARAMETER_B);

        int size = buffer.getSize();
        FloatArray left = buffer.getSamples(LEFT_CHANNEL);
		FloatArray right = buffer.getSamples(RIGHT_CHANNEL);

        hz.setTune(tune);
        float freq = hz.getFrequency(right[0]);

        resonator->set_frequency(freq / sr);
        resonator->set_structure(structure);
        resonator->set_brightness(brightness);
        resonator->set_damping(damping);

        // If button is pressed then fill the buffer with random values (noise burst)
        if(isButtonPressed(PUSHBUTTON) != buttonstateA){
            buttonstateA = isButtonPressed(PUSHBUTTON);
            if (buttonstateA) {
                left.noise();
                left.multiply(0.5);
            }
        }

        // Read exciter signal from left input buffer
        // Write main output to left output buffer and
        // the aux output to the right output buffer
        resonator->Process(left.getData(), left.getData(), right.getData(), size);
    }
};

#endif // __RingsPatch_hpp__