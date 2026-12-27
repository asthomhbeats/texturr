#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"
#include "dsp/Saturator.h"

namespace p = texturr::params;

TexturrProcessor::TexturrProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "texturr", p::createLayout())
{
    for (int l = 0; l < p::numLayers; ++l)
    {
        auto& layer = layers[static_cast<size_t> (l)];
        for (int c = 0; c < p::numCont; ++c)
            layer.raw[static_cast<size_t> (c)] = raw (p::layerId (l, p::cont[c].id));
        layer.on         = raw (p::layerId (l, "on"));
        layer.sync       = raw (p::layerId (l, "sync"));
        layer.scale      = raw (p::layerId (l, "scale"));
        layer.filterType = raw (p::layerId (l, "filter"));
        layer.slope      = raw (p::layerId (l, "slope"));
        layer.voices     = raw (p::layerId (l, "voices"));
        layer.move       = raw (p::layerId (l, "move"));
        layer.mode       = raw (p::layerId (l, "mode"));
        layer.chord      = raw (p::layerId (l, "chord"));
        layer.engine.setSeed (0x1234567u + 7919u * static_cast<unsigned> (l));
    }

    for (int m = 0; m < p::numMods; ++m)
        for (int r = 0; r < p::numRoutes; ++r)
        {
            const juce::String n (r + 1);
            auto& route = routes[static_cast<size_t> (m)][static_cast<size_t> (r)];
            route.dest   = raw (p::modId (m, "dest" + n));
            route.target = raw (p::modId (m, "layer" + n));
            route.amount = raw (p::modId (m, "amount" + n));
        }

    for (int i = 0; i < p::numFx; ++i)
        fxRaw[static_cast<size_t> (i)] = raw (p::fx[i].id);
    delayOn = raw ("dl_on");     delayStyle = raw ("dl_style");  delaySync = raw ("dl_sync");
    delayPingPong = raw ("dl_pingpong");
    reverbOn = raw ("rv_on");    reverbMode = raw ("rv_mode");   reverbColour = raw ("rv_colour");

    chorusOn = raw ("ch_on");    chorusMode = raw ("ch_mode");   chorusAmount = raw ("ch_amount");
    stepsOn = raw ("sq_on");     stepsRate = raw ("sq_rate");    stepsMix = raw ("sq_mix");
    for (int i = 0; i < texturr::StepSequencer::numSteps; ++i)
        steps[static_cast<size_t> (i)] = raw (p::stepId (i));
    lfoWave = raw ("m1_wave");     lfoSync = raw ("m1_sync");       lfoRate = raw ("m1_rate");
    envAttack = raw ("m2_attack"); envRelease = raw ("m2_release");
    randRate = raw ("m3_rate");    randSmooth = raw ("m3_smooth");
    macro = raw ("m4_value");      freeze = raw ("freeze");
    driveValue = raw ("drive");    mixValue = raw ("mix");          outputValue = raw ("output");
}

void TexturrProcessor::prepareToPlay (double sampleRate, int)
{
    updateTargets();
    auto start = [sampleRate] (Linear& s)
    {
        const float target = s.getTargetValue();
        s.reset (sampleRate, 0.02);
        s.setCurrentAndTargetValue (target);
    };

    for (auto& layer : layers)
    {
        layer.engine.prepare (sampleRate);
        for (auto& s : layer.smooth)
            start (s);
        start (layer.gate);
    }
    for (auto& mod : routes)
        for (auto& route : mod)
            start (route.smooth);
    delay.prepare (sampleRate);
    reverb.prepare (sampleRate);
    chorus.prepare (sampleRate);
    sequencer.prepare (sampleRate);
    start (chorusLevel);
    start (stepsLevel);
    for (auto& s : fxSmooth)
        start (s);
    start (delayGate);
    start (reverbGate);
    start (drive);
    start (mix);
    start (output);
    start (macroSmooth);
    reset();
}

