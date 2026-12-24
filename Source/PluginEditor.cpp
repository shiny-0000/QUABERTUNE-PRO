#include "PluginEditor.h"

namespace
{
    const juce::Colour neon (0xff6dff6a), neonLight (0xffc4ffc0), text (0xffdfe3df), dim (0xff8a918a);
    constexpr float pi = juce::MathConstants<float>::pi;

    juce::Font font (float height, bool bold = true)
    {
        return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
    }

    void label (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, float size, juce::Colour c,
                juce::Justification j = juce::Justification::centred)
    {
        g.setColour (c);
        g.setFont (font (size));
        g.drawText (s, r, j, false);
    }

    void glowStroke (juce::Graphics& g, const juce::Path& p, float width, float strength)
    {
        for (int i = 3; i > 0; --i)
        {
            g.setColour (neon.withAlpha (0.07f * strength));
            g.strokePath (p, juce::PathStrokeType (width + (float) i * 7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        g.setColour (neon.interpolatedWith (neonLight, 0.5f).withAlpha (strength));
        g.strokePath (p, juce::PathStrokeType (width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void plate (juce::Graphics& g, juce::Rectangle<float> r, float corner)
    {
        g.setGradientFill ({ juce::Colour (0xff1b1e1c), r.getX(), r.getY(), juce::Colour (0xff070807), r.getX(), r.getBottom(), false });
        g.fillRoundedRectangle (r, corner);
        g.setColour (juce::Colour (0xff343a35));
        g.drawRoundedRectangle (r, corner, 1.5f);
    }
}

QuebertuneLookAndFeel::QuebertuneLookAndFeel()
{
    setColour (juce::ComboBox::textColourId, juce::Colours::white);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0d0f0d));
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff1d4a1e));
    setColour (juce::PopupMenu::highlightedTextColourId, neonLight);
}

void QuebertuneLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (1.5f);
    plate (g, r, 14.0f);
    if (box.isMouseOver (true) || box.hasKeyboardFocus (true))
    {
        g.setColour (neon.withAlpha (0.6f));
        g.drawRoundedRectangle (r, 14.0f, 1.5f);
    }
    juce::Path arrow;
    const float x = (float) w - 40.0f, y = (float) h * 0.5f;
    arrow.startNewSubPath (x - 11, y - 5);
    arrow.lineTo (x, y + 6);
    arrow.lineTo (x + 11, y - 5);
    g.setColour (text);
    g.strokePath (arrow, juce::PathStrokeType (3.0f));
}

juce::Font QuebertuneLookAndFeel::getComboBoxFont (juce::ComboBox&) { return font (30.0f); }

void QuebertuneLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& l)
{
    l.setBounds (12, 1, box.getWidth() - 70, box.getHeight() - 2);
    l.setFont (getComboBoxFont (box));
    l.setMinimumHorizontalScale (0.7f);
}

Knob::Knob (const juce::String& t, const juce::String& u)
    : juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox), title (t), unit (u)
{
    setTitle (t);
    setWantsKeyboardFocus (true);
}

void Knob::animate()
{
    const float target = (float) valueToProportionOfLength (getValue());
    const float targetGlow = isMouseOverOrDragging() || hasKeyboardFocus (false) ? 1.0f : 0.0f;
    if (std::abs (target - shown) < 0.001f && std::abs (targetGlow - glow) < 0.01f) return;
    shown += (target - shown) * 0.35f;
    glow += (targetGlow - glow) * 0.2f;
    repaint();
}

