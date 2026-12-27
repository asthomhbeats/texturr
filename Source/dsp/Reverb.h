// Reverb propia: predelay, difusion por paso-todo y red de 8 lineas
// realimentadas (matriz de Hadamard) con amortiguacion y modulacion.
#pragma once

#include "Biquad.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace texturr
{

struct ReverbParams
{
    float decaySeconds = 3.0f;
    float size         = 0.5f;   // 0..1
    float predelayMs   = 20.0f;
    float modulation   = 0.3f;   // 0..1
    float damping      = 0.5f;   // 0..1: cuanto antes se apagan los agudos
    float lowCutHz     = 20.0f;  // paso alto de la cola
    float highCutHz    = 20000.0f;   // paso bajo de la cola
    int   mode         = 2;      // 0 Room, 1 Plate, 2 Hall
    int   colour       = 0;      // 0 brillante, 1 oscuro, 2 vintage
};

class Reverb
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        for (auto& line : lines)
            line.data.assign (static_cast<std::size_t> (sr * 0.2) + 8, 0.0f);
        for (int c = 0; c < 2; ++c)
        {
            predelay[c].data.assign (static_cast<std::size_t> (sr * 0.3) + 8, 0.0f);
            for (int a = 0; a < 4; ++a)
            {
                const double ms[2][4] = { { 4.7, 3.6, 12.7, 9.3 }, { 4.9, 3.4, 13.1, 8.9 } };
                allpass[c][a].data.assign (static_cast<std::size_t> (ms[c][a] * 0.001 * sr) + 1, 0.0f);
            }
        }
        reset();
    }

    void reset()
    {
        auto clear = [] (Line& l) { std::fill (l.data.begin(), l.data.end(), 0.0f); l.write = 0; };
        for (auto& line : lines) clear (line);
        for (auto& line : predelay) clear (line);
        for (auto& side : allpass) for (auto& a : side) clear (a);
        damp = {};
        length = {};
        inputFilter = {};
        phase = 0.0;
        lowPass.reset();
        highPass.reset();
        lastLowCut = lastHighCut = -1.0f;
    }

    void process (float inL, float inR, const ReverbParams& p, float& outL, float& outR)
    {
        static constexpr double base[3][8] = {   // milisegundos, sin factores comunes
            { 11.3, 13.9, 16.7, 19.1, 22.3, 25.9, 29.3, 31.7 },
            { 21.7, 26.3, 29.9, 34.1, 39.7, 43.3, 49.1, 53.9 },
            { 43.7, 53.3, 61.9, 71.3, 79.9, 89.1, 97.3, 107.9 } };
        const int mode = std::clamp (p.mode, 0, 2);
        const double diffusion = mode == 1 ? 0.72 : mode == 2 ? 0.62 : 0.55;
        // damping 0.5 deja el color tal cual; hacia 0 mas brillo, hacia 1 mas apagado
        const double cutoff = std::min (0.45 * sr, (p.colour == 0 ? 11000.0 : p.colour == 1 ? 2800.0 : 5500.0)
                                                      * std::pow (2.0, 4.0 * (0.5 - p.damping)));
        const float damping = static_cast<float> (std::exp (-6.283185307179586 * cutoff / sr));
        const double depth = (p.modulation * (p.colour == 2 ? 1.6 : 1.0)) * 0.0006 * sr;

        float in[2] = { inL, inR };
        for (int c = 0; c < 2; ++c)
        {
            auto& pre = predelay[c];
            pre.data[pre.write] = in[c];
            const auto back = static_cast<std::size_t> (std::clamp (p.predelayMs * 0.001 * sr, 0.0, 0.28 * sr));
            float x = pre.data[(pre.write + pre.data.size() - back) % pre.data.size()];
            pre.write = (pre.write + 1) % pre.data.size();

            if (p.colour == 2)   // vintage: entrada con menos ancho de banda
                x = inputFilter[static_cast<std::size_t> (c)] += 0.55f * (x - inputFilter[static_cast<std::size_t> (c)]);

            for (auto& a : allpass[c])
            {
                const float delayed = a.data[a.write];
                const float g = static_cast<float> (diffusion);
                const float v = x + g * delayed;
                a.data[a.write] = v;
                x = delayed - g * v;
                a.write = (a.write + 1) % a.data.size();
            }
            in[c] = x;
        }

        phase += 1.0 / sr;
        std::array<float, 8> out {};
        for (std::size_t i = 0; i < 8; ++i)
        {
            auto& line = lines[i];
            const double wanted = base[mode][i] * (0.55 + 0.9 * p.size) * 0.001 * sr;
            if (length[i] <= 0.0)
                length[i] = wanted;
            length[i] += (wanted - length[i]) * (1.0 - std::exp (-1.0 / (0.15 * sr)));

            const double wobble = depth * std::sin (6.283185307179586 * phase * (0.21 + 0.13 * static_cast<double> (i)));
            const double delay = std::clamp (length[i] + wobble, 4.0, static_cast<double> (line.data.size() - 4));
            double pos = static_cast<double> (line.write) - delay;
            if (pos < 0.0)
                pos += static_cast<double> (line.data.size());
            const auto at = static_cast<std::size_t> (pos);
            const auto frac = static_cast<float> (pos - static_cast<double> (at));
            const float a = line.data[at % line.data.size()];
            const float sample = a + frac * (line.data[(at + 1) % line.data.size()] - a);

            damp[i] = sample + damping * (damp[i] - sample);
            // Ganancia para caer 60 dB en decaySeconds
            const float gain = static_cast<float> (std::pow (10.0, -3.0 * length[i] / (sr * std::max (0.1f, p.decaySeconds))));
            out[i] = damp[i] * gain;
        }

        if (std::abs (p.lowCutHz - lastLowCut) > 0.01f)
            highPass.setHighPass (sr, lastLowCut = p.lowCutHz);
        if (std::abs (p.highCutHz - lastHighCut) > 0.01f)
            lowPass.setLowPass (sr, lastHighCut = p.highCutHz);
        outL = lowPass.process (0, highPass.process (0, 0.35f * (out[0] - out[2] + out[4] - out[6])));
        outR = lowPass.process (1, highPass.process (1, 0.35f * (out[1] - out[3] + out[5] - out[7])));

        // Hadamard 8x8 (ortogonal tras dividir por raiz de 8)
        for (std::size_t half = 1; half < 8; half <<= 1)
            for (std::size_t i = 0; i < 8; i += 2 * half)
                for (std::size_t j = i; j < i + half; ++j)
                {
                    const float a = out[j], b = out[j + half];
                    out[j] = a + b;
                    out[j + half] = a - b;
                }

        for (std::size_t i = 0; i < 8; ++i)
        {
            auto& line = lines[i];
            line.data[line.write] = 0.35355339f * out[i] + 0.5f * in[i & 1];
            line.write = (line.write + 1) % line.data.size();
        }
    }

private:
    struct Line { std::vector<float> data; std::size_t write = 0; };

    std::array<Line, 8> lines;
    Line predelay[2];
    Line allpass[2][4];
    std::array<float, 8> damp {};
    std::array<double, 8> length {};
    std::array<float, 2> inputFilter {};
    Biquad lowPass, highPass;
    float lastLowCut = -1.0f, lastHighCut = -1.0f;
    double sr = 44100.0, phase = 0.0;
};

} // namespace texturr
