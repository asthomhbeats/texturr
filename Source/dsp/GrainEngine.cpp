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

    // Retardos de difusion (ms), distintos a cada lado para abrir el estereo
    constexpr double ms[2][4] = { { 21.3, 34.7, 52.9, 80.3 }, { 24.1, 38.9, 57.7, 74.9 } };
    for (std::size_t c = 0; c < 2; ++c)
        for (std::size_t a = 0; a < 4; ++a)
            diffusers[c][a].data.assign (static_cast<std::size_t> (ms[c][a] * 0.001 * sr) + 1, 0.0f);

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
    written = 0.0;
    current = {};
    cloudClock = 1.0;
    stepSince = tone = 0;
    step = -1;
    stepNote = stepWhere = 0.0f;
    accented = false;
    accentGain = 1.0f;
    for (auto& side : diffusers)
        for (auto& a : side)
        {
            std::fill (a.data.begin(), a.data.end(), 0.0f);
            a.at = 0;
        }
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
        if (p.smooth > 0.0f)   // alarga los granos para que no queden huecos
            v.duration = std::max (v.duration, static_cast<int> (std::min (2.0, 4.0 * p.smooth / p.density) * sr));
        v.fade = 0;
        v.stops = false;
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

void GrainEngine::slice (const GrainParams& p)
{
    const int period = std::max (64, static_cast<int> (std::clamp (p.sliceMs * 0.001, 0.02, 1.2) * sr));
    const bool boundary = p.externalClock ? p.trigger
                                          : (! current.running || current.since >= current.period);
    if (boundary)
    {
        current.period = period;
        current.since = 0;
        const double size = static_cast<double> (mask + 1);
        const bool stale = written - current.start > 0.6 * size;

        if (! current.running || current.used >= std::max (1, p.repeats) || stale
            || std::abs (current.length - period) > 1.0)
        {
            // Trozo nuevo. El retardo se redondea a trozos enteros para ir a tempo
            const double extra = std::round ((p.offsetMs + p.sprayMs * random()) * 0.001 * sr / period) * period;
            current.created = written;
            current.start = written - std::min (period + extra, 0.5 * size);
            current.length = period;
            current.used = 0;
            current.running = true;
        }
        ++current.used;

        current.kind = 0;
        current.division = 1;
        if (p.mode == LayerMode::glitch && random() < p.chance)
        {
            current.kind = 1 + static_cast<int> (random() * 5.0f);
            if (current.kind == 1)                         // tartamudeo
                current.division = 2 << static_cast<int> (random() * 3.0f);
        }
    }

    const int sub = std::max (32, current.period / current.division);
    if (current.running && current.since % sub == 0 && current.since + sub / 2 < current.period)
        spawnSlice (p);
    ++current.since;
}

void GrainEngine::spawnSlice (const GrainParams& p)
{
    if (p.voiceLimit <= 0)
        return;

    for (auto& v : voices)
    {
        if (v.active)
            continue;

        const int sub = std::max (32, current.period / current.division);
        // shape 0 = fundidos largos (suave), 1 = cortes secos de 2 ms
        const double longest = 0.25 * sub, shortest = 0.002 * sr;
        v.fade = std::max (8, static_cast<int> (std::min (0.5 * sub, longest + (shortest - longest) * p.shape)));
        v.duration = sub + v.fade;
        v.age = 0;

        float semis = p.pitch + p.pitchRandom * (2.0f * random() - 1.0f);
        semis = quantise (semis, p.scale);
        bool backwards = random() < p.reverse;
        v.stops = false;
        if (current.kind == 2) backwards = true;
        if (current.kind == 3) semis += 12.0f;
        if (current.kind == 4) semis -= 12.0f;
        if (current.kind == 5) v.stops = true;
        semis = std::clamp (semis, -24.0f, 24.0f);
        const double ratio = std::exp2 (semis / 12.0);
        v.step = backwards ? -ratio : ratio;

        // Nunca se lee por delante de lo grabado al capturar el trozo
        const double size = static_cast<double> (mask + 1);
        double from = backwards ? std::min (current.start + current.length, current.created - 4.0)
                                : std::min (current.start, current.created - v.duration * ratio - 4.0);
        from = std::max (from, written - 0.9 * size);

        v.readPos = std::fmod (from, size);
        if (v.readPos < 0.0)
            v.readPos += size;

        const double angle = (p.spread * (2.0 * random() - 1.0) + 1.0) * 0.25 * 3.14159265358979323846;
        v.gainL = static_cast<float> (1.4142135623730951 * std::cos (angle));
        v.gainR = static_cast<float> (1.4142135623730951 * std::sin (angle));

        v.active = true;
        last = { static_cast<float> ((written - from) / sr), semis, static_cast<float> (sub / sr) };
        ++spawns;
        return;
    }
}

