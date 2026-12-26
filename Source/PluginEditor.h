// Interfaz propia de texturr en tonos cafe: un disco donde se ven y se
// mueven los granos, tres capas, cuatro moduladores y presets.
#pragma once

#include "PluginProcessor.h"

#include <array>
#include <deque>

namespace texturr::ui
{
const juce::Colour background { 0xff33241b }, panel { 0xff453126 }, raised { 0xff574032 },
                   line { 0xff75594a }, text { 0xfff4e9da }, muted { 0xffc4ab95 };
const std::array<juce::Colour, 3> layer { juce::Colour (0xffe8ae5f), juce::Colour (0xffd9805a),
                                          juce::Colour (0xffeedcbc) };

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float position,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
};

// Control giratorio con nombre encima
struct Knob : juce::Component
{
    Knob();
    void attach (juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& name);
    void resized() override;
    void paint (juce::Graphics&) override;

    juce::Slider slider;
    juce::String title;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

struct Choice : juce::Component
{
    void attach (juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& name);
    void resized() override;
    void paint (juce::Graphics&) override;

    juce::ComboBox box;
    juce::String title;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

// Disco: horizontal = retardo, vertical = tono. Cada punto es un grano.
class Disc : public juce::Component
{
public:
    explicit Disc (TexturrProcessor& p) : processor (p) {}

    void select (int newLayer) { selected = newLayer; repaint(); }
    void advance (float seconds);
    void discardPending();                                      // eventos de antes de abrir

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    struct Dot { int layer; float back, semitones, seconds, age; };
    static constexpr float maxBack = 3.0f;   // segundos en el borde derecho

    juce::Point<float> toDisc (float x01, float y01) const;   // cuadrado -> circulo
    juce::Point<float> fromDisc (juce::Point<float>) const;
    float radius() const { return 0.5f * static_cast<float> (juce::jmin (getWidth(), getHeight())) - 13.0f; }
    juce::RangedAudioParameter* parameter (const char* name) const;

    TexturrProcessor& processor;
    std::deque<Dot> dots;
    int selected = 0;
};

class Scope : public juce::Component
{
public:
    explicit Scope (TexturrProcessor& p) : processor (p) {}
    void paint (juce::Graphics&) override;
private:
    TexturrProcessor& processor;
};
} // namespace texturr::ui

class TexturrEditor : public juce::AudioProcessorEditor,
                      public juce::FileDragAndDropTarget,
                      private juce::Timer
{
public:
    explicit TexturrEditor (TexturrProcessor&);
    ~TexturrEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int, int) override;

private:
    void timerCallback() override;
    void selectLayer (int);
    void chooseFile (const juce::String& title, const juce::String& pattern, bool save,
                     std::function<void (const juce::File&)>);
    void refreshHeader();

    TexturrProcessor& processor;
    texturr::ui::LookAndFeel look;

    juce::ComboBox presetBox;
    juce::TextButton previous { "<" }, next { ">" }, save { "Save" }, open { "Open" },
                     loadAudio { "Load audio" }, liveInput { "Live" }, freeze { "Freeze" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> freezeAttachment;

    texturr::ui::Disc disc;
    texturr::ui::Scope scope;

    std::array<juce::TextButton, 3> tabs;
    juce::ToggleButton layerOn { "Layer on" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> layerOnAttachment;
    std::array<texturr::ui::Knob, texturr::params::numCont> knobs;
    texturr::ui::Knob voices;
    texturr::ui::Choice sync, scale, filter, slope;
    int selected = 0;

    struct ModPanel
    {
        std::array<texturr::ui::Knob, 2> knobs;
        std::array<texturr::ui::Choice, 2> options;
        std::array<texturr::ui::Choice, 2> dest, target;
        std::array<juce::Slider, 2> amount;
        std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 2> amountAttachment;
    };
    std::array<ModPanel, texturr::params::numMods> mods;
    texturr::ui::Knob driveKnob, mixKnob, outputKnob;

    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TexturrEditor)
};
