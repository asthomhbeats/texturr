// Motor granular: buffer circular + reserva fija de voces.
// Sin dependencias de JUCE. No asigna memoria fuera de prepare().
#pragma once

#include <array>
#include <cstddef>
#include <vector>

namespace texturr
{

class GrainEngine
{
public:
    static constexpr int    maxVoices     = 64;   // 100 granos/s x 0.5 s = 50 voces
    static constexpr double bufferSeconds = 5.0;

    void prepare (double sampleRate);
    void reset();

    // Procesa una muestra estereo y devuelve solo la senal procesada (wet).
    // sizeMs, density (granos/s) y ratio se leen al nacer cada grano.
    void process (float inL, float inR,
                  float sizeMs, float density, float ratio,
                  float& outL, float& outR);

    int activeVoices() const;

private:
    struct Voice
    {
        bool   active   = false;
        double readPos  = 0.0;
        double ratio    = 1.0;
        int    age      = 0;
        int    duration = 1;
    };

    void  spawn (float sizeMs, float ratio);
    float read (const std::vector<float>& data, double pos) const;
    float window (double phase) const;

    static constexpr int tableSize = 1024;
    std::array<float, tableSize + 1> hann {};
    std::array<Voice, maxVoices> voices {};
    std::vector<float> left, right;
    std::size_t mask = 0;
    std::size_t writePos = 0;
    double sr = 44100.0;
    double spawnPhase = 1.0;
};

} // namespace texturr