void TexturrProcessor::reset()
{
    for (auto& layer : layers)
    {
        layer.engine.reset();
        layer.seenSpawns = layer.engine.spawnCount();
        for (auto& f : layer.filter)
            f.reset();
    }
    delay.reset();
    reverb.reset();
    chorus.reset();
    sequencer.reset();
    freeSteps = 0.0;
    currentStep.store (-1);
    for (size_t l = 0; l < layers.size(); ++l)
    {
        layers[l].scan = 0.0;
        layers[l].wander = {};
        layers[l].wander.seed += 977u * static_cast<unsigned> (l);
    }
    lfo = {};
    follower = {};
    randomWalk = {};
    envelope = 0.0f;
    controlCountdown = 0;
    playPosition = 0.0;
}

bool TexturrProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == layouts.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void TexturrProcessor::updateTargets()
{
    for (auto& layer : layers)
    {
        for (size_t c = 0; c < p::numCont; ++c)
            layer.smooth[c].setTargetValue (layer.raw[c]->load());
        layer.gate.setTargetValue (layer.on->load() > 0.5f ? 1.0f : 0.0f);
    }
    for (size_t i = 0; i < fxSmooth.size(); ++i)
        fxSmooth[i].setTargetValue (fxRaw[i]->load());
    delayGate.setTargetValue (delayOn->load() > 0.5f ? 1.0f : 0.0f);
    reverbGate.setTargetValue (reverbOn->load() > 0.5f ? 1.0f : 0.0f);
    for (auto& mod : routes)
        for (auto& route : mod)
            route.smooth.setTargetValue (route.amount->load());
    drive.setTargetValue (juce::Decibels::decibelsToGain (driveValue->load()));
    mix.setTargetValue (mixValue->load());
    output.setTargetValue (juce::Decibels::decibelsToGain (outputValue->load()));
    macroSmooth.setTargetValue (macro->load());
    chorusLevel.setTargetValue (chorusOn->load() > 0.5f ? chorusAmount->load() : 0.0f);
    stepsLevel.setTargetValue (stepsOn->load() > 0.5f ? stepsMix->load() : 0.0f);
}

// Cada 16 muestras: suma la modulacion y recalcula los coeficientes
void TexturrProcessor::updateControl (Layer& layer, const std::array<float, p::numMods>& mods)
{
    const int index = static_cast<int> (&layer - layers.data());
    std::array<float, 9> shift {};

    for (size_t m = 0; m < routes.size(); ++m)
        for (auto& route : routes[m])
        {
            const int dest = juce::roundToInt (route.dest->load());
            const int target = juce::roundToInt (route.target->load());
            if (dest == p::none || (target != 3 && target != index))
                continue;
            const float a = route.smooth.getCurrentValue();
            shift[static_cast<size_t> (dest)] += mods[m] * a * std::abs (a);   // fino cerca de cero
        }

    auto v = layer.value;
    v[p::pitch]    += 24.0f * shift[p::destPitch];
    v[p::size]     *= std::exp2 (2.0f * shift[p::destSize]);
    v[p::density]  *= std::exp2 (3.0f * shift[p::destDensity]);
    v[p::offset]   += 1000.0f * shift[p::destOffset];
    v[p::spray]    += 500.0f * shift[p::destSpray];
    v[p::cutoff]   *= std::exp2 (5.0f * shift[p::destCutoff]);
    v[p::level]    += 24.0f * shift[p::destLevel];
    v[p::feedback] += 0.6f * shift[p::destFeedback];
    for (int c = 0; c < p::numCont; ++c)
        v[static_cast<size_t> (c)] = juce::jlimit (p::cont[c].lo, p::cont[c].hi, v[static_cast<size_t> (c)]);

    // Movimiento: un recorrido que se suma al Offset
    const int move = juce::roundToInt (layer.move->load());
    const double seconds = 16.0 / getSampleRate();
    const double advance = v[p::speed] * seconds / juce::jmax (0.05, 0.001 * v[p::range]);
    if (move == 1)      layer.scan -= advance;        // hacia el presente
    else if (move == 2) layer.scan += advance;        // hacia el pasado
    else if (move == 3) layer.scan = 0.5 + 0.5 * layer.wander.next (2.0 * advance, 0.45f, seconds);
    else                layer.scan = 0.0;
    if (move == 1 || move == 2)
        layer.scan -= std::floor (layer.scan);
    if (move != 0)
        v[p::offset] += v[p::range] * static_cast<float> (layer.scan);

    auto& g = layer.grain;
    g.jitter = v[p::jitter];
    g.sizeMs = v[p::size];             g.density = v[p::density];       g.shape = v[p::shape];
    g.offsetMs = v[p::offset];         g.sprayMs = v[p::spray];         g.reverse = v[p::reverse];
    g.pitch = v[p::pitch];             g.pitchRandom = v[p::pitchRandom];
    g.spread = v[p::spread];           g.feedback = v[p::feedback];
    g.feedbackHp = v[p::feedbackHp];   g.feedbackLp = v[p::feedbackLp];
    g.scale = static_cast<texturr::Scale> (juce::roundToInt (layer.scale->load()));
    g.voiceLimit = layer.on->load() > 0.5f ? juce::roundToInt (layer.voices->load()) : 0;
    g.smooth = v[p::smoothing];
    g.mode = static_cast<texturr::LayerMode> (juce::roundToInt (layer.mode->load()));
    g.repeats = juce::roundToInt (v[p::repeats]);
    g.chance = v[p::chance];
    g.chord = juce::roundToInt (layer.chord->load());
    g.blur = v[p::blur];
    g.shimmer = v[p::shimmer];
    g.evolve = v[p::evolve];
    g.phrase = juce::roundToInt (v[p::phrase]);
    g.accent = v[p::accent];

    // En el fondo de la escala, Level silencia del todo
    layer.gain = juce::Decibels::decibelsToGain (v[p::level], -48.0f);

    const auto type = static_cast<texturr::Biquad::Type> (juce::roundToInt (layer.filterType->load()));
    for (auto& f : layer.filter)
        f.set (type, getSampleRate(), v[p::cutoff], v[p::reso]);
}

void TexturrProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int channels = juce::jmin (buffer.getNumChannels(), 2);
    if (channels == 0)
        return;

    updateTargets();

    // Se declara el puntero en uso y se comprueba que siga vigente
    Sample* sample = nullptr;
    do
    {
        sample = currentSample.load();
        sampleInUse.store (sample);
    } while (sample != currentSample.load());
    if (sample != playing)
    {
        playing = sample;
        playPosition = 0.0;
    }

    double bpm = 120.0, ppq = 0.0;
    bool rolling = false;
    if (auto* host = getPlayHead())
        if (auto position = host->getPosition())
        {
            if (auto hostBpm = position->getBpm())
                bpm = *hostBpm;
            if (auto hostPpq = position->getPpqPosition(); hostPpq && position->getIsPlaying())
            {
                ppq = *hostPpq;
                rolling = true;
            }
        }

    const double sr = getSampleRate();
    const double ppqPerSample = bpm / (60.0 * sr);
    const bool frozen = freeze->load() > 0.5f;

    for (auto& layer : layers)
    {
        layer.beats = p::syncBeats[juce::jlimit (0, 6, juce::roundToInt (layer.sync->load()))];
        layer.grain.freeze = frozen;
        layer.grain.externalClock = rolling && layer.beats > 0.0f;
    }

    // Secuenciador: con el host en marcha sigue su posicion; parado, corre solo
    const bool stepping = stepsOn->load() > 0.5f;
    const float stepBeat = p::stepBeats[juce::jlimit (0, 2, juce::roundToInt (stepsRate->load()))];
    const double stepSamples = stepBeat * 60.0 * sr / bpm;
    for (size_t i = 0; i < pattern.size(); ++i)
        pattern[i] = static_cast<texturr::StepFx> (juce::roundToInt (steps[i]->load()));

    auto* left = buffer.getWritePointer (0);
    auto* right = channels > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float dryL = left[i];
        float dryR = right != nullptr ? right[i] : dryL;

        if (sample != nullptr)   // el archivo en bucle sustituye a la entrada
        {
            const int length = sample->data.getNumSamples();
            const int at = static_cast<int> (playPosition);
            const int next = (at + 1) % length;
            const float frac = static_cast<float> (playPosition - at);
            const int rc = sample->data.getNumChannels() > 1 ? 1 : 0;
            const float a = sample->data.getSample (0, at), b = sample->data.getSample (rc, at);
            dryL = a + frac * (sample->data.getSample (0, next) - a);
            dryR = b + frac * (sample->data.getSample (rc, next) - b);
            playPosition += sample->rate / sr;
            while (playPosition >= length)
                playPosition -= length;
        }

        envelope = follower.next (0.5f * (dryL + dryR), sr, envAttack->load(), envRelease->load());

        const bool control = controlCountdown-- <= 0;
        std::array<float, p::numMods> mods {};
        if (control)
        {
            controlCountdown = 15;
            const double seconds = 16.0 / sr;
            const float beats = p::lfoBeats[juce::jlimit (0, 7, juce::roundToInt (lfoSync->load()))];
            if (beats > 0.0f && rolling)
                lfo.phase = std::fmod ((ppq + i * ppqPerSample) / beats, 1.0);
            const double lfoHz = beats > 0.0f ? bpm / (60.0 * beats) : lfoRate->load();

            mods[0] = lfo.next (lfoHz * seconds, juce::roundToInt (lfoWave->load()));
            mods[1] = envelope;
            mods[2] = randomWalk.next (randRate->load() * seconds, randSmooth->load(), seconds);
            mods[3] = macroSmooth.getCurrentValue();
        }

        float wetL = 0.0f, wetR = 0.0f;

        for (size_t l = 0; l < layers.size(); ++l)
        {
            auto& layer = layers[l];
            for (size_t c = 0; c < p::numCont; ++c)
                layer.value[c] = layer.smooth[c].getNextValue();
            if (control)
                updateControl (layer, mods);

            auto grain = layer.grain;
            if (right == nullptr)
                grain.spread = 0.0f;   // en mono el paneo solo quitaria nivel

            if (layer.beats > 0.0f)
            {
                if (grain.mode == texturr::LayerMode::cloud)
                    grain.density = juce::jlimit (1.0f, 100.0f, static_cast<float> (bpm / 60.0) / layer.beats);
                if (grain.externalClock)
                {
                    const double now = ppq + i * ppqPerSample;
                    grain.trigger = static_cast<long long> (std::floor (now / layer.beats))
                                  != static_cast<long long> (std::floor ((now - ppqPerSample) / layer.beats));
                }
            }

            // Loop y glitch: trozo = la division elegida o, en Free, Size
            grain.sliceMs = layer.beats > 0.0f ? static_cast<float> (60000.0 * layer.beats / bpm)
                                               : grain.sizeMs;
            if (grain.mode == texturr::LayerMode::texture && layer.beats <= 0.0f)
                grain.sliceMs = 2000.0f;   // Free: un paso de la frase cada 2 s

            float outL = 0.0f, outR = 0.0f;
            layer.engine.process (dryL, dryR, grain, outL, outR);

            if (layer.engine.spawnCount() != layer.seenSpawns)
            {
                layer.seenSpawns = layer.engine.spawnCount();
                if (eventFifo.getFreeSpace() > 0)
                {
                    int start1, size1, start2, size2;
                    eventFifo.prepareToWrite (1, start1, size1, start2, size2);
                    const auto info = layer.engine.lastSpawn();
                    events[static_cast<size_t> (size1 > 0 ? start1 : start2)] =
                        { static_cast<int> (l), info.backSeconds, info.semitones, info.seconds };
                    eventFifo.finishedWrite (1);
                }
            }

            outL = layer.filter[0].process (0, outL);
            outR = layer.filter[0].process (1, outR);
            const float steepL = layer.filter[1].process (0, outL);
            const float steepR = layer.filter[1].process (1, outR);
            if (layer.slope->load() > 0.5f)
            {
                outL = steepL;
                outR = steepR;
            }

            const float gain = layer.gain * layer.gate.getNextValue();
            wetL += gain * outL;
            wetR += gain * outR;
        }

        for (auto& mod : routes)
            for (auto& route : mod)
                route.smooth.getNextValue();
        macroSmooth.getNextValue();

        const float d = drive.getNextValue();
        // Los granos pierden nivel con las ventanas: se compensa antes de saturar
        wetL = texturr::saturate (1.6f * wetL, d);
        wetR = texturr::saturate (1.6f * wetR, d);

        // Los efectos van despues de Mix: suenan con o sin capas
        const float m = mix.getNextValue();
        // Mezcla de potencia constante: a media perilla no se hunde el volumen
        const float dryGain = std::cos (m * juce::MathConstants<float>::halfPi);
        const float wetGain = std::sin (m * juce::MathConstants<float>::halfPi);
        float sumL = dryGain * dryL + wetGain * wetL;
        float sumR = dryGain * dryR + wetGain * wetR;

        const double position = rolling ? (ppq + i * ppqPerSample) / stepBeat : freeSteps;
        freeSteps = position + 1.0 / stepSamples;
        sequencer.process (sumL, sumR, position, stepSamples, pattern, stepsLevel.getNextValue());
        if (control)
            currentStep.store (stepping ? static_cast<int> (static_cast<long long> (std::floor (position)) & 15) : -1);

        const float c = chorusLevel.getNextValue();
        float chL = sumL, chR = sumR;
        chorus.process (chL, chR, juce::roundToInt (chorusMode->load()), c);
        sumL = chL;
        sumR = chR;

        processEffects (sumL, sumR, bpm);

        const float out = output.getNextValue();
        left[i] = out * (right != nullptr ? sumL : 0.5f * (sumL + sumR));
        if (right != nullptr)
            right[i] = out * sumR;

        scopePeak = juce::jmax (scopePeak, std::abs (dryL), std::abs (dryR));
        if (++scopeCount >= static_cast<int> (sr * 0.01) && ! frozen)
        {
            const int w = scopeWrite.load();
            scope[static_cast<size_t> (w)].store (scopePeak);
            scopeWrite.store ((w + 1) % scopeSize);
            scopePeak = 0.0f;
            scopeCount = 0;
        }
    }

    sampleInUse.store (nullptr);
}

