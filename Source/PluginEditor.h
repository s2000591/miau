#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ImprintPanel.h"

class MiauLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MiauLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float startAngle,
                           float endAngle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
};

// Säädin: nuppi + nimi + arvo, kiinnitetty parametriin, tooltip
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& s, const char* pid, const juce::String& caption, const juce::String& tip);
    void resized() override;

private:
    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

class Choice : public juce::Component
{
public:
    Choice (juce::AudioProcessorValueTreeState& s, const char* pid, const juce::String& caption, const juce::String& tip,
            int width = 120);
    void resized() override;
    const int preferredWidth;

private:
    juce::ComboBox box;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
};

class Toggle : public juce::Component
{
public:
    Toggle (juce::AudioProcessorValueTreeState& s, const char* pid, const juce::String& caption, const juce::String& tip);
    void resized() override;

private:
    juce::ToggleButton button;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
};

// Otsikollinen osio, joka asettelee lapsensa riviin (tarvittaessa usealle riville)
class Section : public juce::Component
{
public:
    explicit Section (const juce::String& t) : title (t) {}
    template <typename C> C& add (std::unique_ptr<C> c, int width = 66)
    {
        auto& ref = *c;
        addAndMakeVisible (ref);
        items.push_back ({ std::move (c), width });
        return ref;
    }
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    juce::String title;
    struct Item { std::unique_ptr<juce::Component> c; int width; };
    std::vector<Item> items;
};

// Liikeradan näyttö: sävelkaari, F1/F2, voimakkuus, pitoalue ja toistopää
class TrajectoryView : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit TrajectoryView (MiauProcessor& p) : proc (p), tele (p.telemetry()) {}
    void paint (juce::Graphics&) override;

private:
    MiauProcessor& proc;
    miau::Telemetry& tele;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool dragging = false;
    miau::Phrase phrases[3];
    miau::BlendVoc blend;
};

// Gate-askeleet: 16 nappia, soiva askel korostettuna
class StepRow : public juce::Component
{
public:
    StepRow (juce::AudioProcessorValueTreeState& s, miau::Telemetry& t);
    void resized() override;
    void paintOverChildren (juce::Graphics&) override;
    void poll();

private:
    juce::AudioProcessorValueTreeState& apvts;
    miau::Telemetry& tele;
    juce::TextButton buttons[16];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> atts[16];
    int shownStep = -1;
};

// Morph: päälle/pois, lokeroiden määrä, Morph-liukusäädin ja lokerot A–C
class MorphPanel : public juce::Component
{
public:
    explicit MorphPanel (MiauProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void poll();

private:
    struct SlotUI
    {
        juce::Label letter;
        juce::ComboBox box;
        juce::TextButton load { juce::String::fromUTF8 ("→ säätimiin") };
    };
    MiauProcessor& proc;
    Toggle onButton;
    Choice countBox;
    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAtt;
    SlotUI slots[MiauProcessor::numSlots];
    juce::String shownNames[MiauProcessor::numSlots];
    bool shownOn = false;
    int shownCount = -1;
};

class MiauEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit MiauEditor (MiauProcessor&);
    ~MiauEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    bool isInterestedInFileDrag (const juce::StringArray& files) override
    {
        return files.size() == 1 && files[0].endsWithIgnoreCase (".wav");
    }
    void filesDropped (const juce::StringArray& files, int, int) override
    {
        if (isInterestedInFileDrag (files)) imprintPanel->open (juce::File (files[0]));
    }
    ImprintPanel* imprintPanel = nullptr; // Section omistaa

    MiauProcessor& proc;
    MiauLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };
    juce::ComboBox presetBox;
    juce::Label hint, textLabel;
    juce::TextEditor meowText;
    TrajectoryView trajectory;
    Section voice { u8 ("ÄÄNTELY") }, time { "AIKA" }, weird { "OUTOUS" }, gate { "TRANCEGATE" }, out { "ULOS" };
    StepRow steps;
    MorphPanel morph;
    static juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MiauEditor)
};
