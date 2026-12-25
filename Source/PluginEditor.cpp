#include "PluginEditor.h"

namespace
{
const juce::Colour bg (0xff1b1714), panel (0xff26201b), line (0xff3a3029), text (0xffeadfce), dim (0xff9c8c78),
    amber (0xfff0a040), pink (0xffe8708a), teal (0xff63c5b8);
juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
}

// ---------------------------------------------------------------------------
MiauLookAndFeel::MiauLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, bg);
    setColour (juce::Label::textColourId, text);
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::backgroundColourId, panel.brighter (0.1f));
    setColour (juce::ComboBox::backgroundColourId, panel.brighter (0.08f));
    setColour (juce::ComboBox::outlineColourId, line);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::arrowColourId, amber);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, amber.withAlpha (0.35f));
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::TextButton::buttonColourId, panel.brighter (0.1f));
    setColour (juce::TextButton::buttonOnColourId, amber);
    setColour (juce::TextButton::textColourOffId, dim);
    setColour (juce::TextButton::textColourOnId, bg);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff302822));
    setColour (juce::TooltipWindow::textColourId, text);
    setColour (juce::TooltipWindow::outlineColourId, amber.withAlpha (0.5f));
}

void MiauLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1,
                                        juce::Slider& s)
{
    const auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4);
    const float rad = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f;
    const auto c = r.getCentre();
    const float ang = a0 + pos * (a1 - a0);
    juce::Path track, val;
    track.addCentredArc (c.x, c.y, rad - 2, rad - 2, 0, a0, a1, true);
    g.setColour (line.brighter (0.2f));
    g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    // kaksisuuntaiset säätimet (min < 0 < max) piirtyvät keskeltä
    const bool bipolar = s.getMinimum() < 0 && s.getMaximum() > 0;
    const float from = bipolar ? (float) (a0 + (a1 - a0) * s.valueToProportionOfLength (0.0)) : a0;
    val.addCentredArc (c.x, c.y, rad - 2, rad - 2, 0, juce::jmin (from, ang), juce::jmax (from, ang), true);
    g.setColour (s.isEnabled() ? amber : dim);
    g.strokePath (val, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (panel.brighter (0.15f));
    g.fillEllipse (c.x - rad * 0.62f, c.y - rad * 0.62f, rad * 1.24f, rad * 1.24f);
    juce::Path tick;
    tick.addRoundedRectangle (-1.5f, -rad * 0.6f, 3.0f, rad * 0.35f, 1.5f);
    g.setColour (text);
    g.fillPath (tick, juce::AffineTransform::rotation (ang).translated (c.x, c.y));
}

void MiauLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (2);
    const bool on = b.getToggleState();
    g.setColour (on ? amber : panel.brighter (highlighted ? 0.2f : 0.1f));
    g.fillRoundedRectangle (r, 5);
    g.setColour (on ? bg : text);
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText (b.getButtonText(), r, juce::Justification::centred);
}

// ---------------------------------------------------------------------------
Knob::Knob (juce::AudioProcessorValueTreeState& s, const char* pid, const juce::String& caption, const juce::String& tip)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxTextColourId, text);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 14);
    slider.setTooltip (tip);
    label.setText (caption, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::FontOptions (12.0f));
    label.setColour (juce::Label::textColourId, dim);
    label.setTooltip (tip);
    addAndMakeVisible (slider);
    addAndMakeVisible (label);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, pid, slider);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (15));
    slider.setBounds (r);
}

Choice::Choice (juce::AudioProcessorValueTreeState& s, const char* pid, const juce::String& caption,
                const juce::String& tip, int width)
    : preferredWidth (width)
{
    if (auto* prm = dynamic_cast<juce::AudioParameterChoice*> (s.getParameter (pid)))
        box.addItemList (prm->choices, 1);
    box.setTooltip (tip);
    label.setText (caption, juce::dontSendNotification);
    label.setFont (juce::FontOptions (12.0f));
    label.setColour (juce::Label::textColourId, dim);
    label.setTooltip (tip);
    addAndMakeVisible (box);
    addAndMakeVisible (label);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, pid, box);
}

void Choice::resized()
{
    auto r = getLocalBounds().reduced (2, 0);
    label.setBounds (r.removeFromTop (15));
    box.setBounds (r.removeFromTop (26).withTrimmedTop (2));
}

Toggle::Toggle (juce::AudioProcessorValueTreeState& s, const char* pid, const juce::String& caption,
                const juce::String& tip)
{
    button.setButtonText (caption);
    button.setTooltip (tip);
    addAndMakeVisible (button);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, pid, button);
}

void Toggle::resized() { button.setBounds (getLocalBounds().withSizeKeepingCentre (getWidth() - 4, 28).withY (17)); }

