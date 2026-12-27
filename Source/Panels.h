// Piezas nuevas de la interfaz: dado, dialogo de guardado y editor de temas.
#pragma once

#include "Theme.h"

#include <functional>

namespace texturr::ui
{
// Boton cuadrado redondeado con tres puntos, como la cara de un dado
struct DiceButton : juce::Button
{
    DiceButton() : juce::Button ("Random") { setTooltip ("Random settings"); }

    void paintButton (juce::Graphics& g, bool hover, bool down) override
    {
        const auto box = getLocalBounds().toFloat().reduced (1.5f);
        auto fill = face;
        if (hover) fill = fill.interpolatedWith (ink, 0.08f);
        if (down)  fill = fill.interpolatedWith (ink, 0.18f);
        g.setColour (fill);
        g.fillRoundedRectangle (box, 8.0f);
        g.setColour (ink);
        g.drawRoundedRectangle (box, 8.0f, 1.8f);
        const float d = box.getWidth() * 0.17f;
        for (float at : { 0.27f, 0.5f, 0.73f })
            g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (
                { box.getX() + box.getWidth() * at, box.getY() + box.getHeight() * at }));
    }

    juce::Colour face, ink;
};

// Capa oscurecida con una tarjeta en el centro
class Overlay : public juce::Component
{
public:
    explicit Overlay (const Theme& t) : theme (t) {}

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colours::black.withAlpha (0.45f));
        g.setColour (theme[Theme::panel]);
        g.fillRoundedRectangle (card().toFloat(), 16.0f);
        g.setColour (theme[Theme::line]);
        g.drawRoundedRectangle (card().toFloat(), 16.0f, 1.5f);
        g.setColour (theme[Theme::text]);
        g.setFont (juce::Font (juce::FontOptions (20.0f, juce::Font::bold)));
        g.drawText (title, card().reduced (20, 14).removeFromTop (26), juce::Justification::centredLeft);
    }

    std::function<void()> close;

protected:
    virtual juce::Rectangle<int> card() const = 0;
    const Theme& theme;
    juce::String title;
};

class SaveDialog : public Overlay
{
public:
    SaveDialog (const Theme& t) : Overlay (t)
    {
        title = "Save preset";
        for (juce::Component* c : std::initializer_list<juce::Component*> { &name, &category, &ok, &cancel })
            addAndMakeVisible (c);
        category.setEditableText (true);
        name.setJustification (juce::Justification::centredLeft);
        name.setTextToShowWhenEmpty ("Preset name", juce::Colours::grey);
        name.onTextChange = [this] { refresh(); };
        category.onChange = [this] { refresh(); };
        ok.onClick = [this]
        {
            const auto file = target();
            if (file != juce::File() && file.getParentDirectory().createDirectory().wasOk() && save (file))
                close();
            else
                ok.setButtonText ("Cannot save");
        };
        cancel.onClick = [this] { close(); };
    }

    void open (const juce::String& suggested)
    {
        juce::StringArray items { "Mine", "Texture", "Cloud", "Space", "Chorus", "Tape", "Radio", "Drums", "Rhythm",
                                  "Motion", "Loop", "Glitch", "Steps", "Play" };
        for (const auto& folder : presetFolder().findChildFiles (juce::File::findDirectories, false))
            items.addIfNotAlreadyThere (folder.getFileName());
        category.clear (juce::dontSendNotification);
        category.addItemList (items, 1);
        category.setSelectedId (1, juce::dontSendNotification);
        name.setText (suggested, false);
        name.applyColourToAllText (theme[Theme::text]);
        setVisible (true);
        toFront (true);
        refresh();
    }

    std::function<bool (const juce::File&)> save;

    void resized() override
    {
        const auto area = card().reduced (20);
        name.setBounds (area.getX(), area.getY() + 58, area.getWidth(), 32);
        category.setBounds (area.getX(), area.getY() + 122, area.getWidth(), 32);
        ok.setBounds (area.getRight() - 130, area.getBottom() - 34, 130, 34);
        cancel.setBounds (area.getRight() - 236, area.getBottom() - 34, 96, 34);
    }

    void paint (juce::Graphics& g) override
    {
        Overlay::paint (g);
        const auto area = card().reduced (20);
        g.setColour (theme[Theme::muted]);
        g.setFont (juce::Font (juce::FontOptions (13.0f)));
        g.drawText ("Name", area.getX(), area.getY() + 38, 200, 18, juce::Justification::left);
        g.drawText ("Category (pick one or type a new one)", area.getX(), area.getY() + 102, 320, 18,
                    juce::Justification::left);
    }

private:
    juce::Rectangle<int> card() const override { return getLocalBounds().withSizeKeepingCentre (380, 270); }

    juce::File target() const
    {
        const auto file = juce::File::createLegalFileName (name.getText().trim());
        const auto folder = juce::File::createLegalFileName (category.getText().trim());
        if (file.isEmpty() || folder.isEmpty() || file.startsWithChar ('.') || folder.startsWithChar ('.'))
            return {};
        return presetFolder().getChildFile (folder).getChildFile (file + ".texturr");
    }

    void refresh()
    {
        const auto file = target();
        ok.setEnabled (file != juce::File());
        ok.setButtonText (file.existsAsFile() ? "Replace" : "Save");
    }

