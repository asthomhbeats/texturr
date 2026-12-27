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

// Posiciones fijas del diseno (1000 x 720)
const juce::Rectangle<int> stageArea { 16, 76, 968, 300 }, panelArea { 16, 424, 868, 282 },
                           outArea { 896, 424, 88, 282 };

using Slot = ui::Theme::Slot;

// "texturr" en serif cursiva, a franjas horizontales de colores retro
void drawLogo (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour outline)
{
    const juce::Font serif (juce::FontOptions (juce::Font::getDefaultSerifFontName(), 62.0f,
                                               juce::Font::bold | juce::Font::italic));
    juce::GlyphArrangement glyphs;
    glyphs.addLineOfText (serif, "texturr", 0.0f, 0.0f);
    juce::Path word;
    glyphs.createPath (word);
    word.scaleToFit (area.getX(), area.getY(), area.getWidth(), area.getHeight(), true);

    g.setColour (outline.withAlpha (0.6f));
    g.strokePath (word, juce::PathStrokeType (2.5f));

    const juce::Graphics::ScopedSaveState state (g);
    g.reduceClipRegion (word);
    const juce::uint32 stripes[] = { 0xff5ebd3e, 0xfffcb827, 0xfff7821b, 0xffe03a3e, 0xff963d97, 0xff009ddc };
    const auto box = word.getBounds();
    // El verde cubre las puntas altas y el borde superior de las minusculas,
    // para que las seis franjas se vean en todas las letras
    const float first = box.getHeight() * 0.31f, h = (box.getHeight() - first) / 5.0f;
    for (int i = 0; i < 6; ++i)
    {
        g.setColour (juce::Colour (stripes[i]));
        g.fillRect (box.getX(), i == 0 ? box.getY() : box.getY() + first + (i - 1) * h,
                    box.getWidth(), (i == 0 ? first : h) + 0.5f);
    }
}
}

// ---------------------------------------------------------------- estilo
void ui::LookAndFeel::refresh()
{
    const auto ink = theme[Theme::text], face = theme[Theme::button];
    const juce::Colour dark (0xff2a251f);
    setColour (juce::ComboBox::textColourId, ink);
    setColour (juce::ComboBox::backgroundColourId, face);
    setColour (juce::PopupMenu::backgroundColourId, face);
    setColour (juce::PopupMenu::textColourId, ink);
    setColour (juce::PopupMenu::headerTextColourId, theme[Theme::muted]);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, theme[Theme::effects]);
    setColour (juce::PopupMenu::highlightedTextColourId, dark);
    setColour (juce::TextButton::textColourOffId, ink);
    setColour (juce::TextButton::textColourOnId, dark);
    setColour (juce::ToggleButton::textColourId, ink);
    setColour (juce::ToggleButton::tickDisabledColourId, theme[Theme::muted]);
    setColour (juce::Slider::textBoxTextColourId, theme[Theme::muted]);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::backgroundColourId, face);
    setColour (juce::TextEditor::textColourId, ink);
    setColour (juce::TextEditor::outlineColourId, theme[Theme::line]);
    setColour (juce::CaretComponent::caretColourId, ink);
    setColour (juce::TooltipWindow::backgroundColourId, face);
    setColour (juce::TooltipWindow::textColourId, ink);
    setColour (juce::Label::textColourId, ink);
    setColour (juce::BubbleComponent::backgroundColourId, face);
}

void ui::LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float position,
                                        float startAngle, float endAngle, juce::Slider& slider)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (3.0f);
    const float r = 0.5f * juce::jmin (area.getWidth(), area.getHeight());
    const auto c = area.getCentre();
    const float angle = startAngle + position * (endAngle - startAngle);
    const float thick = juce::jlimit (3.0f, 6.0f, r * 0.15f), body = r - thick - 2.5f;

    g.setColour (theme[Theme::knob]);
    g.fillEllipse (c.x - body, c.y - body, 2.0f * body, 2.0f * body);
    g.setColour (theme[Theme::knob].darker (0.25f));
    g.drawEllipse (c.x - body, c.y - body, 2.0f * body, 2.0f * body, 1.2f);

    juce::Path track, value;
    track.addCentredArc (c.x, c.y, r - 2.0f, r - 2.0f, 0.0f, startAngle, endAngle, true);
    value.addCentredArc (c.x, c.y, r - 2.0f, r - 2.0f, 0.0f, startAngle, angle, true);
    const juce::PathStrokeType stroke (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (theme[Theme::line]);
    g.strokePath (track, stroke);
    g.setColour (slider.findColour (juce::Slider::rotarySliderFillColourId)
                     .withAlpha (slider.isEnabled() ? 1.0f : 0.25f));
    g.strokePath (value, stroke);

    g.setColour (theme[Theme::knob].contrasting (0.85f));
    g.drawLine ({ c.getPointOnCircumference (body * 0.35f, angle),
                  c.getPointOnCircumference (body - 2.0f, angle) }, 2.6f);
}