// ---------------------------------------------------------------------------
void Section::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (panel);
    g.fillRoundedRectangle (r, 8);
    g.setColour (amber);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText (title, r.reduced (10, 4).removeFromTop (14), juce::Justification::left);
}

void Section::resized()
{
    const int rowH = 80, top = 22, pad = 8;
    int x = pad, y = top;
    for (auto& it : items)
    {
        if (x + it.width > getWidth() - pad && x > pad) { x = pad; y += rowH; }
        it.c->setBounds (x, y, it.width, rowH - 4);
        x += it.width;
    }
}

// ---------------------------------------------------------------------------
void TrajectoryView::mouseDown (const juce::MouseEvent& event)
{
    if (proc.apvts.getRawParameterValue (mi::id::morphOn)->load() > .5f) return;
    if (proc.apvts.getRawParameterValue (mi::id::freeze)->load() <= 0)
    {
        auto* lock = proc.apvts.getParameter (mi::id::freeze);
        lock->beginChangeGesture();
        lock->setValueNotifyingHost (1);
        lock->endChangeGesture();
    }
    dragging = true;
    proc.apvts.getParameter (mi::id::vowel)->beginChangeGesture();
    mouseDrag (event);
}

void TrajectoryView::mouseDrag (const juce::MouseEvent& event)
{
    if (! dragging) return;
    const float t = (event.position.x - 12) / (float) std::max (1, getWidth() - 24);
    proc.apvts.getParameter (mi::id::vowel)->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, t));
    repaint();
}

void TrajectoryView::mouseUp (const juce::MouseEvent&)
{
    if (dragging) proc.apvts.getParameter (mi::id::vowel)->endChangeGesture();
    dragging = false;
}

