// Pruebas offline del motor, sin JUCE ni DAW.
#include "dsp/GrainEngine.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

using texturr::GrainEngine;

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
                    engine.process (x, x, size, density, ratio, l, r);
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
            engine.process (static_cast<float> (i), 0.0f, 500.0f, 1.0f, ratio, l, r);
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
        engine.process (0.0f, 0.0f, 100.0f, 20.0f, 1.0f, l, r);
        residue = std::fmax (residue, std::fabs (l) + std::fabs (r));
    }
    check (residue == 0.0f, "silencio");
    return 0;
}
