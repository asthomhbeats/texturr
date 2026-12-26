#include "PluginProcessor.h"
#include "dsp/Saturator.h"

namespace p = texturr::params;

TexturrProcessor::TexturrProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "texturr", p::createLayout())
{
    sizeValue    = apvts.getRawParameterValue (p::size);
    densityValue = apvts.getRawParameterValue (p::density);
    pitchValue   = apvts.getRawParameterValue (p::pitch);
    cutoffValue  = apvts.getRawParameterValue (p::cutoff);
    driveValue   = apvts.getRawParameterValue (p::drive);
    mixValue     = apvts.getRawParameterValue (p::mix);
}

void TexturrProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);

    for (auto* s : { &size, &density, &pitch, &drive, &mix })
        s->reset (sampleRate, 0.02);
    cutoff.reset (sampleRate, 0.02);

    size.setCurrentAndTargetValue (sizeValue->load());
    density.setCurrentAndTargetValue (densityValue->load());
    pitch.setCurrentAndTargetValue (pitchValue->load());
    cutoff.setCurrentAndTargetValue (cutoffValue->load());
    drive.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (driveValue->load()));
    mix.setCurrentAndTargetValue (mixValue->load());

    reset();
}

void TexturrProcessor::reset()
{
    engine.reset();
    lowPass.reset();
    coefficientCountdown = 0;
}

bool TexturrProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == layouts.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void TexturrProcessor::updateTargets()
{
    size.setTargetValue (sizeValue->load());
    density.setTargetValue (densityValue->load());
    pitch.setTargetValue (pitchValue->load());
    cutoff.setTargetValue (cutoffValue->load());
    drive.setTargetValue (juce::Decibels::decibelsToGain (driveValue->load()));
    mix.setTargetValue (mixValue->load());
}

void TexturrProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int channels = juce::jmin (buffer.getNumChannels(), 2);
    if (channels == 0)
        return;

    updateTargets();

    auto* left = buffer.getWritePointer (0);
    auto* right = channels > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const float dryL = left[i];
        const float dryR = right != nullptr ? right[i] : dryL;

        const float ratio = std::exp2 (pitch.getNextValue() / 12.0f);

        float wetL = 0.0f, wetR = 0.0f;
        engine.process (dryL, dryR, size.getNextValue(), density.getNextValue(), ratio, wetL, wetR);

        // Coeficientes cada 16 muestras: el cutoff ya va suavizado
        const float hz = cutoff.getNextValue();
        if (coefficientCountdown-- <= 0)
        {
            lowPass.setCutoff (getSampleRate(), hz);
            coefficientCountdown = 15;
        }

        const float gain = drive.getNextValue();
        wetL = texturr::saturate (lowPass.process (0, wetL), gain);
        wetR = texturr::saturate (lowPass.process (1, wetR), gain);

        const float m = mix.getNextValue();
        left[i] = dryL + m * (wetL - dryL);
        if (right != nullptr)
            right[i] = dryR + m * (wetR - dryR);
    }
}

juce::AudioProcessorEditor* TexturrProcessor::createEditor()
{
    // Editor provisional: la UI pastel llega en la Fase 3
    return new juce::GenericAudioProcessorEditor (*this);
}

void TexturrProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void TexturrProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TexturrProcessor();
}