void ui::LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                            bool hover, bool down)
{
    auto colour = button.getToggleState() ? button.findColour (juce::TextButton::buttonOnColourId)
                                          : theme[Theme::button];
    if (hover || down)
        colour = colour.interpolatedWith (theme[Theme::text], down ? 0.16f : 0.08f);
    g.setColour (colour);
    g.fillRoundedRectangle (button.getLocalBounds().toFloat(), 8.0f);
}

void ui::LookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    g.setColour (theme[Theme::button]);
    g.fillRoundedRectangle (0.0f, 0.0f, static_cast<float> (w), static_cast<float> (h), 6.0f);
    juce::Path arrow;
    arrow.addTriangle (w - 13.0f, h * 0.42f, w - 5.0f, h * 0.42f, w - 9.0f, h * 0.64f);
    g.setColour (theme[Theme::muted]);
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
    g.setColour (findColour (juce::Label::textColourId));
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
    g.setColour (findColour (juce::Slider::textBoxTextColourId));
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
    g.setColour (theme[Theme::panel]);
    g.fillRoundedRectangle (area, 14.0f);

    g.setColour (theme[Theme::line].withAlpha (0.6f));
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
    g.setColour (theme[Theme::muted].withAlpha (0.4f));
    g.fillPath (wave);

    // Zona de la capa elegida: offset, spray y recorrido
    const auto colour = theme.layer (selected);
    const float offset = 0.001f * read (p::layerId (selected, "offset"));
    const float spray = 0.001f * read (p::layerId (selected, "spray"));
    const float range = read (p::layerId (selected, "move")) > 0.5f
                          ? 0.001f * read (p::layerId (selected, "range")) : 0.0f;
    const float right = xFor (juce::jmin (span, offset)), left = xFor (juce::jmin (span, offset + spray + range));
    g.setColour (colour.withAlpha (0.2f));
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
        g.setColour (theme.layer (grain.layer).darker (0.2f).withAlpha (0.15f + 0.85f * fade));
        g.fillRoundedRectangle (x, yFor (grain.semitones) - height * 0.5f, width, height, height * 0.5f);
    }

    // Manejador de la capa elegida
    const juce::Point<float> handle (xFor (juce::jmin (span, offset)), yFor (read (p::layerId (selected, "pitch"))));
    g.setColour (theme[Theme::button]);
    g.fillEllipse (juce::Rectangle<float> (24.0f, 24.0f).withCentre (handle));
    g.setColour (colour.darker (0.2f));
    g.drawEllipse (juce::Rectangle<float> (24.0f, 24.0f).withCentre (handle), 3.0f);
    g.setFont (font (12.0f, true));
    g.drawText (juce::String::charToString (static_cast<juce::juce_wchar> ('A' + selected)),
                juce::Rectangle<float> (24.0f, 24.0f).withCentre (handle), juce::Justification::centred);

    g.setColour (theme[Theme::muted]);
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
MainView::MainView (TexturrProcessor& owner)
    : processor (owner), stage (owner, look.theme), saveDialog (look.theme), themeEditor (look.theme)
{
    {
        juce::PropertiesFile settings (ui::settingsOptions());
        if (look.theme.fromString (settings.getValue ("theme")))
            look.refresh();
    }
    setLookAndFeel (&look);
    auto& state = processor.apvts;

    presetButton.onClick = [this] { showPresetMenu(); };
    previous.onClick = [this] { stepPreset (-1); };
    next.onClick = [this] { stepPreset (1); };
    save.onClick = [this]
    {
        const auto current = processor.getPresetName();
        saveDialog.open (current.contains (" - ") || current == "Init" ? juce::String() : current);
    };
    saveDialog.save = [this] (const juce::File& f) { return processor.savePresetFile (f); };
    saveDialog.close = [this] { saveDialog.setVisible (false); refreshHeader(); };
    themeEditor.changed = [this] { applyTheme(); };
    themeEditor.close = [this] { themeEditor.setVisible (false); };
    themeButton.onClick = [this] { themeEditor.open(); };
    sizeButton.onClick = [this] { showSizeMenu(); };
    loadAudio.onClick = [this]
    {
        chooseFile ("Load audio", "*.wav;*.aif;*.aiff;*.flac;*.mp3", false,
                    [this] (const juce::File& f) { processor.loadAudio (f); refreshHeader(); });
    };
    liveInput.onClick = [this] { processor.clearAudio(); refreshHeader(); };
    freeze.setClickingTogglesState (true);
    freezeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, "freeze", freeze);

    dice.onClick = [this] { processor.randomise(); undo.setEnabled (true); };
    undo.onClick = [this] { processor.undoRandomise(); undo.setEnabled (processor.canUndo()); };
    undo.setEnabled (processor.canUndo());
    more.onClick = [this] { updateVisibility(); };

    for (juce::Component* c : std::initializer_list<juce::Component*> { &presetButton, &previous, &next, &save,
                                                                        &dice, &undo, &loadAudio, &liveInput,
                                                                        &freeze, &themeButton, &sizeButton,
                                                                        &stage })
        addAndMakeVisible (c);

    const char* tabNames[] = { "Layer A", "Layer B", "Layer C", "Effects", "Modulation", "Steps" };
    for (int t = 0; t < numPages; ++t)
    {
        auto& tab = tabs[static_cast<size_t> (t)];
        tab.setButtonText (tabNames[t]);
        tab.onClick = [this, t] { showPage (t); };
        addAndMakeVisible (tab);
    }
    for (auto& k : knobs)
        addChildComponent (k);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &layerOn, &more, &voices, &mode, &move, &chord, &sync,
                                                                        &scale, &filter, &slope, &delayStyle,
                                                                        &delaySync, &reverbMode, &reverbColour,
                                                                        &delayOn, &reverbOn, &pingPong,
                                                                        &chorusKnob })
        addChildComponent (c);
    for (int i = 0; i < 3; ++i)
    {
        auto& button = chorusButtons[static_cast<size_t> (i)];
        button.setButtonText (p::chorusNames()[i]);
        button.onClick = [this, i] { pressChorus (i); };
        addChildComponent (button);
    }
    for (juce::Component* c : std::initializer_list<juce::Component*> { &driveKnob, &mixKnob, &outputKnob })
        addAndMakeVisible (c);

    for (int i = 0; i < p::numFx; ++i)
    {
        addChildComponent (fxKnobs[static_cast<size_t> (i)]);
        fxKnobs[static_cast<size_t> (i)].attach (state, p::fx[i].id, p::fx[i].name);
    }
    delayStyle.attach (state, "dl_style", "Character");
    chorusKnob.attach (state, "ch_amount", "Chorus");
    delaySync.onClick = [this]
    {
        auto* parameter = processor.apvts.getParameter ("dl_sync");
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (delaySync.getToggleState() ? 3.0f : 0.0f));
        parameter->endChangeGesture();
        updateDelayTime();
    };
    stepPanel = std::make_unique<ui::StepPanel> (processor, look.theme);
    addChildComponent (*stepPanel);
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

    more.onClick = [this] { updateVisibility(); resized(); };
    addChildComponent (saveDialog);
    addChildComponent (themeEditor);
    attachLayer (0);
    updateDelayTime();
    updateChorusButtons();
    showPage (layerA);
    refreshHeader();
    setSize (designWidth, designHeight);
    applyTheme();
    stage.discardPending();
    startTimerHz (30);
}

