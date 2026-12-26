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
const juce::Rectangle<int> stageArea { 16, 56, 968, 300 }, panelArea { 16, 404, 868, 282 },
                           outArea { 896, 404, 88, 282 };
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

// ---------------------------------------------------------------- escenario
juce::RangedAudioParameter* ui::Stage::parameter (const char* name) const
{
    return processor.apvts.getParameter (p::layerId (selected, name));
}

void ui::Stage::discardPending()
{
    std::array<TexturrProcessor::GrainEvent, 128> old;
    while (processor.readGrainEvents (old.data(), static_cast<int> (old.size())) > 0) {}
}

void ui::Stage::advance (float seconds)
{
    for (auto& g : grains)
        g.age += seconds;

    std::array<TexturrProcessor::GrainEvent, 128> incoming;
    const int n = processor.readGrainEvents (incoming.data(), static_cast<int> (incoming.size()));
    for (int i = 0; i < n; ++i)
    {
        const auto& e = incoming[static_cast<size_t> (i)];
        grains.push_back ({ e.layer, e.back, e.semitones, e.seconds, 0.0f });
    }
    while (! grains.empty() && (grains.size() > 300 || grains.front().age > 1.2f))
        grains.pop_front();
    repaint();
}

void ui::Stage::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    g.setColour (panel);
    g.fillRoundedRectangle (area, 14.0f);

    g.setColour (line.withAlpha (0.45f));
    for (int s = 1; s < static_cast<int> (span); ++s)
        g.fillRect (xFor (static_cast<float> (s)), 24.0f, 1.0f, area.getHeight() - 48.0f);
    g.fillRect (12.0f, yFor (0.0f), area.getWidth() - 24.0f, 1.0f);

    // Onda simetrica
    juce::Path wave;
    const float middle = area.getCentreY(), reach = area.getHeight() * 0.36f;
    auto level = [this] (int i) { return std::sqrt (juce::jlimit (0.0f, 1.0f, processor.scopeValue (i))); };
    wave.startNewSubPath (xFor (0.0f), middle);
    for (int i = 0; i < TexturrProcessor::scopeSize; ++i)
        wave.lineTo (xFor (0.01f * i), middle - level (i) * reach - 0.5f);
    for (int i = TexturrProcessor::scopeSize - 1; i >= 0; --i)
        wave.lineTo (xFor (0.01f * i), middle + level (i) * reach + 0.5f);
    wave.closeSubPath();
    g.setColour (muted.withAlpha (0.42f));
    g.fillPath (wave);

    // Zona de la capa elegida: offset, spray y recorrido
    const auto colour = ui::layer[static_cast<size_t> (selected)];
    const float offset = 0.001f * read (p::layerId (selected, "offset"));
    const float spray = 0.001f * read (p::layerId (selected, "spray"));
    const float range = read (p::layerId (selected, "move")) > 0.5f
                          ? 0.001f * read (p::layerId (selected, "range")) : 0.0f;
    const float right = xFor (juce::jmin (span, offset)), left = xFor (juce::jmin (span, offset + spray + range));
    g.setColour (colour.withAlpha (0.13f));
    g.fillRoundedRectangle (left, 22.0f, juce::jmax (3.0f, right - left), area.getHeight() - 44.0f, 6.0f);

    // Granos: se desvanecen al terminar
    for (const auto& grain : grains)
    {
        const float life = juce::jlimit (0.2f, 1.2f, grain.seconds + 0.3f);
        if (grain.age > life || grain.back > span)
            continue;
        const float fade = 1.0f - grain.age / life;
        const float width = juce::jmax (8.0f, grain.seconds / span * (area.getWidth() - 24.0f));
        const float x = juce::jmin (xFor (grain.back), area.getWidth() - 12.0f - width);
        const float height = 5.0f + 6.0f * fade;
        g.setColour (ui::layer[static_cast<size_t> (grain.layer)].withAlpha (0.12f + 0.8f * fade));
        g.fillRoundedRectangle (x, yFor (grain.semitones) - height * 0.5f, width, height, height * 0.5f);
    }

    // Manejador de la capa elegida
    const juce::Point<float> handle (xFor (juce::jmin (span, offset)), yFor (read (p::layerId (selected, "pitch"))));
    g.setColour (background);
    g.fillEllipse (juce::Rectangle<float> (24.0f, 24.0f).withCentre (handle));
    g.setColour (colour);
    g.drawEllipse (juce::Rectangle<float> (24.0f, 24.0f).withCentre (handle), 3.0f);
    g.setFont (font (12.0f, true));
    g.drawText (juce::String::charToString (static_cast<juce::juce_wchar> ('A' + selected)),
                juce::Rectangle<float> (24.0f, 24.0f).withCentre (handle), juce::Justification::centred);

    g.setColour (muted);
    g.setFont (font (12.0f));
    const auto name = processor.getAudioName();
    const bool frozen = read ("freeze") > 0.5f;
    g.drawText ((name.isEmpty() ? juce::String ("Live input - drop an audio file here") : name)
                    + (frozen ? "   |   FROZEN" : ""), area.reduced (12.0f, 6.0f), juce::Justification::topLeft);
    g.drawText ("drag: left = older, up = higher", area.reduced (12.0f, 6.0f), juce::Justification::topRight);
    g.drawText ("5 s ago", area.reduced (12.0f, 6.0f), juce::Justification::bottomLeft);
    g.drawText ("now", area.reduced (12.0f, 6.0f), juce::Justification::bottomRight);
}