// Delay y despues reverb, sobre toda la senal
void TexturrProcessor::processEffects (float& left, float& right, double bpm)
{
    std::array<float, p::numFx> v {};
    for (size_t i = 0; i < v.size(); ++i)
        v[i] = fxSmooth[i].getNextValue();

    texturr::DelayParams d;
    const float beats = p::delayBeats[juce::jlimit (0, 9, juce::roundToInt (delaySync->load()))];
    d.timeMs = beats > 0.0f ? static_cast<float> (60000.0 * beats / bpm) : v[p::dlTime];
    d.feedback = v[p::dlFeedback];
    d.toneHz = v[p::dlTone];
    d.lowCutHz = v[p::dlLowCut];
    d.wow = v[p::dlWow];
    d.style = juce::roundToInt (delayStyle->load());
    d.pingPong = delayPingPong->load() > 0.5f;

    const float dg = delayGate.getNextValue();
    float echoL = 0.0f, echoR = 0.0f;
    delay.process (left * dg, right * dg, d, echoL, echoR);
    left += v[p::dlMix] * echoL;     // al apagar, las colas terminan solas
    right += v[p::dlMix] * echoR;

    texturr::ReverbParams r;
    r.decaySeconds = v[p::rvDecay];
    r.size = v[p::rvSize];
    r.predelayMs = v[p::rvPredelay];
    r.modulation = v[p::rvMod];
    r.damping = v[p::rvDamping];
    r.lowCutHz = v[p::rvLowCut];
    r.highCutHz = v[p::rvHighCut];
    r.mode = juce::roundToInt (reverbMode->load());
    r.colour = juce::roundToInt (reverbColour->load());

    const float rg = reverbGate.getNextValue();
    float wetL = 0.0f, wetR = 0.0f;
    reverb.process (left * rg, right * rg, r, wetL, wetR);
    const float amount = v[p::rvMix] * rg;
    left += amount * (wetL - left);
    right += amount * (wetR - right);
}

