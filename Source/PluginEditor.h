#pragma once

#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <unordered_map>

struct ModelTheme
{
    juce::String displayName;
    juce::String subtitle;
    juce::Colour bgTop;
    juce::Colour bgBot;
    juce::Colour bayBg;
    juce::Colour bayBorder;
    juce::Colour frameOuter;
    juce::Colour accent;
    juce::Colour titleText;
    juce::Colour labelText;
    juce::Colour knobCollarTop;
    juce::Colour knobCollarBot;
    juce::Colour knobBodyTop;
    juce::Colour knobBodyBot;
    juce::Colour trackBg;
    juce::Colour textBoxBg;
    juce::Colour textBoxText;
    juce::Colour vuTop;
    juce::Colour vuBot;
    bool         isDarkFaceplate;
};

class DynamicStudioLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DynamicStudioLookAndFeel();
    void applyTheme (const ModelTheme& t);

    void drawRotarySlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPosProportional,
                           float rotaryStartAngle,
                           float rotaryEndAngle,
                           juce::Slider& slider) override;

    void drawToggleButton (juce::Graphics& g,
                           juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted,
                           bool shouldDrawButtonAsDown) override;

    void drawButtonBackground (juce::Graphics& g,
                               juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;

private:
    ModelTheme theme;
};

class StudioVuMeter : public juce::Component
{
public:
    StudioVuMeter();
    void setTheme (const ModelTheme& t) { theme = t; repaint(); }
    void setState (float newGrDb, bool isBypassed);
    void paint (juce::Graphics& g) override;

private:
    ModelTheme theme;
    float displayedGrDb = 0.0f;
    bool  bypassed = false;
};

class VerticalLedMeter : public juce::Component
{
public:
    void setLevelDb (float db);
    void paint (juce::Graphics& g) override;

private:
    float smoothedDb = -60.0f;
};

// ============================================================================
// Floating Spanish Tooltip Bubble (Auto-fades & dismisses immediately on click)
// ============================================================================
class FloatingTooltipOverlay : public juce::Component
{
public:
    FloatingTooltipOverlay();

    void showForComponent (const juce::String& title,
                           const juce::String& description,
                           juce::Rectangle<int> targetBounds,
                           juce::Colour accentCol);
    void hideImmediately();
    void tickFade(); // Called at 30 Hz
    void paint (juce::Graphics& g) override;

private:
    juce::String tipTitle;
    juce::String tipBody;
    juce::Colour accent { 0xffb88c46 };
    juce::Rectangle<int> bubbleBounds;
    float alpha = 0.0f;
    int   holdTicksRemaining = 0;
    bool  fadingOut = false;
};

class VariMu670AudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit VariMu670AudioProcessorEditor (VariMu670AudioProcessor&);
    ~VariMu670AudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // Hover & click listeners for Latin-American Spanish tooltips
    void mouseEnter (const juce::MouseEvent& event) override;
    void mouseExit  (const juce::MouseEvent& event) override;
    void mouseDown  (const juce::MouseEvent& event) override;

private:
    struct TooltipInfo
    {
        juce::String title;
        juce::String body;
    };

    static ModelTheme getThemeForModel (int modelIndex);
    void applyCurrentTheme (int modelIndex);
    void updateOversamplingButtonLabel (int osIdx);
    void timerCallback() override;
    void setupKnob (juce::Slider& slider, juce::Label& label,
                    const juce::String& title, const juce::String& suffix,
                    const juce::String& tipTitle, const juce::String& tipDesc);
    void registerTooltip (juce::Component& comp, const juce::String& title, const juce::String& desc);
    void drawScrew (juce::Graphics& g, float cx, float cy, float radius) const;

    void openPresetMenu();
    void openSavePresetDialog();
    void stepFactoryPreset (int delta);

    VariMu670AudioProcessor& audioProcessor;
    DynamicStudioLookAndFeel studioLnf;
    ModelTheme currentTheme;
    int displayedModelIndex = -1;
    int displayedOsIndex    = -1;
    int currentFactoryIdx   = 0;

    StudioVuMeter          vuMeter;
    VerticalLedMeter       inMeter, outMeter;
    FloatingTooltipOverlay tooltipOverlay;

    std::unordered_map<juce::Component*, TooltipInfo> tooltipMap;
    juce::Component* activeTooltipOwner = nullptr;

    // Top Bar
    juce::TextButton presetMenuBtn { "Joaquin Bonilla  v" };
    juce::TextButton prevPresetBtn { "<" };
    juce::TextButton nextPresetBtn { ">" };
    juce::TextButton savePresetBtn { "Guardar" };
    juce::TextButton osButton      { "HQ: 16X" };

    // 5 Circuit Emulation Buttons
    juce::TextButton modelBtns[5];

    // 5 Hardware Switches
    juce::ToggleButton limitButton;   // COMPRESS / LIMIT
    juce::ToggleButton msButton;      // STEREO / MID-SIDE
    juce::ToggleButton autoRelButton; // DUAL REL / MANUAL REL
    juce::ToggleButton analogButton;  // ANALOG ON / CLEAN
    juce::ToggleButton bypassButton;  // ACTIVE / BYPASS

    // 12 Knobs (2 large I/O + 10 lower bay)
    juce::Slider inputSlider, outputSlider;
    juce::Slider threshSlider, biasSlider, scHpfSlider, attackSlider, releaseSlider;
    juce::Slider headroomSlider, warmthSlider, ironSlider, airSlider, mixSlider;

    juce::Label inputLabel, outputLabel;
    juce::Label threshLabel, biasLabel, scHpfLabel, attackLabel, releaseLabel;
    juce::Label headroomLabel, warmthLabel, ironLabel, airLabel, mixLabel;

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAtt> inputAtt, outputAtt;
    std::unique_ptr<SliderAtt> threshAtt, biasAtt, scHpfAtt, attackAtt, releaseAtt;
    std::unique_ptr<SliderAtt> headroomAtt, warmthAtt, ironAtt, airAtt, mixAtt;
    std::unique_ptr<ButtonAtt> limitAtt, msAtt, autoRelAtt, analogAtt, bypassAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VariMu670AudioProcessorEditor)
};
