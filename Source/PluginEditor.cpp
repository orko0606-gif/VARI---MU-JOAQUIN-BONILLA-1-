#include "PluginEditor.h"

// ============================================================================
// Floating Spanish Tooltip Overlay
// ============================================================================
FloatingTooltipOverlay::FloatingTooltipOverlay()
{
    setInterceptsMouseClicks (false, false);
    setAlwaysOnTop (true);
}

void FloatingTooltipOverlay::showForComponent (const juce::String& title,
                                               const juce::String& description,
                                               juce::Rectangle<int> targetBounds,
                                               juce::Colour accentCol)
{
    tipTitle = title;
    tipBody  = description;
    accent   = accentCol;

    const int bubbleW = 290;
    const int bubbleH = 68;

    int bx = targetBounds.getCentreX() - bubbleW / 2;
    int by = targetBounds.getY() - bubbleH - 10;

    if (by < 48)
        by = targetBounds.getBottom() + 10;

    bx = juce::jlimit (14, std::max (14, getWidth()  - bubbleW - 14), bx);
    by = juce::jlimit (14, std::max (14, getHeight() - bubbleH - 14), by);

    bubbleBounds       = { bx, by, bubbleW, bubbleH };
    holdTicksRemaining = 125; // ~4.2 seconds at 30 Hz
    fadingOut          = false;
    if (alpha < 0.1f)
        alpha = 0.15f;
    repaint();
}

void FloatingTooltipOverlay::hideImmediately()
{
    holdTicksRemaining = 0;
    fadingOut = false;
    if (alpha > 0.0f)
    {
        alpha = 0.0f;
        repaint();
    }
}

void FloatingTooltipOverlay::tickFade()
{
    if (alpha <= 0.0f && holdTicksRemaining == 0)
        return;

    if (! fadingOut)
    {
        if (alpha < 1.0f)
            alpha = std::min (1.0f, alpha + 0.18f);

        if (holdTicksRemaining > 0)
        {
            --holdTicksRemaining;
            if (holdTicksRemaining == 0)
                fadingOut = true;
        }
        repaint();
    }
    else
    {
        alpha = std::max (0.0f, alpha - 0.10f);
        if (alpha <= 0.0f)
            fadingOut = false;
        repaint();
    }
}

void FloatingTooltipOverlay::paint (juce::Graphics& g)
{
    if (alpha <= 0.01f || tipBody.isEmpty())
        return;

    auto b = bubbleBounds.toFloat();

    g.setColour (juce::Colours::black.withAlpha (0.36f * alpha));
    g.fillRoundedRectangle (b.translated (0.0f, 4.0f), 8.0f);

    g.setColour (juce::Colour (0xff15181e).withAlpha (0.95f * alpha));
    g.fillRoundedRectangle (b, 8.0f);

    g.setColour (accent.withAlpha (0.85f * alpha));
    g.drawRoundedRectangle (b, 8.0f, 1.3f);
    g.fillRoundedRectangle (b.getX() + 4.0f, b.getY() + 8.0f, 3.0f, b.getHeight() - 16.0f, 1.5f);

    g.setColour (accent.brighter (0.25f).withAlpha (alpha));
    g.setFont (juce::Font (11.5f, juce::Font::bold));
    g.drawText (tipTitle, bubbleBounds.withTrimmedLeft (14).withTrimmedRight (10).withTrimmedTop (6).withHeight (16),
                juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xffebeff5).withAlpha (alpha));
    g.setFont (juce::Font (11.0f, juce::Font::plain));
    g.drawFittedText (tipBody,
                      bubbleBounds.withTrimmedLeft (14).withTrimmedRight (10).withTrimmedTop (23).withTrimmedBottom (6),
                      juce::Justification::topLeft, 3);
}

// ============================================================================
// Dynamic Multi-Theme LookAndFeel
// ============================================================================
DynamicStudioLookAndFeel::DynamicStudioLookAndFeel() {}

void DynamicStudioLookAndFeel::applyTheme (const ModelTheme& t)
{
    theme = t;
    setColour (juce::Slider::textBoxTextColourId,       t.textBoxText);
    setColour (juce::Slider::textBoxBackgroundColourId, t.textBoxBg);
    setColour (juce::Slider::textBoxOutlineColourId,    t.bayBorder);
    setColour (juce::TextButton::textColourOffId,       t.titleText);
    setColour (juce::TextButton::textColourOnId,        juce::Colours::white);
}

void DynamicStudioLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                                 int x, int y, int width, int height,
                                                 float sliderPosProportional,
                                                 float rotaryStartAngle,
                                                 float rotaryEndAngle,
                                                 juce::Slider&)
{
    const float diameter = static_cast<float> (juce::jmin (width, height)) - 14.0f;
    const float radius   = diameter * 0.5f;
    const float cx       = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
    const float cy       = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    const float angle    = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    const float trackR = radius + 4.0f;
    juce::Path bgTrack;
    bgTrack.addCentredArc (cx, cy, trackR, trackR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (theme.trackBg);
    g.strokePath (bgTrack, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path valTrack;
    valTrack.addCentredArc (cx, cy, trackR, trackR, 0.0f, rotaryStartAngle, angle, true);
    g.setColour (theme.accent);
    g.strokePath (valTrack, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const int numTicks = 11;
    for (int i = 0; i < numTicks; ++i)
    {
        const float t = static_cast<float> (i) / static_cast<float> (numTicks - 1);
        const float tickAngle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const float r1 = radius + 6.5f;
        const float r2 = radius + ((i % 5 == 0) ? 9.5f : 8.0f);
        g.setColour (theme.labelText.withAlpha ((i % 5 == 0) ? 0.72f : 0.36f));
        g.drawLine (cx + std::sin (tickAngle) * r1, cy - std::cos (tickAngle) * r1,
                    cx + std::sin (tickAngle) * r2, cy - std::cos (tickAngle) * r2,
                    (i % 5 == 0) ? 1.4f : 1.0f);
    }

    g.setColour (juce::Colours::black.withAlpha (theme.isDarkFaceplate ? 0.45f : 0.18f));
    g.fillEllipse (cx - radius + 1.5f, cy - radius + 4.0f, diameter, diameter);

    juce::ColourGradient collarGrad (theme.knobCollarTop, cx - radius * 0.5f, cy - radius * 0.5f,
                                     theme.knobCollarBot, cx + radius * 0.6f, cy + radius * 0.6f, true);
    g.setGradientFill (collarGrad);
    g.fillEllipse (cx - radius, cy - radius, diameter, diameter);
    g.setColour (theme.knobCollarBot.darker (0.25f));
    g.drawEllipse (cx - radius, cy - radius, diameter, diameter, 1.0f);

    const float bodyR = radius * 0.83f;
    juce::ColourGradient bodyGrad (theme.knobBodyTop, cx - bodyR * 0.45f, cy - bodyR * 0.45f,
                                   theme.knobBodyBot, cx + bodyR * 0.55f, cy + bodyR * 0.55f, false);
    g.setGradientFill (bodyGrad);
    g.fillEllipse (cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f);

    const float capR = radius * 0.66f;
    g.setColour (theme.accent.withAlpha (0.50f));
    g.drawEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.0f);

    juce::Path pointer;
    const float pLen = bodyR * 0.84f;
    const float pW   = 2.4f;
    pointer.addRoundedRectangle (-pW * 0.5f, -pLen, pW, pLen * 0.55f, 1.2f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (cx, cy));
    g.setColour (juce::Colour (0xfffaf6ee));
    g.fillPath (pointer);
}

void DynamicStudioLookAndFeel::drawToggleButton (juce::Graphics& g,
                                                 juce::ToggleButton& button,
                                                 bool shouldDrawButtonAsHighlighted,
                                                 bool)
{
    const auto id = button.getComponentID();
    const bool state = button.getToggleState();
    auto bounds = button.getLocalBounds().toFloat().reduced (1.5f);

    g.setColour (juce::Colours::black.withAlpha (0.14f));
    g.fillRoundedRectangle (bounds.translated (0.0f, 1.8f), 11.0f);

    if (id == "bypass")
    {
        const bool isBypassed = state;
        const auto bgTop = isBypassed ? juce::Colour (0xffd9dde4) : juce::Colour (0xff232830);
        const auto bgBot = isBypassed ? juce::Colour (0xffc6ccd6) : juce::Colour (0xff14171c);
        juce::ColourGradient grad (bgTop, bounds.getX(), bounds.getY(), bgBot, bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (bounds, 11.0f);

        g.setColour (shouldDrawButtonAsHighlighted ? theme.accent : (isBypassed ? juce::Colour (0xffa9b1bd) : juce::Colour (0xff3c434f)));
        g.drawRoundedRectangle (bounds, 11.0f, 1.2f);

        const float ledR = 4.0f;
        const float ledX = bounds.getX() + 12.0f;
        const float ledY = bounds.getCentreY();
        if (! isBypassed)
        {
            g.setColour (juce::Colour (0xff2ecc71).withAlpha (0.35f));
            g.fillEllipse (ledX - ledR * 1.9f, ledY - ledR * 1.9f, ledR * 3.8f, ledR * 3.8f);
            g.setColour (juce::Colour (0xff34d399));
            g.fillEllipse (ledX - ledR, ledY - ledR, ledR * 2.0f, ledR * 2.0f);
        }
        else
        {
            g.setColour (juce::Colour (0xffa65a5a).withAlpha (0.45f));
            g.fillEllipse (ledX - ledR, ledY - ledR, ledR * 2.0f, ledR * 2.0f);
        }

        g.setColour (isBypassed ? juce::Colour (0xff4d5460) : juce::Colour (0xfff4f6f9));
        g.setFont (juce::Font (10.5f, juce::Font::bold));
        g.drawText (isBypassed ? "BYPASS" : "ACTIVE", bounds.withTrimmedLeft (19.0f).withTrimmedRight (4.0f), juce::Justification::centred);
    }
    else
    {
        const auto activeCol = (id == "sc_listen") ? juce::Colour (0xffc0392b) : theme.accent;
        const auto bgTop = state ? activeCol.brighter (0.12f) : theme.textBoxBg;
        const auto bgBot = state ? activeCol.darker (0.15f)   : theme.textBoxBg.darker (0.08f);
        juce::ColourGradient grad (bgTop, bounds.getX(), bounds.getY(), bgBot, bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (bounds, 11.0f);

        g.setColour (shouldDrawButtonAsHighlighted ? theme.accent : theme.bayBorder);
        g.drawRoundedRectangle (bounds, 11.0f, 1.1f);

        juce::String label;
        if (id == "limit")     label = state ? "LIMIT"      : "COMPRESS";
        if (id == "ms_mode")   label = state ? "MID/SIDE"   : "STEREO";
        if (id == "auto_rel")  label = state ? "DUAL REL"   : "MANUAL";
        if (id == "ext_sc")    label = state ? "EXT SC"     : "INT SC";
        if (id == "sc_listen") label = state ? "SC SOLO"    : "SC LISTEN";
        if (id == "auto_gain") label = state ? "AUTO GAIN"  : "MANUAL G";
        if (id == "clipper")   label = state ? "CLIPPER ON" : "CLIPPER";
        if (id == "analog_on") label = state ? "ANALOG ON"  : "DIGITAL";

        g.setColour (state ? juce::Colours::white : theme.labelText);
        g.setFont (juce::Font (9.3f, juce::Font::bold));
        g.drawText (label, bounds, juce::Justification::centred);
    }
}

void DynamicStudioLookAndFeel::drawButtonBackground (juce::Graphics& g,
                                                     juce::Button& button,
                                                     const juce::Colour&,
                                                     bool shouldDrawButtonAsHighlighted,
                                                     bool)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);
    const bool isOn = button.getToggleState();

    if (isOn)
    {
        g.setColour (theme.accent);
        g.fillRoundedRectangle (bounds, 6.0f);
        g.setColour (theme.accent.darker (0.25f));
        g.drawRoundedRectangle (bounds, 6.0f, 1.1f);
    }
    else
    {
        g.setColour (shouldDrawButtonAsHighlighted ? theme.bayBg.brighter (0.05f) : theme.textBoxBg);
        g.fillRoundedRectangle (bounds, 6.0f);
        g.setColour (shouldDrawButtonAsHighlighted ? theme.accent : theme.bayBorder);
        g.drawRoundedRectangle (bounds, 6.0f, 1.0f);
    }
}

// ============================================================================
// Vertical Peak LED Meter
// ============================================================================
void VerticalLedMeter::setLevelDb (float db)
{
    const float clamped = juce::jlimit (-60.0f, 3.0f, db);
    const float coeff   = (clamped > smoothedDb) ? 0.65f : 0.18f;
    smoothedDb += coeff * (clamped - smoothedDb);
    repaint();
}

void VerticalLedMeter::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff171a20));
    g.fillRoundedRectangle (b, 4.0f);
    g.setColour (juce::Colour (0xff3c434f));
    g.drawRoundedRectangle (b, 4.0f, 1.0f);

    const int numSegs = 16;
    const float pad = 3.0f;
    const float segGap = 2.0f;
    const float totalH = b.getHeight() - pad * 2.0f;
    const float segH = (totalH - segGap * (numSegs - 1)) / numSegs;
    const float segW = b.getWidth() - pad * 2.0f;

    const float norm = juce::jlimit (0.0f, 1.0f, (smoothedDb + 54.0f) / 57.0f);
    const int litCount = static_cast<int> (std::round (norm * numSegs));

    for (int i = 0; i < numSegs; ++i)
    {
        const float y = b.getBottom() - pad - (i + 1) * segH - i * segGap;
        const bool lit = (i < litCount);

        juce::Colour col (0xff2ecc71);
        if (i >= 14)      col = juce::Colour (0xffe74c3c);
        else if (i >= 11) col = juce::Colour (0xfff1c40f);

        g.setColour (lit ? col : col.withAlpha (0.14f));
        g.fillRoundedRectangle (b.getX() + pad, y, segW, segH, 1.2f);
    }
}