void TexturrProcessor::randomise()
{
    history.push_back (apvts.copyState().createCopy());
    if (history.size() > 30)
        history.erase (history.begin());

    auto set = [this] (const juce::String& id, float value)
    {
        if (auto* parameter = apvts.getParameter (id))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
    };
    auto between = [this] (float lo, float hi) { return lo + (hi - lo) * dice.nextFloat(); };
    auto oneOf = [this] (std::initializer_list<float> items)
    {
        return *(items.begin() + dice.nextInt (static_cast<int> (items.size())));
    };

    for (int l = 0; l < p::numLayers; ++l)
    {
        auto id = [l] (const char* name) { return p::layerId (l, name); };
        set (id ("on"), l == 0 || dice.nextFloat() < 0.45f ? 1.0f : 0.0f);
        set (id ("size"), 30.0f * std::pow (13.0f, dice.nextFloat()));
        set (id ("density"), between (6.0f, 40.0f));
        set (id ("jitter"), between (0.0f, 0.8f));
        set (id ("pitch"), oneOf ({ -12.0f, -5.0f, 0.0f, 0.0f, 0.0f, 7.0f, 12.0f }));
        set (id ("pitchRandom"), oneOf ({ 0.0f, 0.0f, 0.0f, 7.0f, 12.0f }));
        set (id ("scale"), oneOf ({ 4.0f, 5.0f }));
        set (id ("offset"), between (0.0f, 500.0f));
        set (id ("spray"), between (0.0f, 450.0f));
        set (id ("reverse"), oneOf ({ 0.0f, 0.0f, 0.25f, 0.6f }));
        set (id ("shape"), between (0.0f, 0.8f));
        set (id ("sync"), oneOf ({ 0.0f, 0.0f, 0.0f, 2.0f, 4.0f }));
        set (id ("move"), static_cast<float> (dice.nextInt (4)));
        set (id ("speed"), between (0.2f, 1.6f));
        set (id ("range"), between (200.0f, 2000.0f));
        set (id ("feedback"), between (0.0f, 0.55f));
        set (id ("cutoff"), 1200.0f * std::pow (13.0f, dice.nextFloat()));
        set (id ("level"), l == 0 ? 0.0f : between (-10.0f, -3.0f));
        const float mode = oneOf ({ 0.0f, 1.0f, 3.0f, 3.0f, 3.0f, 3.0f });
        set (id ("mode"), mode);
        set (id ("smooth"), between (0.4f, 0.9f));
        set (id ("repeats"), oneOf ({ 2.0f, 3.0f, 4.0f, 4.0f, 8.0f }));
        set (id ("chance"), between (0.25f, 0.85f));
        set (id ("chord"), static_cast<float> (dice.nextInt (8)));
        set (id ("blur"), between (0.3f, 0.9f));
        set (id ("shimmer"), oneOf ({ 0.0f, 0.15f, 0.3f, 0.6f }));
        set (id ("evolve"), between (0.2f, 0.9f));
        set (id ("phrase"), static_cast<float> (1 + dice.nextInt (16)));
        set (id ("accent"), oneOf ({ 0.0f, 0.0f, 0.4f, 0.7f, 1.0f }));
        if (mode > 2.5f)   // texturas: granos largos, sin transposiciones sueltas
        {
            set (id ("size"), between (90.0f, 400.0f));
            set (id ("pitch"), oneOf ({ -12.0f, 0.0f, 0.0f, 0.0f, 12.0f }));
            set (id ("pitchRandom"), 0.0f);
            set (id ("sync"), oneOf ({ 0.0f, 1.0f, 2.0f }));
        }
        else if (mode > 0.0f)   // los trozos suenan mejor a tempo
        {
            set (id ("sync"), oneOf ({ 1.0f, 2.0f, 2.0f, 4.0f }));
            set (id ("shape"), between (0.4f, 0.95f));
        }
    }
    set ("ch_on", dice.nextFloat() < 0.35f ? 1.0f : 0.0f);
    set ("ch_mode", static_cast<float> (dice.nextInt (3)));
    set ("ch_amount", between (0.4f, 0.9f));
    set ("sq_on", dice.nextFloat() < 0.15f ? 1.0f : 0.0f);
    for (int i = 0; i < texturr::StepSequencer::numSteps; ++i)
        set (p::stepId (i), i > 0 && dice.nextFloat() < 0.3f ? static_cast<float> (1 + dice.nextInt (9)) : 0.0f);
    set ("dl_on", dice.nextFloat() < 0.5f ? 1.0f : 0.0f);
    set ("dl_style", static_cast<float> (dice.nextInt (3)));
    set ("dl_pingpong", dice.nextFloat() < 0.5f ? 1.0f : 0.0f);
    set ("dl_sync", static_cast<float> (1 + dice.nextInt (4)));
    set ("dl_feedback", between (0.25f, 0.65f));
    set ("dl_lowcut", between (20.0f, 500.0f));
    set ("dl_tone", between (2000.0f, 12000.0f));
    set ("dl_wow", between (0.0f, 0.5f));
    set ("dl_mix", between (0.2f, 0.45f));
    set ("rv_on", dice.nextFloat() < 0.7f ? 1.0f : 0.0f);
    set ("rv_mode", static_cast<float> (dice.nextInt (3)));
    set ("rv_colour", static_cast<float> (dice.nextInt (3)));
    set ("rv_decay", between (1.0f, 7.0f));
    set ("rv_size", between (0.2f, 0.9f));
    set ("rv_predelay", between (0.0f, 60.0f));
    set ("rv_damping", between (0.25f, 0.75f));
    set ("rv_lowcut", between (20.0f, 400.0f));
    set ("rv_highcut", between (5000.0f, 20000.0f));
    set ("rv_mod", between (0.1f, 0.6f));
    set ("rv_mix", between (0.2f, 0.5f));

    // Moduladores: cada ruta tiene un 40 % de usarse
    set (p::modId (0, "wave"), static_cast<float> (dice.nextInt (3)));
    set (p::modId (0, "sync"), static_cast<float> (dice.nextInt (8)));
    set (p::modId (0, "rate"), between (0.05f, 4.0f));
    set (p::modId (1, "attack"), between (2.0f, 120.0f));
    set (p::modId (1, "release"), between (50.0f, 800.0f));
    set (p::modId (2, "rate"), between (0.2f, 8.0f));
    set (p::modId (2, "smooth"), between (0.0f, 0.8f));
    set (p::modId (3, "value"), between (0.0f, 1.0f));
    for (int m = 0; m < p::numMods; ++m)
        for (int r = 0; r < p::numRoutes; ++r)
        {
            const juce::String n (r + 1);
            const bool used = dice.nextFloat() < 0.4f;
            const float amount = between (0.1f, 0.5f) * (dice.nextBool() ? 1.0f : -1.0f);
            set (p::modId (m, "dest" + n), used ? static_cast<float> (1 + dice.nextInt (8)) : 0.0f);
            set (p::modId (m, "layer" + n), static_cast<float> (dice.nextInt (4)));
            set (p::modId (m, "amount" + n), used ? amount : 0.0f);
        }

    // Salida: margenes cortos para que el azar no pegue saltos de volumen
    const float driveDb = between (0.0f, 9.0f);
    set ("drive", driveDb);
    set ("mix", between (0.4f, 0.85f));
    set ("output", -0.35f * driveDb);
}

