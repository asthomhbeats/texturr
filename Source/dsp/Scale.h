// Cuantiza el INTERVALO de transposicion (en semitonos) a una escala medida
// desde la nota original: 0 = unisono. No detecta la tonalidad de la entrada.
#pragma once

#include <array>
#include <cmath>

namespace texturr
{

enum class Scale { free = 0, chromatic, major, minor, pentatonic, octavesFifths };

inline float quantise (float semitones, Scale scale)
{
    if (scale == Scale::free)
        return semitones;

    // Bit n activo = el semitono n de la octava pertenece a la escala
    constexpr std::array<unsigned, 6> masks { 0xFFF, 0xFFF, 0xAB5, 0x5AD, 0x295, 0x081 };
    const unsigned mask = masks[static_cast<std::size_t> (scale)];

    const int nearest = static_cast<int> (std::lround (semitones));
    for (int d = 0; d < 12; ++d)
    {
        // Ante un empate se prefiere el lado hacia el que apuntaba el valor
        const int first = semitones >= static_cast<float> (nearest) ? d : -d;
        for (int note : { nearest + first, nearest - first })
            if (mask & (1u << (((note % 12) + 12) % 12)))
                return static_cast<float> (note);
    }
    return semitones;
}

} // namespace texturr