void TrajectoryView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (panel);
    g.fillRoundedRectangle (r, 8);
    auto plot = r.reduced (12, 10).withTrimmedTop (14);
    // soiva ääni näyttää oman varianttinsa, muuten tyypillisin
    const float phNow = tele.playhead.load();
    const bool responding = phNow >= 0 && tele.second.load();
    const auto e = proc.preview (phrases, responding);
    const int type = phNow >= 0 && ! e.typeMorph ? tele.type.load() : e.type;
    const int variant = phNow >= 0 ? tele.variant.load() : 0;
    const auto* chosen = e.written ? e.written : &miau::vocFor (type, variant);
    if (e.typeMorph)
    {
        const miau::Vocalization* sources[3];
        for (int k = 0; k < 3; ++k)
            sources[k] = e.mWritten[k] ? e.mWritten[k] : &miau::vocFor (e.mType[k], 0);
        miau::buildBlend (blend, sources, e.mW);
        chosen = &blend.voc;
        for (int k = 0; k < 3; ++k) if (e.mW[k] >= 1) chosen = sources[k];
    }
    const auto& vc = *chosen;
    const auto& td = miau::types()[(size_t) type];
    const auto& cat = responding ? e.partner : e.cat;
    const float trace = e.imprint.valid() ? e.trace : 0;
    const float contour = e.contour * cat.arc * (1 + .38f * (responding ? -.8f : 1) * e.mood);
    const int hold = e.holdMode;
    const float hp = e.holdPos;
    const float hlen = e.holdLen;

    g.setColour (amber);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    juce::String title = u8 ("LIIKERATA – ") + u8 (td.name);
    if (e.typeMorph) title = u8 ("MORPH · esikatselu");
    else if (e.written)
        title = u8 ("LIIKERATA – kirjoitettu (sävelkaari: ") + u8 (td.name) + ")";
    else if (td.real)
        title += "  (oikea kissa " + juce::String (variant + 1) + "/" + juce::String (miau::variantCount (type)) + ")";
    if (responding) title = u8 ("KAVERI · ") + u8 (td.name);
    g.drawText (title, r.reduced (10, 4).removeFromTop (14).withTrimmedRight (140),
                juce::Justification::left);
    g.setColour (dim);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText (u8 ("sävel  ·  F1/F2  ·  voimakkuus"), r.reduced (10, 4).removeFromTop (14), juce::Justification::right);

    // pitoalue
    if (hold != 0)
    {
        const float hc = juce::jlimit (0.02f, 0.98f, vc.holdPos + hp * 0.45f);
        const float hl = juce::jlimit (0.0f, 1.0f, vc.holdLen * hlen);
        float a = juce::jlimit (0.0f, 1.0f, hc - hl * 0.5f), b = juce::jlimit (0.0f, 1.0f, hc + hl * 0.5f);
        if (hold == 1) { a = hc - 0.004f; b = hc + 0.004f; }
        g.setColour (teal.withAlpha (0.13f));
        g.fillRect (plot.getX() + a * plot.getWidth(), plot.getY(), (b - a) * plot.getWidth(), plot.getHeight());
    }
    // voimakkuus
    juce::Path ampP;
    ampP.startNewSubPath (plot.getX(), plot.getBottom());
    for (int i = 0; i <= 200; ++i)
    {
        const float t = i / 200.0f;
        const float original = vc.amp.eval (t);
        const float imported = miau::Imprint::at (e.imprint.energy, t) * (vc.written ? original : 1);
        const float level = miau::lerp (original, imported, trace);
        ampP.lineTo (plot.getX() + t * plot.getWidth(), plot.getBottom() - juce::jlimit (0.0f, 1.3f, level) * plot.getHeight() * 0.7f);
    }
    ampP.lineTo (plot.getRight(), plot.getBottom());
    ampP.closeSubPath();
    g.setColour (amber.withAlpha (0.12f));
    g.fillPath (ampP);

    // formantit (log-asteikko 200–6000 Hz)
    auto fy = [&] (float hz) { return plot.getBottom() - (std::log (hz / 200.0f) / std::log (30.0f)) * plot.getHeight(); };
    const miau::Track* ft[2] = { &vc.f1, &vc.f2 };
    for (int k = 0; k < 2; ++k)
    {
        juce::Path pth;
        for (int i = 0; i <= 200; ++i)
        {
            const float t = i / 200.0f;
            const float y = fy (ft[k]->eval (miau::lerp (t, e.vowel, e.freeze)) / cat.size);
            if (i == 0) pth.startNewSubPath (plot.getX(), y); else pth.lineTo (plot.getX() + t * plot.getWidth(), y);
        }
        g.setColour (teal.withAlpha (0.55f));
        g.strokePath (pth, juce::PathStrokeType (1.2f));
    }
    // sävelkaari (±12 st)
    juce::Path pp;
    for (int i = 0; i <= 200; ++i)
    {
        const float t = i / 200.0f;
        const float pitch = miau::lerp (vc.pitch.eval (t), miau::Imprint::at (e.imprint.pitch, t), trace);
        const float end = juce::jlimit (0.0f, 1.0f, (t - .55f) / .4f);
        const float st = juce::jlimit (-12.0f, 12.0f, pitch * contour + end * end * (cat.ending + vc.inflection) * e.contour);
        const float y = plot.getCentreY() - st / 12.0f * plot.getHeight() * 0.45f;
        if (i == 0) pp.startNewSubPath (plot.getX(), y); else pp.lineTo (plot.getX() + t * plot.getWidth(), y);
    }
    g.setColour (pink);
    g.strokePath (pp, juce::PathStrokeType (2.0f));

    if (e.freeze > 0)
    {
        const float x = plot.getX() + e.vowel * plot.getWidth();
        g.setColour (teal.withAlpha (.4f + .6f * e.freeze));
        g.drawLine (x, plot.getY(), x, plot.getBottom(), 1.5f);
        g.fillEllipse (x - 4, plot.getY(), 8, 8);
    }
    // toistopää
    const float ph = tele.playhead.load();
    if (ph >= 0)
    {
        const float x = plot.getX() + juce::jlimit (0.0f, 1.0f, ph) * plot.getWidth();
        g.setColour (text);
        g.drawLine (x, plot.getY(), x, plot.getBottom(), 1.5f);
        const float w = tele.weird.load();
        if (w > 0.01f)
        {
            g.setColour (pink.withAlpha (0.9f));
            g.setFont (juce::FontOptions (11.0f));
            g.drawText ("outous " + juce::String (juce::roundToInt (w * 100)) + " %", plot.removeFromBottom (14),
                        juce::Justification::right);
        }
    }
}

// ---------------------------------------------------------------------------
StepRow::StepRow (juce::AudioProcessorValueTreeState& s, miau::Telemetry& t) : apvts (s), tele (t)
{
    for (int i = 0; i < 16; ++i)
    {
        buttons[i].setClickingTogglesState (true);
        buttons[i].setButtonText (juce::String (i + 1));
        buttons[i].setTooltip (u8 ("Gate-askel: päällä = kissa ääntelee tällä askeleella"));
        addAndMakeVisible (buttons[i]);
        atts[i] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, mi::id::step[i], buttons[i]);
    }
}

void StepRow::resized()
{
    const float w = getWidth() / 16.0f;
    for (int i = 0; i < 16; ++i)
        buttons[i].setBounds (juce::roundToInt (i * w) + 1, 0, juce::roundToInt (w) - 2, getHeight());
}

void StepRow::poll()
{
    const int n = (int) apvts.getRawParameterValue (mi::id::gateSteps)->load();
    for (int i = 0; i < 16; ++i) buttons[i].setAlpha (i < n ? 1.0f : 0.3f);
    const int st = tele.gateStep.load();
    if (st != shownStep) { shownStep = st; repaint(); }
}

