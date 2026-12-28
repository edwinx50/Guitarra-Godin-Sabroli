#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include "Theme.h"

// Teclado de piano: se toca con el raton y refleja las notas MIDI recibidas.
class PianoKeyboard : public juce::Component, private juce::Timer
{
public:
    static constexpr int numWhite = 31;
    explicit PianoKeyboard (juce::MidiKeyboardState&);
    ~PianoKeyboard() override;

    void setOctave (int newOctave);
    int lowestNote() const { return 36 + 12 * octave; }
    int noteAt (juce::Point<float>) const;          // -1 si no hay tecla

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    struct Key { int note; juce::Rectangle<float> r; bool black; };
    std::vector<Key> keys() const;
    void play (juce::Point<float>);
    void stop();
    void timerCallback() override;
    bool isDown (int note) const;

    juce::MidiKeyboardState& state;
    int octave = 0, mouseNote = -1;
    juce::uint64 lastMaskLo = 0, lastMaskHi = 0;
};
