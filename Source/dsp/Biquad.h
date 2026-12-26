// Biquad multimodo (formulas RBJ), forma directa I, estado propio.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace texturr
{

class Biquad
{
public:
    enum class Type { lowPass = 0, highPass, bandPass };

    void reset() { state = {}; }

    void set (Type type, double sampleRate, double hz, double q = 0.70710678118654752)
    {
        const double f = std::clamp (hz, 10.0, 0.45 * sampleRate);   // lejos de Nyquist
        const double w = 2.0 * 3.14159265358979323846 * f / sampleRate;
        const double alpha = std::sin (w) / (2.0 * q);
        const double c = std::cos (w);
        const double a0 = 1.0 + alpha;
        double n0, n1, n2;

        if (type == Type::lowPass)       { n0 = (1.0 - c) * 0.5; n1 = 1.0 - c;    n2 = n0; }
        else if (type == Type::highPass) { n0 = (1.0 + c) * 0.5; n1 = -(1.0 + c); n2 = n0; }
        else                             { n0 = alpha;           n1 = 0.0;        n2 = -alpha; }

        b0 = static_cast<float> (n0 / a0);
        b1 = static_cast<float> (n1 / a0);
        b2 = static_cast<float> (n2 / a0);
        a1 = static_cast<float> (-2.0 * c / a0);
        a2 = static_cast<float> ((1.0 - alpha) / a0);
    }

    void setLowPass (double sampleRate, double hz)  { set (Type::lowPass, sampleRate, hz); }
    void setHighPass (double sampleRate, double hz) { set (Type::highPass, sampleRate, hz); }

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
