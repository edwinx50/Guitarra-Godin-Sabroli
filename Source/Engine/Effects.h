#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <vector>

namespace sabroli
{
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    std::array<float, 2> z1 {}, z2 {};
    void reset() { z1 = {}; z2 = {}; }
    inline float process (float x, int ch) noexcept
    {
        const float y = b0 * x + z1[(size_t) ch];
        z1[(size_t) ch] = b1 * x - a1 * y + z2[(size_t) ch];
        z2[(size_t) ch] = b2 * x - a2 * y;
        return y;
    }
    void lowPass (double sr, double f, double q);
    void bandPass (double sr, double f, double q);
    void peak (double sr, double f, double q, double db);
    void shelf (double sr, double f, double db, bool high);
private:
    void set (double B0, double B1, double B2, double A0, double A1, double A2);
};

struct FxSettings
{
    float body = 0.45f, tone = 0.5f, bass = 0, mid = 0, treble = 0, chorus = 0;
    float delay = 0.2f, delayMs = 360, delayFb = 0.3f, reverb = 0.3f, room = 0.55f, volumeDb = 0;
};

class Effects
{
public:
    void prepare (double sampleRate);
    void reset();
    void process (float* left, float* right, int numSamples, const FxSettings&);

private:
    double sr = 44100.0;
    std::array<Biquad, 5> bodyModes;
    Biquad toneLp, low, mids, high;
    std::array<std::vector<float>, 2> delayBuf, chorusBuf;
    int delayPos = 0, chorusPos = 0;
    float delaySamples = 0.0f, fbL = 0.0f, fbR = 0.0f;
    double phase = 0.0;
    juce::SmoothedValue<float> gain, delayMix, chorusMix, bodyMix;
    juce::Reverb reverb;
    bool first = true;
};
}
