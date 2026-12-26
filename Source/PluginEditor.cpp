#include "PluginEditor.h"
#include "Presets.h"

namespace p = texturr::params;
using namespace texturr;

namespace
{
juce::Font font (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
}

// Posiciones fijas de la ventana (1000 x 700)
const juce::Rectangle<int> discArea { 16, 60, 350, 350 }, scopeArea { 16, 420, 350, 56 },
                           layerArea { 380, 60, 604, 416 }, modArea { 16, 488, 868, 200 },
                           outArea { 896, 488, 88, 200 };
}

// ---------------------------------------------------------------- estilo
ui::LookAndFeel::LookAndFeel()
{
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::PopupMenu::backgroundColourId, raised);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, layer[0]);
    setColour (juce::PopupMenu::highlightedTextColourId, background);
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::TextButton::textColourOnId, background);
    setColour (juce::ToggleButton::textColourId, text);
    setColour (juce::ToggleButton::tickColourId, layer[0]);
    setColour (juce::ToggleButton::tickDisabledColourId, muted);
    setColour (juce::Slider::textBoxTextColourId, muted);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::rotarySliderFillColourId, layer[0]);
}

void ui::LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float position,
                                        float startAngle, float endAngle, juce::Slider& slider)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (3.0f);
    const float r = 0.5f * juce::jmin (area.getWidth(), area.getHeight());
    const auto c = area.getCentre();
    const float angle = startAngle + position * (endAngle - startAngle);

    g.setColour (raised);
    g.fillEllipse (c.x - r + 5.0f, c.y - r + 5.0f, 2.0f * r - 10.0f, 2.0f * r - 10.0f);

    juce::Path track, value;
    track.addCentredArc (c.x, c.y, r - 2.0f, r - 2.0f, 0.0f, startAngle, endAngle, true);
    value.addCentredArc (c.x, c.y, r - 2.0f, r - 2.0f, 0.0f, startAngle, angle, true);
    const juce::PathStrokeType stroke (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (line);
    g.strokePath (track, stroke);
    g.setColour (slider.findColour (juce::Slider::rotarySliderFillColourId));
    g.strokePath (value, stroke);

    g.setColour (text);
    g.drawLine ({ c.getPointOnCircumference (r * 0.2f, angle), c.getPointOnCircumference (r - 7.0f, angle) }, 2.0f);
}

void ui::LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                            bool hover, bool down)
{
    auto colour = button.getToggleState() ? button.findColour (juce::TextButton::buttonOnColourId)
                                          : raised;
    if (hover || down)
        colour = colour.brighter (0.12f);
    g.setColour (colour);
    g.fillRoundedRectangle (button.getLocalBounds().toFloat(), 8.0f);
}

void ui::LookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    g.setColour (raised);
    g.fillRoundedRectangle (0.0f, 0.0f, static_cast<float> (w), static_cast<float> (h), 6.0f);
    juce::Path arrow;
    arrow.addTriangle (w - 13.0f, h * 0.42f, w - 5.0f, h * 0.42f, w - 9.0f, h * 0.64f);
    g.setColour (muted);
    g.fillPath (arrow);
}

juce::Font ui::LookAndFeel::getComboBoxFont (juce::ComboBox&)          { return font (13.0f); }
juce::Font ui::LookAndFeel::getTextButtonFont (juce::TextButton&, int) { return font (14.0f, true); }

// ---------------------------------------------------------------- controles
ui::Knob::Knob()
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 76, 15);
    addAndMakeVisible (slider);
}

void ui::Knob::attach (juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& name)
{
    attachment.reset();
    title = name;
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, id, slider);
    if (auto* param = state.getParameter (id))
        slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    repaint();
}

void ui::Knob::resized() { slider.setBounds (getLocalBounds().withTrimmedTop (14)); }

void ui::Knob::paint (juce::Graphics& g)
{
    g.setColour (text);
    g.setFont (font (12.0f, true));
    g.drawText (title, getLocalBounds().removeFromTop (14), juce::Justification::centred);
}

void ui::Choice::attach (juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& name)
{
    attachment.reset();
    title = name;
    box.clear (juce::dontSendNotification);
    if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (id)))
        box.addItemList (param->choices, 1);
    addAndMakeVisible (box);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, id, box);
    resized();
    repaint();
}

void ui::Choice::resized() { box.setBounds (getLocalBounds().withTrimmedTop (title.isEmpty() ? 0 : 14)); }