void Knob::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight();
    const bool big = w > 250.0f;
    const float titleH = big ? 46.0f : 30.0f, valueH = big ? 62.0f : 44.0f;
    const auto c = juce::Point<float> (w * 0.5f, titleH + (h - titleH - valueH) * 0.5f);
    const float radius = (h - titleH - valueH) * 0.5f - 6.0f;
    const float start = -0.75f * pi, end = 0.75f * pi, angle = start + shown * (end - start);

    label (g, title, { 0, 0, w, titleH - 8 }, big ? 27.0f : 22.0f, text);

    g.setColour (neon.withAlpha (0.25f + 0.2f * glow));
    for (int i = 0; i <= 40; ++i)
    {
        const float a = start + (end - start) * (float) i / 40.0f;
        g.drawLine ({ c.getPointOnCircumference (radius - 2, a), c.getPointOnCircumference (radius + 5, a) }, 1.5f);
    }

    const float arcR = radius * 0.82f;
    juce::Path track, arc;
    track.addCentredArc (c.x, c.y, arcR, arcR, 0, start, end, true);
    g.setColour (juce::Colour (0xff162018));
    g.strokePath (track, juce::PathStrokeType (big ? 14.0f : 7.0f));
    if (shown > 0.002f)
    {
        arc.addCentredArc (c.x, c.y, arcR, arcR, 0, start, angle, true);
        glowStroke (g, arc, big ? 13.0f : 7.0f, 0.9f + 0.1f * glow);
    }

    const float cap = radius * 0.69f;
    const auto body = juce::Rectangle<float> (cap * 2, cap * 2).withCentre (c);
    g.setGradientFill ({ juce::Colour (0xff383d39), c.x - cap * 0.6f, c.y - cap, juce::Colour (0xff030403), c.x + cap * 0.4f, c.y + cap, false });
    g.fillEllipse (body);
    g.setGradientFill ({ juce::Colours::white.withAlpha (0.55f), c.x + cap, c.y - cap, neon.withAlpha (0.25f), c.x - cap * 0.3f, c.y + cap, false });
    g.drawEllipse (body.reduced (2), 3.0f);
    g.setColour (juce::Colours::white);
    g.drawLine ({ c.getPointOnCircumference (cap * 0.62f, angle), c.getPointOnCircumference (cap * 0.92f, angle) }, big ? 8.0f : 4.0f);

    const auto pill = juce::Rectangle<float> (big ? 148.0f : 116.0f, big ? 56.0f : 40.0f).withCentre ({ w * 0.5f, h - valueH * 0.5f });
    plate (g, pill, pill.getHeight() * 0.4f);
    label (g, juce::String ((int) std::lround (getValue())) + " " + unit, pill, big ? 31.0f : 23.0f, juce::Colours::white);
}

Keyboard::Keyboard (QuebertuneAudioProcessor& p) : processor (p)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

bool Keyboard::isBlack (int midi)
{
    const int n = midi % 12;
    return n == 1 || n == 3 || n == 6 || n == 8 || n == 10;
}

juce::Rectangle<float> Keyboard::keyBounds (int midi) const
{
    int whites = 0, total = 0;
    for (int n = low; n <= high; ++n)
    {
        if (isBlack (n)) continue;
        ++total;
        if (n < midi) ++whites;
    }
    const float w = (float) getWidth() / (float) total;
    if (isBlack (midi))
        return { (float) whites * w - w * 0.32f, 0.0f, w * 0.64f, (float) getHeight() * 0.62f };
    return { (float) whites * w, 0.0f, w - 2.0f, (float) getHeight() };
}

void Keyboard::mouseDown (const juce::MouseEvent& e)
{
    for (bool black : { true, false }) // black keys sit on top
        for (int n = low; n <= high; ++n)
            if (isBlack (n) == black && keyBounds (n).contains (e.position))
            {
                if (auto* param = processor.apvts.getParameter ("toggle" + juce::String (n % 12)))
                {
                    param->beginChangeGesture();
                    param->setValueNotifyingHost (param->getValue() > 0.5f ? 0.0f : 1.0f);
                    param->endChangeGesture();
                }
                return;
            }
}

void Keyboard::animate()
{
    const int mask = processor.activeNoteMask();
    const float midi = processor.detectedMidi.load();
    const int detected = midi < 0 ? -1 : (int) std::lround (midi), target = processor.targetNote.load();
    bool changed = false;

    for (int n = low; n <= high; ++n)
    {
        auto ease = [&changed] (float& v, float to, float speed)
        {
            if (std::abs (to - v) < 0.005f) return;
            v += (to - v) * speed;
            changed = true;
        };
        ease (enabled[(size_t) (n - low)], (mask >> (n % 12)) & 1 ? 1.0f : 0.0f, 0.2f);
        const float to = n == target && detected >= 0 ? 1.0f : (n == detected ? 0.55f : 0.0f);
        ease (lit[(size_t) (n - low)], to, to > lit[(size_t) (n - low)] ? 0.45f : 0.15f);
    }
    if (changed) repaint();
}

