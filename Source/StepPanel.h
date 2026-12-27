// Pagina "Steps": rejilla de 16 pasos con un efecto por paso.
#pragma once

#include "PluginProcessor.h"
#include "Theme.h"

namespace texturr::ui
{
class StepPanel : public juce::Component
{
public:
    StepPanel (TexturrProcessor& p, const Theme& t) : processor (p), theme (t)
    {
        rate.addItemList (params::stepRateNames(), 1);
        mix.setSliderStyle (juce::Slider::LinearHorizontal);
        mix.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        for (juce::Component* c : std::initializer_list<juce::Component*> { &on, &rate, &mix, &random, &clear })
            addAndMakeVisible (c);
        onAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "sq_on", on);
        rateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "sq_rate", rate);
        mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, "sq_mix", mix);

        random.onClick = [this]
        {
            auto& dice = juce::Random::getSystemRandom();
            for (int i = 0; i < steps; ++i)
                set (i, i > 0 && dice.nextFloat() < 0.4f ? 1 + dice.nextInt (rows) : 0);
            turnOn();
        };
        clear.onClick = [this] { for (int i = 0; i < steps; ++i) set (i, 0); };
    }

    // Se llama desde el temporizador mientras la pagina esta visible
    void refresh() { repaint(); }

    void resized() override
    {
        on.setBounds (16, 8, 110, 26);
        rate.setBounds (132, 8, 80, 26);
        mix.setBounds (262, 8, 180, 26);
        random.setBounds (getWidth() - 196, 8, 90, 26);
        clear.setBounds (getWidth() - 100, 8, 84, 26);
    }

    void paint (juce::Graphics& g) override
    {
        const auto lit = theme[Theme::modulation];
        g.setColour (theme[Theme::panel]);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 14.0f);
        g.setColour (theme[Theme::muted]);
        g.setFont (juce::Font (juce::FontOptions (12.0f)));
        g.drawText ("Mix", 226, 8, 34, 26, juce::Justification::centredLeft);

        const int playing = processor.getCurrentStep();
        const auto names = params::stepNames();
        for (int r = 0; r < rows; ++r)
        {
            g.setColour (theme[Theme::text]);
            g.drawText (names[r + 1], 16, top + r * rowHeight, 74, rowHeight, juce::Justification::centredLeft);
        }
        for (int i = 0; i < steps; ++i)
        {
            const int chosen = value (i);
            for (int r = 0; r < rows; ++r)
            {
                const auto box = cell (i, r);
                const bool filled = chosen == r + 1;
                auto colour = filled ? lit : theme[Theme::button];
                if (i == playing)
                    colour = colour.interpolatedWith (theme[Theme::text], filled ? 0.25f : 0.14f);
                else if (! filled && (i / 4) % 2 == 1)   // marca los tiempos
                    colour = colour.interpolatedWith (theme[Theme::line], 0.35f);
                g.setColour (colour);
                g.fillRoundedRectangle (box, 5.0f);
            }
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        for (int i = 0; i < steps; ++i)
            for (int r = 0; r < rows; ++r)
                if (cell (i, r).expanded (1.5f).contains (e.position))
                {
                    painting = value (i) == r + 1 ? 0 : r + 1;   // un segundo clic lo quita
                    set (i, painting);
                    if (painting != 0)
                        turnOn();
                    return;
                }
    }

    // Arrastrar pinta el mismo efecto en los demas pasos
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (painting <= 0)
            return;
        for (int i = 0; i < steps; ++i)
            if (cell (i, painting - 1).expanded (1.5f).contains (e.position) && value (i) != painting)
                set (i, painting);
    }

private:
    static constexpr int steps = 16, rows = 9, top = 42, rowHeight = 26, left = 96;

    juce::Rectangle<float> cell (int step, int row) const
    {
        const float width = (getWidth() - left - 16.0f) / steps;
        return { left + step * width + 1.5f, top + row * rowHeight + 1.5f, width - 3.0f, rowHeight - 3.0f };
    }

    int value (int step) const
    {
        return juce::roundToInt (processor.apvts.getRawParameterValue (params::stepId (step))->load());
    }

    void set (int step, int choice)
    {
        auto* parameter = processor.apvts.getParameter (params::stepId (step));
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (static_cast<float> (choice)));
        parameter->endChangeGesture();
        repaint();
    }

    void turnOn()
    {
        if (! on.getToggleState())
            on.setToggleState (true, juce::sendNotificationSync);
    }

    TexturrProcessor& processor;
    const Theme& theme;
    juce::ToggleButton on { "Steps on" };
    juce::ComboBox rate;
    juce::Slider mix;
    juce::TextButton random { "Random" }, clear { "Clear" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> rateAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment;
    int painting = 0;

public:
    juce::ToggleButton& onButton() { return on; }
    juce::Slider& mixSlider() { return mix; }
};
} // namespace texturr::ui