void StepRow::paintOverChildren (juce::Graphics& g)
{
    if (shownStep < 0 || shownStep > 15) return;
    g.setColour (pink);
    g.drawRoundedRectangle (buttons[shownStep].getBounds().toFloat().reduced (0.5f), 4, 2);
}

// ---------------------------------------------------------------------------
MorphPanel::MorphPanel (MiauProcessor& p)
    : proc (p),
      onButton (p.apvts, mi::id::morphOn, "MORPH",
                u8 ("Morph päälle: ääni liukuu lokeroiden A, B (ja C) välillä Morph-säätimellä. Päällä ollessa "
                    "muut säätimet eivät vaikuta ääneen (paitsi Voimakkuus ja Oma kaari) – ääni tulee lokeroista.")),
      countBox (p.apvts, mi::id::morphCount, u8 ("Lokerot"), u8 ("Morph kahden (A–B) tai kolmen (A–B–C) lokeron välillä."), 86)
{
    addAndMakeVisible (onButton);
    addAndMakeVisible (countBox);
    slider.setSliderStyle (juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::trackColourId, amber);
    slider.setColour (juce::Slider::backgroundColourId, line.brighter (0.2f));
    slider.setColour (juce::Slider::thumbColourId, text);
    slider.setTooltip (u8 ("Morph-asento. Automatisoi tätä: jatkuvat säätimet liukuvat, valinnat (Pito, Gate-tila, Tahti, Asteikko) "
                           "vaihtuvat puolivälissä, gate-askeleet vaihtuvat yksi kerrallaan ja ääntelyjen liikeradat sekoittuvat "
                           "(miau voi muuttua mouruksi). Transponointi pysyy puolisävelaskelissa."));
    addAndMakeVisible (slider);
    sliderAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, mi::id::morph, slider);

    for (int k = 0; k < MiauProcessor::numSlots; ++k)
    {
        auto& sl = slots[k];
        sl.letter.setText (juce::String::charToString ((juce::juce_wchar) ('A' + k)), juce::dontSendNotification);
        sl.letter.setFont (juce::FontOptions (16.0f, juce::Font::bold));
        sl.letter.setColour (juce::Label::textColourId, amber);
        sl.letter.setJustificationType (juce::Justification::centred);
        sl.box.addItem (u8 ("Tallenna nykyiset säädöt tähän"), 1);
        sl.box.addSeparator();
        sl.box.addSectionHeading ("Tehdaspresetti lokeroon");
        for (int i = 0; i < p.getNumPrograms(); ++i) sl.box.addItem (p.getProgramName (i), 100 + i);
        sl.box.setTooltip (u8 ("Lokero: valitse tehdaspresetti tai tallenna nykyiset säädöt. Lokero tallentuu projektin mukana."));
        sl.box.onChange = [this, k]
        {
            auto& b = slots[k].box;
            const int id = b.getSelectedId();
            if (id == 1) proc.storeSlotFromCurrent (k);
            else if (id >= 100) proc.loadPresetToSlot (k, id - 100);
            b.setSelectedId (0, juce::dontSendNotification);
            shownNames[k] = {};
            poll();
        };
        sl.load.setTooltip (u8 ("Lataa lokeron säädöt säätimiin muokattavaksi (Morph menee pois päältä, jotta muokkaus kuuluu). "
                                "Kun ääni on valmis, valitse lokerosta \"Tallenna nykyiset säädöt tähän\" ja laita Morph takaisin."));
        sl.load.onClick = [this, k] { proc.applySlotToKnobs (k); };
        addAndMakeVisible (sl.letter);
        addAndMakeVisible (sl.box);
        addAndMakeVisible (sl.load);
    }
    poll();
}

void MorphPanel::poll()
{
    const bool on = proc.apvts.getRawParameterValue (mi::id::morphOn)->load() > 0.5f;
    const int count = (int) proc.apvts.getRawParameterValue (mi::id::morphCount)->load() + 2;
    for (int k = 0; k < MiauProcessor::numSlots; ++k)
    {
        const auto n = proc.slotName (k);
        if (n != shownNames[k]) { shownNames[k] = n; slots[k].box.setTextWhenNothingSelected (n); slots[k].box.repaint(); }
        const float a = k < count ? 1.0f : 0.35f;
        slots[k].box.setAlpha (a); slots[k].letter.setAlpha (a); slots[k].load.setAlpha (a);
    }
    slider.setAlpha (on ? 1.0f : 0.5f);
    if (on != shownOn || count != shownCount) { shownOn = on; shownCount = count; repaint(); }
}

void MorphPanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (panel);
    g.fillRoundedRectangle (r, 8);
    g.setColour (amber);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("MORPH", r.reduced (10, 4).removeFromTop (14), juce::Justification::left);
    if (shownOn)
    {
        g.setColour (pink);
        g.setFont (juce::FontOptions (11.0f));
        g.drawText (u8 ("päällä: ääni tulee lokeroista"), r.reduced (10, 4).removeFromTop (14).withTrimmedLeft (60),
                    juce::Justification::left);
    }
    // A, B, (C) liukusäätimen alle
    const auto sb = slider.getBounds().toFloat();
    g.setColour (dim);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    const int n = juce::jmax (2, shownCount);
    for (int k = 0; k < n; ++k)
    {
        const float x = sb.getX() + 10 + (sb.getWidth() - 20) * (float) k / (float) (n - 1);
        g.drawText (juce::String::charToString ((juce::juce_wchar) ('A' + k)), juce::Rectangle<float> (x - 10, sb.getBottom() - 2, 20, 14),
                    juce::Justification::centred);
    }
}

void MorphPanel::resized()
{
    auto r = getLocalBounds().reduced (8, 0);
    r.removeFromTop (14);
    onButton.setBounds (r.removeFromLeft (76).withHeight (60));
    countBox.setBounds (r.removeFromLeft (90).withTrimmedTop (4).withHeight (50));
    r.removeFromLeft (8);
    slider.setBounds (r.removeFromLeft (280).withTrimmedTop (14).withHeight (28));
    r.removeFromLeft (14);
    const int w = r.getWidth() / MiauProcessor::numSlots;
    for (auto& sl : slots)
    {
        auto c = r.removeFromLeft (w).reduced (3, 0).withTrimmedTop (14).withHeight (28);
        sl.letter.setBounds (c.removeFromLeft (20));
        sl.load.setBounds (c.removeFromRight (78));
        c.removeFromRight (3);
        sl.box.setBounds (c);
    }
}