void Keyboard::paint (juce::Graphics& g)
{
    for (bool black : { false, true })
        for (int n = low; n <= high; ++n)
        {
            if (isBlack (n) != black) continue;
            const auto r = keyBounds (n);
            const float on = enabled[(size_t) (n - low)], glow = lit[(size_t) (n - low)];
            const auto top = black ? juce::Colour (0xff050605) : juce::Colour (0xff6f736f).interpolatedWith (juce::Colour (0xffb9beb9), on);
            const auto bottom = black ? juce::Colour (0xff1b1e1b) : juce::Colour (0xff8d928d).interpolatedWith (juce::Colour (0xffeef1ee), on);

            g.setGradientFill ({ top.interpolatedWith (neon, glow * 0.8f), 0, r.getY(),
                                 bottom.interpolatedWith (black ? neon : neonLight, glow), 0, r.getBottom(), false });
            g.fillRoundedRectangle (r, 6.0f);

            if (on > 0.01f) // green marker on every selected note
            {
                g.setColour ((black ? neon : juce::Colour (0xff1fae2c)).withAlpha (on));
                g.fillRoundedRectangle (r.reduced (black ? 7.0f : 14.0f, 0).withY (r.getBottom() - 12).withHeight (5), 2.5f);
            }
            if (! black && n % 12 == 0)
                label (g, "C" + juce::String (n / 12 - 1), r.withTrimmedTop (r.getHeight() - 46).withTrimmedBottom (14),
                       23.0f, juce::Colour (0xff101210));
        }
}

Canvas::Canvas (QuebertuneAudioProcessor& p) : processor (p), keyboard (p)
{
    auto& state = p.apvts;
    setOpaque (true);
    for (auto* c : std::initializer_list<juce::Component*> { &retune, &amount, &humanize, &formant, &keyBox, &scaleBox, &latencyButton, &keyboard })
        addAndMakeVisible (c);

    retuneLink   = std::make_unique<SliderAttachment> (state, "retune", retune);
    amountLink   = std::make_unique<SliderAttachment> (state, "amount", amount);
    humanizeLink = std::make_unique<SliderAttachment> (state, "humanize", humanize);
    formantLink  = std::make_unique<SliderAttachment> (state, "formant", formant);

    for (int i = 0; i < 12; ++i) keyBox.addItem (ScaleMapper::noteNames[i], i + 1);
    int id = 1;
    for (auto* name : ScaleMapper::scaleNames) scaleBox.addItem (name, id++);
    keyBox.setTitle ("Key");
    scaleBox.setTitle ("Scale");

    // ParameterAttachment keeps host/preset changes apart from user choices:
    // only a user choice clears the custom keyboard toggles.
    auto clearToggles = [this]
    {
        for (int i = 0; i < 12; ++i)
            if (auto* t = processor.apvts.getParameter ("toggle" + juce::String (i)))
                if (t->getValue() > 0.5f)
                {
                    t->beginChangeGesture();
                    t->setValueNotifyingHost (0.0f);
                    t->endChangeGesture();
                }
    };
    auto link = [this, &state, clearToggles] (juce::ComboBox& box, const char* paramId)
    {
        auto a = std::make_unique<juce::ParameterAttachment> (*state.getParameter (paramId), [this, &box] (float v)
        {
            box.setSelectedItemIndex ((int) v, juce::dontSendNotification);
            flash = 1.0f;
        });
        auto* raw = a.get();
        box.onChange = [this, &box, raw, clearToggles]
        {
            clearToggles();
            flash = 1.0f;
            raw->setValueAsCompleteGesture ((float) box.getSelectedItemIndex());
        };
        a->sendInitialUpdate();
        return a;
    };
    keyLink = link (keyBox, "key");
    scaleLink = link (scaleBox, "scale");

    latencyLink = std::make_unique<juce::ParameterAttachment> (*state.getParameter ("lowLatency"),
                                                               [this] (float v) { lowRequested = v > 0.5f; });
    latencyLink->sendInitialUpdate();
    latencyButton.setTitle ("Low Latency");
    latencyButton.setAlpha (0.0f); // hit area only; the indicator is painted below
    latencyButton.onClick = [this] { latencyLink->setValueAsCompleteGesture (lowRequested ? 0.0f : 1.0f); };
}

void Canvas::resized()
{
    keyBox.setBounds (76, 325, 245, 76);
    scaleBox.setBounds (72, 498, 250, 76);
    retune.setBounds (426, 222, 300, 385);
    amount.setBounds (814, 222, 300, 385);
    humanize.setBounds (1260, 212, 170, 215);
    formant.setBounds (1260, 440, 170, 215);
    latencyButton.setBounds (1150, 84, 320, 60);
    keyboard.setBounds (34, 740, 1468, 194);

    background = juce::Image (juce::Image::ARGB, 1536, 976, true);
    juce::Graphics g (background);
    paintBackground (g);
}