// Numero fijo en [0, 1) para una frase y un paso: la misma frase suena igual siempre
static float fixedRandom (int phrase, int step, int salt)
{
    auto x = static_cast<unsigned> (phrase * 73856093) ^ static_cast<unsigned> ((step + 1) * 19349663)
             ^ static_cast<unsigned> (salt * 83492791);
    x ^= x >> 16;  x *= 0x7feb352dU;
    x ^= x >> 15;  x *= 0x846ca68bU;
    x ^= x >> 16;
    return static_cast<float> (x >> 8) * (1.0f / 16777216.0f);
}

void GrainEngine::texture (const GrainParams& p)
{
    // Frase de 8 pasos: cada paso fija una nota base y una zona del buffer
    const int period = std::max (64, static_cast<int> (std::clamp (p.sliceMs * 0.001, 0.05, 8.0) * sr));
    const bool advance = p.externalClock ? (p.trigger || step < 0) : (step < 0 || stepSince >= period);
    if (advance)
    {
        step = (step + 1) % 8;
        stepSince = 0;
        constexpr float notes[] = { 0.0f, -5.0f, 7.0f, 5.0f, -7.0f, 2.0f, -2.0f, 3.0f };
        const bool moves = step != 0 && fixedRandom (p.phrase, step, 1) < p.evolve;
        stepNote = moves ? notes[static_cast<int> (fixedRandom (p.phrase, step, 2) * 8.0f)] : 0.0f;
        stepWhere = fixedRandom (p.phrase, step, 3) * p.evolve;
        accented = step == 0 || fixedRandom (p.phrase, step, 4) < 0.35f;
    }
    ++stepSince;

    // Siempre muchos granos solapados: de 4 a 16 segun Density
    const int overlap = static_cast<int> (std::clamp (p.density * 0.4f, 4.0f, 16.0f));
    const double seconds = std::clamp (p.sizeMs * 0.004, 0.15, 2.5);
    if (cloudClock >= 1.0)
    {
        cloudClock -= 1.0;
        spawnTexture (p, overlap);
    }
    cloudClock += overlap / (seconds * sr) * (1.0 + 0.15 * (2.0 * random() - 1.0) * p.evolve);
}

void GrainEngine::spawnTexture (const GrainParams& p, int overlap)
{
    if (activeVoices() >= std::min (p.voiceLimit, maxVoices))
        return;

    // Intervalos de cada acorde, en semitonos
    constexpr int chordTones[8][4] = { { 0, 0, 0, 0 }, { 0, 12, -12, 0 }, { 0, 7, 12, -12 }, { 0, 4, 7, 12 },
                                       { 0, 3, 7, 12 }, { 0, 5, 7, 12 }, { 0, 4, 7, 14 }, { 0, 3, 7, 10 } };

    for (auto& v : voices)
    {
        if (v.active)
            continue;

        // Las notas del acorde se reparten por turnos para que suenen todas
        float semis = p.pitch + stepNote
                      + static_cast<float> (chordTones[std::clamp (p.chord, 0, 7)][tone++ % 4]);
        if (random() < p.shimmer * 0.5f)
            semis += 12.0f;
        semis += p.pitchRandom * (2.0f * random() - 1.0f);
        semis = std::clamp (semis, -24.0f, 24.0f) + 0.12f * (2.0f * random() - 1.0f);   // desafinado leve

        const double ratio = std::exp2 (semis / 12.0);
        const bool backwards = random() < p.reverse;
        v.step = backwards ? -ratio : ratio;

        const double size = static_cast<double> (mask + 1);
        const double d = std::min (std::clamp (p.sizeMs * 0.004, 0.15, 2.5) * sr, 0.4 * size / std::max (1.0, ratio));
        v.duration = std::max (2, static_cast<int> (d));
        v.age = 0;
        v.fade = 0;
        v.stops = false;
        v.taper = 1.0f;

        const double minimum = (backwards ? 0.0 : std::max (p.freeze ? ratio : ratio - 1.0, p.freeze ? 0.0 : 0.05) * d) + 4.0;
        const double growth = backwards ? ((p.freeze ? 0.0 : 1.0) + ratio) * d
                                        : (p.freeze ? 0.0 : std::max (0.0, 1.0 - ratio) * d);
        const double extra = (p.offsetMs + p.sprayMs * random() + 1500.0f * stepWhere) * 0.001 * sr;
        const double lookback = std::min (minimum + extra, size - growth - 8.0);

        v.readPos = static_cast<double> (writePos) - lookback;
        while (v.readPos < 0.0)
            v.readPos += size;

        // Paneo repartido y algo al azar; el nivel baja con el solapamiento
        const double angle = (p.spread * (2.0 * random() - 1.0) + 1.0) * 0.25 * 3.14159265358979323846;
        const double level = 1.4142135623730951 * 1.5 / std::sqrt (static_cast<double> (overlap));
        v.gainL = static_cast<float> (level * std::cos (angle));
        v.gainR = static_cast<float> (level * std::sin (angle));

        v.active = true;
        last = { static_cast<float> (lookback / sr), semis, static_cast<float> (v.duration / sr) };
        ++spawns;
        return;
    }
}

