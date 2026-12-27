// Secuenciador de 16 pasos: cada paso aplica un efecto a toda la senal.
// Sin dependencias de JUCE; solo asigna memoria en prepare().
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace texturr
{

enum class StepFx { off, stutter, repeat, reverse, tapeStop, octaveDown, octaveUp, gate, crush, sweep, count };

class StepSequencer
{
public:
    static constexpr int numSteps = 16;

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        std::size_t size = 1;
        while (size < static_cast<std::size_t> (sr * 4.0))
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
        written = 0;
        stepIndex = -1;
        age = 0;
        held = {};
        low = {};
        holdCount = 0;
    }

    // position: paso absoluto con decimales (0 = inicio). stepSamples: duracion de un paso.
    void process (float& left, float& right, double position, double stepSamples,
                  const std::array<StepFx, numSteps>& pattern, float mix)
    {
        buffer[0][written & mask] = left;
        buffer[1][written & mask] = right;

        const auto index = static_cast<long long> (std::floor (position));
        if (index != stepIndex)
        {
            stepIndex = index;
            start = written;
            age = 0;
            stopPosition = 0.0;
        }

        const int step = static_cast<int> (((index % numSteps) + numSteps) % numSteps);
        const StepFx fx = pattern[static_cast<std::size_t> (step)];
        const double length = std::clamp (stepSamples, 64.0, 1.5 * sr);

        if (fx != StepFx::off)
        {
            const double into = (position - std::floor (position)) * length;
            const double fade = 0.003 * sr;
            // Entrada y salida suaves para que no haya chasquidos entre pasos
            const float g = mix * static_cast<float> (std::clamp (std::min (into, length - into) / fade, 0.0, 1.0));
            float outL = left, outR = right;
            render (fx, length, into, outL, outR);
            left += g * (outL - left);
            right += g * (outR - right);
        }

        ++written;
        ++age;
    }

private:
    void render (StepFx fx, double length, double into, float& l, float& r)
    {
        const double before = static_cast<double> (start) - length;   // inicio del paso anterior
        const double t = static_cast<double> (age);
        const double edge = 0.002 * sr;
        auto loop = [&] (double from, double size, double at)
        {
            const double x = std::fmod (at, size);
            const float w = static_cast<float> (std::clamp (std::min (x, size - x) / edge, 0.0, 1.0));
            l = w * read (0, from + x);
            r = w * read (1, from + x);
        };

        switch (fx)
        {
            case StepFx::stutter:    loop (static_cast<double> (start) - length / 4.0, length / 4.0, t); break;
            case StepFx::repeat:     loop (before, length, t); break;
            case StepFx::reverse:
            {
                const double x = std::fmod (t, length);
                l = read (0, static_cast<double> (start) - 1.0 - x);
                r = read (1, static_cast<double> (start) - 1.0 - x);
                break;
            }
            case StepFx::tapeStop:
            {
                stopPosition += std::max (0.0, 1.0 - into / length);
                const double at = std::min (static_cast<double> (start) + stopPosition, static_cast<double> (written));
                l = read (0, at);
                r = read (1, at);
                break;
            }
            case StepFx::octaveDown: loop (before, length, 0.5 * t); break;
            case StepFx::octaveUp:   loop (before, length, 2.0 * t); break;
            case StepFx::gate:
            {
                const double x = std::fmod (into, length / 4.0), on = length / 8.0;
                const float w = static_cast<float> (std::clamp (std::min (x, on - x) / edge, 0.0, 1.0));
                l *= w;
                r *= w;
                break;
            }
            case StepFx::crush:
            {
                if (holdCount-- <= 0)
                {
                    holdCount = static_cast<int> (sr / 7000.0);
                    held = { std::round (l * 24.0f) / 24.0f, std::round (r * 24.0f) / 24.0f };
                }
                l = held[0];
                r = held[1];
                break;
            }
            case StepFx::sweep:
            {
                // Paso bajo de un polo que se cierra de 12 kHz a 200 Hz
                const double hz = 12000.0 * std::pow (200.0 / 12000.0, into / length);
                const float c = static_cast<float> (1.0 - std::exp (-6.283185307179586 * hz / sr));
                low[0] += c * (l - low[0]);
                low[1] += c * (r - low[1]);
                l = low[0];
                r = low[1];
                break;
            }
            case StepFx::off:
            case StepFx::count:      break;
        }
    }

    float read (int channel, double pos) const
    {
        pos = std::max (0.0, pos);
        const auto i = static_cast<std::size_t> (pos);
        const auto frac = static_cast<float> (pos - static_cast<double> (i));
        const auto& b = buffer[channel];
        const float a = b[i & mask];
        return i >= written ? a : a + frac * (b[(i + 1) & mask] - a);
    }

    std::vector<float> buffer[2];
    std::size_t mask = 0, written = 0, start = 0;
    long long stepIndex = -1;
    int age = 0, holdCount = 0;
    double sr = 44100.0, stopPosition = 0.0;
    std::array<float, 2> held {}, low {};
};

} // namespace texturr