// ============================================================================
// Illuminated Dual Studio VU Meter
// ============================================================================
StudioVuMeter::StudioVuMeter (const juce::String& channelLabel)
    : chLabel (channelLabel)
{
}

void StudioVuMeter::setState (float newGrDb, bool isBypassed)
{
    bypassed = isBypassed;
    const float target = isBypassed ? 0.0f : juce::jlimit (-20.0f, 0.0f, newGrDb);
    const float coeff  = (target < displayedGrDb) ? 0.55f : 0.16f;
    displayedGrDb += coeff * (target - displayedGrDb);
    repaint();
}

void StudioVuMeter::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    g.setColour (juce::Colours::black.withAlpha (0.18f));
    g.fillRoundedRectangle (bounds.translated (0.0f, 2.0f), 9.0f);

    juce::ColourGradient bezelGrad (juce::Colour (0xff2b3038), bounds.getX(), bounds.getY(),
                                    juce::Colour (0xff15181d), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (bezelGrad);
    g.fillRoundedRectangle (bounds, 9.0f);

    g.setColour (theme.accent.withAlpha (0.65f));
    g.drawRoundedRectangle (bounds.reduced (1.0f), 8.5f, 1.2f);

    auto face = bounds.reduced (6.5f);

    const auto topCol = bypassed ? juce::Colour (0xffcfd3da) : theme.vuTop;
    const auto botCol = bypassed ? juce::Colour (0xffaeb4be) : theme.vuBot;
    juce::ColourGradient bgGrad (topCol, face.getCentreX(), face.getY() + 8.0f,
                                 botCol, face.getCentreX(), face.getBottom(), true);
    g.setGradientFill (bgGrad);
    g.fillRoundedRectangle (face, 4.5f);

    const float pivotX = face.getCentreX();
    const float pivotY = face.getBottom() + face.getHeight() * 0.28f;
    const float arcR   = face.getHeight() * 0.90f;

    const float minAngle = juce::degreesToRadians (-41.0f);
    const float maxAngle = juce::degreesToRadians ( 41.0f);

    auto dbToAngle = [=] (float db)
    {
        const float norm   = juce::jlimit (0.0f, 1.0f, (db + 20.0f) / 20.0f);
        const float curved = std::pow (norm, 0.82f);
        return minAngle + curved * (maxAngle - minAngle);
    };

    juce::Path arcPath;
    arcPath.addCentredArc (pivotX, pivotY, arcR, arcR, 0.0f, minAngle, maxAngle, true);
    g.setColour (juce::Colour (0xff242830));
    g.strokePath (arcPath, juce::PathStrokeType (1.4f));

    juce::Path redArc;
    redArc.addCentredArc (pivotX, pivotY, arcR - 3.2f, arcR - 3.2f, 0.0f, minAngle, dbToAngle (-10.0f), true);
    g.setColour (bypassed ? juce::Colour (0xff8a6565) : juce::Colour (0xffc0392b));
    g.strokePath (redArc, juce::PathStrokeType (2.8f));

    const float marks[] = { -20.0f, -15.0f, -10.0f, -7.0f, -5.0f, -3.0f, -1.0f, 0.0f };
    g.setFont (juce::Font (10.0f, juce::Font::bold));

    for (float db : marks)
    {
        const float a = dbToAngle (db);
        const bool isRed = (db <= -10.0f);
        g.setColour (isRed
            ? (bypassed ? juce::Colour (0xff7d5a5a) : juce::Colour (0xffb52b20))
            : juce::Colour (0xff20242a));

        const float x1 = pivotX + std::sin (a) * (arcR - 4.5f);
        const float y1 = pivotY - std::cos (a) * (arcR - 4.5f);
        const float x2 = pivotX + std::sin (a) * (arcR + 4.5f);
        const float y2 = pivotY - std::cos (a) * (arcR + 4.5f);
        g.drawLine (x1, y1, x2, y2, 1.4f);

        const float tx = pivotX + std::sin (a) * (arcR + 13.5f);
        const float ty = pivotY - std::cos (a) * (arcR + 13.5f);
        g.drawText (juce::String (static_cast<int> (std::abs (db))),
                    static_cast<int> (tx - 11.0f), static_cast<int> (ty - 6.5f), 22, 13,
                    juce::Justification::centred);
    }

    g.setColour (juce::Colour (0xff3a3e46));
    g.setFont (juce::Font (10.2f, juce::Font::bold));
    g.drawText (chLabel, face.withTrimmedTop (face.getHeight() * 0.48f).withHeight (14.0f), juce::Justification::centred);
    g.setFont (juce::Font (9.0f));
    g.drawText (bypassed ? "BYPASSED" : theme.displayName, face.withTrimmedTop (face.getHeight() * 0.62f).withHeight (13.0f), juce::Justification::centred);

    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (face.toNearestInt());

        const float needleAngle = dbToAngle (displayedGrDb);
        const float nx = pivotX + std::sin (needleAngle) * (arcR + 5.0f);
        const float ny = pivotY - std::cos (needleAngle) * (arcR + 5.0f);

        g.setColour (juce::Colours::black.withAlpha (0.20f));
        g.drawLine (pivotX + 2.0f, pivotY + 2.0f, nx + 2.0f, ny + 2.0f, 2.0f);

        g.setColour (juce::Colour (0xff191c22));
        g.drawLine (pivotX, pivotY, nx, ny, 1.9f);

        g.setColour (juce::Colour (0xff23272f));
        g.fillEllipse (pivotX - 16.0f, face.getBottom() - 9.0f, 32.0f, 22.0f);
    }

    juce::ColourGradient glass (juce::Colours::white.withAlpha (0.28f), face.getX(), face.getY(),
                                juce::Colours::transparentWhite, face.getX(), face.getY() + face.getHeight() * 0.35f, false);
    g.setGradientFill (glass);
    g.fillRoundedRectangle (face, 4.5f);

    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.drawRoundedRectangle (face, 4.5f, 1.5f);

    g.setColour (juce::Colour (0xff2c3038).withAlpha (0.85f));
    g.setFont (juce::Font (9.5f, juce::Font::bold));
    g.drawText (juce::String (displayedGrDb, 1) + " dB",
                face.reduced (6.0f, 3.0f), juce::Justification::bottomRight);
}

