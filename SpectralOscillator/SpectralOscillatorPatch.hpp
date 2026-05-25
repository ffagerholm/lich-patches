#ifndef __SpectralOscillatorPatch_hpp__
#define __SpectralOscillatorPatch_hpp__

/**
AUTHOR:
    (c) 2025 Fredrik Fagerholm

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
    Spectral oscillator patch.

    Parameters:
        PARAMETER_A: Tuning
        PARAMETER_B: Shape
*/


#include "Patch.h"
#include "FastFourierTransform.h"
#include "Window.h"
#include "VoltsPerOctave.h"


int getFreqIndex(float freq, int fftsize, int samplerate)
{
    int binindex = round(freq * fftsize / samplerate);
    return binindex;
}

class SpectralOscillatorPatch : public Patch
{
private:
    int blocksize;
    int fftsize;
    FastFourierTransform fft;
    FloatArray timedomain;
    ComplexFloatArray freqdomain;
    FloatArray overlap;
    Window outwin;
    float tuning;
    int sr;
    VoltsPerOctave hz;
    bool buttonstateB = false;
    bool evenHarmonics = false;
public:
    SpectralOscillatorPatch()
    {
        blocksize = getBlockSize();
        fftsize = blocksize * 2;
        timedomain = FloatArray::create(fftsize);
        freqdomain = ComplexFloatArray::create(fftsize);
        overlap = FloatArray::create(blocksize);
        fft.init(fftsize);
        outwin = Window::create(Window::TriangularWindow, fftsize);
        timedomain.clear();
        overlap.clear();
        sr = getSampleRate();
        registerParameter(PARAMETER_A, "Tuning");
        registerParameter(PARAMETER_B, "Octave");
        registerParameter(PARAMETER_C, "Shape");
        registerParameter(PARAMETER_D, "Gain");
    }

    void processSpectrum(ComplexFloatArray bins, float fundamental, float shape){
        int maxharmonic = sr / (2 * fundamental) - 1;
        for (int k = 1; k < maxharmonic; k++) {
            float freq = k * fundamental;
            float magnitude = 1 / pow(k, shape);
            int ix = getFreqIndex(freq, blocksize, sr);
            // Create a complex number (default is 0 + 0i)
            ComplexFloat z = ComplexFloat();
            if (ix % 2)
            {                
                // The index is odd
                z.setMagnitude(blocksize * magnitude);
            }
            else if (evenHarmonics)
            {
                // The index is even
                // Add magnitude if evenHarmonics is true
                z.setMagnitude(blocksize * magnitude);
            }
            bins[ix] = z;
            bins[blocksize - ix] = z;
        }
    }

    void processAudio(AudioBuffer &buffer)
    {
        float tune = getParameterValue(PARAMETER_A)*2.0 - 1.0;
        int octave = round(getParameterValue(PARAMETER_B)*8) - 4;
        float shape = 5.f * getParameterValue(PARAMETER_C) + 0.1f;
        float gain = getParameterValue(PARAMETER_D);

        if (isButtonPressed(BUTTON_B) != buttonstateB)
        {
            buttonstateB = isButtonPressed(BUTTON_B);
            if (buttonstateB)
            {
                evenHarmonics = !evenHarmonics;
            }
        }

        if (evenHarmonics)
        {
            setButton(BUTTON_B, false);
        }
        else
        {
            setButton(BUTTON_B, true);
        }
        
        FloatArray left = buffer.getSamples(LEFT_CHANNEL);
        FloatArray right = buffer.getSamples(RIGHT_CHANNEL);
        // Get the frequency based on the parameters and RIGHT IN CV input
        hz.setTune(tune + octave);
        float freq = hz.getFrequency(right[0]);
        // Create the frequency domain singal based on the frequency and shape parameters
        freqdomain.clear();
        processSpectrum(freqdomain.subArray(0, blocksize), freq, shape);
        // Generate the time domain signal by using the inverse fft in the
        // frequency domain signal
        fft.ifft(freqdomain, timedomain);
        // Apply the windowing function to the timedomain signal
        outwin.apply(timedomain);
        // Use the first half of the output and add overlap from the last iteration
        left.copyFrom(timedomain);
        left.add(overlap);
        // Take the latter part of the output and assign it to the overlap for the next iteration.
        overlap.copyFrom(timedomain.subArray(blocksize, blocksize));
        left.multiply(gain);
        right.copyFrom(left);
    }
};

#endif // __SpectralOscillatorPatch_hpp__
