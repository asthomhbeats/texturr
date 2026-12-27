// Interfaz propia de texturr en tonos cafe: un disco donde se ven y se
// mueven los granos, tres capas, cuatro moduladores y presets.
#pragma once

#include "Panels.h"
#include "PluginProcessor.h"
#include "StepPanel.h"

#include <array>
#include <deque>

namespace texturr::ui
{
class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    Theme theme = defaultTheme();

    LookAndFeel() { refresh(); }
    void refresh();                 // aplica theme a los colores de JUCE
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

// Escenario: la onda de los ultimos 5 s (derecha = ahora) con cada grano
// como una capsula. Posicion = de donde nace, largo = duracion, altura = tono.
class Stage : public juce::Component
{
public:
    Stage (TexturrProcessor& p, const Theme& t) : processor (p), theme (t) {}

    void select (int newLayer) { selected = newLayer; repaint(); }
    void advance (float seconds);
    void discardPending();                                      // eventos de antes de abrir

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    struct Grain { int layer; float back, semitones, seconds, age; };
    static constexpr float span = 0.01f * TexturrProcessor::scopeSize;   // segundos visibles

    float xFor (float secondsAgo) const { return (getWidth() - 12.0f) - secondsAgo / span * (getWidth() - 24.0f); }
    float yFor (float semitones) const  { return getHeight() * 0.5f - semitones / 24.0f * (getHeight() * 0.5f - 22.0f); }
    float read (const juce::String& id) const { return processor.apvts.getRawParameterValue (id)->load(); }
    juce::RangedAudioParameter* parameter (const char* name) const;

    TexturrProcessor& processor;
    const Theme& theme;
    std::deque<Grain> grains;
    int selected = 0;
};
} // namespace texturr::ui

// Todo el contenido, dibujado a 1000 x 720; el editor lo escala
class MainView : public juce::Component,
                 public juce::FileDragAndDropTarget,
                 private juce::Timer
{
public:
    static constexpr int designWidth = 1000, designHeight = 720;

    explicit MainView (TexturrProcessor&);
    ~MainView() override;

    std::function<void (float)> requestScale;
    std::function<float()> currentScale;
    void scaleChanged();
    void showTheme() { themeEditor.open(); }
    void showSave()  { saveDialog.open ({}); }

    void paint (juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int, int) override;

private:
    enum Page { layerA, layerB, layerC, effects, modulation, stepsPage, numPages };

public:
    void showPage (int);

private:
    void timerCallback() override;
    void attachLayer (int);
    void applyTheme();
    void showPresetMenu();
    void showSizeMenu();
    void stepPreset (int);
    void updateVisibility();
    void chooseFile (const juce::String& title, const juce::String& pattern, bool save,
                     std::function<void (const juce::File&)>);
    void refreshHeader();
    int choiceValue (const juce::String& id) const;
    void updateDelayTime();
    void updateChorusButtons();
    void pressChorus (int mode);        // pulsar el modo activo apaga el chorus             // la perilla Time pasa a figuras si va al tempo

    TexturrProcessor& processor;
    texturr::ui::LookAndFeel look;

    juce::TextButton presetButton, previous { "<" }, next { ">" }, save { "Save" }, undo { "Undo" },
                     themeButton { "Theme" }, sizeButton { "100%" },
                     loadAudio { "Load audio" }, liveInput { "Live" }, freeze { "Freeze" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> freezeAttachment;

    texturr::ui::Stage stage;
    texturr::ui::DiceButton dice;
    texturr::ui::SaveDialog saveDialog;
    texturr::ui::ThemeEditor themeEditor;
    juce::TooltipWindow tooltips { this };

    std::array<juce::TextButton, numPages> tabs;
    juce::ToggleButton layerOn { "Layer on" }, more { "More controls" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> layerOnAttachment;
    std::array<texturr::ui::Knob, texturr::params::numCont> knobs;
    texturr::ui::Knob voices;
    texturr::ui::Choice mode, move, chord, sync, scale, filter, slope;

    std::array<texturr::ui::Knob, texturr::params::numFx> fxKnobs;
    texturr::ui::Choice delayStyle, reverbMode, reverbColour;
    std::array<juce::TextButton, 3> chorusButtons;      // I, II, I+II
    int shownChorus = -2;
    texturr::ui::Knob chorusKnob;
    juce::ToggleButton delaySync { "Sync" };
    int shownDelaySync = -1, shownMode = -1, shownSync = -1;
    juce::ToggleButton delayOn { "Delay" }, reverbOn { "Reverb" }, pingPong { "Ping-pong" };
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>, 3> fxButtons;
    std::unique_ptr<texturr::ui::StepPanel> stepPanel;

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
    int page = layerA, layer = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainView)
};

class TexturrEditor : public juce::AudioProcessorEditor
{
public:
    explicit TexturrEditor (TexturrProcessor&);
    void resized() override;
    MainView& content() { return view; }

private:
    void setScale (float);
    MainView view;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TexturrEditor)
};
