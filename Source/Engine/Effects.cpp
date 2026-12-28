#include "Effects.h"
#include <cmath>

namespace sabroli
{
static constexpr double pi = juce::MathConstants<double>::pi;

void Biquad::set (double B0, double B1, double B2, double A0, double A1, double A2)
{
    b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0);
    a1 = (float) (A1 / A0); a2 = (float) (A2 / A0);
}
void Biquad::lowPass (double sr, double f, double q)
{
    const double w = 2 * pi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
    set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
}
void Biquad::bandPass (double sr, double f, double q)
{
    const double w = 2 * pi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
    set (al, 0, -al, 1 + al, -2 * c, 1 - al);
}
void Biquad::peak (double sr, double f, double q, double db)
{
    const double A = std::pow (10.0, db / 40), w = 2 * pi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
    set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
}
void Biquad::shelf (double sr, double f, double db, bool isHigh)
{
    const double A = std::pow (10.0, db / 40), w = 2 * pi * f / sr, c = std::cos (w);
    const double al = std::sin (w) / 2 * std::sqrt (2.0), s = 2 * std::sqrt (A) * al;
    const double k = isHigh ? -1.0 : 1.0;
    set (A * ((A + 1) - k * (A - 1) * c + s), k * 2 * A * ((A - 1) - k * (A + 1) * c), A * ((A + 1) - k * (A - 1) * c - s),
         (A + 1) + k * (A - 1) * c + s, k * -2 * ((A - 1) + k * (A + 1) * c), (A + 1) + k * (A - 1) * c - s);
}

void Effects::prepare (double sampleRate)
{
    sr = sampleRate;
    for (auto& d : delayBuf)  d.assign ((size_t) (sr * 1.2), 0.0f);
    for (auto& d : chorusBuf) d.assign ((size_t) (sr * 0.05), 0.0f);
    const double f[] = { 102, 204, 390, 620, 1150 };
    const double q[] = { 9, 7, 5, 4, 3 };
    for (size_t i = 0; i < bodyModes.size(); ++i) bodyModes[i].bandPass (sr, f[i], q[i]);
    for (auto* s : { &gain, &delayMix, &chorusMix, &bodyMix }) s->reset (sr, 0.03);
    reverb.setSampleRate (sr);
    reset();
}

void Effects::reset()
{
    for (auto& d : delayBuf)  std::fill (d.begin(), d.end(), 0.0f);
    for (auto& d : chorusBuf) std::fill (d.begin(), d.end(), 0.0f);
    for (auto& b : bodyModes) b.reset();
    toneLp.reset(); low.reset(); mids.reset(); high.reset();
    reverb.reset();
    fbL = fbR = 0.0f; delayPos = chorusPos = 0; first = true;
}

static inline float readFrac (const std::vector<float>& b, int writePos, float delay)
{
    const int size = (int) b.size();
    float p = (float) writePos - delay; while (p < 0) p += (float) size;
    const int i = (int) p; const float f = p - (float) i;
    return b[(size_t) (i % size)] * (1.0f - f) + b[(size_t) ((i + 1) % size)] * f;
}

void Effects::process (float* left, float* right, int n, const FxSettings& s)
{
    toneLp.lowPass (sr, juce::jmin (sr * 0.45, 900.0 * std::pow (2.0, s.tone * 4.2)), 0.65);
    low.shelf (sr, 180.0, s.bass, false);
    mids.peak (sr, 850.0, 0.8, s.mid);
    high.shelf (sr, 3200.0, s.treble, true);

    const float g = juce::Decibels::decibelsToGain (s.volumeDb, -60.0f);
    const float targetDelay = (float) (s.delayMs * 0.001 * sr);
    if (first)
    {
        gain.setCurrentAndTargetValue (g); delayMix.setCurrentAndTargetValue (s.delay);
        chorusMix.setCurrentAndTargetValue (s.chorus); bodyMix.setCurrentAndTargetValue (s.body);
        delaySamples = targetDelay; first = false;
    }
    gain.setTargetValue (g); delayMix.setTargetValue (s.delay);
    chorusMix.setTargetValue (s.chorus); bodyMix.setTargetValue (s.body);

    const int dSize = (int) delayBuf[0].size(), cSize = (int) chorusBuf[0].size();
    for (int i = 0; i < n; ++i)
    {
        float l = left[i], r = right[i];

        const float body = bodyMix.getNextValue();
        float bl = 0, br = 0;
        for (auto& m : bodyModes) { bl += m.process (l, 0); br += m.process (r, 1); }
        l += bl * body * 1.8f; r += br * body * 1.8f;

        l = high.process (mids.process (low.process (toneLp.process (l, 0), 0), 0), 0);
        r = high.process (mids.process (low.process (toneLp.process (r, 1), 1), 1), 1);

        const float ch = chorusMix.getNextValue();
        chorusBuf[0][(size_t) chorusPos] = l; chorusBuf[1][(size_t) chorusPos] = r;
        phase += 2 * pi * 0.7 / sr; if (phase > 2 * pi) phase -= 2 * pi;
        const float dl = (float) (sr * (0.012 + 0.004 * std::sin (phase)));
        const float dr = (float) (sr * (0.015 + 0.004 * std::cos (phase)));
        l = l * (1.0f - 0.35f * ch) + readFrac (chorusBuf[0], chorusPos, dl) * 0.6f * ch;
        r = r * (1.0f - 0.35f * ch) + readFrac (chorusBuf[1], chorusPos, dr) * 0.6f * ch;
        chorusPos = (chorusPos + 1) % cSize;

        delaySamples += 0.0005f * (targetDelay - delaySamples);
        const float el = readFrac (delayBuf[0], delayPos, delaySamples);
        const float er = readFrac (delayBuf[1], delayPos, delaySamples * 1.015f);
        fbL += 0.4f * (el - fbL); fbR += 0.4f * (er - fbR);    // ecos mas calidos
        delayBuf[0][(size_t) delayPos] = l + fbR * s.delayFb;  // realimentacion cruzada
        delayBuf[1][(size_t) delayPos] = r + fbL * s.delayFb;
        delayPos = (delayPos + 1) % dSize;
        const float dm = delayMix.getNextValue() * 0.8f;
        left[i] = l + fbL * dm;
        right[i] = r + fbR * dm;
    }

    juce::Reverb::Parameters p;
    p.roomSize = 0.3f + 0.65f * s.room;
    p.damping = 0.45f;
    p.width = 1.0f;
    p.dryLevel = 0.5f;               // ganancia unitaria en juce::Reverb
    p.wetLevel = s.reverb * 0.4f;
    reverb.setParameters (p);
    reverb.processStereo (left, right, n);

    auto limit = [] (float x)        // transparente hasta -3 dB, despues satura suave
    {
        const float t = 0.7f, m = std::abs (x);
        return m <= t ? x : std::copysign (t + (1.0f - t) * std::tanh ((m - t) / (1.0f - t)), x);
    };
    for (int i = 0; i < n; ++i)
    {
        const float v = gain.getNextValue() * 0.82f;
        left[i] = limit (left[i] * v);
        right[i] = limit (right[i] * v);
    }
}
}