void ui::Stage::mouseDown (const juce::MouseEvent& e)
{
    for (auto* name : { "offset", "pitch" })
        parameter (name)->beginChangeGesture();
    mouseDrag (e);
}

void ui::Stage::mouseDrag (const juce::MouseEvent& e)
{
    auto set = [this] (const char* name, float value)
    {
        auto* param = parameter (name);
        param->setValueNotifyingHost (param->convertTo0to1 (value));
    };
    const float secondsAgo = (getWidth() - 12.0f - e.position.x) / (getWidth() - 24.0f) * span;
    const float semitones = (getHeight() * 0.5f - e.position.y) / (getHeight() * 0.5f - 22.0f) * 24.0f;
    set ("offset", juce::jlimit (0.0f, 2000.0f, secondsAgo * 1000.0f));
    set ("pitch", std::round (juce::jlimit (-24.0f, 24.0f, semitones)));
}

void ui::Stage::mouseUp (const juce::MouseEvent&)
{
    for (auto* name : { "offset", "pitch" })
        parameter (name)->endChangeGesture();
}

// ---------------------------------------------------------------- ventana
TexturrEditor::TexturrEditor (TexturrProcessor& owner)
    : AudioProcessorEditor (owner), processor (owner), stage (owner)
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

    random.onClick = [this] { processor.randomise(); undo.setEnabled (true); };
    undo.onClick = [this] { processor.undoRandomise(); undo.setEnabled (processor.canUndo()); };
    undo.setEnabled (processor.canUndo());
    more.onClick = [this] { updateVisibility(); };

    for (juce::Component* c : std::initializer_list<juce::Component*> { &presetBox, &previous, &next, &save,
                                                                        &open, &random, &undo, &loadAudio,
                                                                        &liveInput, &freeze, &stage })
        addAndMakeVisible (c);

    const char* tabNames[] = { "Layer A", "Layer B", "Layer C", "Effects", "Modulation" };
    for (int t = 0; t < numPages; ++t)
    {
        auto& tab = tabs[static_cast<size_t> (t)];
        tab.setButtonText (tabNames[t]);
        tab.setColour (juce::TextButton::buttonOnColourId,
                       t < p::numLayers ? ui::layer[static_cast<size_t> (t)] : ui::muted);
        tab.onClick = [this, t] { showPage (t); };
        addAndMakeVisible (tab);
    }
    for (auto& k : knobs)
        addChildComponent (k);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &layerOn, &more, &voices, &move, &sync,
                                                                        &scale, &filter, &slope, &delayStyle,
                                                                        &delaySync, &reverbMode, &reverbColour,
                                                                        &delayOn, &reverbOn, &pingPong })
        addChildComponent (c);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &driveKnob, &mixKnob, &outputKnob })
        addAndMakeVisible (c);

    for (int i = 0; i < p::numFx; ++i)
    {
        addChildComponent (fxKnobs[static_cast<size_t> (i)]);
        fxKnobs[static_cast<size_t> (i)].attach (state, p::fx[i].id, p::fx[i].name);
    }
    delayStyle.attach (state, "dl_style", "Character");
    delaySync.attach (state, "dl_sync", "Sync");
    reverbMode.attach (state, "rv_mode", "Mode");
    reverbColour.attach (state, "rv_colour", "Colour");
    const std::pair<juce::ToggleButton*, const char*> switches[] = {
        { &delayOn, "dl_on" }, { &reverbOn, "rv_on" }, { &pingPong, "dl_pingpong" } };
    for (size_t i = 0; i < 3; ++i)
        fxButtons[i] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            state, switches[i].second, *switches[i].first);

    for (int m = 0; m < p::numMods; ++m)
    {
        auto& panel = mods[static_cast<size_t> (m)];
        for (auto& k : panel.knobs)   addChildComponent (k);
        for (auto& o : panel.options) addChildComponent (o);
        auto knob = [&] (int i, const char* id, const char* name)
        {
            panel.knobs[static_cast<size_t> (i)].attach (state, p::modId (m, id), name);
        };
        auto option = [&] (int i, const char* id, const char* name)
        {
            panel.options[static_cast<size_t> (i)].attach (state, p::modId (m, id), name);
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
            addChildComponent (panel.dest[i]);
            addChildComponent (panel.target[i]);
            auto& amount = panel.amount[i];
            amount.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            amount.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            amount.setPopupDisplayEnabled (true, true, this);
            addChildComponent (amount);
            panel.amountAttachment[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
                state, p::modId (m, "amount" + n), amount);
            amount.setDoubleClickReturnValue (true, 0.0);
        }
    }
    driveKnob.attach (state, "drive", "Drive");
    mixKnob.attach (state, "mix", "Mix");
    outputKnob.attach (state, "output", "Output");

    attachLayer (0);
    showPage (layerA);
    refreshHeader();
    setSize (1000, 700);
    sendLookAndFeelChange();   // las cajas de texto se crearon antes del estilo
    stage.discardPending();
    startTimerHz (30);
}

