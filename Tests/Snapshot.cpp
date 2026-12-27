// Herramienta de desarrollo: procesa audio y guarda una captura de la interfaz.
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "Presets.h"

// "texturr_snapshot --demo salida.wav": un bucle a 120 bpm, primero sin
// procesar y luego por varios presets, para escuchar el plugin sin DAW
static int renderDemo (const juce::File& file)
{
    constexpr double sr = 48000.0;
    constexpr int bar = 96000, length = 4 * bar;
    juce::AudioBuffer<float> loop (2, length);
    juce::Random noise (7);
    const int chords[4][3] = { { 57, 60, 64 }, { 53, 57, 60 }, { 48, 52, 55 }, { 55, 59, 62 } };
    for (int i = 0; i < length; ++i)
    {
        const double beat = i / 24000.0, inBeat = std::fmod (beat, 1.0) * 0.5;
        const int b = static_cast<int> (beat), c = (i / bar) % 4;
        double x = 0.0;
        if (b % 2 == 0)   // bombo
            x += 0.6 * std::sin (6.2832 * (55.0 * inBeat + 3.0 * (1.0 - std::exp (-40.0 * inBeat)))) * std::exp (-9.0 * inBeat);
        else              // caja
            x += 0.25 * (noise.nextFloat() * 2.0f - 1.0f) * std::exp (-22.0 * inBeat);
        x += 0.07 * (noise.nextFloat() * 2.0f - 1.0f) * std::exp (-90.0 * std::fmod (beat, 0.5) * 0.5);
        const double note = std::fmod (beat, 0.5) * 0.5;   // arpegio en corcheas
        const double hz = 440.0 * std::pow (2.0, (chords[c][(static_cast<int> (beat * 2.0)) % 3] + 12 - 69) / 12.0);
        const double pluck = std::min (1.0, note * 300.0) * std::exp (-7.0 * note);
        x += 0.22 * pluck * (std::sin (6.2832 * hz * note) + 0.3 * std::sin (6.2832 * 2.0 * hz * note));
        for (int n : chords[c])
            x += 0.035 * std::sin (6.2832 * 440.0 * std::pow (2.0, (n - 69) / 12.0) * i / sr);
        loop.setSample (0, i, static_cast<float> (x));
        loop.setSample (1, i, static_cast<float> (x));
    }

    const char* wanted[] = { "", "chorus", "Texture - Warm halo", "Texture - Glass choir",
                             "Texture - Slow chords", "Texture - Phrase maker", "Texture - Accents",
                             "Texture - Broken silk" };
    constexpr int parts = static_cast<int> (std::size (wanted));
    juce::AudioBuffer<float> out (2, parts * length);
    out.clear();
    TexturrProcessor processor;
    processor.setRateAndBufferSizeDetails (sr, 512);
    juce::MidiBuffer midi;
    for (int part = 0; part < parts; ++part)
    {
        const juce::String name (wanted[part]);
        processor.applyPreset (0);
        if (name == "chorus")
            for (const auto& [id, value] : { std::pair { "mix", 0.0f }, std::pair { "ch_on", 1.0f } })
                processor.apvts.getParameter (id)->setValueNotifyingHost (value);
        for (int i = 0; i < texturr::numPresets; ++i)
            if (name == texturr::presets[i].name)
                processor.applyPreset (i);
        processor.prepareToPlay (sr, 512);
        juce::AudioBuffer<float> block (2, 512);
        float peak = 0.0f;
        double energy = 0.0;
        for (int at = 0; at < length; at += 512)
        {
            const int n = std::min (512, length - at);
            block.clear();
            for (int ch = 0; ch < 2; ++ch)
                block.copyFrom (ch, 0, loop, ch, at, n);
            if (name.isNotEmpty())
                processor.processBlock (block, midi);
            for (int ch = 0; ch < 2; ++ch)
                out.copyFrom (ch, part * length + at, block, ch, 0, n);
            peak = std::max (peak, block.getMagnitude (0, n));
            energy += std::pow (block.getRMSLevel (0, 0, n), 2) * n;
        }
        std::printf ("%2d s  %-26s pico %.2f rms %.3f\n", part * 8, name.isEmpty() ? "original" : wanted[part],
                     peak, std::sqrt (energy / length));
    }

    file.deleteFile();
    juce::WavAudioFormat format;
    std::unique_ptr<juce::AudioFormatWriter> writer (format.createWriterFor (
        new juce::FileOutputStream (file), sr, 2, 16, {}, 0));
    return writer != nullptr && writer->writeFromAudioSampleBuffer (out, 0, out.getNumSamples()) ? 0 : 1;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc > 2 && juce::String (argv[1]) == "--demo")
        return renderDemo (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
    TexturrProcessor processor;
    processor.setRateAndBufferSizeDetails (48000.0, 512);   // lo que hace un host
    processor.prepareToPlay (48000.0, 512);

    // Todos los presets deben sonar, sin NaN ni picos desbocados
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> buffer (2, 512);
    bool ok = true;
    for (int preset = 0; preset < texturr::numPresets; ++preset)
    {
        processor.applyPreset (preset);
        processor.prepareToPlay (48000.0, 512);
        float peak = 0.0f, energy = 0.0f;
        for (int block = 0; block < 400; ++block)
        {
            for (int i = 0; i < 512; ++i)
            {
                const double t = (block * 512 + i) / 48000.0;
                const float x = static_cast<float> (0.4 * std::sin (t * 1382.3) * std::exp (-6.0 * std::fmod (t, 0.5)));
                buffer.setSample (0, i, x);
                buffer.setSample (1, i, x);
            }
            processor.processBlock (buffer, midi);
            for (int i = 0; i < 512; ++i)
            {
                const float v = buffer.getSample (0, i);
                ok = ok && std::isfinite (v);
                peak = std::max (peak, std::abs (v));
                energy += v * v;
            }
        }
        std::printf ("%-28s pico %.2f rms %.3f\n", texturr::presets[preset].name, peak,
                     std::sqrt (energy / (400 * 512)));
        ok = ok && energy > 0.0f && peak < 4.0f;

        // Cada id escrito en el preset debe existir
        for (const auto& pair : juce::StringArray::fromTokens (texturr::presets[preset].values, " ", ""))
            if (processor.apvts.getParameter (pair.upToFirstOccurrenceOf ("=", false, false)) == nullptr)
            {
                std::printf ("id desconocido: %s\n", pair.toRawUTF8());
                ok = false;
            }
    }

    // Cargar un archivo, procesar, guardar y recuperar el estado
    {
        const auto wav = juce::File::createTempFile (".wav");
        juce::AudioBuffer<float> tone (1, 22050);
        for (int i = 0; i < tone.getNumSamples(); ++i)
            tone.setSample (0, i, 0.5f * std::sin (i * 0.1f));
        {
            juce::WavAudioFormat format;
            std::unique_ptr<juce::AudioFormatWriter> writer (format.createWriterFor (
                new juce::FileOutputStream (wav), 22050.0, 1, 16, {}, 0));
            writer->writeFromAudioSampleBuffer (tone, 0, tone.getNumSamples());
        }
        processor.applyPreset (0);
        ok = ok && processor.loadAudio (wav);
        float heard = 0.0f;
        for (int block = 0; block < 300; ++block)
        {
            buffer.clear();
            processor.processBlock (buffer, midi);
            heard = std::max (heard, buffer.getMagnitude (0, 512));
        }
        ok = ok && heard > 0.1f;

        juce::MemoryBlock state;
        processor.getStateInformation (state);
        processor.clearAudio();
        processor.setStateInformation (state.getData(), static_cast<int> (state.getSize()));
        ok = ok && processor.getAudioName() == wav.getFileName();
        processor.clearAudio();
        ok = ok && processor.getAudioName().isEmpty();
        std::printf ("archivo y estado: %s (pico %.2f)\n", ok ? "ok" : "FALLA", heard);
        wav.deleteFile();
    }

    {
        processor.applyPreset (1);
        auto* size = processor.apvts.getRawParameterValue ("a_size");
        const float before = size->load();
        float worst = 0.0f;
        for (int round = 0; round < 25; ++round)
        {
            processor.randomise();
            for (int block = 0; block < 200; ++block)
            {
                for (int i = 0; i < 512; ++i)
                    buffer.setSample (0, i, 0.4f * std::sin (i * 0.11f));
                buffer.copyFrom (1, 0, buffer, 0, 0, 512);
                processor.processBlock (buffer, midi);
                worst = std::max (worst, buffer.getMagnitude (0, 512));
                ok = ok && std::isfinite (buffer.getSample (0, 0));
            }
        }
        while (processor.canUndo())
            processor.undoRandomise();
        ok = ok && worst < 4.0f && std::abs (size->load() - before) < 0.01f;
        std::printf ("azar x25 pico %.2f, deshacer: %s\n", worst, ok ? "ok" : "FALLA");
    }

    processor.applyPreset (argc > 2 ? juce::String (argv[2]).getIntValue() : 3);
    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    if (argc > 3)
        {
        auto& view = static_cast<TexturrEditor*> (editor.get())->content();
        const int wanted = juce::String (argv[3]).getIntValue();
        if (wanted == 10)      view.showTheme();
        else if (wanted == 11) view.showSave();
        else                  view.showPage (wanted);
    }
    for (int frame = 0; frame < 60; ++frame)
    {
        for (int block = 0; block < 3; ++block)
        {
            for (int i = 0; i < 512; ++i)
                {
                    const double t = ((frame * 3 + block) * 512 + i) / 48000.0;
                    buffer.setSample (0, i, static_cast<float> (0.7 * std::sin (t * 1300.0)
                                      * std::exp (-5.0 * std::fmod (t, 0.43)) + 0.08 * std::sin (t * 517.0)));
                }
            buffer.copyFrom (1, 0, buffer, 0, 0, 512);
            processor.processBlock (buffer, midi);
        }
        juce::MessageManager::getInstance()->runDispatchLoopUntil (35);
    }
    if (argc > 1)
    {
        juce::File file (argv[1]);
        file.deleteFile();
        juce::FileOutputStream stream (file);
        juce::PNGImageFormat().writeImageToStream (editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f), stream);
    }
    std::printf (ok ? "OK\n" : "FALLA\n");
    return ok ? 0 : 1;
}
