#include <juce_audio_processors/juce_audio_processors.h>
#include "Tuner.h"

class AfinaVox : public juce::AudioProcessor {
public:
    AfinaVox() : AudioProcessor(BusesProperties()
        .withInput("In", juce::AudioChannelSet::stereo(), true)
        .withOutput("Out", juce::AudioChannelSet::stereo(), true)) {
        addParameter(key = new juce::AudioParameterChoice({"key",1}, "Tonalidad",
            {"Do","Do#","Re","Re#","Mi","Fa","Fa#","Sol","Sol#","La","La#","Si"}, 0));
        addParameter(scale = new juce::AudioParameterChoice({"scale",1}, "Escala", {"Cromatica","Mayor","Menor"}, 0));
        addParameter(speed = new juce::AudioParameterFloat({"speed",1}, "Velocidad (ms)", 0.0f, 200.0f, 20.0f));
        addParameter(amount = new juce::AudioParameterFloat({"amount",1}, "Correccion", 0.0f, 1.0f, 1.0f));
        addParameter(mix = new juce::AudioParameterFloat({"mix",1}, "Mezcla", 0.0f, 1.0f, 1.0f));
    }
    void prepareToPlay(double sr, int) override { tuner.prepare(sr); setLatencySamples(tuner.latency()); }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override {
        const auto o = l.getMainOutputChannelSet();
        return o == l.getMainInputChannelSet()
            && (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo());
    }
    void processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer&) override {
        juce::ScopedNoDenormals noDenormals;
        tuner.key = key->getIndex(); tuner.scale = scale->getIndex();
        tuner.retuneMs = *speed; tuner.amount = *amount; tuner.mix = *mix;
        tuner.process(b.getArrayOfWritePointers(), b.getNumChannels(), b.getNumSamples());
    }
    juce::AudioProcessorEditor* createEditor() override { return makeEditor(); }
    juce::AudioProcessorEditor* makeEditor();
    int noteNow() const { return tuner.shownNote; }
    float offsetNow() const { return tuner.offset; }
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "AfinaVox"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& data) override {
        juce::MemoryOutputStream s(data, false);
        for (auto* p : getParameters()) s.writeFloat(p->getValue());
    }
    void setStateInformation(const void* data, int size) override {
        juce::MemoryInputStream s(data, (size_t) size, false);
        for (auto* p : getParameters()) if (!s.isExhausted()) p->setValueNotifyingHost(s.readFloat());
    }
private:
    Tuner tuner;
    juce::AudioParameterChoice *key, *scale;
    juce::AudioParameterFloat *speed, *amount, *mix;
};

#include "Editor.h"
juce::AudioProcessorEditor* AfinaVox::makeEditor() { return new Editor(*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AfinaVox(); }