// Cuatro paso-todo en serie por canal: emborronan los ataques sin cambiar el timbre
void GrainEngine::diffuse (float& l, float& r, float amount)
{
    float* channel[2] = { &l, &r };
    const float g = 0.68f;
    for (std::size_t c = 0; c < 2; ++c)
    {
        float x = *channel[c];
        for (auto& a : diffusers[c])
        {
            const float delayed = a.data[a.at];
            const float v = x + g * delayed;
            a.data[a.at] = v;
            x = delayed - g * v;
            a.at = (a.at + 1) % a.data.size();
        }
        *channel[c] += amount * (x - *channel[c]);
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

    if (p.mode == LayerMode::texture)
    {
        current.running = false;
        texture (p);
        spawnPhase = 1.0;
    }
    else if (p.mode != LayerMode::cloud)
    {
        slice (p);
        spawnPhase = 1.0;
    }
    else if (p.externalClock)
    {
        current.running = false;
        if (p.trigger)
            spawn (p);
        spawnPhase = 1.0;   // al volver a modo libre dispara enseguida
    }
    else
    {
        current.running = false;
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

        float w;
        if (v.fade > 0)   // subida y bajada de coseno: dos trozos seguidos suman 1
        {
            const int edge = std::min (v.age, v.duration - v.age);
            w = edge >= v.fade ? 1.0f
                               : hann[static_cast<std::size_t> (tableSize / 2 * edge / v.fade)];
        }
        else
            w = window (static_cast<double> (v.age) / v.duration, v.taper);
        sumL += w * v.gainL * read (left, v.readPos);
        sumR += w * v.gainR * read (right, v.readPos);

        v.readPos += v.stops ? v.step * (1.0 - static_cast<double> (v.age) / v.duration) : v.step;
        if (v.readPos >= length)
            v.readPos -= length;
        else if (v.readPos < 0.0)
            v.readPos += length;

        if (++v.age >= v.duration)
            v.active = false;
    }

    // Compensacion 1/sqrt(N), con N = solapamiento esperado
    const float overlap = std::min (p.density * p.sizeMs * 0.001f, static_cast<float> (p.voiceLimit));
    const float gain = p.mode != LayerMode::cloud ? 1.0f
                     : 1.0f / std::sqrt (std::max (1.0f, std::max (overlap, 4.0f * p.smooth)));

    outL = sumL * gain;
    outR = sumR * gain;
    if (p.mode == LayerMode::texture)
    {
        diffuse (outL, outR, p.blur);

        // Acento: golpe que decae en los pasos fuertes, los demas bajan
        const double since = stepSince / sr;
        const float target = accented ? 1.0f + p.accent * static_cast<float> (0.9 * std::exp (-since / 0.18))
                                      : 1.0f - 0.8f * p.accent;
        accentGain += static_cast<float> (1.0 - std::exp (-1.0 / (0.006 * sr))) * (target - accentGain);
        outL *= accentGain;
        outR *= accentGain;
    }
    fbL = outL;
    fbR = outR;

    if (! p.freeze)
    {
        writePos = (writePos + 1) & mask;
        written += 1.0;
    }
}

} // namespace texturr