// ============================================================================
// 5 Hardware-Inspired Themes
// ============================================================================
ModelTheme VariMu670AudioProcessorEditor::getThemeForModel (int modelIndex)
{
    switch (modelIndex)
    {
        case 1: // MAN-MU
            return {
                "MAN-MU", "MASTERING VARIABLE-MU  |  BY JOAQUIN BONILLA",
                juce::Colour (0xffdbe6f2), juce::Colour (0xffb7c9de),
                juce::Colour (0xffcddbeb), juce::Colour (0xff9ab0ca),
                juce::Colour (0xff8ea6c2), juce::Colour (0xff205b9c),
                juce::Colour (0xff102640), juce::Colour (0xff1b3554),
                juce::Colour (0xfff4f8fc), juce::Colour (0xff9eb2c9),
                juce::Colour (0xff233447), juce::Colour (0xff101a26),
                juce::Colour (0xffa8bcd4), juce::Colour (0xffe6eff7), juce::Colour (0xff102640),
                juce::Colour (0xfff2f8ff), juce::Colour (0xffcbe0f5),
                false
            };

        case 2: // U-176
            return {
                "U-176", "VARIABLE-BIAS TUBE LIMITER  |  BY JOAQUIN BONILLA",
                juce::Colour (0xfff5efe2), juce::Colour (0xffe3d6be),
                juce::Colour (0xffede4d1), juce::Colour (0xffc9b899),
                juce::Colour (0xffbfa984), juce::Colour (0xffa85a2a),
                juce::Colour (0xff2e2116), juce::Colour (0xff473322),
                juce::Colour (0xfffffaf0), juce::Colour (0xffc4b295),
                juce::Colour (0xff3b2d22), juce::Colour (0xff1c1510),
                juce::Colour (0xffd1c2a7), juce::Colour (0xfff7f1e6), juce::Colour (0xff2e2116),
                juce::Colour (0xfffff5d9), juce::Colour (0xffe6c78c),
                false
            };

        case 3: // AL-436
            return {
                "AL-436", "BRITISH VINTAGE VARI-MU  |  BY JOAQUIN BONILLA",
                juce::Colour (0xff3c4c43), juce::Colour (0xff26332c),
                juce::Colour (0xff314038), juce::Colour (0xff52665b),
                juce::Colour (0xff5c7065), juce::Colour (0xffd4a94e),
                juce::Colour (0xfff2ebd9), juce::Colour (0xffd9d4c3),
                juce::Colour (0xffb8c2ba), juce::Colour (0xff66736a),
                juce::Colour (0xff282e2a), juce::Colour (0xff121714),
                juce::Colour (0xff4c5e54), juce::Colour (0xff1f2923), juce::Colour (0xfff2ebd9),
                juce::Colour (0xfffdf2d2), juce::Colour (0xffd9b468),
                true
            };

        case 4: // STA-LVL
            return {
                "STA-LVL", "BROADCAST 6386 TUBE LEVELER  |  BY JOAQUIN BONILLA",
                juce::Colour (0xff333842), juce::Colour (0xff20242b),
                juce::Colour (0xff2a2f38), juce::Colour (0xff4a5261),
                juce::Colour (0xff555e6e), juce::Colour (0xffe08b36),
                juce::Colour (0xfff5efe6), juce::Colour (0xffd6dae2),
                juce::Colour (0xffc5cbd4), juce::Colour (0xff6a7280),
                juce::Colour (0xff242830), juce::Colour (0xff111317),
                juce::Colour (0xff454d5c), juce::Colour (0xff1b1f26), juce::Colour (0xfff5efe6),
                juce::Colour (0xffffefc8), juce::Colour (0xffe5b05c),
                true
            };

        default: // 0: FAIR-670
            return {
                "FAIR-670", "SIGNATURE VARI-MU MASTERING  |  BY JOAQUIN BONILLA",
                juce::Colour (0xfffafbfc), juce::Colour (0xffe8ecf2),
                juce::Colour (0xfff1f3f7), juce::Colour (0xffd4dae3),
                juce::Colour (0xffcbd2dc), juce::Colour (0xffb88c46),
                juce::Colour (0xff191d24), juce::Colour (0xff2a303b),
                juce::Colour (0xffffffff), juce::Colour (0xffbcc3ce),
                juce::Colour (0xff3b4049), juce::Colour (0xff1a1d23),
                juce::Colour (0xffd2d7e0), juce::Colour (0xffe9ecf1), juce::Colour (0xff1b2028),
                juce::Colour (0xfffffaf0), juce::Colour (0xffe8d7b7),
                false
            };
    }
}

