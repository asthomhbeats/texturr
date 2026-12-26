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
    syncValue        = apvts.getRawParameterValue (p::sync);
    scaleValue       = apvts.getRawParameterValue (p::scale);
    voicesValue      = apvts.getRawParameterValue (p::voices);
    pitchRandomValue = apvts.getRawParameterValue (p::pitchRandom);
    sprayValue       = apvts.getRawParameterValue (p::spray);
    offsetValue      = apvts.getRawParameterValue (p::offset);
    reverseValue     = apvts.getRawParameterValue (p::reverse);
    spreadValue      = apvts.getRawParameterValue (p::spread);
    shapeValue       = apvts.getRawParameterValue (p::shape);
    feedbackValue    = apvts.getRawParameterValue (p::feedback);
    feedbackHpValue  = apvts.getRawParameterValue (p::feedbackHp);
    feedbackLpValue  = apvts.getRawParameterValue (p::feedbackLp);
}

void TexturrProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);

    for (auto* s : { &size, &density, &pitch, &drive, &mix, &pitchRandom,
                     &spray, &offset, &reverse, &spread, &shape, &feedback })
        s->reset (sampleRate, 0.02);
    for (auto* s : { &cutoff, &feedbackHp, &feedbackLp })
        s->reset (sampleRate, 0.02);

    // Arranca en los valores actuales, sin rampa desde cero
    updateTargets();
    for (auto* s : { &size, &density, &pitch, &drive, &mix, &pitchRandom,
                     &spray, &offset, &reverse, &spread, &shape, &feedback })
        s->setCurrentAndTargetValue (s->getTargetValue());
    for (auto* s : { &cutoff, &feedbackHp, &feedbackLp })
        s->setCurrentAndTargetValue (s->getTargetValue());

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
    pitchRandom.setTargetValue (pitchRandomValue->load());
    spray.setTargetValue (sprayValue->load());
    offset.setTargetValue (offsetValue->load());
    reverse.setTargetValue (reverseValue->load());
    spread.setTargetValue (spreadValue->load());
    shape.setTargetValue (shapeValue->load());
    feedback.setTargetValue (feedbackValue->load());
    feedbackHp.setTargetValue (feedbackHpValue->load());
    feedbackLp.setTargetValue (feedbackLpValue->load());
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

    // Sincronia: tempo del host y, si esta reproduciendo, su rejilla
    const float beats = p::syncBeats[juce::jlimit (0, 6, juce::roundToInt (syncValue->load()))];
    double bpm = 120.0, ppq = 0.0;
    bool onGrid = false;
    if (auto* host = getPlayHead())
        if (auto position = host->getPosition())
        {
            if (auto hostBpm = position->getBpm())
                bpm = *hostBpm;
            if (auto hostPpq = position->getPpqPosition(); hostPpq && position->getIsPlaying())
            {
                ppq = *hostPpq;
                onGrid = beats > 0.0f;
            }
        }
    const double ppqPerSample = bpm / (60.0 * getSampleRate());

    texturr::GrainParams grain;
    grain.scale = static_cast<texturr::Scale> (juce::roundToInt (scaleValue->load()));
    grain.voiceLimit = juce::roundToInt (voicesValue->load());
    grain.externalClock = onGrid;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const float dryL = left[i];
        const float dryR = right != nullptr ? right[i] : dryL;

        grain.sizeMs      = size.getNextValue();
        grain.density     = density.getNextValue();
        grain.pitch       = pitch.getNextValue();
        grain.pitchRandom = pitchRandom.getNextValue();
        grain.sprayMs     = spray.getNextValue();
        grain.offsetMs    = offset.getNextValue();
        grain.reverse     = reverse.getNextValue();
        grain.spread      = spread.getNextValue();
        grain.shape       = shape.getNextValue();
        grain.feedback    = feedback.getNextValue();
        grain.feedbackHp  = feedbackHp.getNextValue();
        grain.feedbackLp  = feedbackLp.getNextValue();
        if (right == nullptr)
            grain.spread = 0.0f;   // en mono el paneo solo quitaria nivel

        if (beats > 0.0f)
        {
            // Con sync, Density la marca la division (afecta a la ganancia)
            grain.density = juce::jlimit (1.0f, 100.0f, static_cast<float> (bpm / 60.0) / beats);
            if (onGrid)
            {
                const double now = ppq + i * ppqPerSample;
                grain.trigger = std::floor (now / beats) != std::floor ((now - ppqPerSample) / beats);
            }
        }

        float wetL = 0.0f, wetR = 0.0f;
        engine.process (dryL, dryR, grain, wetL, wetR);

        // Coeficientes cada 16 muestras: el cutoff ya va suavizado
        const float hz = cutoff.getNextValue();
        if (coefficientCountdown-- <= 0)
        {
            lowPass.setLowPass (getSampleRate(), hz);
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