void Canvas::paintBackground (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);
    const juce::Rectangle<float> shell (12, 2, 1512, 962);
    g.setGradientFill ({ juce::Colour (0xff141715), 0, 0, juce::Colour (0xff030403), 500, 700, false });
    g.fillRoundedRectangle (shell, 22);
    g.setColour (juce::Colour (0xff2d322e));
    g.drawRoundedRectangle (shell, 22, 2);

    juce::Path sheen; // brushed-metal highlights
    sheen.addQuadrilateral (60, 4, 430, 4, 180, 170, 14, 170);
    sheen.addQuadrilateral (820, 4, 1000, 4, 720, 172, 600, 172);
    sheen.addQuadrilateral (1420, 190, 1522, 190, 1300, 640, 1200, 640);
    g.setColour (juce::Colours::white.withAlpha (0.025f));
    g.fillPath (sheen);

    juce::ColourGradient line (neon.withAlpha (0.05f), 14, 172, neon.withAlpha (0.1f), 1522, 172, false);
    line.addColour (0.56, neon.withAlpha (0.9f));
    g.setGradientFill (line);
    g.fillRect (14, 172, 1508, 2);

    g.setColour (juce::Colour (0xff2a332b));
    for (int x : { 378, 1162 }) g.fillRect (x, 218, 2, 420);

    // Logo
    juce::Path ring;
    ring.addCentredArc (103, 112, 34, 28, 0.15f, 0, 2 * pi, true);
    g.setColour (juce::Colour (0xffc9cec9));
    g.strokePath (ring, juce::PathStrokeType (13));
    g.setColour (neon);
    g.drawLine (100, 115, 140, 150, 15);
    g.setColour (juce::Colour (0xfff1f3f1));
    g.setFont (font (50).italicised().withExtraKerningFactor (0.02f));
    g.drawText ("QUEBERTUNE", 182, 80, 350, 68, juce::Justification::centredLeft);
    g.setColour (neon);
    g.drawRoundedRectangle (545, 92, 94, 43, 12, 2.5f);
    g.setFont (font (31).italicised());
    g.drawText ("PRO", 545, 92, 94, 43, juce::Justification::centred);

    plate (g, { 60, 272, 275, 135 }, 24);
    label (g, "KEY", { 86, 286, 100, 30 }, 23, text, juce::Justification::centredLeft);
    label (g, "SCALE", { 80, 460, 120, 30 }, 23, text, juce::Justification::centredLeft);

    juce::Path bed; // raised tab behind the pitch meter
    bed.startNewSubPath (16, 718);
    bed.lineTo (345, 718);
    bed.cubicTo (385, 718, 385, 662, 440, 662);
    bed.lineTo (1100, 662);
    bed.cubicTo (1155, 662, 1155, 718, 1195, 718);
    bed.lineTo (1520, 718);
    bed.lineTo (1520, 950);
    bed.lineTo (16, 950);
    bed.closeSubPath();
    g.setColour (juce::Colour (0xff060706));
    g.fillPath (bed);
    g.setColour (neon.withAlpha (0.35f));
    g.strokePath (bed, juce::PathStrokeType (2));
}

void Canvas::animate()
{
    phase += 0.025f;
    latencyGlow += ((processor.activeLowLatency.load() ? 1.0f : 0.0f) - latencyGlow) * 0.15f;
    flash *= 0.9f;

    const float midi = processor.detectedMidi.load();
    if (midi >= 0)
    {
        note = (int) std::lround (midi);
        meterPosition += (0.5f + (midi - (float) note) - meterPosition) * 0.25f;
    }
    meterLevel += ((midi >= 0 ? 1.0f : 0.0f) - meterLevel) * 0.2f;

    retune.animate(); amount.animate(); humanize.animate(); formant.animate();
    keyboard.animate();

    // Repaint only the areas that move.
    repaint (14, 172, 364, 100);   // left light
    repaint (14, 580, 1508, 138);  // waves and pitch meter
    repaint (1150, 70, 320, 90);   // latency badge
    repaint (60, 272, 280, 310);   // key / scale transition
}