// ---------------------------------------------------------------------------
MiauEditor::MiauEditor (MiauProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      trajectory (p),
      steps (p.apvts, p.telemetry()), morph (p)
{
    setLookAndFeel (&lnf);
    trajectory.setTooltip (u8 ("Raahaa vokaalia käyrällä. Jos lukko on auki, se kytkeytyy päälle. Vapauta kääntämällä Vokaalilukko nollaan."));
    auto& s = p.apvts;
    auto knob = [&s] (Section& sec, const char* pid, const char* cap, const char* tip, int w = 66)
    { sec.add (std::make_unique<Knob> (s, pid, u8 (cap), u8 (tip)), w); };
    auto choice = [&s] (Section& sec, const char* pid, const char* cap, const char* tip, int w = 120)
    { sec.add (std::make_unique<Choice> (s, pid, u8 (cap), u8 (tip), w), w); };
    auto toggle = [&s] (Section& sec, const char* pid, const char* cap, const char* tip, int w = 90)
    { sec.add (std::make_unique<Toggle> (s, pid, u8 (cap), u8 (tip)), w); };

    choice (voice, mi::id::type, "Ääntely", "Mitä kissa tekee: maukuu, mouruaa, trillaa, kehrää, sähisee vai murisee. Jokaisella on oma liikeratansa.", 110);
    knob (voice, mi::id::transpose, "Transp.", "Transponointi puolisävelaskelina. Oikea kissa maukuu noin D5–A5:n korkeudella, murisee paljon matalammalla.");
    knob (voice, mi::id::size, "Koko", "Kissan koko: pieni = kissanpentu (korkeat formantit), iso = leijona.");
    knob (voice, mi::id::variation, "Vaihtelu", "Jokainen nuotti on hieman erilainen: sävelkaari, kesto ja vokaalit vaihtelevat. 0 = robotin tarkka toisto.");
    knob (voice, mi::id::contour, "Kaari", "Sävelkaaren syvyys: 0 = tasainen sävel, 1 = luonnollinen, 2 = liioiteltu.");
    knob (voice, mi::id::formTrack, "F-seuranta", "Formanttiseuranta: seuraavatko vokaalit soitettua säveltä. 0 = sama kissa joka korkeudella (luonnollinen), 1 = sävy pysyy samana.");
    knob (voice, mi::id::tension, "Jännitys", "Äänihuulten puristus: pieni = pehmeä ja henkäilevä, suuri = kirkas ja kireä.");
    knob (voice, mi::id::breath, "Henkäys", "Henkäyskohinan määrä (0.5 = luonnollinen).");
    knob (voice, mi::id::screech, "Rääkäisy", "Maukaisun alku: nasaali m-murina, kohinainen j ja karhea, kirkas rääkäisy. 0 = pehmeä alku, 1 = kova rääkäisy.");
    knob (voice, mi::id::vibrato, "Vibrato", "Lisävibrato. Mourussa on luontaista hidasta huojuntaa jo valmiiksi.");

    choice (voice, mi::id::cat, "Kissa", "Oma = alkuperäinen. Muut kissat muuttavat kurkun kokoa, kestoa, käheyttä ja sävelkaaren loppua.", 100);
    knob (voice, mi::id::mood, "Mieliala", "Vasen: uninen ja hengittävä. Oikea: kärsimätön, nopea ja karhea. Kaveri reagoi päinvastoin.", 68);
    choice (voice, mi::id::conversation, "Keskustelu", "Vuorotellen vaihtaa kissaa joka painalluksella. Vastaus lisää toisen kissan samalle sävelelle viiveellä. 1 KISSA estää päällekkäisen vastauksen.", 116);
    choice (voice, mi::id::partner, "Kaveri", "Toisen kissan oma ääntöväylä ja äänihuulet.", 94);
    knob (voice, mi::id::replyTime, "Vastaus", "Kauanko kaveri odottaa nuotin alusta ennen omaa maukaisuaan. Nolla = yhdessä.", 70);
    knob (voice, mi::id::width, "Etäisyys", "Kissojen etäisyys toisistaan stereokuvassa. Nolla keskittää molemmat.", 68);

    knob (voice, mi::id::purity, "Puhtaus", "Vähentää jatkuvaa pörinää ja huojuntaa. Täysillä Paine tuottaa epäsäännöllistä värähtelyä. Karheus lisää yhä alisäveltä.", 66);

    knob (time, mi::id::stretch, "Venytys", "Liikeradan kesto. Venyttää aikaa muuttamatta säveltä tai vokaaleja: hidastettu miau on miiiaaauuu.");
    choice (time, mi::id::holdMode, "Pito", "Mitä tapahtuu, kun koskettimen pitää pohjassa: Kerta = soi aina kokonaan kuin oikea kissa, Pysäytä = jää pitokohtaan, Edestakaisin ja Luuppi = liikkuu pitoalueella. Irrottaessa liikerata jatkuu loppuun (miau → u).", 116);
    knob (time, mi::id::holdPos, "Pitokohta", "Siirtää pitoaluetta liikeradan alku- tai loppupäähän.");
    knob (time, mi::id::holdLen, "Pitoalue", "Pitoalueen leveys. Näkyy liikeradassa vihreänä.");
    knob (time, mi::id::melt, "Venyminen", "Toistopää hidastuu outouden kasvaessa: ääni alkaa normaalisti ja venyy ja vanuu matkan varrella.");
    knob (time, mi::id::scrubDepth, "Selaus", "LFO, joka selaa toistopäätä edestakaisin: vokaalit vaeltavat.");
    knob (time, mi::id::scrubRate, "Sel. nop.", "Selauksen nopeus.");

    knob (time, mi::id::freeze, "Vokaalilukko", "Lukitse suun asento ja formantit. Sävel, tavuvoimakkuus ja äänihuulet jatkavat liikettä.", 91);
    knob (time, mi::id::vowel, "Vokaalikohta", "Lukon lukukohta. Kokeile täydellä lukolla ja liikuta tätä tai raahaa käyrän päällä.", 92);

    knob (time, mi::id::strain, "Paine", "Äänihuulten värähtely horjuu maukaisun voimakkaissa kohdissa. Soita kovempaa tai nosta painetta kesken vedon.", 76);

    knob (weird, mi::id::weird, "Outous", "Päämakro: vokaalit menevät yli sen, mihin oikea suu pystyy, resonanssit kapenevat, kaaos, kaksoisääni ja kampa lisääntyvät. Modulaatiopyörä lisää outoutta.");
    knob (weird, mi::id::weirdTime, "Muutosaika", "Kuinka monessa sekunnissa ääni kasvaa normaalista kissasta Outous-säätimen asentoon. 0 = heti.");
    knob (weird, mi::id::chaos, "Kaaos", "Kaoottinen värähtely äänihuulissa (logistinen kuvaus): epäsäännöllinen, särkyvä ääni.");
    knob (weird, mi::id::rough, "Karheus", "Alisävel: joka toinen jakso on voimakkaampi, jolloin oktaavia alempi sävel kuuluu karheutena.");
    knob (weird, mi::id::biphon, "2-ääni", "Kaksoisääni: toinen äänilähde epäharmonisessa suhteessa. Oikeat kissat tekevät tätä mouruessaan.");
    knob (weird, mi::id::formShift, "F-siirto", "Siirtää kaikkia formantteja sävelestä riippumatta.");
    knob (weird, mi::id::quant, "Kvantisoi", "Pakottaa liukuvan sävelkaaren asteikkoon: luonnollinen liuku muuttuu melodiaksi.");
    choice (weird, mi::id::scale, "Asteikko", "Kvantisoinnin asteikko soitetun sävelen suhteen.", 110);
    knob (weird, mi::id::comb, "Kampa", "Kampasuodin takaisinkytkennällä: metallinen putki- ja robottisävy. Negatiivinen = ontto.");
    knob (weird, mi::id::combTune, "Kampavire", "Kampasuotimen viritys perustaajuuteen nähden.");

    knob (weird, mi::id::chatter, "Säksätys", "Ikkunalaudalla näkyy lintu! Leuka sulkeutuu epätasaisissa purskeissa.", 80);
    knob (weird, mi::id::fur, "Turkki", "Nostaa läsnäoloa 5 kHz:n ympärillä ja pyöristää korkeinta suhinaa. Kokeile 0,8.", 74);

    knob (weird, mi::id::trace, "Oma kaari", "Lainaa tuodulta kissalta sävelkaari, voimakkuus ja kesto. MIDI määrää edelleen perussävelen. Yhteinen kaikille lokeroille.", 82);
    knob (weird, mi::id::tone, "Oma sointi", "Lainaa tuodulta kissalta osasävelten liike ja käheys. Nollassa kuulet alkuperäisen synteesin. Yhteinen kaikille lokeroille.", 84);
    imprintPanel = &weird.add (std::make_unique<ImprintPanel> (p), 255);

    toggle (gate, mi::id::gateOn, "GATE", "Trancegate päälle/pois. Tahti seuraa isäntäohjelman tempoa.", 70);
    choice (gate, mi::id::gateMode, "Tila", "Voimakkuus = tavallinen gate. Suu = suu sulkeutuu (m) askelten välissä. Pilko = toistopää etenee vain gaten ollessa auki. Toisto = jokainen askel aloittaa oman pienen maukaisun.", 104);
    choice (gate, mi::id::gateRate, "Tahti", "Askeleen pituus.", 74);
    knob (gate, mi::id::gateLen, "Pituus", "Kuinka suuren osan askeleesta gate on auki.");
    knob (gate, mi::id::gateSmooth, "Pehmeys", "Gaten reunojen pehmeys: 0 = napakka, 1 = pehmeä.");
    knob (gate, mi::id::gateDepth, "Syvyys", "Gaten syvyys.");
    knob (gate, mi::id::gateSwing, "Swing", "Parittomat askeleet myöhästyvät.");
    knob (gate, mi::id::gateSteps, "Askelia", "Kuvion pituus askelina.");
    knob (gate, mi::id::gateRise, "Nousu", "Gate-nousu: kuinka monessa sekunnissa gate tulee mukaan nuotin alusta. 0 = heti. Toisto-tilassa tavuja tulee vähitellen tiheämmin. Yksi kissa -legato jatkaa samaa nousua.");

    knob (out, mi::id::room, "Huone", "Pieni huonekaiku: kissa samassa huoneessa.");
    knob (out, mi::id::volume, "Voimakk.", "Lopullinen voimakkuus. Lopussa on aina kuulon turvaketju (limitteri −1 dBFS).");
    toggle (out, mi::id::mono, "1 KISSA", "Yksi kissa (mono): legato-soitossa liikerata jatkuu ja sävel liukuu. Pois = kissakuoro (8 ääntä).", 76);
    knob (out, mi::id::glide, "Liuku", "Sävelen liukuaika yksi kissa -tilassa.");

    for (auto* c : std::initializer_list<juce::Component*> { &trajectory, &voice, &time, &weird, &gate, &out, &steps, &morph })
        addAndMakeVisible (*c);

    for (int i = 0; i < p.getNumPrograms(); ++i) presetBox.addItem (p.getProgramName (i), i + 1);
    presetBox.setSelectedId (p.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0) proc.setCurrentProgram (idx);
    };
    presetBox.setTooltip (u8 ("Tehdaspresetit. Oma ääni tallentuu projektin mukana."));
    addAndMakeVisible (presetBox);
    textLabel.setText ("Kirjoita:", juce::dontSendNotification);
    textLabel.setColour (juce::Label::textColourId, amber);
    textLabel.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    textLabel.setJustificationType (juce::Justification::centredRight);
    const auto tip = u8 ("Kirjoita maukaisu, esim. nnjjiaau, mrrrau tai nau. Kirjaimet: vokaalit a e i o u y ä ö, "
                         "m n (nasaalit), j (kohinainen nj-alku), w l, r (värinä), h (henkäys), välilyönti = tauko. "
                         "Toistettu kirjain = pidempi, ISO KIRJAIN = korostus. Sävelkaari tulee Ääntely-valinnasta. "
                         "Kaverin oma vastaus pystyviivan jälkeen: njii? | mrrRAU! Kysymys nousee, huudahdus laskee. Enintään 40 merkkiä per kissa. Tyhjä = valittu ääntely sellaisenaan.");
    textLabel.setTooltip (tip);
    meowText.setTooltip (tip);
    meowText.setTextToShowWhenEmpty (u8 ("esim. nnjjiaau (tyhjä = pois)"), dim);
    meowText.setFont (juce::FontOptions (15.0f));
    meowText.setColour (juce::TextEditor::textColourId, text);
    meowText.setColour (juce::TextEditor::focusedOutlineColourId, amber);
    meowText.setColour (juce::TextEditor::outlineColourId, line);
    meowText.setInputRestrictions (miau::maxDialogue);
    meowText.setText (p.getMeowText(), false);
    meowText.onTextChange = [this] { proc.setMeowText (meowText.getText()); };
    meowText.onReturnKey = [this] { meowText.giveAwayKeyboardFocus(); };
    addAndMakeVisible (textLabel);
    addAndMakeVisible (meowText);
    hint.setText (u8 ("modulaatiopyörä = outous · taivutus ±2"), juce::dontSendNotification);
    hint.setColour (juce::Label::textColourId, dim);
    hint.setFont (juce::FontOptions (11.0f));
    hint.setJustificationType (juce::Justification::right);
    addAndMakeVisible (hint);

    setSize (1140, 716);
    startTimerHz (30);
}

