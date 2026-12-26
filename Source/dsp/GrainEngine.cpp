#include "GrainEngine.h"

#include <algorithm>
#include <cmath>

namespace texturr
{

void GrainEngine::prepare (double sampleRate)
{
    sr = sampleRate;

    // Tamano potencia de 2 para indexar con mascara
    std::size_t size = 1;
    while (size < static_cast<std::size_t> (sr * bufferSeconds))
        size <<= 1;

    left.assign (size, 0.0f);
    right.assign (size, 0.0f);
    mask = size - 1;

    for (int i = 0; i <= tableSize; ++i)
        hann[static_cast<std::size_t> (i)] = static_cast<float> (
            0.5 - 0.5 * std::cos (2.0 * 3.14159265358979323846 * i / tableSize));

    reset();
}

void GrainEngine::reset()
{
    std::fill (left.begin(), left.end(), 0.0f);
    std::fill (right.begin(), right.end(), 0.0f);
    for (auto& v : voices)
        v.active = false;
    writePos = 0;
    spawnPhase = 1.0;   // el primer grano nace en la primera muestra
}

int GrainEngine::activeVoices() const
{
    return static_cast<int> (std::count_if (voices.begin(), voices.end(),
                                            [] (const Voice& v) { return v.active; }));
}

void GrainEngine::spawn (float sizeMs, float ratio)
{
    for (auto& v : voices)
    {
        if (v.active)
            continue;

        v.duration = std::max (2, static_cast<int> (sizeMs * 0.001 * sr));
        v.ratio = ratio;
        v.age = 0;

        // Con ratio > 1 la lectura avanza mas rapido que la escritura y
        // recorta (ratio - 1) * duracion muestras de distancia. Se empieza
        // lo bastante atras para que nunca la alcance. El margen de 4 muestras
        // cubre tambien la interpolacion.
        const double lookback = std::max (1.0, static_cast<double> (ratio) - 1.0) * v.duration + 4.0;

        v.readPos = static_cast<double> (writePos) - lookback;
        if (v.readPos < 0.0)
            v.readPos += static_cast<double> (mask + 1);

        v.active = true;
        return;
    }
    // Sin voces libres: se omite el grano
}

float GrainEngine::read (const std::vector<float>& data, double pos) const
{
    const auto i = static_cast<std::size_t> (pos);
    const auto frac = static_cast<float> (pos - static_cast<double> (i));
    const float a = data[i & mask];
    const float b = data[(i + 1) & mask];
    return a + frac * (b - a);
}

float GrainEngine::window (double phase) const
{
    const double x = phase * tableSize;
    const auto i = std::min (static_cast<int> (x), tableSize - 1);
    const auto frac = static_cast<float> (x - i);
    const auto idx = static_cast<std::size_t> (i);
    return hann[idx] + frac * (hann[idx + 1] - hann[idx]);
}

void GrainEngine::process (float inL, float inR,
                           float sizeMs, float density, float ratio,
                           float& outL, float& outR)
{
    left[writePos] = inL;
    right[writePos] = inR;

    // Disparo a intervalo regular. El acumulador admite intervalos
    // fraccionarios y cambios de densidad sin saltos.
    if (spawnPhase >= 1.0)
    {
        spawnPhase -= std::floor (spawnPhase);
        spawn (sizeMs, ratio);
    }
    spawnPhase += density / sr;

    float sumL = 0.0f, sumR = 0.0f;
    const auto length = static_cast<double> (mask + 1);

    for (auto& v : voices)
    {
        if (! v.active)
            continue;

        const float w = window (static_cast<double> (v.age) / v.duration);
        sumL += w * read (left, v.readPos);
        sumR += w * read (right, v.readPos);

        v.readPos += v.ratio;
        if (v.readPos >= length)
            v.readPos -= length;

        if (++v.age >= v.duration)
            v.active = false;
    }

    // Compensacion 1/sqrt(N), con N = solapamiento esperado
    const float overlap = density * sizeMs * 0.001f;
    const float gain = 1.0f / std::sqrt (std::max (1.0f, overlap));

    outL = sumL * gain;
    outR = sumR * gain;

    writePos = (writePos + 1) & mask;
}

} // namespace texturr