void TexturrProcessor::undoRandomise()
{
    if (history.empty())
        return;
    apvts.replaceState (history.back());
    history.pop_back();
}

int TexturrProcessor::readGrainEvents (GrainEvent* out, int maxEvents)
{
    int start1, size1, start2, size2;
    eventFifo.prepareToRead (maxEvents, start1, size1, start2, size2);
    for (int i = 0; i < size1; ++i) out[i] = events[static_cast<size_t> (start1 + i)];
    for (int i = 0; i < size2; ++i) out[size1 + i] = events[static_cast<size_t> (start2 + i)];
    eventFifo.finishedRead (size1 + size2);
    return size1 + size2;
}

float TexturrProcessor::scopeValue (int ageInPoints) const
{
    const int i = (scopeWrite.load() - 1 - ageInPoints + 2 * scopeSize) % scopeSize;
    return scope[static_cast<size_t> (i)].load();
}

void TexturrProcessor::applyPreset (int index)
{
    presetIndex = juce::jlimit (0, texturr::numPresets - 1, index);

    for (auto* parameter : getParameters())
        parameter->setValueNotifyingHost (parameter->getDefaultValue());

    for (const auto& pair : juce::StringArray::fromTokens (texturr::presets[presetIndex].values, " ", ""))
        if (auto* parameter = apvts.getParameter (pair.upToFirstOccurrenceOf ("=", false, false)))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (
                pair.fromFirstOccurrenceOf ("=", false, false).getFloatValue()));
    apvts.state.setProperty ("presetName", texturr::presets[presetIndex].name, nullptr);
}

