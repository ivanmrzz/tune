#pragma once

struct Look : juce::LookAndFeel_V4 {
    const juce::Colour bg{0xff05070a}, panel{0xff0e1622}, accent{0xff1e90ff};
    Look() {
        setColour(juce::ComboBox::backgroundColourId, panel);
        setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
        setColour(juce::PopupMenu::backgroundColourId, panel);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, accent);
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    }
    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos,
                          float start, float end, juce::Slider&) override {
        const float r = juce::jmin(w, h) * 0.5f - 6.0f, cx = x + w * 0.5f, cy = y + h * 0.5f;
        auto arc = [&](float to, juce::Colour c) {
            juce::Path p; p.addCentredArc(cx, cy, r, r, 0, start, to, true);
            g.setColour(c);
            g.strokePath(p, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };
        const float angle = start + pos * (end - start);
        arc(end, panel.brighter(0.2f)); arc(angle, accent);
        g.setColour(juce::Colours::white);
        g.drawLine({ {cx, cy}, {cx + std::sin(angle) * r * 0.65f, cy - std::cos(angle) * r * 0.65f} }, 3.0f);
    }
};

class Editor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit Editor(AfinaVox& p) : AudioProcessorEditor(p), proc(p) {
        setLookAndFeel(&look);
        auto& ps = p.getParameters();
        for (int i = 0; i < 2; ++i) {
            auto* c = static_cast<juce::AudioParameterChoice*>(ps[i]);
            box[i].addItemList(c->choices, 1);
            addAndMakeVisible(box[i]);
            boxLink[i] = std::make_unique<juce::ComboBoxParameterAttachment>(*c, box[i]);
        }
        for (int i = 0; i < 3; ++i) {
            auto& k = knob[i];
            k.setSliderStyle(juce::Slider::RotaryVerticalDrag);
            k.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
            addAndMakeVisible(k);
            knobLink[i] = std::make_unique<juce::SliderParameterAttachment>(
                *static_cast<juce::AudioParameterFloat*>(ps[i + 2]), k);
            k.setNumDecimalPlacesToDisplay(i == 0 ? 0 : 2);
        }
        setSize(440, 430);
        startTimerHz(30);
    }
    ~Editor() override { stopTimer(); setLookAndFeel(nullptr); }

    void paint(juce::Graphics& g) override {
        g.fillAll(look.bg);
        g.setColour(juce::Colours::white);
        g.setFont(juce::Font(22.0f, juce::Font::bold));
        g.drawText("AfinaVox", 24, 14, 200, 30, juce::Justification::centredLeft);
        g.setColour(look.panel);
        g.fillRoundedRectangle(24, 100, 392, 160, 16);
        static const char* names[] = {"Do","Do#","Re","Re#","Mi","Fa","Fa#","Sol","Sol#","La","La#","Si"};
        const int n = proc.noteNow();
        g.setColour(n < 0 ? juce::Colours::grey : juce::Colours::white);
        g.setFont(juce::Font(64.0f, juce::Font::bold));
        g.drawText(n < 0 ? "--" : names[n % 12], 24, 112, 392, 80, juce::Justification::centred);
        g.setColour(look.bg);
        g.fillRoundedRectangle(70, 220, 300, 8, 4);
        g.setColour(juce::Colours::grey);
        g.fillRect(219, 212, 2, 24);
        if (n >= 0) {
            const float o = juce::jlimit(-0.5f, 0.5f, proc.offsetNow());
            g.setColour(look.accent);
            g.fillEllipse(220.0f + o * 300.0f - 8.0f, 216.0f, 16.0f, 16.0f);
        }
        g.setColour(juce::Colours::lightgrey);
        g.setFont(14.0f);
        const char* labels[] = {"Velocidad (ms)", "Corrección", "Mezcla"};
        for (int i = 0; i < 3; ++i)
            g.drawText(juce::String::fromUTF8(labels[i]), 24 + i * 131, 275, 130, 20, juce::Justification::centred);
    }
    void resized() override {
        box[0].setBounds(24, 56, 190, 30);
        box[1].setBounds(226, 56, 190, 30);
        for (int i = 0; i < 3; ++i) knob[i].setBounds(24 + i * 131, 295, 130, 120);
    }
private:
    void timerCallback() override { repaint(24, 100, 392, 160); }
    AfinaVox& proc;
    Look look;
    juce::ComboBox box[2];
    juce::Slider knob[3];
    std::unique_ptr<juce::ComboBoxParameterAttachment> boxLink[2];
    std::unique_ptr<juce::SliderParameterAttachment> knobLink[3];
};