TexturrEditor::~TexturrEditor()
{
    // Primero los enlaces, despues el temporizador y por ultimo el estilo
    freezeAttachment.reset();
    layerOnAttachment.reset();
    for (auto& k : knobs) k.attachment.reset();
    for (auto* k : { &voices, &driveKnob, &mixKnob, &outputKnob }) k->attachment.reset();
    for (auto* c : { &move, &sync, &scale, &filter, &slope, &delayStyle, &delaySync, &reverbMode, &reverbColour })
        c->attachment.reset();
    for (auto& k : fxKnobs) k.attachment.reset();
    for (auto& b : fxButtons) b.reset();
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

void TexturrEditor::attachLayer (int newLayer)
{
    layer = newLayer;
    auto& state = processor.apvts;
    const auto colour = ui::layer[static_cast<size_t> (layer)];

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
    move.attach (state, p::layerId (layer, "move"), "Move");
    sync.attach (state, p::layerId (layer, "sync"), "Sync");
    scale.attach (state, p::layerId (layer, "scale"), "Scale");
    filter.attach (state, p::layerId (layer, "filter"), "Filter");
    slope.attach (state, p::layerId (layer, "slope"), "Slope");
    stage.select (layer);
}

void TexturrEditor::showPage (int newPage)
{
    page = newPage;
    if (page < p::numLayers && page != layer)
        attachLayer (page);
    for (int t = 0; t < numPages; ++t)
        tabs[static_cast<size_t> (t)].setToggleState (t == page, juce::dontSendNotification);
    updateVisibility();
    resized();
    repaint();
}

void TexturrEditor::updateVisibility()
{
    const bool onLayer = page < p::numLayers, extra = onLayer && more.getToggleState();
    const bool basic = onLayer && ! extra;

    layerOn.setVisible (onLayer);
    more.setVisible (onLayer);
    for (auto c : { p::size, p::density, p::jitter, p::pitch, p::pitchRandom, p::spray, p::level,
                    p::speed, p::range, p::reverse, p::feedback, p::cutoff })
        knobs[static_cast<size_t> (c)].setVisible (basic);
    move.setVisible (basic);
    for (auto c : { p::shape, p::offset, p::spread, p::feedbackHp, p::feedbackLp, p::reso })
        knobs[static_cast<size_t> (c)].setVisible (extra);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &voices, &sync, &scale, &filter, &slope })
        c->setVisible (extra);

    const bool fxPage = page == effects;
    for (auto& k : fxKnobs) k.setVisible (fxPage);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &delayStyle, &delaySync, &reverbMode,
                                                                        &reverbColour, &delayOn, &reverbOn,
                                                                        &pingPong })
        c->setVisible (fxPage);

    const bool modPage = page == modulation;
    for (int m = 0; m < p::numMods; ++m)
    {
        auto& panel = mods[static_cast<size_t> (m)];
        for (auto& k : panel.knobs)   k.setVisible (modPage && k.attachment != nullptr);
        for (auto& o : panel.options) o.setVisible (modPage && o.attachment != nullptr);
        for (size_t i = 0; i < 2; ++i)
        {
            panel.dest[i].setVisible (modPage);
            panel.target[i].setVisible (modPage);
            panel.amount[i].setVisible (modPage);
        }
    }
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
    stage.repaint();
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
    stage.advance (1.0f / 30.0f);
}