MainView::~MainView()
{
    // Primero los enlaces, despues el temporizador y por ultimo el estilo
    freezeAttachment.reset();
    layerOnAttachment.reset();
    for (auto& k : knobs) k.attachment.reset();
    for (auto* k : { &voices, &driveKnob, &mixKnob, &outputKnob }) k->attachment.reset();
    stepPanel.reset();
    chorusKnob.attachment.reset();
    for (auto* c : { &mode, &move, &chord, &sync, &scale, &filter, &slope, &delayStyle, &reverbMode, &reverbColour })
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

void MainView::attachLayer (int newLayer)
{
    layer = newLayer;
    auto& state = processor.apvts;
    const auto colour = look.theme[Slot::layers];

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
    mode.attach (state, p::layerId (layer, "mode"), "Mode");
    move.attach (state, p::layerId (layer, "move"), "Move");
    chord.attach (state, p::layerId (layer, "chord"), "Chord");
    sync.attach (state, p::layerId (layer, "sync"), "Sync");
    scale.attach (state, p::layerId (layer, "scale"), "Scale");
    filter.attach (state, p::layerId (layer, "filter"), "Filter");
    slope.attach (state, p::layerId (layer, "slope"), "Slope");
    stage.select (layer);
}

void MainView::applyTheme()
{
    look.refresh();
    const auto& t = look.theme;
    auto lit = [] (juce::Slider& s, juce::Colour c) { s.setColour (juce::Slider::rotarySliderFillColourId, c); };

    for (auto& k : knobs) lit (k.slider, t[Slot::layers]);
    lit (voices.slider, t[Slot::layers]);
    for (auto& k : fxKnobs) lit (k.slider, t[Slot::effects]);
    lit (chorusKnob.slider, t[Slot::effects]);
    stepPanel->mixSlider().setColour (juce::Slider::thumbColourId, t[Slot::modulation]);
    stepPanel->mixSlider().setColour (juce::Slider::trackColourId, t[Slot::modulation]);
    stepPanel->mixSlider().setColour (juce::Slider::backgroundColourId, t[Slot::line]);
    stepPanel->onButton().setColour (juce::ToggleButton::tickColourId, t[Slot::modulation].darker (0.45f));
    for (auto* k : { &driveKnob, &mixKnob, &outputKnob }) lit (k->slider, t[Slot::effects]);
    for (auto& panel : mods)
    {
        for (auto& k : panel.knobs) lit (k.slider, t[Slot::modulation]);
        for (auto& a : panel.amount) lit (a, t[Slot::modulation]);
    }
    for (int i = 0; i < numPages; ++i)
        tabs[static_cast<size_t> (i)].setColour (juce::TextButton::buttonOnColourId,
            i < p::numLayers ? t[Slot::layers] : i == effects ? t[Slot::effects] : t[Slot::modulation]);
    freeze.setColour (juce::TextButton::buttonOnColourId, t[Slot::modulation]);
    layerOn.setColour (juce::ToggleButton::tickColourId, t[Slot::layers].darker (0.45f));
    for (auto& b : chorusButtons)
        b.setColour (juce::TextButton::buttonOnColourId, t[Slot::effects]);
    for (auto* b : { &delayOn, &reverbOn, &pingPong, &delaySync })
        b->setColour (juce::ToggleButton::tickColourId, t[Slot::effects].darker (0.45f));
    more.setColour (juce::ToggleButton::tickColourId, t[Slot::text]);
    dice.face = t[Slot::button];
    dice.ink = t[Slot::text];
    sendLookAndFeelChange();
    repaint();
}

void MainView::stepPreset (int delta)
{
    const int index = (processor.getPresetIndex() + delta + numPresets) % numPresets;
    processor.applyPreset (index);
    refreshHeader();
}

void MainView::showPresetMenu()
{
    juce::Component::SafePointer<MainView> self (this);
    juce::PopupMenu menu;

    juce::StringArray categories;
    for (int i = 1; i < numPresets; ++i)
        categories.addIfNotAlreadyThere (juce::String (presets[i].name).upToFirstOccurrenceOf (" - ", false, false));
    for (const auto& folder : ui::presetFolder().findChildFiles (juce::File::findDirectories, false))
        categories.addIfNotAlreadyThere (folder.getFileName());

    const auto current = processor.getPresetName();
    auto useFactory = [self] (int i) { if (self) { self->processor.applyPreset (i); self->refreshHeader(); } };
    menu.addItem ("Init", true, current == "Init", [useFactory] { useFactory (0); });
    for (const auto& category : categories)
    {
        juce::PopupMenu list;
        for (int i = 1; i < numPresets; ++i)
        {
            const juce::String full (presets[i].name);
            if (full.upToFirstOccurrenceOf (" - ", false, false) == category)
                list.addItem (full.fromFirstOccurrenceOf (" - ", false, false), true, current == full,
                              [useFactory, i] { useFactory (i); });
        }
        auto files = ui::presetFolder().getChildFile (category).findChildFiles (juce::File::findFiles, false, "*.texturr");
        files.sort();
        if (! files.isEmpty())
            list.addSectionHeader ("Mine");
        for (const auto& file : files)
            list.addItem (file.getFileNameWithoutExtension(), true, current == file.getFileNameWithoutExtension(),
                          [self, file] { if (self) { self->processor.loadPresetFile (file); self->refreshHeader(); } });
        if (list.getNumItems() > 0)
            menu.addSubMenu (category, list);
    }
    menu.addSeparator();
    menu.addItem ("Import preset file...", [self]
    {
        if (self)
            self->chooseFile ("Open preset", "*.texturr", false, [self] (const juce::File& f)
            {
                if (self) { self->processor.loadPresetFile (f); self->refreshHeader(); }
            });
    });
    menu.addItem ("Show my presets folder", [] { ui::presetFolder().createDirectory(); ui::presetFolder().revealToUser(); });
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetButton).withParentComponent (this));
}

