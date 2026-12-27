// Herramienta de desarrollo: procesa audio y guarda una captura de la interfaz.
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "Presets.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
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
        if (wanted == 5)      view.showTheme();
        else if (wanted == 6) view.showSave();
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
