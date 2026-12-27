// Colores de la interfaz, skins incluidos y ajustes guardados del usuario.
#pragma once

#include <juce_gui_extra/juce_gui_extra.h>

#include <array>

namespace texturr::ui
{
struct Theme
{
    enum Slot { background, panel, button, line, text, muted, knob, layers, effects, modulation, numSlots };
    std::array<juce::Colour, numSlots> c;

    juce::Colour operator[] (Slot s) const { return c[static_cast<size_t> (s)]; }

    // Tres tonos del color de capas, para distinguir A, B y C
    juce::Colour layer (int i) const
    {
        const float turn[] = { 0.0f, 0.17f, -0.1f };
        return (*this)[layers].withRotatedHue (turn[i]);
    }

    juce::String toString() const
    {
        juce::StringArray parts;
        for (const auto& colour : c)
            parts.add (colour.toString());
        return parts.joinIntoString (" ");
    }

    bool fromString (const juce::String& s)
    {
        const auto parts = juce::StringArray::fromTokens (s, " \r\n", "");
        if (parts.size() < numSlots)
            return false;
        for (int i = 0; i < numSlots; ++i)
            c[static_cast<size_t> (i)] = juce::Colour::fromString (parts[i]).withAlpha (1.0f);
        return true;
    }
};

inline const char* slotName (int i)
{
    const char* names[] = { "Background", "Panels", "Buttons", "Lines", "Text", "Soft text",
                            "Knobs", "Layers", "Effects", "Modulation" };
    return names[i];
}

struct Skin { const char* name; const char* colours; };
inline constexpr Skin skins[] = {
    { "Beige", "ffefe7d6 ffe5dac3 fffaf5e9 ffc7b99c ff3a332a ff6f6453 ffaaa69f ff7fb56f ffe9bd45 ffdd7468" },
    { "Cafe",  "ff33241b ff453126 ff574032 ff75594a fff4e9da ffc4ab95 ff6b5446 ffa9cc8f fff0c866 ffe68d7f" },
    { "Night", "ff17191f ff222631 ff303645 ff4a5266 ffeef0f6 ffaab1c2 ff596075 ff8fd6a4 fff4d675 fff29a92" },
    { "Mint",  "ffe4f0e8 ffd3e6da fff6fbf8 ffaac8b6 ff23352b ff54695d ff9fa8a2 ff5fae86 ffe2b84a ffdc7b79" },
};

inline Theme defaultTheme()
{
    Theme t;
    t.fromString (skins[0].colours);
    return t;
}

// Ajustes globales (tema y tamano). Solo desde el hilo de mensajes.
inline juce::PropertiesFile::Options settingsOptions()
{
    juce::PropertiesFile::Options o;
    o.applicationName = "texturr";
    o.filenameSuffix = "settings";
    o.folderName = "texturr";
    o.osxLibrarySubFolder = "Application Support";
    return o;
}

inline void saveSetting (const juce::String& key, const juce::var& value)
{
    juce::PropertiesFile file (settingsOptions());
    file.setValue (key, value);
    file.saveIfNeeded();
}

// Presets del usuario: Presets/<categoria>/<nombre>.texturr
inline juce::File presetFolder()
{
    return settingsOptions().getDefaultFile().getParentDirectory().getChildFile ("Presets");
}
} // namespace texturr::ui