void MainView::showSizeMenu()
{
    juce::Component::SafePointer<MainView> self (this);
    const int now = juce::roundToInt (100.0f * (currentScale ? currentScale() : 1.0f));
    juce::PopupMenu menu;
    for (int percent : { 50, 70, 80, 100, 120 })
        menu.addItem (juce::String (percent) + "%", true, percent == now, [self, percent]
        {
            if (self && self->requestScale)
                self->requestScale (0.01f * static_cast<float> (percent));
        });
    menu.addSeparator();
    menu.addItem ("Use " + juce::String (now) + "% as default", [now] { ui::saveSetting ("scale", 0.01 * now); });
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (sizeButton).withParentComponent (this));
}

void MainView::scaleChanged()
{
    if (currentScale)
        sizeButton.setButtonText (juce::String (juce::roundToInt (100.0f * currentScale())) + "%");
}

void MainView::showPage (int newPage)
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

int MainView::choiceValue (const juce::String& id) const
{
    return juce::roundToInt (processor.apvts.getRawParameterValue (id)->load());
}

void MainView::updateChorusButtons()
{
    shownChorus = choiceValue ("ch_on") > 0 ? choiceValue ("ch_mode") : -1;
    for (int i = 0; i < 3; ++i)
        chorusButtons[static_cast<size_t> (i)].setToggleState (i == shownChorus, juce::dontSendNotification);
}

