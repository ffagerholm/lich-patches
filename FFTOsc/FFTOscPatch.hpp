#ifndef __FFTOscPatch_hpp__
#define __FFTOscPatch_hpp__

/**
AUTHOR:
    (c) 2026 Fredrik Fagerholm

LICENSE:
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.

DESCRIPTION:
    Oscillator patch using the FFT to generate a wavetable.
    The wavetable is generated eveytime the fundamental frequency is changed, either by
    the IN_L V/Oct CV input, by Knob A (Tuning) or Knob A (Octave).

    The frequency content/waveshape can be affected by the Knob C (Shape) or Knob D (Even).
    Parameters:
    PARAMETER_A "Tune"      Fine-tuning offset for the oscillator.
    PARAMETER_B "Octave"    Octave offset for the oscillator.
    PARAMETER_C "Shape"     Determines the magnitude of upper harmonics.
    PARAMETER_D "Even"      Determines the magnitude of even harmonics.

    NOTE: Currently sounds very glitchy when switching frequency and when the
    "shape" parameter is turned up. The fading that is applied when switching
    wavetables and the shape parameter curve needs to be improved. 
*/

#include "Patch.h"
#include "FastFourierTransform.h"
#include "VoltsPerOctave.h"
#include "custom_dsp.h"

#define WAVETABLE_SIZE 1024


int getFreqIndex(float freq, int fftsize, int samplerate)
{
    int binindex = round(freq * fftsize / samplerate);
    return binindex;
}

class FFTOscPatch : public Patch
{
private:
    int sr;
    int blocksize;
    int fftsize;
    int phase;
    int ix, previousIx;
    FastFourierTransform fft;
    ComplexFloatArray freqdomain;
    FloatArray currTable;
    FloatArray nextTable;

    int nyqvistIndex;
    VoltsPerOctave hz;
    float fade;
    float fadeStep;
    bool isFading;
    bool buttonstateB;
public:
    FFTOscPatch()
    {
        sr = getSampleRate();
        blocksize = getBlockSize();
        fftsize = WAVETABLE_SIZE;
        phase = 0;
        // Wavetables
        currTable = FloatArray::create(fftsize);
        nextTable = FloatArray::create(fftsize);
        currTable.clear();
        nextTable.clear();        
        freqdomain = ComplexFloatArray::create(fftsize);
        fft.init(fftsize);
        ix = 0;
        previousIx = 0;
        nyqvistIndex = fftsize / 2;
        // Fading
        fade = 1.0f;
        fadeStep = 1.0f / (0.02f * sr); // 20 ms fade
        isFading = false;
        buttonstateA = false;
        registerParameter(PARAMETER_A, "Tuning");
        registerParameter(PARAMETER_B, "Octave");
        registerParameter(PARAMETER_C, "Shape");
        registerParameter(PARAMETER_D, "Even");
    }

    ~FFTOscPatch()
    {
        FloatArray::destroy(currTable);
        FloatArray::destroy(nextTable);
        ComplexFloatArray::destroy(freqdomain);
    }

    void generateTable()
    {
        int maxharmonic = DSY_MIN(sr / (2 * fundamental) - 1, nyqvistIndex);

        nextTable.clear();
        freqdomain.clear();
        for (int k = 1; k < maxharmonic; k++) {
            float freq = k * fundamental;
            float magnitude = fftsize / (2.f * pow(k, shape));
            int ix = getFreqIndex(freq, fftsize, sr);
            // Check if the harmonic is even
            if (k % 2 == 0)
                magnitude *= evens;
            freqdomain[ix].setMagnitude(magnitude);
            freqdomain[fftsize - ix].setMagnitude(magnitude);
        }
        fft.ifft(freqdomain, nextTable);
        previousIx = ix;
        fade = 0.0f;
        isFading = true;
    }

    void processAudio(AudioBuffer &buffer)
    {
        float tune = getParameterValue(PARAMETER_A)*2.0 - 1.0;
        int octave = round(getParameterValue(PARAMETER_B)*8) - 4;
        float shape = 5.f * (1.0f - getParameterValue(PARAMETER_C)) + 0.1f;
        float evens = getParameterValue(PARAMETER_D);

        FloatArray left = buffer.getSamples(LEFT_CHANNEL);
        // Get the frequency based on the LEFT IN CV input and
        // tune + octave parameters
        hz.setTune(tune + octave);
        float fundamental = hz.getFrequency(left[0]);
        int ix = getFreqIndex(fundamental, fftsize, sr);

        // TODO: Trigger wavetable generation on button press.
        // TODO: Scan wavetable according to the current pitch.

        for(int n = 0; n < blocksize; n++)
        {
            float a = currTable[phase];
            float b = nextTable[phase];
            if(isFading)
            {
                left[n] = a * (1.0f - fade) + b * fade;
                fade += fadeStep;
                if(fade >= 1.0f)
                {
                    fade = 1.0f;
                    isFading = false;
                    currTable.copyFrom(nextTable);
                }
            }
            else
            {
                left[n] = a;
            }
            phase++;
            if(phase >= fftsize)
                phase = 0;
        }
    }
};

#endif // __FFTOscPatch_hpp__