#include "GuitarEngine.h"
#include <cmath>

namespace sabroli
{
static constexpr double twoPi = juce::MathConstants<double>::twoPi;

void StringLoop::tune (double sr, double freq, float damping)
{
    a = damping;
    const double om = twoPi * freq / sr;
    const double lpDelay = std::atan2 (a * std::sin (om), 1.0 - a * std::cos (om)) / om;
    const double total = sr / freq - lpDelay;
    delay = juce::jlimit (2, (int) buf.size() - 2, (int) std::floor (total - 0.1));
    const double frac = juce::jlimit (0.1, 1.2, total - delay);
    ap = (float) (std::sin ((1.0 - frac) * om * 0.5) / std::sin ((1.0 + frac) * om * 0.5));
    lossAtF0 = (float) ((1.0 - a) / std::sqrt (1.0 + a * a - 2.0 * a * std::cos (om)));
}

void StringLoop::setDecay (double freq, double t60)
{
    const double perPeriod = std::pow (0.001, 1.0 / juce::jmax (1.0, t60 * freq));
    gain = (float) juce::jmin (0.99996, perPeriod / lossAtF0);
}

void StringLoop::excite (const std::vector<float>& shape, int n)
{
    reset();
    const int size = (int) buf.size();
    for (int i = 0; i < n; ++i)
        buf[(size_t) ((size - n + i) % size)] = shape[(size_t) i];
}

void GuitarEngine::prepare (double sampleRate)
{
    sr = sampleRate;
    const int size = (int) (sr / 12.0) + 8;      // admite hasta ~12 Hz
    for (auto& v : voices) { v.s1.prepare (size); v.s2.prepare (size); }
    shape.assign ((size_t) size, 0.0f);
    tmp.assign ((size_t) size, 0.0f);
    reset();
}

void GuitarEngine::reset()
{
    for (auto& v : voices) { v.s1.reset(); v.s2.reset(); v.active = false; }
    pedal = false; bend = 0.0f;
}

double GuitarEngine::frequencyOf (int note) const
{
    const double f = settings.tuning * std::pow (2.0, (note - 69 + bend) / 12.0);
    return juce::jlimit (16.0, sr * 0.22, f);
}

void GuitarEngine::retune (Voice& v)
{
    const double f = frequencyOf (v.note);
    // nylon: agudos amortiguados; las notas altas usan menos filtrado para no apagarse
    const float height = juce::jlimit (0.0f, 1.0f, (float) (v.note - 40) / 56.0f);
    const float damping = (0.62f - 0.52f * settings.bright) * (1.0f - 0.7f * height);
    v.s1.tune (sr, f, damping);
    v.s2.tune (sr, f * 1.0007, juce::jmin (0.8f, damping + 0.06f));
    updateDecay (v);
}

void GuitarEngine::updateDecay (Voice& v)
{
    const double f = frequencyOf (v.note);
    double t60 = 5.5 * std::pow (110.0 / f, 0.4) * settings.sustain;
    if (! v.held && ! v.sustained) t60 = juce::jmin (t60, (double) settings.release);
    v.s1.setDecay (f, t60);
    v.s2.setDecay (f, t60 * 0.65);
}

void GuitarEngine::setSettings (const VoiceSettings& s)
{
    const bool pitch = std::abs (s.tuning - settings.tuning) > 0.001f || std::abs (s.bright - settings.bright) > 0.001f;
    const bool decay = std::abs (s.sustain - settings.sustain) > 0.001f || std::abs (s.release - settings.release) > 0.001f;
    settings = s;
    for (auto& v : voices)
        if (v.active) { if (pitch) retune (v); else if (decay) updateDecay (v); }
}

void GuitarEngine::noteOn (int note, float velocity)
{
    // Volver a pulsar la misma nota apaga la anterior, como en una cuerda real
    for (auto& v : voices)
        if (v.active && v.note == note) { v.held = v.sustained = false; v.s1.setDecay (frequencyOf (note), 0.06); v.s2.setDecay (frequencyOf (note), 0.06); }

    Voice* target = nullptr;
    for (auto& v : voices) if (! v.active) { target = &v; break; }
    if (target == nullptr)
    {
        auto score = [] (const Voice& v) { return (v.held ? 1000000000ull * 1000 : 0ull) + v.age; };
        target = &voices[0];
        for (auto& v : voices) if (score (v) < score (*target)) target = &v;
    }

    Voice& v = *target;
    v.note = note; v.active = v.held = true; v.sustained = false; v.age = ++counter;
    v.s1.reset(); v.s2.reset();
    retune (v);

    const int n = v.s1.period();
    const float vel = juce::jlimit (0.02f, 1.0f, velocity);

    // Forma de la pulsacion: desplazamiento triangular (yema) + ruido (una) segun la velocidad
    const float pos = settings.pluck;
    const float nail = 0.12f + 0.55f * vel * vel;
    for (int i = 0; i < n; ++i)
    {
        const float t = (float) i / (float) n;
        const float tri = t < pos ? t / pos : (1.0f - t) / (1.0f - pos);
        tmp[(size_t) i] = tri * 2.0f - 1.0f + nail * (random.nextFloat() * 2.0f - 1.0f);
    }
    // peine de posicion de pulsacion
    const int comb = juce::jmax (1, (int) (pos * (float) n));
    for (int i = 0; i < n; ++i)
        shape[(size_t) i] = tmp[(size_t) i] - 0.5f * tmp[(size_t) ((i + n - comb) % n)];
    // filtro paso bajo dependiente de velocidad y tono
    const double cutoff = juce::jmin (sr * 0.45, 600.0 + 7000.0 * std::pow ((double) vel, 1.6) * (0.35 + 1.3 * settings.tone)
                                                   + 2000.0 * settings.bright);
    const float k = (float) (1.0 - std::exp (-twoPi * cutoff / sr));
    float z = 0.0f;
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < n; ++i) { z += k * (shape[(size_t) i] - z); if (pass == 1) shape[(size_t) i] = z; }
    // sin componente continua y nivel normalizado
    float mean = 0.0f; for (int i = 0; i < n; ++i) mean += shape[(size_t) i];
    mean /= (float) n;
    float energy = 0.0f;
    for (int i = 0; i < n; ++i) { shape[(size_t) i] -= mean; energy += shape[(size_t) i] * shape[(size_t) i]; }
    const float amp = (0.06f + 0.22f * std::pow (vel, 1.3f)) / (std::sqrt (energy / (float) n) + 1.0e-6f);
    for (int i = 0; i < n; ++i) shape[(size_t) i] *= amp;