void MainView::pressChorus (int chosen)
{
    auto set = [this] (const char* id, float value)
    {
        auto* parameter = processor.apvts.getParameter (id);
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
        parameter->endChangeGesture();
    };
    if (shownChorus == chosen)
        set ("ch_on", 0.0f);
    else
    {
        set ("ch_mode", static_cast<float> (chosen));
        set ("ch_on", 1.0f);
    }
    updateChorusButtons();
}

void MainView::updateDelayTime()
{
    auto& knob = fxKnobs[static_cast<size_t> (p::dlTime)];
    auto& slider = knob.slider;
    const int index = choiceValue ("dl_sync");
    shownDelaySync = index;
    delaySync.setToggleState (index > 0, juce::dontSendNotification);

    knob.attachment.reset();
    slider.onValueChange = nullptr;
    slider.onDragStart = nullptr;
    slider.onDragEnd = nullptr;
    slider.textFromValueFunction = nullptr;
    slider.valueFromTextFunction = nullptr;

    if (index == 0)
    {
        knob.attach (processor.apvts, p::fx[p::dlTime].id, p::fx[p::dlTime].name);
    }
    else
    {
        static constexpr int count = static_cast<int> (std::size (p::delayOrder));
        int position = 0;
        for (int i = 0; i < count; ++i)
            if (p::delayOrder[i] == index)
                position = i;

        auto* parameter = processor.apvts.getParameter ("dl_sync");
        slider.setNormalisableRange ({ 0.0, count - 1.0, 1.0 });
        slider.textFromValueFunction = [] (double v)
        {
            return p::delayNames()[p::delayOrder[juce::jlimit (0, count - 1, juce::roundToInt (v))]];
        };
        slider.setValue (position, juce::dontSendNotification);
        slider.updateText();
        slider.setDoubleClickReturnValue (false, 0.0);
        slider.onDragStart = [parameter] { parameter->beginChangeGesture(); };
        slider.onDragEnd = [parameter] { parameter->endChangeGesture(); };
        slider.onValueChange = [this, parameter, &slider]
        {
            const int chosen = p::delayOrder[juce::jlimit (0, count - 1, juce::roundToInt (slider.getValue()))];
            shownDelaySync = chosen;
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (static_cast<float> (chosen)));
        };
    }
    knob.repaint();
}

