// LFO, seguidor de envolvente y aleatorio suavizado. Sin dependencias.
#pragma once

#include <algorithm>
#include <cmath>

namespace texturr
{

struct Lfo
{
    double phase = 0.0;

    // shape: 0 seno, 1 triangulo, 2 cuadrada. Devuelve [-1, 1]
    float next (double cyclesAdvanced, int shape)
    {
        const double p = phase;
        phase += cyclesAdvanced;
        phase -= std::floor (phase);
        if (shape == 1) return static_cast<float> (1.0 - 4.0 * std::fabs (p - 0.5));
        if (shape == 2) return p < 0.5 ? 1.0f : -1.0f;
        return static_cast<float> (std::sin (2.0 * 3.14159265358979323846 * p));
    }
};

struct Follower
{
    float level = 0.0f;

    float next (float input, double sampleRate, float attackMs, float releaseMs)
    {
        const float x = std::fabs (input);
        const float ms = x > level ? attackMs : releaseMs;
        const float c = static_cast<float> (std::exp (-1.0 / (0.001 * ms * sampleRate)));
        level = x + c * (level - x);
        return std::min (1.0f, level);
    }
};

struct RandomWalk
{
    double phase = 1.0;
    unsigned seed = 0x7a3c91u;
    float target = 0.0f, value = 0.0f;

    // smooth 0 = escalones, 1 = muy suave. Devuelve [-1, 1]
    float next (double cyclesAdvanced, float smooth, double secondsAdvanced)
    {
        phase += cyclesAdvanced;
        if (phase >= 1.0)
        {
            phase -= std::floor (phase);
            seed ^= seed << 13;  seed ^= seed >> 17;  seed ^= seed << 5;
            target = static_cast<float> (seed >> 8) * (2.0f / 16777216.0f) - 1.0f;
        }
        const double tau = 0.001 + 0.5 * smooth * smooth;
        value += static_cast<float> (1.0 - std::exp (-secondsAdvanced / tau)) * (target - value);
        return value;
    }
};

} // namespace texturr