void TexturrEditor::paint (juce::Graphics& g)
{
    g.fillAll (ui::background);
    g.setColour (ui::text);
    g.setFont (font (28.0f, true));
    g.drawText ("texturr", 18, 8, 120, 40, juce::Justification::centredLeft);

    g.setColour (ui::panel);
    g.fillRoundedRectangle (outArea.toFloat(), 14.0f);
    if (page != modulation)
        g.fillRoundedRectangle (panelArea.toFloat(), 14.0f);

    const int x = panelArea.getX(), y = panelArea.getY();
    if (page == effects)
    {
        g.setColour (ui::line);
        g.fillRect (x + 16, y + 141, panelArea.getWidth() - 32, 1);
    }
    if (page == modulation)
    {
        const char* names[] = { "LFO", "Envelope", "Random", "Macro" };
        const int width = (panelArea.getWidth() - 3 * 8) / 4;
        for (int m = 0; m < p::numMods; ++m)
        {
            const juce::Rectangle<int> box (x + m * (width + 8), y, width, panelArea.getHeight());
            g.setColour (ui::panel);
            g.fillRoundedRectangle (box.toFloat(), 14.0f);
            g.setColour (ui::text);
            g.setFont (font (14.0f, true));
            g.drawText (names[m], box.reduced (12, 8).removeFromTop (18), juce::Justification::topLeft);
        }
    }
}

