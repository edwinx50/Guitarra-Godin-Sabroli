#include "Keyboard.h"

PianoKeyboard::PianoKeyboard (juce::MidiKeyboardState& s) : state (s) { startTimerHz (40); }
PianoKeyboard::~PianoKeyboard() { stop(); }

void PianoKeyboard::setOctave (int o)
{
    stop();
    octave = juce::jlimit (-2, 2, o);
    repaint();
}

std::vector<PianoKeyboard::Key> PianoKeyboard::keys() const
{
    static const int steps[] = { 0, 2, 4, 5, 7, 9, 11 };
    const float w = (float) getWidth() / numWhite, h = (float) getHeight();
    std::vector<Key> white, black;
    for (int i = 0; i < numWhite; ++i)
    {
        const int note = lowestNote() + 12 * (i / 7) + steps[i % 7];
        white.push_back ({ note, { (float) i * w, 0.0f, w, h }, false });
        const int d = i % 7;
        if (d != 2 && d != 6 && i < numWhite - 1)
            black.push_back ({ note + 1, { (float) (i + 1) * w - w * 0.28f, 0.0f, w * 0.56f, h * 0.61f }, true });
    }
    white.insert (white.end(), black.begin(), black.end());
    return white;
}

int PianoKeyboard::noteAt (juce::Point<float> p) const
{
    const auto k = keys();
    for (auto it = k.rbegin(); it != k.rend(); ++it)       // primero las negras
        if (it->r.contains (p)) return it->note;
    return -1;
}

bool PianoKeyboard::isDown (int note) const { return state.isNoteOnForChannels (0xffff, note); }

void PianoKeyboard::paint (juce::Graphics& g)
{
    for (const auto& k : keys())
    {
        const bool down = isDown (k.note);
        auto r = k.r.reduced (k.black ? 0.0f : 0.8f, 0.0f);
        if (! k.black)
        {
            g.setGradientFill ({ down ? theme::gold.darker (0.15f) : juce::Colour (0xffd9cfc0), 0, r.getY(),
                                 down ? theme::amber            : juce::Colour (0xfffbf5ea), 0, r.getBottom(), false });
            g.fillRoundedRectangle (r, 3.0f);
            g.setColour (juce::Colour (0xffa89c8a));
            g.fillRect (r.getX() + 1, r.getBottom() - (down ? 3.0f : 8.0f), r.getWidth() - 2, 1.5f);
            if (k.note % 12 == 0)
            {
                g.setColour (juce::Colour (0xff6d6254));
                g.setFont (theme::font (12.0f));
                g.drawText ("C" + juce::String (k.note / 12 - 1), r.withTrimmedBottom (10), juce::Justification::centredBottom);
            }
        }
        else
        {
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.fillRoundedRectangle (r.translated (3, 3), 3.0f);
            g.setColour (juce::Colour (0xff0b0a0a));
            g.fillRoundedRectangle (r, 3.0f);
            g.setGradientFill ({ down ? theme::gold.darker (0.5f) : juce::Colour (0xff3a3735), r.getX(), r.getY(),
                                 down ? theme::gold               : juce::Colour (0xff151413), r.getX(), r.getBottom(), false });
            g.fillRoundedRectangle (r.reduced (3.0f, 0).withTrimmedBottom (down ? 5.0f : 11.0f), 2.0f);
        }
    }
    g.setGradientFill ({ juce::Colours::black.withAlpha (0.6f), 0, 0, juce::Colours::transparentBlack, 0, 9, false });
    g.fillRect (0, 0, getWidth(), 9);
}

void PianoKeyboard::play (juce::Point<float> p)
{
    const int note = noteAt (p);
    if (note == mouseNote) return;
    stop();
    if (note >= 0 && note < 128)
    {
        // mas abajo en la tecla = mas fuerte
        const float velocity = juce::jlimit (0.25f, 1.0f, 0.3f + 0.7f * p.y / (float) getHeight());
        state.noteOn (1, note, velocity);
        mouseNote = note;
    }
    repaint();
}

void PianoKeyboard::stop()
{
    if (mouseNote >= 0) state.noteOff (1, mouseNote, 0.0f);
    mouseNote = -1;
}

void PianoKeyboard::mouseDown (const juce::MouseEvent& e) { play (e.position); }
void PianoKeyboard::mouseDrag (const juce::MouseEvent& e) { play (e.position); }
void PianoKeyboard::mouseUp (const juce::MouseEvent&)     { stop(); repaint(); }

void PianoKeyboard::timerCallback()
{
    juce::uint64 lo = 0, hi = 0;
    for (int n = 0; n < 64; ++n)
    {
        if (isDown (n))      lo |= 1ull << n;
        if (isDown (n + 64)) hi |= 1ull << n;
    }
    if (lo != lastMaskLo || hi != lastMaskHi) { lastMaskLo = lo; lastMaskHi = hi; repaint(); }
}