void MainView::updateVisibility()
{
    const bool onLayer = page < p::numLayers, extra = onLayer && more.getToggleState();
    const bool basic = onLayer && ! extra;
    shownMode = choiceValue (p::layerId (layer, "mode"));
    shownSync = choiceValue (p::layerId (layer, "sync"));
    const bool cloud = shownMode == 0, glitch = shownMode == 2, pad = shownMode == 3;

    layerOn.setVisible (onLayer);
    more.setVisible (onLayer);
    for (auto& k : knobs)
        k.setVisible (false);
    auto show = [this] (std::initializer_list<p::Cont> list)
    {
        for (auto c : list)
            knobs[static_cast<size_t> (c)].setVisible (true);
    };
    if (basic)
    {
        show ({ p::size, p::pitch, p::spray, p::level, p::reverse, p::feedback, p::cutoff });
        if (! pad)
            show ({ p::pitchRandom });
        if (pad)
            show ({ p::density, p::blur, p::shimmer, p::evolve, p::phrase, p::accent });
        else if (cloud)
            show ({ p::density, p::smoothing, p::jitter, p::speed, p::range });
        else
            show ({ p::repeats, p::shape, p::spread });
        if (glitch)
            show ({ p::chance });
    }
    if (extra)
        show ({ p::offset, p::spread, p::shape, p::feedbackHp, p::feedbackLp, p::reso });
    if (extra && pad)
        show ({ p::feedback });   // en la pagina principal su sitio lo ocupa Accent

    // Con Sync puesto, el tempo manda sobre estos
    knobs[static_cast<size_t> (p::size)].setEnabled (cloud || pad || shownSync == 0);
    knobs[static_cast<size_t> (p::density)].setEnabled (pad || shownSync == 0);

    mode.setVisible (basic);
    move.setVisible (basic && cloud);
    chord.setVisible (basic && pad);
    sync.setVisible (extra || (basic && ! cloud));
    scale.setVisible (extra || (basic && ! cloud && ! pad));
    for (juce::Component* c : std::initializer_list<juce::Component*> { &voices, &filter, &slope })
        c->setVisible (extra);

    const bool fxPage = page == effects;
    for (auto& k : fxKnobs) k.setVisible (fxPage);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &delayStyle, &delaySync, &reverbMode,
                                                                        &reverbColour, &delayOn, &reverbOn,
                                                                        &pingPong, &chorusKnob })
        c->setVisible (fxPage);

    for (auto& b : chorusButtons)
        b.setVisible (fxPage);
    stepPanel->setVisible (page == stepsPage);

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

void MainView::chooseFile (const juce::String& title, const juce::String& pattern, bool saving,
                                std::function<void (const juce::File&)> done)
{
    chooser = std::make_unique<juce::FileChooser> (title, juce::File(), pattern);
    const int chooserFlags = juce::FileBrowserComponent::canSelectFiles
                    | (saving ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                              : juce::FileBrowserComponent::openMode);
    chooser->launchAsync (chooserFlags, [done] (const juce::FileChooser& fc)
    {
        if (fc.getResult() != juce::File())
            done (fc.getResult());
    });
}

void MainView::refreshHeader()
{
    presetButton.setButtonText (processor.getPresetName());
    liveInput.setEnabled (processor.getAudioName().isNotEmpty());
    stage.repaint();
}

bool MainView::isInterestedInFileDrag (const juce::StringArray& files)
{
    return files.size() == 1 && juce::File (files[0]).hasFileExtension ("wav;aif;aiff;flac;mp3");
}

void MainView::filesDropped (const juce::StringArray& files, int, int)
{
    processor.loadAudio (juce::File (files[0]));
    refreshHeader();
}

void MainView::timerCallback()
{
    stage.advance (1.0f / 30.0f);
    if ((choiceValue ("ch_on") > 0 ? choiceValue ("ch_mode") : -1) != shownChorus)
        updateChorusButtons();

    // Cambios hechos por automatizacion, presets o el dado
    if (choiceValue ("dl_sync") != shownDelaySync)
        updateDelayTime();
    if (choiceValue (p::layerId (layer, "mode")) != shownMode || choiceValue (p::layerId (layer, "sync")) != shownSync)
    {
        updateVisibility();
        resized();
    }
    if (page == stepsPage)
        stepPanel->refresh();
}