// ============================================================================
// Main Plugin Editor (960 x 540)
// ============================================================================
VariMu670AudioProcessorEditor::VariMu670AudioProcessorEditor (VariMu670AudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&studioLnf);

    savedStateA = audioProcessor.apvts.copyState();
    savedStateB = audioProcessor.apvts.copyState();

    addAndMakeVisible (vuMeterL);
    addAndMakeVisible (vuMeterR);
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);

    // Top bar
    presetMenuBtn.setButtonText (audioProcessor.presetManager.getCurrentPresetName() + "  v");
    presetMenuBtn.onClick = [this] { openPresetMenu(); };
    addAndMakeVisible (presetMenuBtn);
    registerTooltip (presetMenuBtn, "PRESETS JOAQUIN BONILLA",
                     "Abre presets por categoria (Voces, Reverbs y FX, Pianos, Percusion, Mix Bus) y tus presets guardados.");

    prevPresetBtn.onClick = [this] { stepFactoryPreset (-1); };
    nextPresetBtn.onClick = [this] { stepFactoryPreset ( 1); };
    savePresetBtn.onClick = [this] { openSavePresetDialog(); };
    addAndMakeVisible (prevPresetBtn);
    addAndMakeVisible (nextPresetBtn);
    addAndMakeVisible (savePresetBtn);
    registerTooltip (savePresetBtn, "GUARDAR PRESET",
                     "Guarda tu configuracion actual en tu PC para cargarla en cualquier proyecto.");

    abToggleBtn.onClick = [this] { toggleABState(); };
    abCopyBtn.onClick   = [this] { copyABState(); };
    addAndMakeVisible (abToggleBtn);
    addAndMakeVisible (abCopyBtn);
    registerTooltip (abToggleBtn, "COMPARADOR A / B",
                     "Alterna al instante entre dos configuraciones (A y B) para comparar tus ajustes.");
    registerTooltip (abCopyBtn, "COPIAR A -> B",
                     "Copia tu ajuste actual a la otra ranura (A o B) para hacer cambios sin perder lo anterior.");

    tubeButton.onClick = [this]
    {
        if (auto* param = audioProcessor.apvts.getParameter ("tube_type"))
        {
            const int cur  = static_cast<int> (std::round (audioProcessor.apvts.getRawParameterValue ("tube_type")->load()));
            const int next = (cur + 1) % 3;
            param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (next)));
        }
    };
    addAndMakeVisible (tubeButton);
    registerTooltip (tubeButton, "SELECTOR DE VALVULA (TUBE SWAP)",
                     "6386: cremoso clasico. 6BC8: limpio de mastering con mas headroom. 6BA6: mas garra y armonicos.");

    osButton.onClick = [this]
    {
        if (auto* param = audioProcessor.apvts.getParameter ("oversampling"))
        {
            const int cur  = static_cast<int> (std::round (audioProcessor.apvts.getRawParameterValue ("oversampling")->load()));
            const int next = (cur + 1) % 4;
            param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (next)));
        }
    };
    addAndMakeVisible (osButton);
    registerTooltip (osButton, "OVERSAMPLING HQ (2X A 16X)",
                     "Calidad interna hasta 16x en 64-bit para eliminar aliasing. Mas alto = sonido mas analogo y mas CPU.");

    // 5 Circuit Emulation Buttons
    const char* modelLabels[5] = { "FAIR-670", "MAN-MU", "U-176", "AL-436", "STA-LVL" };
    const char* modelTips[5] = {
        "Inspirado en el clasico 670: balanceado, calido y con pegamento de estudio para voces, reverbs y mezcla.",
        "Inspirado en el Vari-Mu azul de mastering: super limpio, abierto y perfecto para bus y ducking de reverb.",
        "Inspirado en el clasico 176: ataque mas rapido y pegada rica en medios para voces, pianos y congas.",
        "Inspirado en el 436 britanico: hierro grueso, saturacion vintage y caracter denso para timbales y buses.",
        "Inspirado en el Sta-Level de broadcast: compresion super cremosa y gorda para voces, delays y bajo."
    };

    for (int i = 0; i < 5; ++i)
    {
        modelBtns[i].setButtonText (modelLabels[i]);
        modelBtns[i].setClickingTogglesState (false);
        modelBtns[i].onClick = [this, i]
        {
            if (auto* param = audioProcessor.apvts.getParameter ("model"))
                param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (i)));
        };
        addAndMakeVisible (modelBtns[i]);
        registerTooltip (modelBtns[i], juce::String ("EMULACION ") + modelLabels[i], modelTips[i]);
    }

    // 8 Hardware Mode Toggles + Bypass
    limitButton.setComponentID    ("limit");
    msButton.setComponentID       ("ms_mode");
    autoRelButton.setComponentID  ("auto_rel");
    extScButton.setComponentID    ("ext_sc");
    scListenButton.setComponentID ("sc_listen");
    autoGainButton.setComponentID ("auto_gain");
    clipperButton.setComponentID  ("clipper");
    analogButton.setComponentID   ("analog_on");
    bypassButton.setComponentID   ("bypass");

    juce::ToggleButton* allToggles[] = {
        &limitButton, &msButton, &autoRelButton, &extScButton, &scListenButton,
        &autoGainButton, &clipperButton, &analogButton, &bypassButton
    };
    for (auto* t : allToggles)
    {
        t->setClickingTogglesState (true);
        addAndMakeVisible (*t);
    }

    registerTooltip (limitButton, "COMPRESS / LIMIT",
                     "Cambia entre compresion suave musical (COMPRESS) o control firme de picos fuertes (LIMIT).");
    registerTooltip (msButton, "STEREO / MID-SIDE",
                     "STEREO comprime L y R juntos. MID/SIDE comprime el centro (voz/bajo) separado de los lados.");
    registerTooltip (autoRelButton, "DUAL REL / MANUAL",
                     "DUAL REL usa doble condensador: recupera rapido en golpes cortos y sostiene suave en notas largas.");
    registerTooltip (extScButton, "INT SC / EXT SC (SIDECHAIN REASON)",
                     "Activa la entrada trasera Sidechain de Reason para hacer ducking de reverbs, delays o bombos.");
    registerTooltip (scListenButton, "SC LISTEN (ESCUCHAR SIDECHAIN)",
                     "Te deja escuchar exactamente la senal que esta disparando la compresion (ideal para ajustar SC HPF).");
    registerTooltip (autoGainButton, "AUTO GAIN (COMPENSACION)",
                     "Compensa automaticamente el volumen perdido al comprimir para comparar el color sin enganos.");
    registerTooltip (clipperButton, "SOFT CLIPPER DE SALIDA",
                     "Recorta picos fugaces de forma analoga suave a -0.3 dB. Ideal para timbales y voces con mucha dinamica.");
    registerTooltip (analogButton, "ANALOG ON / DIGITAL",
                     "Activa deriva termica de valvulas, crosstalk entre canales y piso analogo ultra sutil.");
    registerTooltip (bypassButton, "ACTIVE / BYPASS",
                     "Prende o apaga el compresor sin clics para comparar facil el antes y despues de tu audio.");

    // 12 Knobs with Double-Click Reset + Latin-American Spanish Tooltips
    setupKnob (inputSlider,    inputLabel,    "INPUT",      " dB",   0.0,
               "INPUT (ENTRADA)",
               "Empuja la senal hacia las valvulas y transformadores. Doble clic para volver a 0 dB.");

    setupKnob (outputSlider,   outputLabel,   "OUTPUT",     " dB",   0.0,
               "OUTPUT (SALIDA)",
               "Ajusta el volumen final despues de comprimir. Doble clic para volver a 0 dB.");

    setupKnob (threshSlider,   threshLabel,   "THRESHOLD",  " dB", -14.0,
               "THRESHOLD (UMBRAL)",
               "Desde que nivel empieza a comprimir (o bajar la reverb en EXT SC). Mas negativo = mas compresion.");

    setupKnob (biasSlider,     biasLabel,     "DC BIAS",    " %",   45.0,
               "DC BIAS (RODILLA VALVULAR)",
               "Ajusta la polarizacion del tubo: bajo es mas suave y progresivo; alto agarra los picos mas firme.");

    setupKnob (scHpfSlider,    scHpfLabel,    "SC HPF",     " Hz",  80.0,
               "SC HPF (FILTRO SIDECHAIN)",
               "Filtra los graves del detector (interno o externo) para evitar bombeo por bombo o subgraves.");

    setupKnob (attackSlider,   attackLabel,   "ATTACK",     " ms",  15.0,
               "ATTACK (ATAQUE)",
               "Velocidad de reaccion. Rapido (3-6 ms) ideal para ducking de reverb y voces; lento para congas.");

    setupKnob (releaseSlider,  releaseLabel,  "RELEASE",    " ms", 250.0,
               "RELEASE (RECUPERACION)",
               "Cuanto tarda en volver a subir. En reverbs define que tan rapido aparece la cola al terminar la frase.");

    setupKnob (headroomSlider, headroomLabel, "HEADROOM",   " dB", -18.0,
               "HEADROOM (CALIBRACION)",
               "Calibra que tan caliente trabaja el circuito interno. Subirlo da mas color sin disparar el volumen.");

    setupKnob (warmthSlider,   warmthLabel,   "TUBE DRIVE", " %",   35.0,
               "TUBE DRIVE (SATURACION VALVULAR)",
               "Agrega calor y armonicos de las valvulas push-pull para darle cuerpo y presencia al audio.");

    setupKnob (ironSlider,     ironLabel,     "TRAFO IRON", " %",   45.0,
               "TRAFO IRON (HIERRO DE TRANSFORMADOR)",
               "Saturacion magnetica con histeresis en entrada y salida: suma peso en graves y textura analoga.");

    setupKnob (airSlider,      airLabel,      "TRAFO AIR",  " dB",   0.8,
               "TRAFO AIR (AIRE DE TRANSFORMADOR)",
               "Brillo sedoso en agudos altos del transformador de salida. Increible para reverbs, voces y timbal.");

    setupKnob (mixSlider,      mixLabel,      "MIX",        " %",  100.0,
               "MIX (MEZCLA PARALELA)",
               "Mezcla el audio original con el procesado en perfecta fase. Ideal para compresion paralela.");

    auto& apvts = audioProcessor.apvts;
    inputAtt    = std::make_unique<SliderAtt> (apvts, "input",    inputSlider);
    outputAtt   = std::make_unique<SliderAtt> (apvts, "output",   outputSlider);
    threshAtt   = std::make_unique<SliderAtt> (apvts, "thresh",   threshSlider);
    biasAtt     = std::make_unique<SliderAtt> (apvts, "bias",     biasSlider);
    scHpfAtt    = std::make_unique<SliderAtt> (apvts, "sc_hpf",   scHpfSlider);
    attackAtt   = std::make_unique<SliderAtt> (apvts, "attack",   attackSlider);
    releaseAtt  = std::make_unique<SliderAtt> (apvts, "release",  releaseSlider);
    headroomAtt = std::make_unique<SliderAtt> (apvts, "headroom", headroomSlider);
    warmthAtt   = std::make_unique<SliderAtt> (apvts, "warmth",   warmthSlider);
    ironAtt     = std::make_unique<SliderAtt> (apvts, "iron",     ironSlider);
    airAtt      = std::make_unique<SliderAtt> (apvts, "air",      airSlider);
    mixAtt      = std::make_unique<SliderAtt> (apvts, "mix",      mixSlider);

    limitAtt    = std::make_unique<ButtonAtt> (apvts, "limit",     limitButton);
    msAtt       = std::make_unique<ButtonAtt> (apvts, "ms_mode",   msButton);
    autoRelAtt  = std::make_unique<ButtonAtt> (apvts, "auto_rel",  autoRelButton);
    extScAtt    = std::make_unique<ButtonAtt> (apvts, "ext_sc",    extScButton);
    scListenAtt = std::make_unique<ButtonAtt> (apvts, "sc_listen", scListenButton);
    autoGainAtt = std::make_unique<ButtonAtt> (apvts, "auto_gain", autoGainButton);
    clipperAtt  = std::make_unique<ButtonAtt> (apvts, "clipper",   clipperButton);
    analogAtt   = std::make_unique<ButtonAtt> (apvts, "analog_on", analogButton);
    bypassAtt   = std::make_unique<ButtonAtt> (apvts, "bypass",    bypassButton);

    addAndMakeVisible (tooltipOverlay);

    applyCurrentTheme (static_cast<int> (std::round (apvts.getRawParameterValue ("model")->load())));
    updateOversamplingButtonLabel (static_cast<int> (std::round (apvts.getRawParameterValue ("oversampling")->load())));
    updateTubeButtonLabel (static_cast<int> (std::round (apvts.getRawParameterValue ("tube_type")->load())));

    setSize (960, 540);
    startTimerHz (30);
}

