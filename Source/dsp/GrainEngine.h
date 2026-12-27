// Motor granular: buffer circular + reserva fija de voces.
// Sin dependencias de JUCE. No asigna memoria fuera de prepare().
#pragma once

#include "Biquad.h"
#include "Scale.h"

#include <array>
#include <cstddef>
#include <vector>

namespace texturr
{

// cloud: nube de granos; loop: repite trozos al tempo; glitch: ademas los
// trastoca al azar (subdivide, invierte, cambia de octava, frena);
// texture: colchon largo y difuso, con acorde y una frase de notas que avanza
enum class LayerMode { cloud, loop, glitch, texture };

// Valores de entrada del motor. Los de grano se leen al nacer cada grano.
struct GrainParams
{
    float sizeMs      = 100.0f;
    float density     = 20.0f;   // granos/s
    float pitch       = 0.0f;    // semitonos
    float pitchRandom = 0.0f;    // +/- semitonos por grano
    Scale scale       = Scale::free;
    float offsetMs    = 0.0f;    // retardo fijo extra
    float sprayMs     = 0.0f;    // retardo aleatorio extra
    float reverse     = 0.0f;    // probabilidad 0..1
    float spread      = 0.0f;    // paneo aleatorio 0..1
    float shape       = 0.0f;    // 0 = Hann, 1 = meseta con bordes cortos
    int   voiceLimit  = 64;
    float feedback    = 0.0f;    // 0..0.95
    float feedbackHp  = 80.0f;   // Hz
    float feedbackLp  = 8000.0f; // Hz
    float jitter        = 0.0f;      // 0 = intervalos exactos, 1 = muy sueltos
    bool  freeze        = false;     // deja de grabar el buffer
    bool  externalClock = false; // true: los granos nacen solo con trigger
    bool  trigger       = false;
    float smooth        = 0.0f;      // cloud: solapamiento minimo = 4 x smooth
    LayerMode mode      = LayerMode::cloud;
    float sliceMs       = 250.0f;    // loop/glitch: duracion de cada trozo
    int   repeats       = 4;         // loop/glitch: veces que se repite un trozo
    float chance        = 0.5f;      // glitch: probabilidad de trastocarlo
    int   chord         = 2;         // texture: ver GrainEngine::chordTones
    float blur          = 0.6f;      // texture: difusion de los ataques
    float shimmer       = 0.2f;      // texture: probabilidad de octava arriba
    float evolve        = 0.5f;      // texture: cuanto cambia la frase
    int   phrase        = 1;         // texture: cual de las 16 frases (sliceMs = paso)
    float accent        = 0.0f;      // texture: pasos fuertes y flojos de la frase
};

// Datos del ultimo grano nacido, para la visualizacion
struct SpawnInfo
{
    float backSeconds = 0.0f;
    float semitones   = 0.0f;
    float seconds     = 0.0f;
};

class GrainEngine
{
public:
    static constexpr int    maxVoices     = 64;   // 100 granos/s x 0.5 s = 50 voces
    static constexpr double bufferSeconds = 5.0;

    void prepare (double sampleRate);
    void setSeed (unsigned s) { startSeed = s; seed = s; }
    void reset();

    // Procesa una muestra estereo y devuelve solo la senal procesada (wet).
    void process (float inL, float inR, const GrainParams& params,
                  float& outL, float& outR);

    int activeVoices() const;
    unsigned spawnCount() const { return spawns; }
    SpawnInfo lastSpawn() const { return last; }

private:
    struct Voice
    {
        bool   active   = false;
        double readPos  = 0.0;
        double step     = 1.0;     // negativo = reverse
        float  gainL    = 1.0f;
        float  gainR    = 1.0f;
        float  taper    = 1.0f;    // fraccion del grano dedicada a los fundidos
        int    age      = 0;
        int    duration = 1;
        int    fade     = 0;       // > 0: trozo con fundidos fijos (loop/glitch)
        bool   stops    = false;   // frenada de cinta
    };

    void  spawn (const GrainParams& params);
    void  slice (const GrainParams& params);          // reloj de loop/glitch
    void  spawnSlice (const GrainParams& params);
    void  texture (const GrainParams& params);        // reloj del modo texture
    void  spawnTexture (const GrainParams& params, int overlap);
    void  diffuse (float& l, float& r, float amount);
    float random();                      // [0, 1)
    float read (const std::vector<float>& data, double pos) const;
    float window (double phase, double taper) const;

    static constexpr int tableSize = 1024;
    std::array<float, tableSize + 1> hann {};
    std::array<Voice, maxVoices> voices {};
    std::vector<float> left, right;
    std::size_t mask = 0;
    std::size_t writePos = 0;
    double sr = 44100.0;
    double spawnPhase = 1.0;
    double nextSpawn = 1.0;
    unsigned startSeed = 0x1234567u;
    unsigned seed = 0x1234567u;
    unsigned spawns = 0;
    SpawnInfo last;

    // Estado de loop/glitch
    struct Slice
    {
        bool     running = false;
        double   created = 0.0;      // cabeza de escritura al capturar (sin modulo)
        double   start = 0.0, length = 0.0;
        int      used = 0, division = 1, kind = 0;
        int      since = 0, period = 1;
    } current;
    double written = 0.0;                // muestras grabadas

    // Estado de texture
    double cloudClock = 1.0;             // 1 = toca un grano
    int    stepSince = 0, step = -1, tone = 0;
    float  stepNote = 0.0f, stepWhere = 0.0f;
    bool  accented = false;
    float accentGain = 1.0f;

    struct Allpass { std::vector<float> data; std::size_t at = 0; };
    std::array<std::array<Allpass, 4>, 2> diffusers;

    Biquad highPass, lowPass;            // filtros del lazo de realimentacion
    float lastHp = -1.0f, lastLp = -1.0f;
    float fbL = 0.0f, fbR = 0.0f;
};

} // namespace texturr
