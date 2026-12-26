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

    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (make (size,    "Grain Size", skewed (10.0f, 500.0f, 100.0f),     100.0f,   "ms"));
    layout.add (make (density, "Density",    skewed (1.0f, 100.0f, 20.0f),       20.0f,    "g/s"));
    layout.add (make (pitch,   "Pitch",      Range (-24.0f, 24.0f, 0.01f),       0.0f,     "st"));
    layout.add (make (cutoff,  "LP Cutoff",  skewed (40.0f, 20000.0f, 1000.0f),  12000.0f, "Hz"));
    layout.add (make (drive,   "Drive",      Range (0.0f, 24.0f, 0.1f),          0.0f,     "dB"));
    layout.add (make (mix,     "Mix",        Range (0.0f, 1.0f, 0.001f),         0.5f,     ""));
    return layout;
}
}
