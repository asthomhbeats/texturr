// Pruebas offline del motor, sin JUCE ni DAW.
#include "dsp/Delay.h"
#include "dsp/GrainEngine.h"
#include "dsp/Reverb.h"
#include "dsp/Chorus.h"
#include "dsp/StepSequencer.h"
#include "dsp/Modulators.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

using texturr::GrainEngine;
using texturr::GrainParams;
using texturr::Scale;

// Atajo: parametros neutros salvo tamano, densidad y ratio de pitch
static GrainParams basic (float size, float density, float ratio)
{
    GrainParams p;
    p.sizeMs = size;
    p.density = density;
    p.pitch = 12.0f * std::log2 (ratio);
    return p;
}

static void check (bool ok, const char* what)
{
    std::printf ("%s  %s\n", ok ? "ok  " : "FALLA", what);
    if (! ok)
        std::exit (1);
}

int main()
{
    constexpr double sr = 48000.0;
    GrainEngine engine;
    engine.prepare (sr);

    // 1. Extremos: salida finita, acotada y sin agotar las voces
    int peakVoices = 0;
    for (float size : { 10.0f, 500.0f })
        for (float density : { 1.0f, 100.0f })
            for (float ratio : { 0.25f, 1.0f, 4.0f })
            {
                engine.reset();
                bool finite = true;
                float peak = 0.0f;
                for (int i = 0; i < 2 * 48000; ++i)
                {
                    const float x = static_cast<float> (std::sin (2.0 * 3.14159265358979 * 220.0 * i / sr));
                    float l = 0, r = 0;
                    engine.process (x, x, basic (size, density, ratio), l, r);
                    finite = finite && std::isfinite (l) && std::isfinite (r);
                    peak = std::fmax (peak, std::fabs (l));
                    peakVoices = std::max (peakVoices, engine.activeVoices());
                }
                std::printf ("size %.0f density %.0f ratio %.2f -> pico %.2f\n", size, density, ratio, peak);
                check (finite && peak > 0.01f && peak < 8.0f, "salida audible, finita y acotada");
            }
    std::printf ("voces maximas: %d\n", peakVoices);
    check (peakVoices <= 51, "no se agotan las voces");

    // 2. La lectura nunca alcanza la escritura. La entrada es una rampa
    // (valor = indice de muestra): si un grano leyera datos no escritos o
    // de la vuelta anterior, la salida saldria del rango valido.
    for (float ratio : { 2.0f, 4.0f })
    {
        engine.reset();
        bool causal = true;
        for (int i = 0; i < 6 * 48000; ++i)
        {
            float l = 0, r = 0;
            // un solo grano a la vez: ganancia 1, salida = ventana * muestra leida
            engine.process (static_cast<float> (i), 0.0f, basic (500.0f, 1.0f, ratio), l, r);
            causal = causal && l <= static_cast<float> (i) && l >= 0.0f;
        }
        check (causal, "pitch alto sin adelantar la escritura");
    }

    // 3. Silencio a la entrada, silencio a la salida
    engine.reset();
    float residue = 0.0f;
    for (int i = 0; i < 48000; ++i)
    {
        float l = 0, r = 0;
        engine.process (0.0f, 0.0f, basic (100.0f, 20.0f, 1.0f), l, r);
        residue = std::fmax (residue, std::fabs (l) + std::fabs (r));
    }
    check (residue == 0.0f, "silencio");
    // 4. Reverse, offset y spray al maximo: la lectura sigue siendo causal
    for (float ratio : { 0.25f, 1.0f, 4.0f })
        for (float reverse : { 0.0f, 1.0f })
        {
            engine.reset();
            auto p = basic (500.0f, 1.0f, ratio);
            p.offsetMs = 2000.0f;
            p.sprayMs = 1000.0f;
            p.reverse = reverse;
            bool causal = true;
            for (int i = 0; i < 20 * 48000; ++i)
            {
                float l = 0, r = 0;
                engine.process (static_cast<float> (i), 0.0f, p, l, r);
                causal = causal && l <= static_cast<float> (i) && l >= -0.01f;
            }
            check (causal, "offset/spray/reverse dentro del buffer");
        }

    // 5. Feedback maximo: acotado durante 30 s y decae al bajarlo
    engine.reset();
    GrainParams loop = basic (200.0f, 40.0f, 1.0f);
    loop.feedback = 0.95f;
    loop.sprayMs = 300.0f;
    loop.spread = 1.0f;
    float loudest = 0.0f;
    for (int i = 0; i < 30 * 48000; ++i)
    {
        const float x = i < 48000 ? static_cast<float> (std::sin (0.03 * i)) : 0.0f;
        float l = 0, r = 0;
        engine.process (x, x, loop, l, r);
        loudest = std::fmax (loudest, std::fmax (std::fabs (l), std::fabs (r)));
    }
    std::printf ("pico con feedback 0.95: %.2f\n", loudest);
    check (std::isfinite (loudest) && loudest < 12.0f, "feedback acotado");

    loop.feedback = 0.0f;
    float tail = 0.0f;
    for (int i = 0; i < 12 * 48000; ++i)
    {
        float l = 0, r = 0;
        engine.process (0.0f, 0.0f, loop, l, r);
        if (i > 11 * 48000)
            tail = std::fmax (tail, std::fabs (l));
    }
    check (tail < 1.0e-6f, "la cola se apaga sin feedback");

    // 6. Cuantizacion
    check (texturr::quantise (4.4f, Scale::major) == 4.0f, "mayor: tercera mayor");
    check (texturr::quantise (3.6f, Scale::minor) == 3.0f, "menor: tercera menor");
    check (texturr::quantise (-5.2f, Scale::major) == -5.0f, "intervalos negativos");
    check (texturr::quantise (9.0f, Scale::octavesFifths) == 7.0f, "octavas y quintas");
    check (texturr::quantise (2.37f, Scale::free) == 2.37f, "libre no cambia");

    // 7. Voices limita y el reloj externo solo dispara con trigger
    engine.reset();
    auto limited = basic (500.0f, 100.0f, 1.0f);
    limited.voiceLimit = 3;
    for (int i = 0; i < 48000; ++i)
    {
        float l = 0, r = 0;
        engine.process (0.0f, 0.0f, limited, l, r);
    }
    check (engine.activeVoices() == 3, "limite de voces");

    engine.reset();
    auto clocked = basic (100.0f, 20.0f, 1.0f);
    clocked.externalClock = true;
    float l = 0, r = 0;
    engine.process (0.0f, 0.0f, clocked, l, r);
    check (engine.activeVoices() == 0, "sin trigger no hay grano");
    clocked.trigger = true;
    engine.process (0.0f, 0.0f, clocked, l, r);
    check (engine.activeVoices() == 1, "con trigger nace un grano");
    // 8. Freeze: sigue sonando lo grabado aunque la entrada calle
    engine.reset();
    auto held = basic (100.0f, 20.0f, 1.0f);
    for (int i = 0; i < 6 * 48000; ++i)
    {
        const float x = static_cast<float> (std::sin (0.05 * i));
        engine.process (x, x, held, l, r);
    }
    held.freeze = true;
    float kept = 0.0f;
    for (int i = 0; i < 10 * 48000; ++i)
    {
        engine.process (0.0f, 0.0f, held, l, r);
        if (i > 9 * 48000)
            kept = std::fmax (kept, std::fabs (l));
    }
    check (kept > 0.2f, "freeze conserva el audio");

    // 9. Moduladores dentro de rango
    texturr::Lfo lfo;
    texturr::Follower env;
    texturr::RandomWalk walk;
    bool inRange = true;
    for (int i = 0; i < 20000; ++i)
    {
        inRange = inRange && std::fabs (lfo.next (0.013, i % 3)) <= 1.0f
                          && std::fabs (walk.next (0.01, 0.2f, 0.001)) <= 1.0f;
        const float e = env.next (static_cast<float> (2.0 * std::sin (0.1 * i)), sr, 5.0f, 100.0f);
        inRange = inRange && e >= 0.0f && e <= 1.0f;
    }
    check (inRange, "moduladores en rango");

    // 10. La irregularidad no cambia la densidad media
    engine.reset();
    auto loose = basic (20.0f, 30.0f, 1.0f);
    loose.jitter = 1.0f;
    const unsigned before = engine.spawnCount();
    for (int i = 0; i < 60 * 48000; ++i)
        engine.process (0.0f, 0.0f, loose, l, r);
    const unsigned born = engine.spawnCount() - before;
    std::printf ("granos en 60 s con jitter: %u\n", born);
    check (born > 1700 && born < 1900, "densidad media estable");

    // 11. Delay y reverb: estables al maximo y sus colas se apagan
    for (int style = 0; style < 3; ++style)
    {
        texturr::Delay d;
        d.prepare (sr);
        texturr::DelayParams dp;
        dp.style = style;
        dp.feedback = 0.95f;
        dp.wow = 1.0f;
        dp.pingPong = style == 1;
        float top = 0.0f;
        for (int i = 0; i < 20 * 48000; ++i)
        {
            const float x = i < 48000 ? static_cast<float> (std::sin (0.04 * i)) : 0.0f;
            d.process (x, x, dp, l, r);
            top = std::fmax (top, std::fabs (l));
        }
        check (std::isfinite (top) && top > 0.05f && top < 4.0f, "delay acotado");
    }
    for (int mode = 0; mode < 3; ++mode)
        for (int colour = 0; colour < 3; ++colour)
        {
            texturr::Reverb v;
            v.prepare (sr);
            texturr::ReverbParams rp;
            rp.mode = mode;
            rp.colour = colour;
            rp.decaySeconds = 2.0f;
            rp.modulation = 1.0f;
            float early = 0.0f, late = 0.0f;
            for (int i = 0; i < 8 * 48000; ++i)
            {
                const float x = i < 4800 ? static_cast<float> (std::sin (0.04 * i)) : 0.0f;
                v.process (x, x, rp, l, r);
                if (i < 48000)      early = std::fmax (early, std::fabs (l));
                if (i > 6 * 48000)  late = std::fmax (late, std::fabs (l));
            }
            check (early > 0.01f && early < 3.0f && late < 0.002f, "reverb suena y decae");
        }
    // 12. Loop sobre senal constante: los trozos se encadenan sin huecos ni saltos
    for (float shape : { 0.0f, 1.0f })
    {
        engine.reset();
        GrainParams p;
        p.mode = texturr::LayerMode::loop;
        p.sliceMs = 125.0f;
        p.shape = shape;
        float low = 10.0f, high = 0.0f;
        for (int i = 0; i < 3 * 48000; ++i)
        {
            engine.process (0.5f, 0.5f, p, l, r);
            if (i > 48000) { low = std::fmin (low, l); high = std::fmax (high, l); }
        }
        std::printf ("loop shape %.0f: min %.3f max %.3f\n", shape, low, high);
        check (low > 0.49f && high < 0.51f, "loop sin huecos");
    }
    // 13. Glitch a tope: finito, acotado y con sonido
    {
        engine.reset();
        GrainParams p;
        p.mode = texturr::LayerMode::glitch;
        p.chance = 1.0f;
        p.pitchRandom = 24.0f;
        p.reverse = 0.5f;
        p.feedback = 0.95f;
        float top = 0.0f;
        for (int i = 0; i < 30 * 48000; ++i)
        {
            const float x = static_cast<float> (0.5 * std::sin (0.031 * i));
            p.freeze = i > 20 * 48000;
            engine.process (x, x, p, l, r);
            top = std::fmax (top, std::fabs (l));
        }
        check (std::isfinite (top) && top > 0.1f && top < 3.0f, "glitch acotado");
    }
    // 14. Secuenciador: cada efecto es finito, no salta y con el paso vacio no toca nada
    for (int fx = 0; fx < static_cast<int> (texturr::StepFx::count); ++fx)
    {
        texturr::StepSequencer seq;
        seq.prepare (sr);
        std::array<texturr::StepFx, 16> pattern {};
        pattern.fill (static_cast<texturr::StepFx> (fx));
        constexpr double step = 6000.0;
        float jump = 0.0f, previous = 0.0f, changed = 0.0f;
        for (int i = 0; i < 4 * 48000; ++i)
        {
            const float x = static_cast<float> (0.5 * std::sin (0.02 * i) * std::exp (-std::fmod (i / 6000.0, 1.0)));
            float a = x, b = x;
            seq.process (a, b, i / step, step, pattern, 1.0f);
            if (i > 12000)
            {
                if (fx != static_cast<int> (texturr::StepFx::crush))
                    jump = std::fmax (jump, std::fabs (a - previous));
                changed = std::fmax (changed, std::fabs (a - x));
            }
            previous = a;
        }
        std::printf ("paso %d: salto %.3f cambio %.3f\n", fx, jump, changed);
        check (std::isfinite (previous) && jump < 0.35f && (fx == 0 ? changed == 0.0f : changed > 0.02f),
               "efecto de paso");
    }
    // 15. Chorus: estereo distinto en cada lado y acotado
    for (int mode = 0; mode < 3; ++mode)
    {
        texturr::Chorus chorus;
        chorus.prepare (sr);
        float top = 0.0f, side = 0.0f;
        for (int i = 0; i < 4 * 48000; ++i)
        {
            float a = static_cast<float> (0.5 * std::sin (0.05 * i)), b = a;
            chorus.process (a, b, mode, 1.0f);
            top = std::fmax (top, std::fabs (a));
            side = std::fmax (side, std::fabs (a - b));
        }
        check (top < 1.2f && side > 0.02f, "chorus estereo");
    }
    // 16. Damping y filtros: deben quitar energia a la cola
    {
        auto tail = [] (float damping, float lowCut, float highCut)
        {
            texturr::Reverb reverb;
            reverb.prepare (48000.0);
            texturr::ReverbParams rp;
            rp.damping = damping;
            rp.lowCutHz = lowCut;
            rp.highCutHz = highCut;
            double energy = 0.0;
            for (int n = 0; n < 96000; ++n)
            {
                const float x = n < 480 ? static_cast<float> (0.5 * std::sin (0.6 * n)) : 0.0f;
                float a = 0.0f, b = 0.0f;
                reverb.process (x, x, rp, a, b);
                if (n > 24000)
                    energy += a * a;
            }
            return energy;
        };
        const double open = tail (0.5f, 20.0f, 20000.0f);
        check (std::isfinite (open) && tail (1.0f, 20.0f, 20000.0f) < 0.5 * open, "damping apaga agudos");
        check (tail (0.5f, 20.0f, 1000.0f) < 0.3 * open, "paso bajo de reverb");
    }
    // 17. Texture: continua (sin huecos), acotada con todo al maximo y con freeze
    {
        engine.reset();
        GrainParams p;
        p.mode = texturr::LayerMode::texture;
        p.sliceMs = 500.0f;
        p.sizeMs = 200.0f;
        double energy = 0.0, quietest = 1.0e9;
        for (int i = 0; i < 12 * 48000; ++i)
        {
            const float x = static_cast<float> (0.4 * std::sin (0.031 * i));
            engine.process (x, x, p, l, r);
            if (i > 4 * 48000)
            {
                energy += l * l + r * r;
                if (i % 4800 == 0) { quietest = std::fmin (quietest, energy); energy = 0.0; }
            }
        }
        std::printf ("texture: tramo mas flojo %.1f\n", quietest);
        check (quietest > 20.0, "texture sin huecos");

        // Con Accent al maximo los pasos se distinguen: unos fuertes y otros flojos
        p.accent = 1.0f;
        double low = 1.0e9, high = 0.0, block = 0.0;
        for (int i = 0; i < 16 * 24000; ++i)
        {
            const float x = static_cast<float> (0.4 * std::sin (0.031 * i));
            engine.process (x, x, p, l, r);
            block += l * l + r * r;
            if ((i + 1) % 24000 == 0)
            {
                low = std::fmin (low, block);
                high = std::fmax (high, block);
                block = 0.0;
            }
        }
        check (high > 4.0 * low, "accent marca los pasos");
        p.accent = 0.0f;

        p.sizeMs = 500.0f;
        p.density = 100.0f;
        p.pitch = 24.0f;
        p.shimmer = p.evolve = p.blur = 1.0f;
        p.reverse = 0.5f;
        p.feedback = 0.95f;
        float top = 0.0f;
        for (int i = 0; i < 30 * 48000; ++i)
        {
            const float x = static_cast<float> (0.5 * std::sin (0.05 * i));
            p.freeze = i > 20 * 48000;
            engine.process (x, x, p, l, r);
            top = std::fmax (top, std::fabs (l));
        }
        check (std::isfinite (top) && top > 0.05f && top < 6.0f, "texture acotada");
    }
    return 0;
}
