// IDs y rangos. No cambiar los IDs una vez que haya sesiones guardadas.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace texturr::params
{
inline constexpr const char* size    = "grainSize";
inline constexpr const char* density = "density";
inline constexpr const char* pitch   = "pitch";
inline constexpr const char* cutoff  = "cutoff";
inline constexpr const char* drive   = "drive";
inline constexpr const char* mix     = "mix";
inline constexpr const char* sync        = "sync";
inline constexpr const char* scale       = "scale";
inline constexpr const char* pitchRandom = "pitchRandom";
inline constexpr const char* spray       = "spray";
inline constexpr const char* offset      = "offset";
inline constexpr const char* reverse     = "reverse";
inline constexpr const char* spread      = "spread";
inline constexpr const char* shape       = "shape";
inline constexpr const char* voices      = "voices";
inline constexpr const char* feedback    = "feedback";
inline constexpr const char* feedbackHp  = "feedbackHp";
inline constexpr const char* feedbackLp  = "feedbackLp";

// Duracion de cada division en negras; 0 = libre (manda Density)
inline constexpr float syncBeats[] = { 0.0f, 1.0f, 0.5f, 1.0f / 3.0f, 0.25f, 1.0f / 6.0f, 0.125f };

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using Float = juce::AudioParameterFloat;
    using Range = juce::NormalisableRange<float>;

    auto skewed = [] (float lo, float hi, float centre)
    {
        Range r (lo, hi);
        r.setSkewForCentre (centre);
        return r;
    };

    auto make = [] (const char* id, const char* name, Range range, float def, const char* unit)
    {
        return std::make_unique<Float> (juce::ParameterID { id, 1 }, name, range, def,
                                        juce::AudioParameterFloatAttributes().withLabel (unit));
    };

    auto choice = [] (const char* id, const char* name, juce::StringArray items, int def)
    {
        return std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, items, def);
    };

    const Range unit (0.0f, 1.0f, 0.001f);

    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    // Grano
    layout.add (make (size,    "Grain Size", skewed (10.0f, 500.0f, 100.0f), 100.0f, "ms"));
    layout.add (make (density, "Density",    skewed (1.0f, 100.0f, 20.0f),   20.0f,  "g/s"));
    layout.add (choice (sync,  "Sync", { "Libre", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }, 0));
    layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { voices, 1 }, "Voices", 1, 64, 64));
    layout.add (make (shape,   "Shape",      unit, 0.0f, ""));
    // Tiempo
    layout.add (make (offset,  "Offset",     skewed (0.0f, 2000.0f, 300.0f), 0.0f,   "ms"));
    layout.add (make (spray,   "Spray",      skewed (0.0f, 1000.0f, 200.0f), 120.0f, "ms"));
    layout.add (make (reverse, "Reverse",    unit, 0.15f, ""));
    // Tono y estereo
    layout.add (make (pitch,       "Pitch",        Range (-24.0f, 24.0f, 0.01f), 0.0f,  "st"));
    layout.add (make (pitchRandom, "Pitch Random", Range (0.0f, 24.0f, 0.01f),   12.0f, "st"));
    layout.add (choice (scale, "Scale",
                        { "Libre", "Cromatica", "Mayor", "Menor", "Pentatonica", "Octavas y quintas" }, 5));
    layout.add (make (spread,  "Spread",     unit, 0.6f, ""));
    // Realimentacion
    layout.add (make (feedback,   "Feedback", Range (0.0f, 0.95f, 0.001f),       0.35f,   ""));
    layout.add (make (feedbackHp, "FB HP",    skewed (20.0f, 2000.0f, 200.0f),   120.0f,  "Hz"));
    layout.add (make (feedbackLp, "FB LP",    skewed (500.0f, 20000.0f, 4000.0f), 7000.0f, "Hz"));
    // Salida
    layout.add (make (cutoff,  "LP Cutoff",  skewed (40.0f, 20000.0f, 1000.0f),  12000.0f, "Hz"));
    layout.add (make (drive,   "Drive",      Range (0.0f, 24.0f, 0.1f),          0.0f,     "dB"));
    layout.add (make (mix,     "Mix",        unit,                               0.5f,     ""));
    return layout;
}
}