VariMu670AudioProcessorEditor::~VariMu670AudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VariMu670AudioProcessorEditor::toggleABState()
{
    if (! isSlotB)
    {
        savedStateA = audioProcessor.apvts.copyState();
        isSlotB = true;
        if (savedStateB.isValid())
            audioProcessor.apvts.replaceState (savedStateB.createCopy());
        abToggleBtn.setButtonText ("B");
        abCopyBtn.setButtonText ("B>A");
    }
    else
    {
        savedStateB = audioProcessor.apvts.copyState();
        isSlotB = false;
        if (savedStateA.isValid())
            audioProcessor.apvts.replaceState (savedStateA.createCopy());
        abToggleBtn.setButtonText ("A");
        abCopyBtn.setButtonText ("A>B");
    }
}

void VariMu670AudioProcessorEditor::copyABState()
{
    if (! isSlotB)
        savedStateB = audioProcessor.apvts.copyState();
    else
        savedStateA = audioProcessor.apvts.copyState();
}

void VariMu670AudioProcessorEditor::registerTooltip (juce::Component& comp,
                                                     const juce::String& title,
                                                     const juce::String& desc)
{
    tooltipMap[&comp] = { title, desc };
    comp.addMouseListener (this, true);
}

void VariMu670AudioProcessorEditor::mouseEnter (const juce::MouseEvent& event)
{
    juce::Component* c = event.originalComponent;
    while (c != nullptr && c != this)
    {
        auto it = tooltipMap.find (c);
        if (it != tooltipMap.end())
        {
            if (activeTooltipOwner != c)
            {
                activeTooltipOwner = c;
                auto boundsInEditor = getLocalArea (c, c->getLocalBounds());
                tooltipOverlay.showForComponent (it->second.title, it->second.body, boundsInEditor, currentTheme.accent);
            }
            return;
        }
        c = c->getParentComponent();
    }
}

void VariMu670AudioProcessorEditor::mouseExit (const juce::MouseEvent& event)
{
    if (activeTooltipOwner != nullptr)
    {
        auto posInOwner = event.getEventRelativeTo (activeTooltipOwner).getPosition();
        if (! activeTooltipOwner->getLocalBounds().contains (posInOwner))
        {
            activeTooltipOwner = nullptr;
            tooltipOverlay.hideImmediately();
        }
    }
}

void VariMu670AudioProcessorEditor::mouseDown (const juce::MouseEvent&)
{
    activeTooltipOwner = nullptr;
    tooltipOverlay.hideImmediately();
}

void VariMu670AudioProcessorEditor::updateOversamplingButtonLabel (int osIdx)
{
    displayedOsIndex = osIdx;
    const char* labels[4] = { "HQ: 2X", "HQ: 4X", "HQ: 8X", "HQ: 16X" };
    osButton.setButtonText (labels[std::clamp (osIdx, 0, 3)]);
}

void VariMu670AudioProcessorEditor::updateTubeButtonLabel (int tubeIdx)
{
    displayedTubeIndex = tubeIdx;
    const char* labels[3] = { "TUBO: 6386", "TUBO: 6BC8", "TUBO: 6BA6" };
    tubeButton.setButtonText (labels[std::clamp (tubeIdx, 0, 2)]);
}