    v.s1.excite (shape, n);
    v.s2.excite (shape, n);

    v.env = 0.0f;
    v.envStep = (float) (1.0 / juce::jmax (1.0, settings.attackMs * 0.001 * sr));
    const float pan = juce::jlimit (-0.8f, 0.8f, (float) (note - 60) / 30.0f) * settings.width;
    v.panL = std::sqrt (0.5f * (1.0f - pan));
    v.panR = std::sqrt (0.5f * (1.0f + pan));
    v.level = 1.0f;
    v.noiseAmp = settings.noise * vel * 0.09f;
    v.noiseDecay = (float) std::exp (-1.0 / (0.007 * sr));
    v.n1 = v.n2 = 0.0f;
}

void GuitarEngine::releaseVoice (Voice& v)
{
    v.held = v.sustained = false;
    updateDecay (v);
}

void GuitarEngine::noteOff (int note)
{
    for (auto& v : voices)
        if (v.active && v.held && v.note == note)
        {
            v.held = false;
            if (pedal) v.sustained = true; else releaseVoice (v);
        }
}

void GuitarEngine::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())            noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())      noteOff (m.getNoteNumber());
    else if (m.isSustainPedalOn())  pedal = true;
    else if (m.isSustainPedalOff())
    {
        pedal = false;
        for (auto& v : voices) if (v.active && v.sustained) releaseVoice (v);
    }
    else if (m.isAllSoundOff())  reset();
    else if (m.isAllNotesOff())  { pedal = false; for (auto& v : voices) if (v.active) releaseVoice (v); }
    else if (m.isPitchWheel())
    {
        bend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f;
        for (auto& v : voices) if (v.active) retune (v);
    }
}

void GuitarEngine::render (float* left, float* right, int numSamples)
{
    const float spread = 0.35f * settings.width;
    for (auto& v : voices)
    {
        if (! v.active) continue;
        float peak = 0.0f;
        for (int i = 0; i < numSamples; ++i)
        {
            const float a = v.s1.tick(), b = v.s2.tick();
            float click = 0.0f;
            if (v.noiseAmp > 1.0e-5f)
            {
                const float white = random.nextFloat() * 2.0f - 1.0f;
                v.n1 += 0.45f * (white - v.n1);
                v.n2 += 0.08f * (v.n1 - v.n2);
                click = (v.n1 - v.n2) * v.noiseAmp;
                v.noiseAmp *= v.noiseDecay;
            }
            v.env = juce::jmin (1.0f, v.env + v.envStep);
            const float mono = (0.62f * a + 0.38f * b) * v.env + click;
            const float side = (a - b) * spread * v.env;
            left[i]  += mono * v.panL + side;
            right[i] += mono * v.panR - side;
            peak = juce::jmax (peak, std::abs (a), std::abs (b));
        }
        v.level = juce::jmax (peak, v.level * 0.5f);
        if (v.env >= 1.0f && v.level < 2.0e-5f) v.active = false;
    }
}

int GuitarEngine::activeVoices() const
{
    int n = 0; for (auto& v : voices) n += v.active ? 1 : 0; return n;
}
}
