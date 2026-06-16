#ifndef __XYWavetablePatch_hpp__
#define __XYWavetablePatch_hpp__


/**
AUTHOR:
    Copyright (c) 2015 Martin Klang
    Copyright (c) 2026 Fredrik Fagerholm

    Derived from WavetablePatch.hpp by pingdynasty
    https://github.com/pingdynasty/MyPatches/blob/master/WavetablePatch.hpp
LICENSE:
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License version 2, as 
    published by the Free Software Foundation.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program. If not, see <http://www.gnu.org/licenses/>.

DESCRIPTION:
    Two-dimensional wavetable navigable by x and y position, implemented with interpolated DDS.
    Left in: 1v/oct cv and exp fm
    Right in: linear fm

    Parameters on the Befaco Lich module:
        PARAMETER_A Oscilaltor tuning.
        PARAMETER_B X-axis for wavetable.
        PARAMETER_C Y-axis for wavetable.
        PARAMETER_D Gain.

*/

#include "Patch.h"
#include "wavetable.h"

#define WAVETABLE_SIZE 1024

class XYWavetablePatch : public Patch
{
private:
    int acc = 0;
    float waves[3][3][WAVETABLE_SIZE];
    float MSQRT12;
    float fs;

    int32_t calculateIncrement(float exp, float lin)
    {
        float freq = 440 * powf(2, exp) + lin * 200;
        int32_t inc = (int32_t)(freq * WAVETABLE_SIZE * (1 << 22) / fs);
        //  inc <<= 22;
        return inc;
    }

public:
    XYWavetablePatch()
    {
        MSQRT12 = 1.0f / sqrtf(2.0);
        fs = getSampleRate();
        registerParameter(PARAMETER_A, "Tune");
        registerParameter(PARAMETER_B, "X");
        registerParameter(PARAMETER_C, "Y");
        registerParameter(PARAMETER_D, "Gain");
        for (int y = 0; y < 3; ++y)
            for (int i = 0; i < WAVETABLE_SIZE; ++i)
                waves[0][y][i] = i / WAVETABLE_SIZE;
        for (int y = 0; y < 3; ++y)
            for (int i = 0; i < WAVETABLE_SIZE; ++i)
                waves[1][y][i] = sinf(2.0 * M_PI * i / (float)WAVETABLE_SIZE);
        for (int y = 0; y < 3; ++y)
            for (int i = 0; i < WAVETABLE_SIZE; ++i)
                waves[2][y][i] = (WAVETABLE_SIZE - i) / WAVETABLE_SIZE;
    }

    void processAudio(AudioBuffer &buffer)
    {
        float tune = getParameterValue(PARAMETER_A);
        float x = getParameterValue(PARAMETER_B) * 3;
        float y = getParameterValue(PARAMETER_C) * 3;
        float gain = getParameterValue(PARAMETER_D);
        int xLow = floor(x);
        int xHigh = ceil(x);
        int yLow = floor(y);
        int yHigh = ceil(y);
        // calculate distance multipliers
        float x0y0 = 1.0 - sqrtf((x - xLow) * (x - xLow) + (y - yLow) * (y - yLow)) * MSQRT12;
        float x0y1 = 1.0 - sqrtf((x - xLow) * (x - xLow) + (yHigh - y) * (yHigh - y)) * MSQRT12;
        float x1y0 = 1.0 - sqrtf((xHigh - x) * (xHigh - x) + (y - yLow) * (y - yLow)) * MSQRT12;
        float x1y1 = 1.0 - sqrtf((xHigh - x) * (xHigh - x) + (yHigh - y) * (yHigh - y)) * MSQRT12;
        FloatArray cvExp = buffer.getSamples(LEFT_CHANNEL);
        FloatArray cvLin = buffer.getSamples(RIGHT_CHANNEL);
        FloatArray out = buffer.getSamples(LEFT_CHANNEL);
        for (int i = 0; i < buffer.getSize(); ++i)
        {
            int inc = calculateIncrement(cvExp[i] + tune, cvLin[i]);
            int idx = acc >> 22;
            out[i] = x0y0 * waves[xLow][yLow][idx] + x0y1 * waves[xLow][yHigh][idx] +
                     x1y0 * waves[xHigh][yLow][idx] + x1y1 * waves[xHigh][yHigh][idx];
            acc += inc;
        }
        out.multiply(gain);
    }
};


#endif // __XYWavetablePatch_hpp__