void VariMu670AudioProcessorEditor::applyCurrentTheme (int modelIndex)
{
    displayedModelIndex = modelIndex;
    currentTheme = getThemeForModel (modelIndex);
    studioLnf.applyTheme (currentTheme);
    vuMeterL.setTheme (currentTheme);
    vuMeterR.setTheme (currentTheme);

    juce::Label* allLabels[] = {
        &inputLabel, &outputLabel, &threshLabel, &biasLabel, &scHpfLabel,
        &attackLabel, &releaseLabel, &headroomLabel, &warmthLabel, &ironLabel, &airLabel, &mixLabel
    };
    for (auto* lbl : allLabels)
        lbl->setColour (juce::Label::textColourId, currentTheme.labelText);

    juce::Slider* allSliders[] = {
        &inputSlider, &outputSlider, &threshSlider, &biasSlider, &scHpfSlider,
        &attackSlider, &releaseSlider, &headroomSlider, &warmthSlider, &ironSlider, &airSlider, &mixSlider
    };
    for (auto* s : allSliders)
    {
        s->setColour (juce::Slider::textBoxTextColourId,       currentTheme.textBoxText);
        s->setColour (juce::Slider::textBoxBackgroundColourId, currentTheme.textBoxBg);
        s->setColour (juce::Slider::textBoxOutlineColourId,    currentTheme.bayBorder);
    }

    for (int i = 0; i < 5; ++i)
    {
        modelBtns[i].setToggleState (i == modelIndex, juce::dontSendNotification);
        modelBtns[i].setColour (juce::TextButton::textColourOffId, currentTheme.labelText);
        modelBtns[i].setColour (juce::TextButton::textColourOnId,  juce::Colours::white);
    }

    presetMenuBtn.setColour (juce::TextButton::textColourOffId, currentTheme.titleText);
    prevPresetBtn.setColour (juce::TextButton::textColourOffId, currentTheme.titleText);
    nextPresetBtn.setColour (juce::TextButton::textColourOffId, currentTheme.titleText);
    savePresetBtn.setColour (juce::TextButton::textColourOffId, currentTheme.titleText);
    abToggleBtn.setColour   (juce::TextButton::textColourOffId, currentTheme.accent);
    abCopyBtn.setColour     (juce::TextButton::textColourOffId, currentTheme.titleText);
    tubeButton.setColour    (juce::TextButton::textColourOffId, currentTheme.titleText);
    osButton.setColour      (juce::TextButton::textColourOffId, currentTheme.accent);

    repaint();
}

void VariMu670AudioProcessorEditor::setupKnob (juce::Slider& slider, juce::Label& label,
                                               const juce::String& title, const juce::String& suffix,
                                               double defaultVal,
                                               const juce::String& tipTitle, const juce::String& tipDesc)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 17);
    slider.setTextValueSuffix (suffix);
    slider.setDoubleClickReturnValue (true, defaultVal);
    addAndMakeVisible (slider);
    registerTooltip (slider, tipTitle, tipDesc);

    label.setText (title, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::Font (10.0f, juce::Font::bold));
    addAndMakeVisible (label);
}

void VariMu670AudioProcessorEditor::openPresetMenu()
{
    tooltipOverlay.hideImmediately();
    juce::PopupMenu rootMenu;
    juce::PopupMenu jbMenu;

    const auto& presets = audioProcessor.presetManager.getFactoryPresets();
    const auto categories = audioProcessor.presetManager.getCategories();

    for (const auto& cat : categories)
    {
        juce::PopupMenu catMenu;
        for (int i = 0; i < static_cast<int> (presets.size()); ++i)
        {
            if (presets[static_cast<size_t> (i)].category == cat)
                catMenu.addItem (1000 + i, presets[static_cast<size_t> (i)].name);
        }
        jbMenu.addSubMenu (cat, catMenu);
    }

    rootMenu.addSubMenu ("Joaquin Bonilla", jbMenu);

    const auto userFiles = audioProcessor.presetManager.getUserPresetFiles();
    juce::PopupMenu userMenu;
    if (userFiles.isEmpty())
        userMenu.addItem (-1, "(Sin presets guardados)", false);
    else
        for (int i = 0; i < userFiles.size(); ++i)
            userMenu.addItem (2000 + i, userFiles[i].getFileNameWithoutExtension());

    rootMenu.addSubMenu ("Mis Presets", userMenu);

    rootMenu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetMenuBtn),
        [this, userFiles] (int result)
        {
            if (result >= 1000 && result < 2000)
            {
                currentFactoryIdx = result - 1000;
                audioProcessor.presetManager.applyFactoryPreset (currentFactoryIdx);
                presetMenuBtn.setButtonText (audioProcessor.presetManager.getCurrentPresetName() + "  v");
            }
            else if (result >= 2000)
            {
                const int idx = result - 2000;
                if (idx >= 0 && idx < userFiles.size())
                {
                    audioProcessor.presetManager.loadUserPreset (userFiles[idx]);
                    presetMenuBtn.setButtonText (audioProcessor.presetManager.getCurrentPresetName() + "  v");
                }
            }
        });
}

void VariMu670AudioProcessorEditor::stepFactoryPreset (int delta)
{
    const int count = static_cast<int> (audioProcessor.presetManager.getFactoryPresets().size());
    if (count == 0) return;

    currentFactoryIdx = (currentFactoryIdx + delta + count) % count;
    audioProcessor.presetManager.applyFactoryPreset (currentFactoryIdx);
    presetMenuBtn.setButtonText (audioProcessor.presetManager.getCurrentPresetName() + "  v");
}

void VariMu670AudioProcessorEditor::openSavePresetDialog()
{
    tooltipOverlay.hideImmediately();
    auto* aw = new juce::AlertWindow ("Guardar Preset",
                                      "Escribe un nombre para guardar tu configuracion:",
                                      juce::MessageBoxIconType::NoIcon);
    aw->addTextEditor ("presetName", "Mi VariMu", "Nombre:");
    aw->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    aw->enterModalState (true, juce::ModalCallbackFunction::create ([this, aw] (int result)
    {
        if (result == 1)
        {
            const auto name = aw->getTextEditorContents ("presetName");
            if (audioProcessor.presetManager.saveUserPreset (name))
                presetMenuBtn.setButtonText (audioProcessor.presetManager.getCurrentPresetName() + "  v");
        }
    }), true);
}

void VariMu670AudioProcessorEditor::drawScrew (juce::Graphics& g, float cx, float cy, float r) const
{
    juce::ColourGradient grad (currentTheme.knobCollarTop, cx - r * 0.45f, cy - r * 0.45f,
                               currentTheme.knobCollarBot, cx + r * 0.55f, cy + r * 0.55f, true);
    g.setGradientFill (grad);
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
    g.setColour (currentTheme.knobCollarBot.darker (0.3f));
    g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);
    g.drawLine (cx - r * 0.6f, cy - r * 0.35f, cx + r * 0.6f, cy + r * 0.35f, 1.4f);
}