void ui::Choice::paint (juce::Graphics& g)
{
    g.setColour (muted);
    g.setFont (font (11.0f));
    if (title.isNotEmpty())
        g.drawText (title, getLocalBounds().removeFromTop (14), juce::Justification::centredLeft);
}

// ---------------------------------------------------------------- disco
juce::Point<float> ui::Disc::toDisc (float x01, float y01) const
{
    const float x = juce::jlimit (-1.0f, 1.0f, 2.0f * x01 - 1.0f);
    const float y = juce::jlimit (-1.0f, 1.0f, 2.0f * y01 - 1.0f);
    const float u = x * std::sqrt (1.0f - 0.5f * y * y);
    const float v = y * std::sqrt (1.0f - 0.5f * x * x);
    return getLocalBounds().toFloat().getCentre() + juce::Point<float> (u, -v) * radius();
}

juce::Point<float> ui::Disc::fromDisc (juce::Point<float> point) const
{
    auto d = (point - getLocalBounds().toFloat().getCentre()) / radius();
    d.y = -d.y;
    const float length = d.getDistanceFromOrigin();
    if (length > 1.0f)
        d /= length;

    const float k = 2.0f * std::sqrt (2.0f), s = d.x * d.x - d.y * d.y;
    auto root = [] (float a) { return std::sqrt (juce::jmax (0.0f, a)); };
    const float x = 0.5f * (root (2.0f + s + k * d.x) - root (2.0f + s - k * d.x));
    const float y = 0.5f * (root (2.0f - s + k * d.y) - root (2.0f - s - k * d.y));
    return { 0.5f * (x + 1.0f), 0.5f * (y + 1.0f) };
}

juce::RangedAudioParameter* ui::Disc::parameter (const char* name) const
{
    return processor.apvts.getParameter (p::layerId (selected, name));
}

void ui::Disc::advance (float seconds)
{
    for (auto& d : dots)
        d.age += seconds;

    std::array<TexturrProcessor::GrainEvent, 128> incoming;
    const int n = processor.readGrainEvents (incoming.data(), static_cast<int> (incoming.size()));
    for (int i = 0; i < n; ++i)
        dots.push_back ({ incoming[static_cast<size_t> (i)].layer, incoming[static_cast<size_t> (i)].back,
                          incoming[static_cast<size_t> (i)].semitones, incoming[static_cast<size_t> (i)].seconds, 0.0f });

    while (! dots.empty() && (dots.size() > 300 || dots.front().age > 1.0f))
        dots.pop_front();
    repaint();
}

void ui::Disc::discardPending()
{
    std::array<TexturrProcessor::GrainEvent, 128> old;
    while (processor.readGrainEvents (old.data(), static_cast<int> (old.size())) > 0) {}
}

