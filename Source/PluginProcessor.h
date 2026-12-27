#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include "Parameters.h"
#include "dsp/Biquad.h"
#include "dsp/Chorus.h"
#include "dsp/Delay.h"
#include "dsp/GrainEngine.h"
#include "dsp/Modulators.h"
#include "dsp/Reverb.h"
#include "dsp/StepSequencer.h"

#include <array>

class TexturrProcessor : public juce::AudioProcessor
{
public:
    struct GrainEvent { int layer; float back, semitones, seconds; };
    static constexpr int scopeSize = 500;           // puntos de 10 ms = 5 s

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
    double getTailLengthSeconds() const override { return 20.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Hilo de mensajes
    void applyPreset (int index);
    void randomise();
    void undoRandomise();
    bool canUndo() const { return ! history.empty(); }
    int getPresetIndex() const { return presetIndex; }
    juce::String getPresetName() const { return apvts.state.getProperty ("presetName", "Init").toString(); }
    bool savePresetFile (const juce::File&);
    bool loadPresetFile (const juce::File&);
    bool loadAudio (const juce::File&);
    void clearAudio();
    juce::String getAudioName() const;
    int readGrainEvents (GrainEvent* out, int maxEvents);
    float scopeValue (int ageInPoints) const;
    int getCurrentStep() const { return currentStep.load(); }   // -1 = secuenciador apagado

    juce::AudioProcessorValueTreeState apvts;

private:
    using Linear = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;

    struct Layer
    {
        texturr::GrainEngine engine;
        std::array<texturr::Biquad, 2> filter;
        std::array<std::atomic<float>*, texturr::params::numCont> raw {};
        std::array<Linear, texturr::params::numCont> smooth;
        std::array<float, texturr::params::numCont> value {};
        std::atomic<float>* on = nullptr;
        std::atomic<float>* sync = nullptr;
        std::atomic<float>* scale = nullptr;
        std::atomic<float>* filterType = nullptr;
        std::atomic<float>* slope = nullptr;
        std::atomic<float>* voices = nullptr;
        std::atomic<float>* move = nullptr;
        std::atomic<float>* mode = nullptr;
        std::atomic<float>* chord = nullptr;
        texturr::RandomWalk wander;
        double scan = 0.0;
        Linear gate;
        texturr::GrainParams grain;
        float beats = 0.0f, gain = 1.0f;
        unsigned seenSpawns = 0;
    };

    struct Route { std::atomic<float>* dest; std::atomic<float>* target; std::atomic<float>* amount; Linear smooth; };

    std::atomic<float>* raw (const juce::String& id) { return apvts.getRawParameterValue (id); }
    void updateTargets();
    void updateControl (Layer&, const std::array<float, texturr::params::numMods>& mods);

    std::array<Layer, texturr::params::numLayers> layers;
    std::array<std::array<Route, texturr::params::numRoutes>, texturr::params::numMods> routes;

    std::atomic<float>* lfoWave;
    std::atomic<float>* lfoSync;
    std::atomic<float>* lfoRate;
    std::atomic<float>* envAttack;
    std::atomic<float>* envRelease;
    std::atomic<float>* randRate;
    std::atomic<float>* randSmooth;
    std::atomic<float>* macro;
    std::atomic<float>* freeze;
    std::atomic<float>* driveValue;
    std::atomic<float>* mixValue;
    std::atomic<float>* outputValue;
    Linear drive, mix, output, macroSmooth;

    void processEffects (float& left, float& right, double bpm);

    texturr::Chorus chorus;
    texturr::StepSequencer sequencer;
    std::array<std::atomic<float>*, texturr::StepSequencer::numSteps> steps {};
    std::array<texturr::StepFx, texturr::StepSequencer::numSteps> pattern {};
    std::atomic<float>* chorusOn;
    std::atomic<float>* chorusMode;
    std::atomic<float>* chorusAmount;
    std::atomic<float>* stepsOn;
    std::atomic<float>* stepsRate;
    std::atomic<float>* stepsMix;
    Linear chorusLevel, stepsLevel;
    double freeSteps = 0.0;
    std::atomic<int> currentStep { -1 };
    texturr::Delay delay;
    texturr::Reverb reverb;
    std::array<std::atomic<float>*, texturr::params::numFx> fxRaw {};
    std::array<Linear, texturr::params::numFx> fxSmooth;
    std::atomic<float>* delayOn;
    std::atomic<float>* delayStyle;
    std::atomic<float>* delaySync;
    std::atomic<float>* delayPingPong;
    std::atomic<float>* reverbOn;
    std::atomic<float>* reverbMode;
    std::atomic<float>* reverbColour;
    Linear delayGate, reverbGate;
    std::vector<juce::ValueTree> history;
    juce::Random dice;

    texturr::Lfo lfo;
    texturr::Follower follower;
    texturr::RandomWalk randomWalk;
    float envelope = 0.0f;
    int controlCountdown = 0;

    // Audio cargado: el hilo de audio solo lee punteros atomicos
    struct Sample { juce::AudioBuffer<float> data; double rate = 44100.0; juce::File file; };
    void publish (std::unique_ptr<Sample>);
    juce::CriticalSection sampleLock;                    // solo entre hilos no-audio
    std::vector<std::unique_ptr<Sample>> samples;
    std::atomic<Sample*> currentSample { nullptr };
    std::atomic<Sample*> sampleInUse { nullptr };
    const Sample* playing = nullptr;
    double playPosition = 0.0;

    // Para la interfaz
    juce::AbstractFifo eventFifo { 512 };
    std::array<GrainEvent, 512> events {};
    std::array<std::atomic<float>, scopeSize> scope {};
    std::atomic<int> scopeWrite { 0 };
    float scopePeak = 0.0f;
    int scopeCount = 0;

    int presetIndex = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TexturrProcessor)
};