void VariMu670AudioProcessorEditor::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();

    juce::ColourGradient bg (currentTheme.bgTop, 0.0f, 0.0f,
                             currentTheme.bgBot, 0.0f, area.getBottom(), false);
    g.setGradientFill (bg);
    g.fillAll();

    g.setColour ((currentTheme.isDarkFaceplate ? juce::Colours::white : juce::Colours::black).withAlpha (0.02f));
    for (int y = 0; y < getHeight(); y += 3)
        g.drawHorizontalLine (y, 0.0f, area.getWidth());

    // Top utility bar
    g.setColour (currentTheme.bayBg.withAlpha (0.90f));
    g.fillRect (0.0f, 0.0f, area.getWidth(), 44.0f);
    g.setColour (currentTheme.bayBorder);
    g.drawLine (0.0f, 44.0f, area.getWidth(), 44.0f, 1.0f);

    // Outer & inner studio frame
    auto frameArea = area.withTrimmedTop (44.0f).reduced (12.0f);
    g.setColour (currentTheme.frameOuter);
    g.drawRoundedRectangle (frameArea, 8.0f, 1.2f);
    g.setColour (currentTheme.accent.withAlpha (0.50f));
    g.drawRoundedRectangle (frameArea.reduced (3.0f), 6.0f, 1.0f);

    // Lower control bay
    auto lowerBay = juce::Rectangle<float> (22.0f, 342.0f, area.getWidth() - 44.0f, 170.0f);
    g.setColour (currentTheme.bayBg);
    g.fillRoundedRectangle (lowerBay, 8.0f);
    g.setColour (currentTheme.bayBorder);
    g.drawRoundedRectangle (lowerBay, 8.0f, 1.0f);

    // Corner screws
    drawScrew (g, 26.0f, 68.0f, 5.5f);
    drawScrew (g, area.getWidth() - 26.0f, 68.0f, 5.5f);
    drawScrew (g, 26.0f, area.getHeight() - 24.0f, 5.5f);
    drawScrew (g, area.getWidth() - 26.0f, area.getHeight() - 24.0f, 5.5f);

    // Brand Header
    g.setColour (currentTheme.titleText);
    g.setFont (juce::Font (21.0f, juce::Font::bold));
    g.drawText ("VARIMU", 0, 54, getWidth(), 24, juce::Justification::centred);

    g.setColour (currentTheme.accent);
    g.setFont (juce::Font (10.0f, juce::Font::bold));
    g.drawText (currentTheme.subtitle, 0, 77, getWidth(), 14, juce::Justification::centred);

    // Top bar brand
    g.setColour (currentTheme.labelText.withAlpha (0.88f));
    g.setFont (juce::Font (11.0f, juce::Font::bold));
    g.drawText ("JOAQUIN BONILLA AUDIO", 14, 0, 175, 44, juce::Justification::centredLeft);

    // Meter mini labels
    g.setColour (currentTheme.labelText.withAlpha (0.75f));
    g.setFont (juce::Font (9.0f, juce::Font::bold));
    g.drawText ("IN",  24, 270, 22, 12, juce::Justification::centred);
    g.drawText ("OUT", getWidth() - 46, 270, 22, 12, juce::Justification::centred);
}

void VariMu670AudioProcessorEditor::resized()
{
    tooltipOverlay.setBounds (getLocalBounds());

    // Top Bar (width 960)
    prevPresetBtn.setBounds (194, 9,  26, 26);
    presetMenuBtn.setBounds (224, 9, 240, 26);
    nextPresetBtn.setBounds (468, 9,  26, 26);
    savePresetBtn.setBounds (498, 9,  66, 26);
    abToggleBtn.setBounds   (574, 9,  42, 26);
    abCopyBtn.setBounds     (620, 9,  42, 26);
    tubeButton.setBounds    (672, 9,  86, 26);
    osButton.setBounds      (764, 9,  78, 26);
    bypassButton.setBounds  (852, 9,  92, 26);

    // Input & Output LED Meters
    inMeter.setBounds  (28, 114, 14, 152);
    outMeter.setBounds (getWidth() - 42, 114, 14, 152);

    // Large I/O Knobs
    inputLabel.setBounds  (56, 110, 132, 18);
    inputSlider.setBounds (56, 130, 132, 132);

    outputLabel.setBounds  (getWidth() - 188, 110, 132, 18);
    outputSlider.setBounds (getWidth() - 188, 130, 132, 132);

    // Dual Center VU Meters (L/MID & R/SIDE)
    vuMeterL.setBounds (214, 98, 258, 142);
    vuMeterR.setBounds (488, 98, 258, 142);

    // 5 Circuit Emulation Buttons
    const int mBarX = 224, mBarY = 252, mGap = 8, mW = 96, mH = 24;
    for (int i = 0; i < 5; ++i)
        modelBtns[i].setBounds (mBarX + i * (mW + mGap), mBarY, mW, mH);

    // 8 Hardware Mode Toggles in 1 clean symmetrical row
    juce::ToggleButton* rowToggles[8] = {
        &limitButton, &msButton, &autoRelButton, &extScButton,
        &scListenButton, &autoGainButton, &clipperButton, &analogButton
    };
    const int tStartX = 36, tY = 294, tW = 104, tGap = 8, tH = 24;
    for (int i = 0; i < 8; ++i)
        rowToggles[i]->setBounds (tStartX + i * (tW + tGap), tY, tW, tH);

    // Lower Control Bay: 10 Precision Knobs
    juce::Slider* bottomSliders[] = {
        &threshSlider, &biasSlider, &scHpfSlider, &attackSlider, &releaseSlider,
        &headroomSlider, &warmthSlider, &ironSlider, &airSlider, &mixSlider
    };
    juce::Label* bottomLabels[] = {
        &threshLabel, &biasLabel, &scHpfLabel, &attackLabel, &releaseLabel,
        &headroomLabel, &warmthLabel, &ironLabel, &airLabel, &mixLabel
    };

    const int marginX = 28;
    const int totalW  = getWidth() - marginX * 2;
    const int colW    = totalW / 10;

    for (int i = 0; i < 10; ++i)
    {
        const int x = marginX + i * colW;
        bottomLabels[i]->setBounds  (x, 354, colW, 18);
        bottomSliders[i]->setBounds (x + 1, 374, colW - 2, 118);
    }
}

void VariMu670AudioProcessorEditor::timerCallback()
{
    const int modelNow = static_cast<int> (std::round (audioProcessor.apvts.getRawParameterValue ("model")->load()));
    if (modelNow != displayedModelIndex)
        applyCurrentTheme (modelNow);

    const int osNow = static_cast<int> (std::round (audioProcessor.apvts.getRawParameterValue ("oversampling")->load()));
    if (osNow != displayedOsIndex)
        updateOversamplingButtonLabel (osNow);

    const int tubeNow = static_cast<int> (std::round (audioProcessor.apvts.getRawParameterValue ("tube_type")->load()));
    if (tubeNow != displayedTubeIndex)
        updateTubeButtonLabel (tubeNow);

    const bool msNow = audioProcessor.apvts.getRawParameterValue ("ms_mode")->load() > 0.5f;
    vuMeterL.setChannelLabel (msNow ? "MID  GAIN REDUCTION"  : "L  GAIN REDUCTION");
    vuMeterR.setChannelLabel (msNow ? "SIDE  GAIN REDUCTION" : "R  GAIN REDUCTION");

    const bool bypassed = audioProcessor.isBypassedNow();
    vuMeterL.setState (audioProcessor.getGainReductionLeftDb(),  bypassed);
    vuMeterR.setState (audioProcessor.getGainReductionRightDb(), bypassed);

    inMeter.setLevelDb  (audioProcessor.getInputLevelDb());
    outMeter.setLevelDb (audioProcessor.getOutputLevelDb());
    tooltipOverlay.tickFade();
}
