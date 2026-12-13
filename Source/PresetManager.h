#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

struct FactoryPreset
{
    juce::String category;
    juce::String name;
    int   model;     // 0=FAIR-670, 1=MAN-MU, 2=U-176, 3=AL-436, 4=STA-LVL
    int   tubeType;  // 0=6386, 1=6BC8, 2=6BA6
    bool  limitMode;
    bool  msMode;
    bool  autoRel;
    bool  extSc;     // true = External Sidechain (Reason Rear Panel!)
    bool  autoGain;
    bool  clipper;
    bool  analogOn;
    float input;
    float thresh;
    float bias;
    float scHpf;
    float attack;
    float release;
    float headroom;
    float warmth;
    float iron;
    float air;
    float mix;
    float output;
};

class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState& state)
        : apvts (state)
    {
        initFactoryPresets();
        getPresetDirectory().createDirectory();
    }

    static juce::File getPresetDirectory()
    {
        return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
            .getChildFile ("Joaquin Bonilla")
            .getChildFile ("VariMu")
            .getChildFile ("Presets");
    }

    const std::vector<FactoryPreset>& getFactoryPresets() const noexcept { return factoryPresets; }

    juce::StringArray getCategories() const
    {
        return { "Voces", "Reverbs y FX", "Pianos y Teclados", "Percusion", "Mix Bus y Master" };
    }

    juce::Array<juce::File> getUserPresetFiles() const
    {
        juce::Array<juce::File> files;
        getPresetDirectory().findChildFiles (files, juce::File::findFiles, false, "*.xml");
        files.sort();
        return files;
    }

    void applyFactoryPreset (int index)
    {
        if (index < 0 || index >= static_cast<int> (factoryPresets.size()))
            return;

        const auto& p = factoryPresets[static_cast<size_t> (index)];
        setParam ("model",     static_cast<float> (p.model));
        setParam ("tube_type", static_cast<float> (p.tubeType));
        setParam ("limit",     p.limitMode ? 1.0f : 0.0f);
        setParam ("ms_mode",   p.msMode    ? 1.0f : 0.0f);
        setParam ("auto_rel",  p.autoRel   ? 1.0f : 0.0f);
        setParam ("ext_sc",    p.extSc     ? 1.0f : 0.0f);
        setParam ("sc_listen", 0.0f);
        setParam ("auto_gain", p.autoGain  ? 1.0f : 0.0f);
        setParam ("clipper",   p.clipper   ? 1.0f : 0.0f);
        setParam ("analog_on", p.analogOn  ? 1.0f : 0.0f);
        setParam ("input",     p.input);
        setParam ("thresh",    p.thresh);
        setParam ("bias",      p.bias);
        setParam ("sc_hpf",    p.scHpf);
        setParam ("attack",    p.attack);
        setParam ("release",   p.release);
        setParam ("headroom",  p.headroom);
        setParam ("warmth",    p.warmth);
        setParam ("iron",      p.iron);
        setParam ("air",       p.air);
        setParam ("mix",       p.mix);
        setParam ("output",    p.output);
        setParam ("bypass",    0.0f);

        currentPresetName = p.category + " / " + p.name;
    }

    bool saveUserPreset (const juce::String& presetName)
    {
        const auto cleanName = juce::File::createLegalFileName (presetName.trim());
        if (cleanName.isEmpty())
            return false;

        auto dir = getPresetDirectory();
        dir.createDirectory();
        auto file = dir.getChildFile (cleanName + ".xml");

        auto state = apvts.copyState();
        std::unique_ptr<juce::XmlElement> xml (state.createXml());
        if (xml != nullptr && xml->writeTo (file))
        {
            currentPresetName = "Usuario / " + cleanName;
            return true;
        }
        return false;
    }

    bool loadUserPreset (const juce::File& file)
    {
        if (! file.existsAsFile())
            return false;

        std::unique_ptr<juce::XmlElement> xml (juce::XmlDocument::parse (file));
        if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            currentPresetName = "Usuario / " + file.getFileNameWithoutExtension();
            return true;
        }
        return false;
    }

    juce::String getCurrentPresetName() const { return currentPresetName; }

