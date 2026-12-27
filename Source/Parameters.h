// IDs y rangos. No cambiar los IDs una vez que haya sesiones guardadas.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace texturr::params
{
inline constexpr int numLayers = 3;
inline constexpr int numMods = 4;      // LFO, envolvente, aleatorio, macro
inline constexpr int numRoutes = 2;    // destinos por modulador

// Parametros continuos de cada capa (ID = prefijo "a_", "b_", "c_" + nombre)
enum Cont { size, density, shape, offset, spray, reverse, pitch, pitchRandom, spread,
            feedback, feedbackHp, feedbackLp, cutoff, reso, level, jitter, speed, range, smoothing, repeats, chance,
            blur, shimmer, evolve, phrase, accent, numCont };

struct ContInfo { const char* id; const char* name; float lo, hi, centre, def; const char* unit; };

inline constexpr ContInfo cont[numCont] = {
    { "size",        "Size",      10.0f,  500.0f,   100.0f,  180.0f,   "ms"  },
    { "density",     "Density",   1.0f,   100.0f,   20.0f,   20.0f,    "g/s" },
    { "shape",       "Shape",     0.0f,   1.0f,     0.5f,    0.0f,     ""    },
    { "offset",      "Offset",    0.0f,   2000.0f,  400.0f,  0.0f,     "ms"  },
    { "spray",       "Spray",     0.0f,   1000.0f,  200.0f,  120.0f,   "ms"  },
    { "reverse",     "Reverse",   0.0f,   1.0f,     0.5f,    0.0f,     ""    },
    { "pitch",       "Pitch",     -24.0f, 24.0f,    0.0f,    0.0f,     "st"  },
    { "pitchRandom", "Random",    0.0f,   24.0f,    6.0f,    0.0f,     "st"  },
    { "spread",      "Spread",    0.0f,   1.0f,     0.5f,    0.6f,     ""    },
    { "feedback",    "Feedback",  0.0f,   0.95f,    0.475f,  0.2f,     ""    },
    { "feedbackHp",  "FB HP",     20.0f,  2000.0f,  200.0f,  120.0f,   "Hz"  },
    { "feedbackLp",  "FB LP",     500.0f, 20000.0f, 4000.0f, 9000.0f,  "Hz"  },
    { "cutoff",      "Cutoff",    40.0f,  20000.0f, 1000.0f, 14000.0f, "Hz"  },
    { "reso",        "Reso",      0.5f,   8.0f,     2.0f,    0.71f,    ""    },
    { "level",       "Level",     -48.0f, 12.0f,    -9.0f,   0.0f,     "dB"  },
    { "jitter",      "Jitter",    0.0f,   1.0f,     0.5f,    0.15f,    ""    },
    { "speed",       "Speed",     0.05f,  4.0f,     0.8f,    0.5f,     "x"   },
    { "range",       "Range",     0.0f,   3000.0f,  900.0f,  1200.0f,  "ms"  },
    { "smooth",      "Smooth",    0.0f,   1.0f,     0.5f,    0.6f,     ""    },
    { "repeats",     "Repeats",   1.0f,   16.0f,    8.5f,    4.0f,     "x"   },
    { "chance",      "Chance",    0.0f,   1.0f,     0.5f,    0.5f,     ""    },
    { "blur",        "Blur",      0.0f,   1.0f,     0.5f,    0.6f,     ""    },
    { "shimmer",     "Shimmer",   0.0f,   1.0f,     0.5f,    0.2f,     ""    },
    { "evolve",      "Evolve",    0.0f,   1.0f,     0.5f,    0.5f,     ""    },
    { "phrase",      "Phrase",    1.0f,   16.0f,    8.5f,    1.0f,     "#"   },
    { "accent",      "Accent",    0.0f,   1.0f,     0.5f,    0.0f,     ""    },
};

inline juce::String layerId (int layer, const char* name)
{
    return juce::String::charToString (static_cast<juce::juce_wchar> ('a' + layer)) + "_" + name;
}
inline juce::String modId (int mod, const juce::String& name) { return "m" + juce::String (mod + 1) + "_" + name; }

// Duracion de cada division en negras; 0 = libre
inline constexpr float syncBeats[] = { 0.0f, 1.0f, 0.5f, 1.0f / 3.0f, 0.25f, 1.0f / 6.0f, 0.125f };
inline constexpr float lfoBeats[]  = { 0.0f, 16.0f, 8.0f, 4.0f, 2.0f, 1.0f, 0.5f, 0.25f };

inline juce::StringArray syncNames()  { return { "Free", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }; }
inline juce::StringArray lfoNames()   { return { "Free", "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16" }; }
inline juce::StringArray scaleNames() { return { "Free", "Chromatic", "Major", "Minor", "Penta", "Oct+5th" }; }
inline juce::StringArray filterNames(){ return { "LP", "HP", "BP" }; }
inline juce::StringArray slopeNames() { return { "12 dB", "24 dB" }; }
inline juce::StringArray waveNames()  { return { "Sine", "Triangle", "Square" }; }

inline juce::StringArray moveNames()   { return { "Still", "Forward", "Backward", "Wander" }; }
inline juce::StringArray styleNames()  { return { "Clean", "Tape", "Analog" }; }
inline juce::StringArray modeNames()   { return { "Room", "Plate", "Hall" }; }
inline juce::StringArray colourNames() { return { "Bright", "Dark", "Vintage" }; }
inline juce::StringArray delayNames()  { return { "Free", "1/4", "1/8.", "1/8", "1/8T", "1/16", "1/2", "1/4.", "1/4T", "1/32" }; }
inline constexpr float delayBeats[] = { 0.0f, 1.0f, 0.75f, 0.5f, 1.0f / 3.0f, 0.25f, 2.0f, 1.5f, 2.0f / 3.0f, 0.125f };
// Orden de la perilla Time cuando va al tempo, de corto a largo
inline constexpr int delayOrder[] = { 9, 5, 4, 3, 8, 2, 1, 7, 6 };

// Parametros continuos de los efectos, en este orden
enum Fx { dlTime, dlFeedback, dlLowCut, dlTone, dlWow, dlMix,
          rvDecay, rvSize, rvPredelay, rvDamping, rvLowCut, rvHighCut, rvMod, rvMix, numFx };
inline constexpr ContInfo fx[numFx] = {
    { "dl_time",     "Time",     20.0f,  2000.0f,  350.0f,  350.0f,  "ms" },
    { "dl_feedback", "Feedback", 0.0f,   0.95f,    0.475f,  0.4f,    ""   },
    { "dl_lowcut",   "Low cut",  20.0f,  2000.0f,  250.0f,  20.0f,   "Hz" },
    { "dl_tone",     "High cut", 500.0f, 18000.0f, 4000.0f, 6000.0f, "Hz" },
    { "dl_wow",      "Wow",      0.0f,   1.0f,     0.5f,    0.2f,    ""   },
    { "dl_mix",      "Mix",      0.0f,   1.0f,     0.5f,    0.35f,   ""   },
    { "rv_decay",    "Decay",    0.2f,   20.0f,    3.0f,    3.0f,    "s"  },
    { "rv_size",     "Size",     0.0f,   1.0f,     0.5f,    0.5f,    ""   },
    { "rv_predelay", "Predelay", 0.0f,   250.0f,   60.0f,   20.0f,   "ms" },
    { "rv_damping",  "Damping",  0.0f,   1.0f,     0.5f,    0.5f,    ""   },
    { "rv_lowcut",   "Low cut",  20.0f,  2000.0f,  250.0f,  20.0f,   "Hz" },
    { "rv_highcut",  "High cut", 1000.0f, 20000.0f, 6000.0f, 20000.0f, "Hz" },
    { "rv_mod",      "Mod",      0.0f,   1.0f,     0.5f,    0.3f,    ""   },
    { "rv_mix",      "Mix",      0.0f,   1.0f,     0.5f,    0.35f,   ""   },
};

enum Dest { none, destPitch, destSize, destDensity, destOffset, destSpray, destCutoff, destLevel, destFeedback };
inline juce::StringArray layerModeNames() { return { "Cloud", "Loop", "Glitch", "Texture" }; }
inline juce::StringArray chordNames()     { return { "Single", "Octaves", "Fifths", "Major", "Minor", "Sus4", "Add9", "Min7" }; }
inline juce::StringArray chorusNames()    { return { "I", "II", "I+II" }; }
inline juce::StringArray stepNames()
{
    return { "-", "Stutter", "Repeat", "Reverse", "Tape stop", "Oct down", "Oct up", "Gate", "Crush", "Sweep" };
}
inline juce::StringArray stepRateNames() { return { "1/16", "1/8", "1/32" }; }
inline constexpr float stepBeats[] = { 0.25f, 0.5f, 0.125f };
inline juce::String stepId (int step) { return "sq_s" + juce::String (step + 1); }

inline juce::StringArray destNames()
{
    return { "-", "Pitch", "Size", "Density", "Offset", "Spray", "Cutoff", "Level", "Feedback" };
}
inline juce::StringArray targetNames() { return { "A", "B", "C", "All" }; }

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto number = [&layout] (const juce::String& id, const juce::String& name, float lo, float hi,
                             float centre, float def, const char* unit)
    {
        juce::NormalisableRange<float> range (lo, hi);
        if (centre > lo && std::abs (centre - 0.5f * (lo + hi)) > 0.001f)
            range.setSkewForCentre (centre);

        const juce::String suffix (unit);
        auto text = [suffix] (float v, int)
        {
            if (suffix == "#")
                return juce::String (juce::roundToInt (v));
            const float a = std::abs (v);
            return juce::String (v, a >= 100.0f ? 0 : a >= 10.0f ? 1 : 2) + (suffix.isEmpty() ? "" : " " + suffix);
        };
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, range, def,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (text)));
    };
    auto choice = [&layout] (const juce::String& id, const juce::String& name, const juce::StringArray& items, int def)
    {
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, items, def));
    };
    auto toggle = [&layout] (const juce::String& id, const juce::String& name, bool def)
    {
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def));
    };

    for (int l = 0; l < numLayers; ++l)
    {
        const juce::String tag = juce::String::charToString (static_cast<juce::juce_wchar> ('A' + l)) + " ";
        toggle (layerId (l, "on"), tag + "On", l == 0);
        for (const auto& c : cont)
            number (layerId (l, c.id), tag + c.name, c.lo, c.hi, c.centre, c.def, c.unit);
        choice (layerId (l, "sync"), tag + "Sync", syncNames(), 0);
        choice (layerId (l, "scale"), tag + "Scale", scaleNames(), 0);
        choice (layerId (l, "filter"), tag + "Filter", filterNames(), 0);
        choice (layerId (l, "slope"), tag + "Slope", slopeNames(), 0);
        choice (layerId (l, "move"), tag + "Move", moveNames(), 0);
        choice (layerId (l, "mode"), tag + "Mode", layerModeNames(), 0);
        choice (layerId (l, "chord"), tag + "Chord", chordNames(), 2);
        layout.add (std::make_unique<juce::AudioParameterInt> (
            juce::ParameterID { layerId (l, "voices"), 1 }, tag + "Voices", 1, 64, 64));
    }

    choice (modId (0, "wave"), "LFO Wave", waveNames(), 0);
    choice (modId (0, "sync"), "LFO Sync", lfoNames(), 0);
    number (modId (0, "rate"), "LFO Rate", 0.02f, 20.0f, 1.0f, 0.5f, "Hz");
    number (modId (1, "attack"), "Env Attack", 1.0f, 500.0f, 40.0f, 10.0f, "ms");
    number (modId (1, "release"), "Env Release", 10.0f, 2000.0f, 250.0f, 200.0f, "ms");
    number (modId (2, "rate"), "Random Rate", 0.05f, 20.0f, 2.0f, 2.0f, "Hz");
    number (modId (2, "smooth"), "Random Smooth", 0.0f, 1.0f, 0.5f, 0.3f, "");
    number (modId (3, "value"), "Macro", 0.0f, 1.0f, 0.5f, 0.0f, "");

    const char* modNames[numMods] = { "LFO", "Env", "Random", "Macro" };
    for (int m = 0; m < numMods; ++m)
        for (int r = 0; r < numRoutes; ++r)
        {
            const juce::String n (r + 1), tag = juce::String (modNames[m]) + " " + n + " ";
            choice (modId (m, "dest" + n), tag + "Dest", destNames(), 0);
            choice (modId (m, "layer" + n), tag + "Layer", targetNames(), 3);
            number (modId (m, "amount" + n), tag + "Amount", -1.0f, 1.0f, 0.0f, 0.0f, "");
        }

    for (int i = 0; i < numFx; ++i)
        number (fx[i].id, juce::String (i < rvDecay ? "Delay " : "Reverb ") + fx[i].name,
                fx[i].lo, fx[i].hi, fx[i].centre, fx[i].def, fx[i].unit);
    toggle ("dl_on", "Delay On", false);
    choice ("dl_style", "Delay Style", styleNames(), 1);
    choice ("dl_sync", "Delay Sync", delayNames(), 0);
    toggle ("dl_pingpong", "Delay PingPong", true);
    toggle ("rv_on", "Reverb On", false);
    choice ("rv_mode", "Reverb Mode", modeNames(), 2);
    choice ("rv_colour", "Reverb Colour", colourNames(), 2);

    toggle ("ch_on", "Chorus On", false);
    choice ("ch_mode", "Chorus Mode", chorusNames(), 0);
    number ("ch_amount", "Chorus", 0.0f, 1.0f, 0.5f, 0.7f, "");
    toggle ("sq_on", "Steps On", false);
    choice ("sq_rate", "Steps Rate", stepRateNames(), 0);
    number ("sq_mix", "Steps Mix", 0.0f, 1.0f, 0.5f, 1.0f, "");
    for (int i = 0; i < 16; ++i)
        choice (stepId (i), "Step " + juce::String (i + 1), stepNames(), 0);
    toggle ("freeze", "Freeze", false);
    number ("drive", "Drive", 0.0f, 24.0f, 12.0f, 0.0f, "dB");
    number ("mix", "Mix", 0.0f, 1.0f, 0.5f, 0.5f, "");
    number ("output", "Output", -24.0f, 12.0f, -6.0f, 0.0f, "dB");
    return layout;
}
}
