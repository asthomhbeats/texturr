// Paso bajo de 12 dB/oct (formulas RBJ), forma directa I, estado propio.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace texturr
{

class LowPass
{
public:
    void reset() { state = {}; }

    void setCutoff (double sampleRate, double hz)
    {
        const double f = std::min (hz, 0.45 * sampleRate);   // lejos de Nyquist
        const double w = 2.0 * 3.14159265358979323846 * f / sampleRate;
        const double alpha = std::sin (w) / (2.0 * 0.70710678118654752);
        const double c = std::cos (w);
        const double a0 = 1.0 + alpha;

        b0 = static_cast<float> ((1.0 - c) * 0.5 / a0);
        b1 = static_cast<float> ((1.0 - c) / a0);
        b2 = b0;
        a1 = static_cast<float> (-2.0 * c / a0);
        a2 = static_cast<float> ((1.0 - alpha) / a0);
    }

    float process (int channel, float x)
    {
        auto& s = state[static_cast<std::size_t> (channel)];
        const float y = b0 * x + b1 * s.x1 + b2 * s.x2 - a1 * s.y1 - a2 * s.y2;
        s.x2 = s.x1;  s.x1 = x;
        s.y2 = s.y1;  s.y1 = y;
        return y;
    }

private:
    struct State { float x1 = 0, x2 = 0, y1 = 0, y2 = 0; };
    std::array<State, 2> state {};
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
};

} // namespace texturr