    juce::TextEditor name;
    juce::ComboBox category;
    juce::TextButton ok { "Save" }, cancel { "Cancel" };
};

class ThemeEditor : public Overlay, private juce::ChangeListener
{
public:
    ThemeEditor (Theme& t) : Overlay (t), editable (t)
    {
        title = "Theme";
        for (int i = 0; i < Theme::numSlots; ++i)
        {
            auto& b = slots[static_cast<size_t> (i)];
            b.setButtonText (slotName (i));
            b.onClick = [this, i] { choose (i); };
            addAndMakeVisible (b);
        }
        for (size_t i = 0; i < skinButtons.size(); ++i)
        {
            skinButtons[i].setButtonText (skins[i].name);
            skinButtons[i].onClick = [this, i] { editable.fromString (skins[i].colours); changedTheme(); choose (slot); };
            addAndMakeVisible (skinButtons[i]);
        }
        selector.addChangeListener (this);
        for (juce::Component* c : std::initializer_list<juce::Component*> { &selector, &done, &exportSkin, &importSkin })
            addAndMakeVisible (c);
        done.onClick = [this] { close(); };
        exportSkin.onClick = [this] { chooseSkin (true); };
        importSkin.onClick = [this] { chooseSkin (false); };
    }

    ~ThemeEditor() override { selector.removeChangeListener (this); }

    void open()
    {
        setVisible (true);
        toFront (true);
        choose (slot);
    }

    std::function<void()> changed;

    void resized() override
    {
        const auto area = card().reduced (20);
        for (int i = 0; i < 4; ++i)
            skinButtons[static_cast<size_t> (i)].setBounds (area.getX() + i * 104, area.getY() + 40, 96, 30);
        for (int i = 0; i < Theme::numSlots; ++i)
            slots[static_cast<size_t> (i)].setBounds (area.getX(), area.getY() + 88 + i * 36, 150, 30);
        selector.setBounds (area.getX() + 210, area.getY() + 84, area.getWidth() - 210, 362);
        importSkin.setBounds (area.getX(), area.getBottom() - 34, 130, 34);
        exportSkin.setBounds (area.getX() + 138, area.getBottom() - 34, 130, 34);
        done.setBounds (area.getRight() - 110, area.getBottom() - 34, 110, 34);
    }

    void paint (juce::Graphics& g) override
    {
        Overlay::paint (g);
        const auto area = card().reduced (20);
        for (int i = 0; i < Theme::numSlots; ++i)
        {
            const juce::Rectangle<float> swatch (area.getX() + 158.0f, area.getY() + 88.0f + i * 36, 34.0f, 30.0f);
            g.setColour (theme[static_cast<Theme::Slot> (i)]);
            g.fillRoundedRectangle (swatch, 7.0f);
            g.setColour (theme[Theme::text]);
            g.drawRoundedRectangle (swatch, 7.0f, i == slot ? 2.5f : 0.8f);
        }
    }

private:
    juce::Rectangle<int> card() const override { return getLocalBounds().withSizeKeepingCentre (620, 560); }

    void choose (int i)
    {
        slot = i;
        for (int k = 0; k < Theme::numSlots; ++k)
        {
            auto& b = slots[static_cast<size_t> (k)];
            b.setColour (juce::TextButton::buttonOnColourId, theme[Theme::effects]);
            b.setToggleState (k == i, juce::dontSendNotification);
        }
        selector.setColour (juce::ColourSelector::backgroundColourId, theme[Theme::panel]);
        selector.setColour (juce::ColourSelector::labelTextColourId, theme[Theme::text]);
        selector.setCurrentColour (theme.c[static_cast<size_t> (i)], juce::dontSendNotification);
        repaint();
    }

    void changeListenerCallback (juce::ChangeBroadcaster*) override
    {
        editable.c[static_cast<size_t> (slot)] = selector.getCurrentColour().withAlpha (1.0f);
        changedTheme();
    }

    void changedTheme()
    {
        saveSetting ("theme", editable.toString());
        if (changed)
            changed();
        repaint();
    }

    void chooseSkin (bool saving)
    {
        chooser = std::make_unique<juce::FileChooser> (saving ? "Export skin" : "Import skin",
                                                       juce::File(), "*.texturrskin");
        const int mode = juce::FileBrowserComponent::canSelectFiles
                       | (saving ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                                 : juce::FileBrowserComponent::openMode);
        chooser->launchAsync (mode, [this, saving] (const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (file == juce::File())
                return;
            if (saving)
                file.withFileExtension ("texturrskin").replaceWithText (editable.toString());
            else if (editable.fromString (file.loadFileAsString()))
            {
                changedTheme();
                choose (slot);
            }
        });
    }

    Theme& editable;
    std::array<juce::TextButton, Theme::numSlots> slots;
    std::array<juce::TextButton, 4> skinButtons;
    juce::ColourSelector selector { juce::ColourSelector::showColourAtTop | juce::ColourSelector::showSliders
                                    | juce::ColourSelector::showColourspace };
    juce::TextButton done { "Done" }, exportSkin { "Export skin" }, importSkin { "Import skin" };
    std::unique_ptr<juce::FileChooser> chooser;
    int slot = Theme::background;
};
} // namespace texturr::ui