bool TexturrProcessor::savePresetFile (const juce::File& file)
{
    apvts.state.setProperty ("presetName", file.getFileNameWithoutExtension(), nullptr);
    auto xml = apvts.copyState().createXml();
    return xml != nullptr && xml->writeTo (file);
}

bool TexturrProcessor::loadPresetFile (const juce::File& file)
{
    auto xml = juce::parseXML (file);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return false;
    auto state = juce::ValueTree::fromXml (*xml);
    state.setProperty ("presetName", file.getFileNameWithoutExtension(), nullptr);
    apvts.replaceState (state);
    return true;
}

// Se llama fuera del hilo de audio
void TexturrProcessor::publish (std::unique_ptr<Sample> next)
{
    const juce::ScopedLock lock (sampleLock);
    currentSample.store (next.get());
    if (next != nullptr)
        samples.push_back (std::move (next));

    // Libera lo que ya no es el actual ni lo esta leyendo el hilo de audio
    const auto* current = currentSample.load();
    const auto* busy = sampleInUse.load();
    samples.erase (std::remove_if (samples.begin(), samples.end(), [current, busy] (const auto& s)
                   { return s.get() != current && s.get() != busy; }),
                   samples.end());
}

bool TexturrProcessor::loadAudio (const juce::File& file)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples < 64 || reader->sampleRate <= 0.0)
        return false;

    // Maximo 60 segundos
    const auto length = static_cast<int> (juce::jmin (reader->lengthInSamples,
                                                      static_cast<juce::int64> (reader->sampleRate * 60.0)));
    auto next = std::make_unique<Sample>();
    next->data.setSize (juce::jmin (2, static_cast<int> (reader->numChannels)), length);
    reader->read (&next->data, 0, length, 0, true, true);
    next->rate = reader->sampleRate;
    next->file = file;
    publish (std::move (next));
    return true;
}

void TexturrProcessor::clearAudio() { publish (nullptr); }

juce::String TexturrProcessor::getAudioName() const
{
    const juce::ScopedLock lock (sampleLock);
    const auto* s = currentSample.load();
    return s != nullptr ? s->file.getFileName() : juce::String();
}

juce::AudioProcessorEditor* TexturrProcessor::createEditor() { return new TexturrEditor (*this); }

void TexturrProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    {
        const juce::ScopedLock lock (sampleLock);
        const auto* s = currentSample.load();
        state.setProperty ("audioFile", s != nullptr ? s->file.getFullPathName() : juce::String(), nullptr);
    }
    state.setProperty ("preset", presetIndex, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void TexturrProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;
    auto state = juce::ValueTree::fromXml (*xml);
    presetIndex = juce::jlimit (0, texturr::numPresets - 1, static_cast<int> (state.getProperty ("preset", 0)));
    const juce::String path = state.getProperty ("audioFile").toString();
    apvts.replaceState (state);

    if (path.isEmpty() || ! juce::File::isAbsolutePath (path) || ! loadAudio (juce::File (path)))
        clearAudio();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TexturrProcessor();
}