MiauEditor::~MiauEditor() { setLookAndFeel (nullptr); }

void MiauEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    g.setColour (amber);
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("Miau", 14, 6, 100, 32, juce::Justification::left);
    g.setColour (dim);
    g.setFont (juce::FontOptions (12.0f));
    g.drawText (juce::String ("v") + MI_VERSION, 85, 15, 80, 18, juce::Justification::left);
    // Molemmat leuat näyttävät oman äänen avautumisen, myös päällekkäin.
    for (int i = 0; i < 2; ++i)
    {
        const float x = 236.0f + (float) i * 57;
        const float jaw = proc.telemetry().jaw[i].load();
        const auto colour = (i == 0 ? amber : teal).withAlpha (.58f + .42f * jaw);
        juce::Path face;
        face.startNewSubPath (x - 17, 26);
        face.lineTo (x - 16, 9); face.lineTo (x - 7, 16);
        face.quadraticTo (x, 13, x + 7, 16);
        face.lineTo (x + 16, 9); face.lineTo (x + 17, 26);
        face.cubicTo (x + 17, 44, x - 17, 44, x - 17, 26);
        g.setColour (colour);
        g.fillPath (face);
        for (float dir : { -1.0f, 1.0f })
        {
            g.setColour (colour);
            for (float dy : { -1.0f, 1.0f })
                g.drawLine (x + dir * 14, 29 + dy, x + dir * 22, 29 + dy * 3);
            g.setColour (bg);
            const float h = 1.6f + 3 * jaw;
            g.fillEllipse (x + dir * 7 - 2, 24 - h / 2, 4, h);
        }
        g.fillEllipse (x - 3, 29 - 2 * jaw, 6, 1.8f + 6 * jaw);
    }
}