void TexturrEditor::resized()
{
    // Cabecera
    previous.setBounds (140, 14, 28, 28);
    presetBox.setBounds (172, 14, 232, 28);
    next.setBounds (408, 14, 28, 28);
    save.setBounds (442, 14, 52, 28);
    open.setBounds (498, 14, 52, 28);
    random.setBounds (562, 14, 80, 28);
    undo.setBounds (646, 14, 52, 28);
    loadAudio.setBounds (710, 14, 100, 28);
    liveInput.setBounds (814, 14, 52, 28);
    freeze.setBounds (896, 14, 88, 28);

    stage.setBounds (stageArea);
    for (int t = 0; t < numPages; ++t)
        tabs[static_cast<size_t> (t)].setBounds (16 + t * 112, 364, 106, 32);
    layerOn.setBounds (704, 368, 110, 26);
    more.setBounds (826, 368, 150, 26);

    const int x = panelArea.getX(), y = panelArea.getY();
    auto knob = [this] (p::Cont c) -> ui::Knob& { return knobs[static_cast<size_t> (c)]; };

    // Capa: siete controles grandes arriba y movimiento abajo
    auto big = [x, y] (int column, int row)
    {
        return juce::Rectangle<int> (x + 8 + column * 122, y + 14 + row * 134, 118, 120);
    };
    const p::Cont top[] = { p::size, p::density, p::jitter, p::pitch, p::pitchRandom, p::spray, p::level };
    for (int i = 0; i < 7; ++i)
        knob (top[i]).setBounds (big (i, 0));
    move.setBounds (big (0, 1).withSizeKeepingCentre (108, 42));
    const p::Cont bottom[] = { p::speed, p::range, p::reverse, p::feedback, p::cutoff };
    for (int i = 0; i < 5; ++i)
        knob (bottom[i]).setBounds (big (i + 1, 1));

    // "More": el resto
    const p::Cont rest[] = { p::offset, p::spread, p::shape, p::feedbackHp, p::feedbackLp, p::reso };
    for (int i = 0; i < 6; ++i)
        knob (rest[i]).setBounds (big (i, 0));
    voices.setBounds (big (6, 0));
    juce::Component* combos[] = { &sync, &scale, &filter, &slope };
    for (int i = 0; i < 4; ++i)
        combos[i]->setBounds (big (i, 1).withSizeKeepingCentre (108, 42));

    // Efectos: delay arriba, reverb abajo
    delayOn.setBounds (x + 16, y + 30, 100, 26);
    pingPong.setBounds (x + 16, y + 66, 110, 26);
    reverbOn.setBounds (x + 16, y + 188, 100, 26);
    delayStyle.setBounds (x + 134, y + 28, 100, 42);
    delaySync.setBounds (x + 134, y + 80, 100, 42);
    reverbMode.setBounds (x + 134, y + 168, 100, 42);
    reverbColour.setBounds (x + 134, y + 220, 100, 42);
    for (int i = 0; i < p::numFx; ++i)
    {
        const bool isReverb = i >= p::rvDecay;
        const int column = isReverb ? i - p::rvDecay : i;
        fxKnobs[static_cast<size_t> (i)].setBounds (x + 252 + column * 122, y + (isReverb ? 154 : 14), 118, 114);
    }

    // Moduladores
    const int width = (panelArea.getWidth() - 3 * 8) / 4;
    for (int m = 0; m < p::numMods; ++m)
    {
        auto& panel = mods[static_cast<size_t> (m)];
        const int left = x + m * (width + 8), y0 = y + 40;
        if (m == 0)
        {
            panel.knobs[0].setBounds (left + 8, y0, 92, 110);
            panel.options[0].setBounds (left + 106, y0 + 8, 96, 42);
            panel.options[1].setBounds (left + 106, y0 + 60, 96, 42);
        }
        else
        {
            panel.knobs[0].setBounds (left + (m == 3 ? 58 : 10), y0, 92, 110);
            panel.knobs[1].setBounds (left + 108, y0, 92, 110);
        }
        for (int r = 0; r < p::numRoutes; ++r)
        {
            const auto i = static_cast<size_t> (r);
            const int rowY = y0 + 140 + r * 46;
            panel.dest[i].setBounds (left + 8, rowY + 6, 88, 26);
            panel.target[i].setBounds (left + 100, rowY + 6, 58, 26);
            panel.amount[i].setBounds (left + 164, rowY, 40, 40);
        }
    }

    driveKnob.setBounds (outArea.getX() + 4, outArea.getY() + 8, 80, 86);
    mixKnob.setBounds (outArea.getX() + 4, outArea.getY() + 98, 80, 86);
    outputKnob.setBounds (outArea.getX() + 4, outArea.getY() + 188, 80, 86);
}
