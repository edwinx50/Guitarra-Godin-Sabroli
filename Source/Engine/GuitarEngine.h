#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <vector>

namespace sabroli
{
struct VoiceSettings
{
    float tone = 0.5f, attackMs = 2.0f, release = 0.35f, sustain = 1.0f;
    float pluck = 0.2f, bright = 0.5f, noise = 0.25f, width = 0.45f, tuning = 440.0f;
};

// Una polarizacion de la cuerda: linea de retardo + filtro de perdidas + allpass de afinacion.
class StringLoop
{
public:
    void prepare (int size)                 { buf.assign ((size_t) size, 0.0f); reset(); }
    void reset()                            { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; lp = apX = apY = 0.0f; }
    void tune (double sr, double freq, float damping);
    void setDecay (double freq, double t60);
    void excite (const std::vector<float>& shape, int n);
    int period() const                      { return delay + 1; }

    inline float tick() noexcept
    {
        const int size = (int) buf.size();
        int r = w - delay; if (r < 0) r += size;
        const float x = buf[(size_t) r];
        const float y = ap * x + apX - ap * apY;        // retardo fraccionario
        apX = x; apY = y;
        lp = (1.0f - a) * y + a * lp;                   // perdidas en agudos
        buf[(size_t) w] = lp * gain;
        if (++w >= size) w = 0;
        return x;
    }

private:
    std::vector<float> buf;
    int w = 0, delay = 100;
    float a = 0.2f, ap = 0.0f, lp = 0.0f, apX = 0.0f, apY = 0.0f, gain = 0.99f, lossAtF0 = 1.0f;
};

class GuitarEngine
{
public:
    static constexpr int numVoices = 32;
    void prepare (double sampleRate);
    void reset();
    void setSettings (const VoiceSettings& s);
    void handleMidi (const juce::MidiMessage& m);
    void render (float* left, float* right, int numSamples);   // suma a los buffers
    int activeVoices() const;

private:
    struct Voice
    {
        StringLoop s1, s2;
        bool active = false, held = false, sustained = false;
        int note = -1; juce::uint64 age = 0;
        float env = 0.0f, envStep = 1.0f, panL = 0.7f, panR = 0.7f, level = 0.0f;
        float noiseAmp = 0.0f, noiseDecay = 0.99f, n1 = 0.0f, n2 = 0.0f;
    };

    void noteOn (int note, float velocity);
    void noteOff (int note);
    void releaseVoice (Voice&);
    void retune (Voice&);
    void updateDecay (Voice&);
    double frequencyOf (int note) const;

    double sr = 44100.0;
    std::array<Voice, numVoices> voices;
    std::vector<float> shape, tmp;
    VoiceSettings settings;
    juce::Random random { 0x5ab701 };
    juce::uint64 counter = 0;
    bool pedal = false;
    float bend = 0.0f;
};
}