void ui::Disc::paint (juce::Graphics& g)
{
    const auto centre = getLocalBounds().toFloat().getCentre();
    const float r = radius();
    g.setColour (panel);
    g.fillEllipse (centre.x - r, centre.y - r, 2 * r, 2 * r);

    g.setColour (line.withAlpha (0.55f));
    for (float ring : { 0.33f, 0.66f, 1.0f })
        g.drawEllipse (centre.x - r * ring, centre.y - r * ring, 2 * r * ring, 2 * r * ring, 1.0f);
    g.drawLine (centre.x - r, centre.y, centre.x + r, centre.y, 1.0f);

    g.setColour (muted);
    g.setFont (font (11.0f));
    g.drawText ("+24 st", juce::Rectangle<float> (centre.x - 30, centre.y - r + 6, 60, 14), juce::Justification::centred);
    g.drawText ("-24 st", juce::Rectangle<float> (centre.x - 30, centre.y + r - 20, 60, 14), juce::Justification::centred);
    g.drawText ("now", juce::Rectangle<float> (centre.x - r + 8, centre.y + 14, 40, 14), juce::Justification::left);
    g.drawText ("3 s", juce::Rectangle<float> (centre.x + r - 48, centre.y + 2, 40, 14), juce::Justification::right);

    for (const auto& d : dots)
    {
        const float life = juce::jlimit (0.15f, 1.0f, d.seconds + 0.25f);
        if (d.age > life)
            continue;
        const float fade = 1.0f - d.age / life;
        const auto at = toDisc (std::sqrt (juce::jlimit (0.0f, 1.0f, d.back / maxBack)),
                                (d.semitones + 24.0f) / 48.0f);
        const float size = 5.0f + 14.0f * std::sqrt (juce::jmin (d.seconds, 0.5f));
        g.setColour (layer[static_cast<size_t> (d.layer)].withAlpha (0.15f + 0.75f * fade));
        g.fillEllipse (at.x - size * 0.5f, at.y - size * 0.5f, size, size);
    }

    // Manejadores: uno por capa activa; el de la capa elegida, mas grande
    for (int l = 0; l < p::numLayers; ++l)
    {
        const bool on = processor.apvts.getRawParameterValue (p::layerId (l, "on"))->load() > 0.5f;
        if (! on && l != selected)
            continue;
        const float offset = processor.apvts.getRawParameterValue (p::layerId (l, "offset"))->load();
        const float pitch = processor.apvts.getRawParameterValue (p::layerId (l, "pitch"))->load();
        const auto at = toDisc (std::sqrt (juce::jlimit (0.0f, 1.0f, offset / (1000.0f * maxBack))),
                                (pitch + 24.0f) / 48.0f);
        const float size = l == selected ? 22.0f : 13.0f;
        g.setColour (layer[static_cast<size_t> (l)].withAlpha (on ? 1.0f : 0.5f));
        g.drawEllipse (at.x - size * 0.5f, at.y - size * 0.5f, size, size, 3.0f);
        g.setFont (font (11.0f, true));
        if (l == selected)
            g.drawText (juce::String::charToString (static_cast<juce::juce_wchar> ('A' + l)),
                        juce::Rectangle<float> (size, size).withCentre (at), juce::Justification::centred);
    }
}

void ui::Disc::mouseDown (const juce::MouseEvent& e)
{
    for (auto* name : { "offset", "pitch" })
        parameter (name)->beginChangeGesture();
    mouseDrag (e);
}

void ui::Disc::mouseDrag (const juce::MouseEvent& e)
{
    const auto at = fromDisc (e.position);
    auto set = [this] (const char* name, float value)
    {
        auto* param = parameter (name);
        param->setValueNotifyingHost (param->convertTo0to1 (value));
    };
    // El eje horizontal es cuadratico: mas precision en retardos cortos
    set ("offset", juce::jmin (2000.0f, at.x * at.x * maxBack * 1000.0f));
    set ("pitch", std::round (at.y * 48.0f - 24.0f));
}

void ui::Disc::mouseUp (const juce::MouseEvent&)
{
    for (auto* name : { "offset", "pitch" })
        parameter (name)->endChangeGesture();
}

void ui::Scope::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    g.setColour (panel);
    g.fillRoundedRectangle (area, 8.0f);

    const float middle = area.getCentreY();
    const float step = (area.getWidth() - 12.0f) / TexturrProcessor::scopeSize;
    g.setColour (muted);
    for (int age = 0; age < TexturrProcessor::scopeSize; ++age)
    {
        const float h = juce::jmax (1.0f, juce::jmin (1.0f, processor.scopeValue (age)) * (area.getHeight() - 12.0f));
        g.fillRect (area.getRight() - 6.0f - (age + 1) * step, middle - h * 0.5f, juce::jmax (1.0f, step - 0.5f), h);
    }

    g.setColour (text);
    g.setFont (font (11.0f));
    const auto name = processor.getAudioName();
    g.drawText (name.isEmpty() ? juce::String ("Live input - drop an audio file here") : name,
                area.reduced (8.0f, 3.0f), juce::Justification::topLeft);
}