void Canvas::paint (juce::Graphics& g)
{
    g.drawImageAt (background, 0, 0);

    // Drifting light ribbons, kept outside the raised meter tab.
    {
        juce::Graphics::ScopedSaveState save (g);
        g.excludeClipRegion ({ 370, 662, 800, 56 });
        for (int i = 0; i < 3; ++i)
        {
            const float o = phase + (float) i * 1.9f;
            juce::Path wave;
            wave.startNewSubPath (14, 640 + 18 * std::sin (o));
            wave.cubicTo (260, 590 + 30 * std::sin (o * 0.8f), 310, 715 + 20 * std::cos (o), 620, 655 + (float) i * 7);
            wave.cubicTo (900, 612 + 20 * std::sin (o * 0.6f), 1250, 735, 1522, 650 + 30 * std::cos (o * 0.7f));
            glowStroke (g, wave, 1.5f, i == 0 ? 0.65f : 0.25f);
        }
    }

    // Twinkling star
    juce::Path star;
    star.addStar ({ 108, 242 }, 4, 3.0f, 22.0f + 4.0f * std::sin (phase * 3));
    g.setColour (neon.withAlpha (0.55f + 0.3f * std::sin (phase * 2)));
    g.fillPath (star);

    // Flash around the selectors when Key or Scale changes
    if (flash > 0.02f)
    {
        g.setColour (neon.withAlpha (flash * 0.7f));
        g.drawRoundedRectangle (73, 322, 251, 82, 16, 2.5f);
        g.drawRoundedRectangle (69, 495, 256, 82, 16, 2.5f);
    }

    // Low latency badge: shows the mode the audio engine is actually running.
    const juce::Rectangle<float> badge (1154, 88, 312, 52);
    plate (g, badge, 18);
    g.setColour (neon.withAlpha (0.2f + 0.6f * latencyGlow));
    g.drawRoundedRectangle (badge, 18, 2);
    g.setColour (dim.interpolatedWith (neon, latencyGlow));
    g.fillEllipse (1176, 104, 20, 20);
    const bool active = processor.activeLowLatency.load();
    label (g, lowRequested != active ? "SWITCHING" : (active ? "LOW LATENCY" : "STANDARD"),
           { 1210, 88, 170, 52 }, 23, text, juce::Justification::centredLeft);
    label (g, juce::String ((int) std::lround (processor.activeLatencyMs.load())) + " ms",
           { 1380, 88, 70, 52 }, 20, dim, juce::Justification::centredRight);

    // Note readout and pitch meter: the bump sits left when flat, right when sharp.
    label (g, "NOTE:", { 444, 676, 90, 40 }, 24, dim, juce::Justification::centredLeft);
    label (g, note < 0 || meterLevel < 0.05f ? juce::String ("--")
                                             : juce::String (ScaleMapper::noteNames[note % 12]) + juce::String (note / 12 - 1),
           { 540, 676, 90, 40 }, 34, neon, juce::Justification::centredLeft);

    constexpr int bars = 29;
    for (int i = 0; i < bars; ++i)
    {
        const float d = ((float) i / (bars - 1) - meterPosition) * 7.0f;
        const float e = std::exp (-d * d) * meterLevel;
        const float h = 6 + e * (30 + 4 * std::sin (phase * 12 + (float) i));
        g.setColour (juce::Colour (0xff263028).interpolatedWith (neonLight, e));
        g.fillRoundedRectangle (640 + (float) i * 16.0f, 696 - h * 0.5f, 8, h, 3);
    }
    g.setColour (dim);
    g.fillRect (867, 714, 2, 6); // in-tune mark
}

QuebertuneAudioProcessorEditor::QuebertuneAudioProcessorEditor (QuebertuneAudioProcessor& p)
    : AudioProcessorEditor (&p), canvas (p)
{
    setLookAndFeel (&lookAndFeel);
    addAndMakeVisible (canvas);
    canvas.setBounds (0, 0, 1536, 976);
    setResizable (true, true);
    setResizeLimits (768, 488, 1536, 976);
    getConstrainer()->setFixedAspectRatio (1536.0 / 976.0);
    setSize (960, 610);
    startTimerHz (30);
}

QuebertuneAudioProcessorEditor::~QuebertuneAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void QuebertuneAudioProcessorEditor::resized()
{
    canvas.setTransform (juce::AffineTransform::scale ((float) getWidth() / 1536.0f));
}
