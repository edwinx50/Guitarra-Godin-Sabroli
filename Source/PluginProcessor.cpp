#include "PluginProcessor.h"
#include "UI/PluginEditor.h"

using namespace sabroli;

SabroliProcessor::SabroliProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Salida", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SABROLI", createLayout())
{
    for (int i = 0; i < numParams; ++i)
        raw[(size_t) i] = apvts.getRawParameterValue (paramInfo[i].id);
    loadFactoryPreset (0);
}

juce::AudioProcessorValueTreeState::ParameterLayout SabroliProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (auto& p : paramInfo)
    {
        const juce::String unit (p.unit);
        const bool isVolume = juce::String (p.id) == "volume";
        const int decimals = p.step < 0.05f ? 2 : (p.step < 0.5f ? 1 : 0);
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { p.id, 1 }, juce::String::fromUTF8 (p.name),
            juce::NormalisableRange<float> (p.min, p.max, p.step, isVolume ? 1.88f : 1.0f), p.def,
            juce::AudioParameterFloatAttributes()
                .withLabel (unit)
                .withStringFromValueFunction ([decimals] (float v, int) {
                    return decimals == 0 ? juce::String (juce::roundToInt (v)) : juce::String (v, decimals); })));
    }
    return layout;
}

void SabroliProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    effects.prepare (sampleRate);
    keyboardState.reset();
}

void SabroliProcessor::reset() { engine.reset(); effects.reset(); }

bool SabroliProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void SabroliProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    if (n == 0 || buffer.getNumChannels() == 0) return;

    if (! midiOn.load()) midi.clear();                  // MIDI OFF: se ignora la entrada externa
    if (panic.exchange (false)) engine.handleMidi (juce::MidiMessage::allNotesOff (1));
    keyboardState.processNextMidiBuffer (midi, 0, n, true);   // anade las notas del teclado en pantalla

    VoiceSettings v;
    v.tone = value (pTone) / 100.0f;      v.attackMs = value (pAttack);
    v.release = value (pRelease);         v.sustain = value (pSustain);
    v.pluck = value (pPluck) / 100.0f;    v.bright = value (pBright) / 100.0f;
    v.noise = value (pNoise) / 100.0f;    v.width = value (pWidth) / 100.0f;
    v.tuning = value (pTuning);
    engine.setSettings (v);

    FxSettings f;
    f.body = value (pBody) / 100.0f;      f.tone = value (pTone) / 100.0f;
    f.bass = value (pBass);               f.mid = value (pMid);
    f.treble = value (pTreble);           f.chorus = value (pChorus) / 100.0f;
    f.delay = value (pDelay) / 100.0f;    f.delayMs = value (pDelayTime);
    f.delayFb = value (pDelayFb) / 100.0f;
    f.reverb = value (pReverb) / 100.0f;  f.room = value (pRoom) / 100.0f;
    f.volumeDb = value (pVolume);

    float* left = buffer.getWritePointer (0);
    juce::AudioBuffer<float> mono;                       // solo se usa en hosts mono
    float* right = nullptr;
    if (buffer.getNumChannels() > 1) right = buffer.getWritePointer (1);
    else { mono.setSize (1, n); mono.clear(); right = mono.getWritePointer (0); }

    int pos = 0;                                         // MIDI con precision de muestra
    for (const auto meta : midi)
    {
        const int at = juce::jlimit (pos, n, meta.samplePosition);
        if (at > pos) { engine.render (left + pos, right + pos, at - pos); pos = at; }
        engine.handleMidi (meta.getMessage());
    }
    if (pos < n) engine.render (left + pos, right + pos, n - pos);

    effects.process (left, right, n, f);
    if (buffer.getNumChannels() == 1)
        for (int i = 0; i < n; ++i) left[i] = 0.5f * (left[i] + right[i]);
    midi.clear();
}

void SabroliProcessor::setParam (int index, float v)
{
    if (auto* p = apvts.getParameter (paramInfo[index].id))
        p->setValueNotifyingHost (p->convertTo0to1 (v));
}

void SabroliProcessor::loadFactoryPreset (int index)
{
    index = juce::jlimit (0, numFactoryPresets - 1, index);
    program = index;
    { const juce::ScopedLock sl (nameLock); userName.clear(); }
    for (int i = 0; i < numPresetParams; ++i)
        setParam (i, factoryPresets[index].v[i]);
}

void SabroliProcessor::setCurrentProgram (int index)
{
    if (index != program.load())
    {
        loadFactoryPreset (index);
        updateHostDisplay (ChangeDetails().withProgramChanged (true));
    }
}

const juce::String SabroliProcessor::getProgramName (int i)
{
    return juce::isPositiveAndBelow (i, numFactoryPresets) ? juce::String::fromUTF8 (factoryPresets[i].name) : juce::String();
}

juce::String SabroliProcessor::presetDisplayName() const
{
    { const juce::ScopedLock sl (nameLock); if (userName.isNotEmpty()) return userName; }
    const int i = program.load();
    return juce::String (i + 1).paddedLeft ('0', 2) + ". " + juce::String::fromUTF8 (factoryPresets[i].name);
}

juce::ValueTree SabroliProcessor::copyState()
{
    auto state = apvts.copyState();
    state.setProperty ("program", program.load(), nullptr);
    state.setProperty ("midiOn", midiOn.load(), nullptr);
    state.setProperty ("octave", octave.load(), nullptr);
    state.setProperty ("editorWidth", editorWidth.load(), nullptr);
    { const juce::ScopedLock sl (nameLock); state.setProperty ("userName", userName, nullptr); }
    return state;
}

void SabroliProcessor::applyState (const juce::ValueTree& state)
{
    program = juce::jlimit (0, numFactoryPresets - 1, (int) state.getProperty ("program", 0));
    { const juce::ScopedLock sl (nameLock); userName = state.getProperty ("userName", "").toString(); }
    apvts.replaceState (state.createCopy());
}

void SabroliProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void SabroliProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            const auto state = juce::ValueTree::fromXml (*xml);
            midiOn = (bool) state.getProperty ("midiOn", true);
            octave = juce::jlimit (-2, 2, (int) state.getProperty ("octave", 0));
            editorWidth = juce::jlimit (768, 2304, (int) state.getProperty ("editorWidth", 1075));
            applyState (state);
        }
}

juce::File SabroliProcessor::userPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("GuitarraGodinSabroli").getChildFile ("Presets");
}

bool SabroliProcessor::saveUserPreset (const juce::File& file)
{
    file.getParentDirectory().createDirectory();
    { const juce::ScopedLock sl (nameLock); userName = file.getFileNameWithoutExtension(); }
    auto xml = copyState().createXml();
    return xml != nullptr && xml->writeTo (file);
}

bool SabroliProcessor::loadUserPreset (const juce::File& file)
{
    auto xml = juce::parseXML (file);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return false;
    applyState (juce::ValueTree::fromXml (*xml));        // no cambia MIDI, octava ni tamano
    { const juce::ScopedLock sl (nameLock); userName = file.getFileNameWithoutExtension(); }
    return true;
}

void SabroliProcessor::setMidiEnabled (bool on)
{
    midiOn = on;
    if (! on) panic = true;
}

juce::AudioProcessorEditor* SabroliProcessor::createEditor() { return new SabroliEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()     { return new SabroliProcessor(); }