// ---------------------------------------------------------------- ventana
TexturrEditor::TexturrEditor (TexturrProcessor& owner)
    : AudioProcessorEditor (owner), processor (owner), disc (owner), scope (owner)
{
    setLookAndFeel (&look);
    auto& state = processor.apvts;

    for (int i = 0; i < numPresets; ++i)
        presetBox.addItem (presets[i].name, i + 1);
    presetBox.onChange = [this]
    {
        const int index = presetBox.getSelectedId() - 1;
        if (index >= 0)
            processor.applyPreset (index);
    };
    auto step = [this] (int delta)
    {
        const int index = (processor.getPresetIndex() + delta + numPresets) % numPresets;
        processor.applyPreset (index);
        presetBox.setSelectedId (index + 1, juce::dontSendNotification);
    };
    previous.onClick = [step] { step (-1); };
    next.onClick = [step] { step (1); };
    save.onClick = [this]
    {
        chooseFile ("Save preset", "*.texturr", true,
                    [this] (const juce::File& f) { processor.savePresetFile (f.withFileExtension ("texturr")); });
    };
    open.onClick = [this]
    {
        chooseFile ("Open preset", "*.texturr", false,
                    [this] (const juce::File& f) { processor.loadPresetFile (f); });
    };
    loadAudio.onClick = [this]
    {
        chooseFile ("Load audio", "*.wav;*.aif;*.aiff;*.flac;*.mp3", false,
                    [this] (const juce::File& f) { processor.loadAudio (f); refreshHeader(); });
    };
    liveInput.onClick = [this] { processor.clearAudio(); refreshHeader(); };
    freeze.setClickingTogglesState (true);
    freeze.setColour (juce::TextButton::buttonOnColourId, ui::layer[2]);
    freezeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, "freeze", freeze);

    for (juce::Component* c : std::initializer_list<juce::Component*> { &presetBox, &previous, &next, &save,
                                                                        &open, &loadAudio, &liveInput, &freeze,
                                                                        &disc, &scope, &layerOn })
        addAndMakeVisible (c);

    for (int l = 0; l < p::numLayers; ++l)
    {
        auto& tab = tabs[static_cast<size_t> (l)];
        tab.setButtonText ("Layer " + juce::String::charToString (static_cast<juce::juce_wchar> ('A' + l)));
        tab.setColour (juce::TextButton::buttonOnColourId, ui::layer[static_cast<size_t> (l)]);
        tab.onClick = [this, l] { selectLayer (l); };
        addAndMakeVisible (tab);
    }
    for (auto& k : knobs)
        addAndMakeVisible (k);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &voices, &sync, &scale, &filter, &slope,
                                                                        &driveKnob, &mixKnob, &outputKnob })
        addAndMakeVisible (c);

    for (int m = 0; m < p::numMods; ++m)
    {
        auto& panel = mods[static_cast<size_t> (m)];
        for (auto& k : panel.knobs)   addChildComponent (k);
        for (auto& o : panel.options) addChildComponent (o);
        auto knob = [&] (int i, const char* id, const char* name)
        {
            panel.knobs[static_cast<size_t> (i)].attach (state, p::modId (m, id), name);
            panel.knobs[static_cast<size_t> (i)].setVisible (true);
        };
        auto option = [&] (int i, const char* id, const char* name)
        {
            panel.options[static_cast<size_t> (i)].attach (state, p::modId (m, id), name);
            panel.options[static_cast<size_t> (i)].setVisible (true);
        };
        if (m == 0) { knob (0, "rate", "Rate"); option (0, "wave", "Wave"); option (1, "sync", "Sync"); }
        if (m == 1) { knob (0, "attack", "Attack"); knob (1, "release", "Release"); }
        if (m == 2) { knob (0, "rate", "Rate"); knob (1, "smooth", "Smooth"); }
        if (m == 3) { knob (0, "value", "Macro"); }

        for (int r = 0; r < p::numRoutes; ++r)
        {
            const auto i = static_cast<size_t> (r);
            const juce::String n (r + 1);
            panel.dest[i].attach (state, p::modId (m, "dest" + n), {});
            panel.target[i].attach (state, p::modId (m, "layer" + n), {});
            addAndMakeVisible (panel.dest[i]);
            addAndMakeVisible (panel.target[i]);
            auto& amount = panel.amount[i];
            amount.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            amount.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            amount.setPopupDisplayEnabled (true, true, this);
            addAndMakeVisible (amount);
            panel.amountAttachment[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
                state, p::modId (m, "amount" + n), amount);
            amount.setDoubleClickReturnValue (true, 0.0);
        }
    }
    driveKnob.attach (state, "drive", "Drive");
    mixKnob.attach (state, "mix", "Mix");
    outputKnob.attach (state, "output", "Output");

    selectLayer (0);
    refreshHeader();
    setSize (1000, 700);
    sendLookAndFeelChange();   // las cajas de texto se crearon antes del estilo
    disc.discardPending();
    startTimerHz (30);
}