private:
    void setParam (const juce::String& id, float realValue)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (realValue));
    }

    void initFactoryPresets()
    {
        //                                          mod tub lim    ms     auto   extSc  aGain  clip   ana    in    thr    bias  hpf   att   rel    hr     wrm   iron  air   mix    out
        // --- VOCES ---
        factoryPresets.push_back ({ "Voces", "Voz Principal Calida",    0, 0, false, false, true,  false, true,  false, true,  3.0f, -16.0f, 45.0f,  95.0f, 10.0f, 180.0f, -18.0f, 38.0f, 45.0f, 1.8f, 100.0f, 0.5f });
        factoryPresets.push_back ({ "Voces", "Voz Lider Al Frente",     2, 2, true,  false, true,  false, true,  true,  true,  5.0f, -18.0f, 65.0f, 110.0f,  6.0f, 140.0f, -16.0f, 52.0f, 55.0f, 2.5f, 100.0f, 0.5f });
        factoryPresets.push_back ({ "Voces", "Voz Sedosa Sta-Level",    4, 0, false, false, true,  false, true,  false, true,  4.0f, -17.0f, 55.0f,  90.0f, 12.0f, 280.0f, -15.0f, 58.0f, 60.0f, 1.5f, 100.0f, 0.5f });
        factoryPresets.push_back ({ "Voces", "Coros Suaves y Pegados",  1, 1, false, true,  true,  false, true,  false, true,  2.5f, -15.0f, 35.0f, 120.0f, 14.0f, 240.0f, -18.0f, 28.0f, 35.0f, 1.2f, 100.0f, 0.0f });

        // --- REVERBS Y FX (Incluye Ducking por Sidechain Trasero de Reason!) ---
        factoryPresets.push_back ({ "Reverbs y FX", "Reverb Ducking Vocal (Ext SC)",   1, 1, true,  false, false, true,  false, false, false, 0.0f, -24.0f, 70.0f, 120.0f,  4.0f, 260.0f, -18.0f, 20.0f, 25.0f, 1.5f, 100.0f, 0.0f });
        factoryPresets.push_back ({ "Reverbs y FX", "Reverb Cola Sedosa y Larga",      0, 0, false, true,  true,  false, true,  false, true,  4.0f, -20.0f, 40.0f, 150.0f, 22.0f, 420.0f, -16.0f, 42.0f, 50.0f, 2.6f, 100.0f, 0.0f });
        factoryPresets.push_back ({ "Reverbs y FX", "Reverb Percusion / Timbal (Ext)", 2, 2, true,  false, false, true,  false, true,  true,  0.0f, -22.0f, 75.0f, 140.0f,  3.0f, 150.0f, -16.0f, 35.0f, 40.0f, 2.0f, 100.0f, 0.0f });
        factoryPresets.push_back ({ "Reverbs y FX", "Delay Vocal Limpio (Ext SC)",     4, 0, true,  false, true,  true,  false, false, true,  0.0f, -26.0f, 65.0f, 130.0f,  5.0f, 320.0f, -18.0f, 30.0f, 35.0f, 1.0f, 100.0f, 0.0f });

        // --- PIANOS Y TECLADOS ---
        factoryPresets.push_back ({ "Pianos y Teclados", "Piano Tumbao / Montuno", 2, 2, false, false, false, false, true,  true,  true, 3.5f, -15.0f, 55.0f, 100.0f, 18.0f, 160.0f, -16.0f, 40.0f, 50.0f, 2.0f,  85.0f, 0.0f });
        factoryPresets.push_back ({ "Pianos y Teclados", "Piano Balada Cremoso",   0, 0, false, false, true,  false, true,  false, true, 2.0f, -14.0f, 30.0f,  60.0f, 24.0f, 320.0f, -18.0f, 32.0f, 40.0f, 1.0f, 100.0f, 0.0f });
        factoryPresets.push_back ({ "Pianos y Teclados", "Metales y Sintetizador", 1, 1, false, true,  true,  false, true,  false, true, 3.0f, -16.0f, 50.0f,  90.0f, 12.0f, 220.0f, -18.0f, 35.0f, 45.0f, 1.5f,  90.0f, 0.0f });

        // --- PERCUSION ---
        factoryPresets.push_back ({ "Percusion", "Congas Con Golpe",       2, 2, false, false, false, false, true,  true,  true, 4.5f, -17.0f, 60.0f,  85.0f, 22.0f, 150.0f, -15.0f, 48.0f, 65.0f, 1.5f,  80.0f, 0.0f });
        factoryPresets.push_back ({ "Percusion", "Timbal Con Filo y Brillo",3, 2, true,  false, false, false, true,  true,  true, 5.0f, -18.0f, 70.0f, 140.0f, 15.0f, 120.0f, -14.0f, 55.0f, 70.0f, 3.0f,  75.0f, 0.0f });
        factoryPresets.push_back ({ "Percusion", "Bongo y Campana",        0, 0, false, false, false, false, true,  true,  true, 3.0f, -16.0f, 50.0f, 130.0f, 12.0f, 130.0f, -17.0f, 36.0f, 50.0f, 2.2f,  85.0f, 0.0f });
        factoryPresets.push_back ({ "Percusion", "Bus Percusion Paralelo", 3, 2, true,  false, true,  false, false, true,  true, 8.0f, -24.0f, 80.0f,  95.0f,  8.0f, 190.0f, -12.0f, 65.0f, 80.0f, 1.8f,  45.0f, 1.5f });

        // --- MIX BUS Y MASTER ---
        factoryPresets.push_back ({ "Mix Bus y Master", "Pegamento Mix Bus",       1, 1, false, false, true,  false, true,  false, false, 1.5f, -12.0f, 35.0f,  90.0f, 25.0f, 260.0f, -18.0f, 24.0f, 40.0f, 1.0f, 100.0f, 0.0f });
        factoryPresets.push_back ({ "Mix Bus y Master", "Mastering Aire y Tubo",   1, 1, false, true,  true,  false, true,  true,  false, 1.0f, -11.0f, 25.0f,  80.0f, 30.0f, 300.0f, -20.0f, 20.0f, 35.0f, 1.8f, 100.0f, 0.0f });
        factoryPresets.push_back ({ "Mix Bus y Master", "Bajo Gordo Sta-Level",    4, 0, true,  false, true,  false, true,  true,  true,  4.5f, -18.0f, 65.0f,  40.0f, 18.0f, 220.0f, -15.0f, 55.0f, 75.0f, 0.0f, 100.0f, 0.0f });
    }

    juce::AudioProcessorValueTreeState& apvts;
    std::vector<FactoryPreset> factoryPresets;
    juce::String currentPresetName { "Joaquin Bonilla / Inicial" };
};