void MiauEditor::resized()
{
    auto r = getLocalBounds().reduced (10);
    auto head = r.removeFromTop (36);
    presetBox.setBounds (head.removeFromLeft (560).withTrimmedLeft (330).withSizeKeepingCentre (230, 26));
    textLabel.setBounds (head.removeFromLeft (80));
    meowText.setBounds (head.removeFromLeft (240).withSizeKeepingCentre (240, 26));
    hint.setBounds (head);
    r.removeFromTop (6);

    auto top = r.removeFromTop (196);
    trajectory.setBounds (top.removeFromLeft (440));
    top.removeFromLeft (8);
    voice.setBounds (top);

    r.removeFromTop (8);
    auto mid = r.removeFromTop (196);
    time.setBounds (mid.removeFromLeft (440));
    mid.removeFromLeft (8);
    weird.setBounds (mid);

    morph.setBounds (r.removeFromBottom (68));
    r.removeFromBottom (8);
    r.removeFromTop (8);
    auto low = r;
    out.setBounds (low.removeFromRight (330));
    low.removeFromRight (8);
    auto gateArea = low;
    gate.setBounds (gateArea);
    steps.setBounds (gateArea.reduced (10).removeFromBottom (30));
}

void MiauEditor::timerCallback()
{
    trajectory.repaint();
    repaint (211, 2, 115, 44);
    steps.poll();
    morph.poll();
    meowText.setEnabled (proc.apvts.getRawParameterValue (mi::id::morphOn)->load() < 0.5f);
    const int cp = proc.getCurrentProgram() + 1;
    if (presetBox.getSelectedId() != cp) presetBox.setSelectedId (cp, juce::dontSendNotification);
    // presetti tai projektin lataus voi vaihtaa tekstin
    if (! meowText.hasKeyboardFocus (true) && meowText.getText() != proc.getMeowText())
        meowText.setText (proc.getMeowText(), false);
}