TexturrEditor::~TexturrEditor()
{
    // Primero los enlaces, despues el temporizador y por ultimo el estilo
    freezeAttachment.reset();
    layerOnAttachment.reset();
    for (auto& k : knobs) k.attachment.reset();
    for (auto* k : { &voices, &driveKnob, &mixKnob, &outputKnob }) k->attachment.reset();
    for (auto* c : { &sync, &scale, &filter, &slope }) c->attachment.reset();
    for (auto& panel : mods)
    {
        for (auto& k : panel.knobs) k.attachment.reset();
        for (auto& o : panel.options) o.attachment.reset();
        for (auto& d : panel.dest) d.attachment.reset();
        for (auto& t : panel.target) t.attachment.reset();
        for (auto& a : panel.amountAttachment) a.reset();
    }
    stopTimer();
    setLookAndFeel (nullptr);
}

void TexturrEditor::selectLayer (int layer)
{
    selected = layer;
    auto& state = processor.apvts;
    const auto colour = ui::layer[static_cast<size_t> (layer)];

    for (int l = 0; l < p::numLayers; ++l)
        tabs[static_cast<size_t> (l)].setToggleState (l == layer, juce::dontSendNotification);

    layerOnAttachment.reset();
    layerOnAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        state, p::layerId (layer, "on"), layerOn);
    layerOn.setColour (juce::ToggleButton::tickColourId, colour);

    for (int c = 0; c < p::numCont; ++c)
    {
        auto& knob = knobs[static_cast<size_t> (c)];
        knob.slider.setColour (juce::Slider::rotarySliderFillColourId, colour);
        knob.attach (state, p::layerId (layer, p::cont[c].id), p::cont[c].name);
    }
    voices.slider.setColour (juce::Slider::rotarySliderFillColourId, colour);
    voices.attach (state, p::layerId (layer, "voices"), "Voices");
    sync.attach (state, p::layerId (layer, "sync"), "Sync");
    scale.attach (state, p::layerId (layer, "scale"), "Scale");
    filter.attach (state, p::layerId (layer, "filter"), "Filter");
    slope.attach (state, p::layerId (layer, "slope"), "Slope");
    disc.select (layer);
    repaint();
}

void TexturrEditor::chooseFile (const juce::String& title, const juce::String& pattern, bool saving,
                                std::function<void (const juce::File&)> done)
{
    chooser = std::make_unique<juce::FileChooser> (title, juce::File(), pattern);
    const int mode = juce::FileBrowserComponent::canSelectFiles
                    | (saving ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                              : juce::FileBrowserComponent::openMode);
    chooser->launchAsync (mode, [done] (const juce::FileChooser& fc)
    {
        if (fc.getResult() != juce::File())
            done (fc.getResult());
    });
}

void TexturrEditor::refreshHeader()
{
    presetBox.setSelectedId (processor.getPresetIndex() + 1, juce::dontSendNotification);
    liveInput.setEnabled (processor.getAudioName().isNotEmpty());
    scope.repaint();
}

bool TexturrEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    return files.size() == 1 && juce::File (files[0]).hasFileExtension ("wav;aif;aiff;flac;mp3");
}

void TexturrEditor::filesDropped (const juce::StringArray& files, int, int)
{
    processor.loadAudio (juce::File (files[0]));
    refreshHeader();
}

void TexturrEditor::timerCallback()
{
    disc.advance (1.0f / 30.0f);
    scope.repaint();
}

void TexturrEditor::paint (juce::Graphics& g)
{
    g.fillAll (ui::background);
    g.setColour (ui::text);
    g.setFont (font (28.0f, true));
    g.drawText ("texturr", 18, 8, 140, 40, juce::Justification::centredLeft);

    g.setColour (ui::panel);
    g.fillRoundedRectangle (layerArea.toFloat(), 12.0f);
    g.fillRoundedRectangle (outArea.toFloat(), 12.0f);
    g.setColour (ui::layer[static_cast<size_t> (selected)]);
    g.fillRect (layerArea.getX() + 12, layerArea.getY() + 46, layerArea.getWidth() - 24, 2);

    const char* rowNames[] = { "grain", "time", "tone", "echo", "filter" };
    g.setColour (ui::muted);
    g.setFont (font (12.0f, true));
    for (int row = 0; row < 5; ++row)
        g.drawText (rowNames[row], layerArea.getX() + 12, layerArea.getY() + 52 + row * 72, 48, 72,
                    juce::Justification::centredLeft);

    const char* modNames[] = { "LFO", "Envelope", "Random", "Macro" };
    const int width = (modArea.getWidth() - 3 * 8) / 4;
    for (int m = 0; m < p::numMods; ++m)
    {
        const juce::Rectangle<int> box (modArea.getX() + m * (width + 8), modArea.getY(), width, modArea.getHeight());
        g.setColour (ui::panel);
        g.fillRoundedRectangle (box.toFloat(), 12.0f);
        g.setColour (ui::text);
        g.setFont (font (13.0f, true));
        g.drawText (modNames[m], box.reduced (10, 6).removeFromTop (16), juce::Justification::topLeft);
    }
}