void MainView::paint (juce::Graphics& g)
{
    g.fillAll (look.theme[Slot::background]);
    drawLogo (g, { 16.0f, 4.0f, 184.0f, 52.0f }, look.theme[Slot::text]);
    g.setColour (look.theme[Slot::muted]);
    g.setFont (font (12.0f, true));
    g.drawText ("By AsthomHB", 16, 58, 184, 15, juce::Justification::centredRight);

    g.setColour (look.theme[Slot::panel]);
    g.fillRoundedRectangle (outArea.toFloat(), 14.0f);
    if (page != modulation && page != stepsPage)
        g.fillRoundedRectangle (panelArea.toFloat(), 14.0f);

    const int x = panelArea.getX(), y = panelArea.getY();
    if (page == effects)
    {
        g.setColour (look.theme[Slot::line]);
        g.fillRect (x + 16, y + 94, panelArea.getWidth() - 32, 1);
        g.fillRect (x + 16, y + 188, panelArea.getWidth() - 32, 1);
        g.setColour (look.theme[Slot::text]);
        g.setFont (font (13.0f, true));
        g.drawText ("Chorus", x + 16, y + 219, 70, 32, juce::Justification::centredLeft);
    }
    if (page == modulation)
    {
        const char* names[] = { "LFO", "Envelope", "Random", "Macro" };
        const int width = (panelArea.getWidth() - 3 * 8) / 4;
        for (int m = 0; m < p::numMods; ++m)
        {
            const juce::Rectangle<int> box (x + m * (width + 8), y, width, panelArea.getHeight());
            g.setColour (look.theme[Slot::panel]);
            g.fillRoundedRectangle (box.toFloat(), 14.0f);
            g.setColour (look.theme[Slot::text]);
            g.setFont (font (14.0f, true));
            g.drawText (names[m], box.reduced (12, 8).removeFromTop (18), juce::Justification::topLeft);
        }
    }
}

