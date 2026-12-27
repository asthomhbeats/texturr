// Delay estereo propio: limpio, cinta y analogico, con ping-pong y wow.
// Sin dependencias; solo asigna memoria en prepare().
#pragma once

#include "Biquad.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace texturr
{

struct DelayParams
{
    float timeMs   = 350.0f;
    float feedback = 0.4f;     // 0..0.95
    float toneHz   = 6000.0f;  // paso bajo de las repeticiones
    float lowCutHz = 20.0f;    // paso alto de las repeticiones
    float wow      = 0.2f;     // 0..1
    int   style    = 0;        // 0 limpio, 1 cinta, 2 analogico
    bool  pingPong = false;
};

class Delay
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        std::size_t size = 1;
        while (size < static_cast<std::size_t> (sr * 2.6))
            size <<= 1;
        for (auto& b : buffer)
            b.assign (size, 0.0f);
        mask = size - 1;
        reset();
    }

    void reset()
    {
        for (auto& b : buffer)
            std::fill (b.begin(), b.end(), 0.0f);
        lowPass.reset();
        highPass.reset();
        write = 0;
        current = -1.0;
        wowPhase = flutterPhase = 0.0;
        lastTone = lastLowCut = -1.0f;
        lastStyle = -1;
    }

    // Devuelve solo las repeticiones
    void process (float inL, float inR, const DelayParams& p, float& outL, float& outR)
    {
        const double target = std::clamp (p.timeMs * 0.001 * sr, 8.0, 2.4 * sr);
        if (current < 0.0)
            current = target;
        current += (target - current) * (1.0 - std::exp (-1.0 / (0.12 * sr)));   // cambio de tiempo suave

        const float tone = p.style == 2 ? p.toneHz * 0.45f : p.toneHz;
        if (std::abs (tone - lastTone) > 0.01f || std::abs (p.lowCutHz - lastLowCut) > 0.01f || p.style != lastStyle)
        {
            lowPass.setLowPass (sr, tone);
            highPass.setHighPass (sr, std::max (p.style == 0 ? 20.0f : 110.0f, p.lowCutHz));
            lastLowCut = p.lowCutHz;
            lastTone = tone;
            lastStyle = p.style;
        }

        wowPhase += 0.6 / sr;      wowPhase -= std::floor (wowPhase);
        flutterPhase += 6.3 / sr;  flutterPhase -= std::floor (flutterPhase);
        const double depth = p.wow * (p.style == 1 ? 1.6 : 1.0) * sr * 0.001;
        const double wobble = depth * (2.5 * std::sin (6.283185307179586 * wowPhase)
                                       + 0.18 * std::sin (6.283185307179586 * flutterPhase));
        const double delay = std::max (4.0, current + wobble);

        // Los filtros actuan desde la primera repeticion y se acumulan en el lazo
        outL = highPass.process (0, lowPass.process (0, read (0, delay)));
        outR = highPass.process (1, lowPass.process (1, read (1, delay)));

        float backL = outL;
        float backR = outR;
        if (p.style != 0)
        {
            const float push = p.style == 2 ? 2.2f : 1.4f;
            backL = std::tanh (push * backL) / push;
            backR = std::tanh (push * backR) / push;
        }

        if (p.pingPong)
        {
            buffer[0][write] = 0.5f * (inL + inR) + p.feedback * backR;
            buffer[1][write] = p.feedback * backL;
        }
        else
        {
            buffer[0][write] = inL + p.feedback * backL;
            buffer[1][write] = inR + p.feedback * backR;
        }
        write = (write + 1) & mask;
    }

private:
    float read (int channel, double delay) const
    {
        double pos = static_cast<double> (write) - delay;
        if (pos < 0.0)
            pos += static_cast<double> (mask + 1);
        const auto i = static_cast<std::size_t> (pos);
        const auto frac = static_cast<float> (pos - static_cast<double> (i));
        const auto& b = buffer[channel];
        const float a = b[i & mask];
        return a + frac * (b[(i + 1) & mask] - a);
    }

    std::vector<float> buffer[2];
    Biquad lowPass, highPass;
    std::size_t mask = 0, write = 0;
    double sr = 44100.0, current = -1.0, wowPhase = 0.0, flutterPhase = 0.0;
    float lastTone = -1.0f, lastLowCut = -1.0f;
    int lastStyle = -1;
};

} // namespace texturr
