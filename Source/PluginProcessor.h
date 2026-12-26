#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include "Parameters.h"
#include "dsp/Biquad.h"
#include "dsp/GrainEngine.h"

class TexturrProcessor : public juce::AudioProcessor
{
public:
    TexturrProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "texturr"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

private:
    void updateTargets();

    juce::AudioProcessorValueTreeState apvts;

    std::atomic<float>* sizeValue;
    std::atomic<float>* densityValue;
    std::atomic<float>* pitchValue;
    std::atomic<float>* cutoffValue;
    std::atomic<float>* driveValue;
    std::atomic<float>* mixValue;

    using Linear = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;
    using Multiplicative = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative>;
    Linear size, density, pitch, drive, mix;
    Multiplicative cutoff, feedbackHp, feedbackLp;
    Linear pitchRandom, spray, offset, reverse, spread, shape, feedback;

    std::atomic<float>* syncValue;
    std::atomic<float>* scaleValue;
    std::atomic<float>* voicesValue;
    std::atomic<float>* pitchRandomValue;
    std::atomic<float>* sprayValue;
    std::atomic<float>* offsetValue;
    std::atomic<float>* reverseValue;
    std::atomic<float>* spreadValue;
    std::atomic<float>* shapeValue;
    std::atomic<float>* feedbackValue;
    std::atomic<float>* feedbackHpValue;
    std::atomic<float>* feedbackLpValue;

    texturr::GrainEngine engine;
    texturr::Biquad lowPass;
    int coefficientCountdown = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TexturrProcessor)
};
