// Chorus de dos lineas BBD al estilo Juno-60: una sola entrada mono, y los
// lados izquierdo y derecho modulados en sentido contrario.
// Sin dependencias de JUCE; solo asigna memoria en prepare().
#pragma once

#include "Biquad.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace texturr
{

class Chorus
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        std::size_t size = 1;
        while (size < static_cast<std::size_t> (sr * 0.02))
            size <<= 1;
        buffer.assign (size, 0.0f);
        mask = size - 1;
        reset();
    }

    void reset()
    {
        std::fill (buffer.begin(), buffer.end(), 0.0f);
        input.reset();
        output.reset();
        input.setLowPass (sr, 9000.0);     // el ancho de banda limitado del BBD
        output.setLowPass (sr, 9000.0);
        write = 0;
        phase = 0.0;
    }

    // mode: 0 = I, 1 = II, 2 = I+II. amount 0..1
    void process (float& left, float& right, int mode, float amount)
    {
        const float mono = input.process (0, 0.5f * (left + right));
        buffer[write] = mono;

        const double rate = mode == 0 ? 0.513 : mode == 1 ? 0.863 : 9.75;
        phase += rate / sr;
        phase -= std::floor (phase);

        double lfo, centre, depth;
        if (mode == 2)
        {
            lfo = std::sin (6.283185307179586 * phase);
            centre = 3.5;  depth = 0.2;
        }
        else
        {
            lfo = 1.0 - 4.0 * std::fabs (phase - 0.5);   // triangulo
            centre = 3.505;  depth = 1.845;              // 1.66 a 5.35 ms
        }

        const float wetL = output.process (0, read ((centre + depth * lfo) * 0.001 * sr));
        const float wetR = output.process (1, read ((centre - depth * lfo) * 0.001 * sr));
        write = (write + 1) & mask;

        const float dry = 1.0f - 0.3f * amount;
        const float wet = 0.85f * amount;
        left = dry * left + wet * wetL;
        right = dry * right + wet * wetR;
    }

private:
    float read (double delay) const
    {
        double pos = static_cast<double> (write) - delay;
        if (pos < 0.0)
            pos += static_cast<double> (mask + 1);
        const auto i = static_cast<std::size_t> (pos);
        const auto frac = static_cast<float> (pos - static_cast<double> (i));
        const float a = buffer[i & mask];
        return a + frac * (buffer[(i + 1) & mask] - a);
    }

    std::vector<float> buffer;
    Biquad input, output;
    std::size_t mask = 0, write = 0;
    double sr = 44100.0, phase = 0.0;
};

} // namespace texturr