void MainView::resized()
{
    // Cabecera (el logo ocupa 16..200)
    previous.setBounds (210, 24, 26, 28);
    presetButton.setBounds (240, 24, 206, 28);
    next.setBounds (450, 24, 26, 28);
    save.setBounds (482, 24, 50, 28);
    dice.setBounds (540, 21, 34, 34);
    undo.setBounds (580, 24, 48, 28);
    loadAudio.setBounds (638, 24, 88, 28);
    liveInput.setBounds (730, 24, 44, 28);
    freeze.setBounds (782, 24, 68, 28);
    themeButton.setBounds (860, 24, 60, 28);
    sizeButton.setBounds (924, 24, 60, 28);

    saveDialog.setBounds (getLocalBounds());
    themeEditor.setBounds (getLocalBounds());
    stage.setBounds (stageArea);
    for (int t = 0; t < numPages; ++t)
        tabs[static_cast<size_t> (t)].setBounds (16 + t * 112, 384, 106, 32);
    layerOn.setBounds (704, 388, 110, 26);
    more.setBounds (826, 388, 150, 26);

    const int x = panelArea.getX(), y = panelArea.getY();
    auto knob = [this] (p::Cont c) -> ui::Knob& { return knobs[static_cast<size_t> (c)]; };

    // Capa: siete controles grandes arriba y movimiento abajo
    auto big = [x, y] (int column, int row)
    {
        return juce::Rectangle<int> (x + 8 + column * 122, y + 14 + row * 134, 118, 120);
    };
    const bool slicing = shownMode == 1 || shownMode == 2, pad = shownMode == 3;
    const p::Cont third = shownMode == 2 ? p::chance : shownMode == 1 ? p::spread : p::smoothing;
    const p::Cont top[] = { p::size, slicing ? p::repeats : p::density, third, p::pitch, p::pitchRandom,
                            p::spray, p::level };
    for (int i = 0; i < 7; ++i)
        knob (top[i]).setBounds (big (i, 0));

    auto slot = [&big] (int column, int row) { return big (column, row).withSizeKeepingCentre (108, 42); };
    mode.setBounds (slot (0, 1).translated (0, -26));
    move.setBounds (slot (0, 1).translated (0, 26));
    if (pad)
    {
        const p::Cont upper[] = { p::size, p::density, p::blur, p::pitch, p::shimmer, p::evolve, p::level };
        for (int i = 0; i < 7; ++i)
            knob (upper[i]).setBounds (big (i, 0));
        sync.setBounds (slot (0, 1).translated (0, 26));
        const p::Cont lower[] = { p::phrase, p::accent, p::spray, p::reverse, p::cutoff };
        for (int i = 0; i < 5; ++i)
            knob (lower[i]).setBounds (big (i + 1, 1));
        chord.setBounds (slot (6, 1));
    }
    else if (! slicing)
    {
        const p::Cont bottom[] = { p::jitter, p::speed, p::range, p::reverse, p::feedback, p::cutoff };
        for (int i = 0; i < 6; ++i)
            knob (bottom[i]).setBounds (big (i + 1, 1));
    }
    else
    {
        sync.setBounds (slot (0, 1).translated (0, 26));
        const p::Cont bottom[] = { p::shape, p::reverse, p::feedback, p::cutoff };
        for (int i = 0; i < 4; ++i)
            knob (bottom[i]).setBounds (big (i + 1, 1));
        if (shownMode == 2)
            knob (p::spread).setBounds (big (5, 1));
        scale.setBounds (slot (6, 1));
    }

    // "More": el resto
    if (more.getToggleState())
    {
        const p::Cont rest[] = { p::offset, p::spread, p::shape, p::feedbackHp, p::feedbackLp, p::reso };
        for (int i = 0; i < 6; ++i)
            knob (rest[i]).setBounds (big (i, 0));
        juce::Component* combos[] = { &sync, &scale, &filter, &slope };
        for (int i = 0; i < 4; ++i)
            combos[i]->setBounds (slot (i, 1));
        if (pad)
            knob (p::feedback).setBounds (big (4, 1));
    }
    voices.setBounds (big (6, 0));

    // Efectos: delay, reverb y chorus, una fila cada uno
    delayOn.setBounds (x + 16, y + 18, 100, 26);
    pingPong.setBounds (x + 16, y + 52, 112, 26);
    delayStyle.setBounds (x + 134, y + 6, 100, 42);
    delaySync.setBounds (x + 134, y + 58, 100, 26);
    reverbOn.setBounds (x + 16, y + 128, 100, 26);
    reverbMode.setBounds (x + 134, y + 98, 100, 42);
    reverbColour.setBounds (x + 134, y + 142, 100, 42);
    for (int i = 0; i < 3; ++i)
        chorusButtons[static_cast<size_t> (i)].setBounds (x + 90 + i * 52, y + 219, 48, 32);
    chorusKnob.setBounds (x + 246, y + 191, 74, 90);
    for (int i = 0; i < p::numFx; ++i)
    {
        const bool isReverb = i >= p::rvDecay;
        const int column = isReverb ? i - p::rvDecay : i;
        fxKnobs[static_cast<size_t> (i)].setBounds (x + 246 + column * 76, y + (isReverb ? 97 : 3), 74, 90);
    }
    stepPanel->setBounds (panelArea);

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

// ---------------------------------------------------------------- editor
TexturrEditor::TexturrEditor (TexturrProcessor& owner) : AudioProcessorEditor (owner), view (owner)
{
    addAndMakeVisible (view);
    view.requestScale = [this] (float s) { setScale (s); };
    view.currentScale = [this] { return static_cast<float> (getWidth()) / MainView::designWidth; };

    // Se puede estirar desde la esquina, siempre con la misma proporcion
    setResizable (true, true);
    setResizeLimits (MainView::designWidth / 2, MainView::designHeight / 2,
                     MainView::designWidth * 3 / 2, MainView::designHeight * 3 / 2);
    getConstrainer()->setFixedAspectRatio (static_cast<double> (MainView::designWidth) / MainView::designHeight);

    juce::PropertiesFile settings (ui::settingsOptions());
    setScale (static_cast<float> (settings.getDoubleValue ("scale", 1.0)));
}

void TexturrEditor::setScale (float scale)
{
    const float s = juce::jlimit (0.5f, 1.5f, scale);
    setSize (juce::roundToInt (s * MainView::designWidth), juce::roundToInt (s * MainView::designHeight));
}

void TexturrEditor::resized()
{
    view.setTransform (juce::AffineTransform::scale (static_cast<float> (getWidth()) / MainView::designWidth));
    view.scaleChanged();
}
