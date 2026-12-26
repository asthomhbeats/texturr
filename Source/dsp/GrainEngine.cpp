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
    nextSpawn = 1.0;
    spawnPhase = 1.0;   // el primer grano nace en la primera muestra
    seed = startSeed;
    highPass.reset();
    lowPass.reset();
    lastHp = lastLp = -1.0f;
    fbL = fbR = 0.0f;
}

int GrainEngine::activeVoices() const
{
    return static_cast<int> (std::count_if (voices.begin(), voices.end(),
                                            [] (const Voice& v) { return v.active; }));
}

float GrainEngine::random()
{
    seed ^= seed << 13;   // xorshift32: sin asignaciones ni estado oculto
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return static_cast<float> (seed >> 8) * (1.0f / 16777216.0f);
}

void GrainEngine::spawn (const GrainParams& p)
{
    if (activeVoices() >= std::min (p.voiceLimit, maxVoices))
        return;

    for (auto& v : voices)
    {
        if (v.active)
            continue;

        v.duration = std::max (2, static_cast<int> (p.sizeMs * 0.001 * sr));
        v.age = 0;

        float semis = p.pitch + p.pitchRandom * (2.0f * random() - 1.0f);
        semis = std::clamp (quantise (semis, p.scale), -24.0f, 24.0f);
        const double ratio = std::exp2 (semis / 12.0);
        const bool backwards = random() < p.reverse;
        v.step = backwards ? -ratio : ratio;

        // Distancia a la cabeza de escritura:
        //  - adelante: se acorta si ratio > 1, asi que se empieza mas atras
        //  - reverse: crece (1 + ratio) por muestra
        // Se limita para no salir nunca del buffer.
        const double d = v.duration;
        // Con freeze la cabeza no avanza: la distancia cambia solo por la lectura
        const double minimum = (backwards ? 0.0 : (p.freeze ? ratio : std::max (1.0, ratio - 1.0)) * d) + 4.0;
        const double growth = backwards ? ((p.freeze ? 0.0 : 1.0) + ratio) * d
                                        : (p.freeze ? 0.0 : std::max (0.0, 1.0 - ratio) * d);
        const double maximum = static_cast<double> (mask + 1) - growth - 8.0;
        const double extra = (p.offsetMs + p.sprayMs * random()) * 0.001 * sr;
        const double lookback = std::min (minimum + extra, maximum);

        v.readPos = static_cast<double> (writePos) - lookback;
        if (v.readPos < 0.0)
            v.readPos += static_cast<double> (mask + 1);

        // Paneo de potencia constante, con ganancia 1 en el centro
        const double angle = (p.spread * (2.0 * random() - 1.0) + 1.0) * 0.25 * 3.14159265358979323846;
        v.gainL = static_cast<float> (1.4142135623730951 * std::cos (angle));
        v.gainR = static_cast<float> (1.4142135623730951 * std::sin (angle));
        v.taper = 1.0f - 0.9f * p.shape;

        v.active = true;
        last = { static_cast<float> (lookback / sr), semis, static_cast<float> (d / sr) };
        ++spawns;
        return;
    }
}

float GrainEngine::read (const std::vector<float>& data, double pos) const
{
    const auto i = static_cast<std::size_t> (pos);
    const auto frac = static_cast<float> (pos - static_cast<double> (i));
    const float a = data[i & mask];
    const float b = data[(i + 1) & mask];
    return a + frac * (b - a);
}

float GrainEngine::window (double phase, double taper) const
{
    // Distancia al borde mas cercano, medida en unidades de fundido
    const double edge = std::min (phase, 1.0 - phase) / taper;
    const double x = std::min (edge, 0.5) * tableSize;
    const auto i = std::min (static_cast<int> (x), tableSize - 1);
    const auto frac = static_cast<float> (x - i);
    const auto idx = static_cast<std::size_t> (i);
    return hann[idx] + frac * (hann[idx + 1] - hann[idx]);
}

void GrainEngine::process (float inL, float inR, const GrainParams& p,
                           float& outL, float& outR)
{
    // Lazo: entrada + salida anterior filtrada (HP -> LP -> tanh).
    // tanh acota lo que vuelve al buffer aunque el feedback sea alto.
    if (p.feedbackHp != lastHp) { highPass.setHighPass (sr, p.feedbackHp); lastHp = p.feedbackHp; }
    if (p.feedbackLp != lastLp) { lowPass.setLowPass (sr, p.feedbackLp);   lastLp = p.feedbackLp; }

    const float backL = std::tanh (lowPass.process (0, highPass.process (0, fbL)));
    const float backR = std::tanh (lowPass.process (1, highPass.process (1, fbR)));
    if (! p.freeze)
    {
        left[writePos] = inL + p.feedback * backL;
        right[writePos] = inR + p.feedback * backR;
    }

    if (p.externalClock)
    {
        if (p.trigger)
            spawn (p);
        spawnPhase = 1.0;   // al volver a modo libre dispara enseguida
    }
    else
    {
        // Intervalo regular con acumulador fraccionario
        if (spawnPhase >= nextSpawn)
        {
            spawnPhase -= nextSpawn;
            spawnPhase -= std::floor (spawnPhase);
            // La media sigue siendo 1, asi que la densidad no cambia
            nextSpawn = p.jitter > 0.0f ? 1.0 + 0.9 * p.jitter * (2.0 * random() - 1.0) : 1.0;
            spawn (p);
        }
        spawnPhase += p.density / sr;
    }

    float sumL = 0.0f, sumR = 0.0f;
    const auto length = static_cast<double> (mask + 1);

    for (auto& v : voices)
    {
        if (! v.active)
            continue;

        const float w = window (static_cast<double> (v.age) / v.duration, v.taper);
        sumL += w * v.gainL * read (left, v.readPos);
        sumR += w * v.gainR * read (right, v.readPos);

        v.readPos += v.step;
        if (v.readPos >= length)
            v.readPos -= length;
        else if (v.readPos < 0.0)
            v.readPos += length;

        if (++v.age >= v.duration)
            v.active = false;
    }

    // Compensacion 1/sqrt(N), con N = solapamiento esperado
    const float overlap = std::min (p.density * p.sizeMs * 0.001f, static_cast<float> (p.voiceLimit));
    const float gain = 1.0f / std::sqrt (std::max (1.0f, overlap));

    outL = fbL = sumL * gain;
    outR = fbR = sumR * gain;

    if (! p.freeze)
        writePos = (writePos + 1) & mask;
}

} // namespace texturr