void TexturrEditor::resized()
{
    // Cabecera
    previous.setBounds (170, 14, 30, 28);
    presetBox.setBounds (204, 14, 250, 28);
    next.setBounds (458, 14, 30, 28);
    save.setBounds (496, 14, 62, 28);
    open.setBounds (564, 14, 62, 28);
    loadAudio.setBounds (660, 14, 110, 28);
    liveInput.setBounds (776, 14, 62, 28);
    freeze.setBounds (890, 14, 94, 28);

    disc.setBounds (discArea);
    scope.setBounds (scopeArea);

    // Capa elegida
    for (int l = 0; l < p::numLayers; ++l)
        tabs[static_cast<size_t> (l)].setBounds (layerArea.getX() + 12 + l * 100, layerArea.getY() + 10, 94, 30);
    layerOn.setBounds (layerArea.getRight() - 112, layerArea.getY() + 12, 100, 26);

    auto cell = [] (int column, int row)
    {
        return juce::Rectangle<int> (layerArea.getX() + 64 + column * 106, layerArea.getY() + 52 + row * 72, 104, 70);
    };
    auto knob = [this] (p::Cont c) -> ui::Knob& { return knobs[static_cast<size_t> (c)]; };
    auto box = [&cell] (int column, int row) { return cell (column, row).withSizeKeepingCentre (96, 40); };

    knob (p::size).setBounds (cell (0, 0));      knob (p::density).setBounds (cell (1, 0));
    knob (p::shape).setBounds (cell (2, 0));     voices.setBounds (cell (3, 0));
    sync.setBounds (box (4, 0));
    knob (p::offset).setBounds (cell (0, 1));    knob (p::spray).setBounds (cell (1, 1));
    knob (p::reverse).setBounds (cell (2, 1));   knob (p::spread).setBounds (cell (3, 1));
    knob (p::pitch).setBounds (cell (0, 2));     knob (p::pitchRandom).setBounds (cell (1, 2));
    scale.setBounds (box (2, 2));
    knob (p::feedback).setBounds (cell (0, 3));  knob (p::feedbackHp).setBounds (cell (1, 3));
    knob (p::feedbackLp).setBounds (cell (2, 3));
    knob (p::cutoff).setBounds (cell (0, 4));    knob (p::reso).setBounds (cell (1, 4));
    filter.setBounds (box (2, 4));               slope.setBounds (box (3, 4));
    knob (p::level).setBounds (cell (4, 4));

    // Moduladores
    const int width = (modArea.getWidth() - 3 * 8) / 4;
    for (int m = 0; m < p::numMods; ++m)
    {
        auto& panel = mods[static_cast<size_t> (m)];
        const int x = modArea.getX() + m * (width + 8), y = modArea.getY() + 26;
        if (m == 0)
        {
            panel.knobs[0].setBounds (x + 8, y, 80, 76);
            panel.options[0].setBounds (x + 100, y + 2, 98, 36);
            panel.options[1].setBounds (x + 100, y + 40, 98, 36);
        }
        else
        {
            panel.knobs[0].setBounds (x + (m == 3 ? 66 : 14), y, 80, 76);
            panel.knobs[1].setBounds (x + 112, y, 80, 76);
        }
        for (int r = 0; r < p::numRoutes; ++r)
        {
            const auto i = static_cast<size_t> (r);
            const int rowY = y + 90 + r * 38;
            panel.dest[i].setBounds (x + 8, rowY + 4, 86, 24);
            panel.target[i].setBounds (x + 100, rowY + 4, 54, 24);
            panel.amount[i].setBounds (x + 166, rowY, 34, 34);
        }
    }
    driveKnob.setBounds (outArea.getX() + 4, outArea.getY() + 4, 80, 62);
    mixKnob.setBounds (outArea.getX() + 4, outArea.getY() + 68, 80, 62);
    outputKnob.setBounds (outArea.getX() + 4, outArea.getY() + 132, 80, 62);
}
