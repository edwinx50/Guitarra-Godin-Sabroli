// Pruebas automaticas: audio real, afinacion, presets, parametros, estado, MIDI e interfaz.
// Uso: SabroliTests [carpeta_de_salida]
#include "../Source/PluginProcessor.h"
#include "../Source/UI/PluginEditor.h"
#include <cstdio>

using namespace sabroli;
static int failures = 0;
static void check (bool ok, const juce::String& what)
{
    std::printf ("[%s] %s\n", ok ? "OK" : "FALLO", what.toRawUTF8());
    if (! ok) ++failures;
}
static constexpr double sr = 48000.0;
using Audio = juce::AudioBuffer<float>;

static Audio render (SabroliProcessor& p, juce::MidiBuffer midi, double seconds)
{
    const int total = (int) (seconds * sr), block = 256;
    Audio out (2, total);
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = juce::jmin (block, total - pos);
        Audio b (2, n);
        juce::MidiBuffer m; m.addEvents (midi, pos, n, -pos);
        p.processBlock (b, m);
        for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, b, c, 0, n);
    }
    return out;
}
static juce::MidiBuffer notes (std::initializer_list<int> list, float vel = 0.8f, double off = 0.8)
{
    juce::MidiBuffer m;
    for (int n : list)
    {
        m.addEvent (juce::MidiMessage::noteOn (1, n, vel), 0);
        m.addEvent (juce::MidiMessage::noteOff (1, n), (int) (off * sr));
    }
    return m;
}
static Audio play (SabroliProcessor& p, std::initializer_list<int> list, float vel = 0.8f, double secs = 1.5, double off = 0.8)
{
    p.prepareToPlay (sr, 256);
    return render (p, notes (list, vel, off), secs);
}
static float rms (const Audio& a, double from = 0, double to = -1)
{
    const int s = (int) (from * sr), e = to < 0 ? a.getNumSamples() : (int) (to * sr);
    return 0.5f * (a.getRMSLevel (0, s, e - s) + a.getRMSLevel (1, s, e - s));
}
static bool finite (const Audio& a)
{
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < a.getNumSamples(); ++i)
            if (! std::isfinite (a.getSample (c, i)) || std::abs (a.getSample (c, i)) > 1.0f) return false;
    return true;
}
static float difference (const Audio& a, const Audio& b)
{
    double d = 0, e = 0;
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < a.getNumSamples(); ++i)
        {
            const float x = a.getSample (c, i), y = b.getSample (c, i);
            d += (x - y) * (x - y); e += x * x + y * y;
        }
    return (float) std::sqrt (d / (e + 1.0e-12));
}
// frecuencia fundamental por autocorrelacion
static double pitch (const Audio& a, double expected)
{
    const int start = (int) (0.15 * sr), len = 16384;
    const float* x = a.getReadPointer (0) + start;
    auto corr = [x, len] (int lag) { double s = 0; for (int i = 0; i < len; ++i) s += x[i] * x[i + lag]; return s; };
    const int lo = (int) (sr / expected * 0.94), hi = (int) (sr / expected * 1.06) + 1;
    int best = lo; double bv = -1e30;
    for (int l = lo; l <= hi; ++l) { const double v = corr (l); if (v > bv) { bv = v; best = l; } }
    const double l = corr (best - 1), r = corr (best + 1);
    return sr / (best + 0.5 * (l - r) / (l - 2 * bv + r));
}
static void set (SabroliProcessor& p, int i, float v)
{
    auto* q = p.apvts.getParameter (paramInfo[i].id);
    q->setValueNotifyingHost (q->convertTo0to1 (v));
}
static float get (SabroliProcessor& p, int i) { return p.apvts.getRawParameterValue (paramInfo[i].id)->load(); }
static void writeWav (const juce::File& f, const Audio& a)
{
    f.deleteFile();
    juce::MemoryOutputStream m;
    const int bytes = a.getNumSamples() * 4;
    m.write ("RIFF", 4); m.writeInt (36 + bytes); m.write ("WAVEfmt ", 8); m.writeInt (16);
    m.writeShort (1); m.writeShort (2); m.writeInt ((int) sr); m.writeInt ((int) sr * 4); m.writeShort (4); m.writeShort (16);
    m.write ("data", 4); m.writeInt (bytes);
    for (int i = 0; i < a.getNumSamples(); ++i)
        for (int c = 0; c < 2; ++c) m.writeShort ((short) juce::roundToInt (juce::jlimit (-1.0f, 1.0f, a.getSample (c, i)) * 32767.0f));
    f.replaceWithData (m.getData(), m.getDataSize());
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "salida");
    out.createDirectory();
    SabroliProcessor p;

    check (p.getNumPrograms() == 30, "30 presets");
    std::vector<Audio> sounds;
    float quietest = 1, loudest = 0; bool allFinite = true;
    for (int i = 0; i < 30; ++i)
    {
        p.loadFactoryPreset (i);
        sounds.push_back (play (p, { 40, 47, 52, 56, 59, 64 }, 0.8f, 1.5));
        allFinite = allFinite && finite (sounds.back());
        const float level = rms (sounds.back(), 0, 0.6);
        quietest = juce::jmin (quietest, level); loudest = juce::jmax (loudest, level);
    }
    std::printf ("     nivel RMS entre presets: %.3f .. %.3f\n", quietest, loudest);
    check (allFinite, "los 30 presets: sin NaN ni recorte");
    check (quietest > 0.02f, "los 30 presets suenan");
    float closest = 10; int ca = 0, cb = 0;
    for (int i = 0; i < 30; ++i)
        for (int j = i + 1; j < 30; ++j)
        {
            const float d = difference (sounds[(size_t) i], sounds[(size_t) j]);
            if (d < closest) { closest = d; ca = i; cb = j; }
        }
    std::printf ("     par mas parecido: %d y %d (diferencia %.2f)\n", ca + 1, cb + 1, closest);
    check (closest > 0.15f, "no hay dos presets con el mismo sonido");

    p.loadFactoryPreset (9);
    for (int i : { pReverb, pDelay, pChorus, pWidth }) set (p, i, 0);
    double worst = 0;
    for (int n : { 40, 45, 52, 57, 64, 69, 76, 81 })
        for (float a4 : { 432.0f, 440.0f })
        {
            set (p, pTuning, a4);
            const double f = a4 * std::pow (2.0, (n - 69) / 12.0);
            const double cents = 1200.0 * std::log2 (pitch (play (p, { n }, 0.7f, 1.0, 0.9), f) / f);
            worst = juce::jmax (worst, std::abs (cents));
        }
    std::printf ("     error maximo de afinacion: %.2f cents\n", worst);
    check (worst < 5.0, "afinacion correcta a 432 y 440 Hz");

    // cada parametro cambia la senal
    for (int i = 0; i < numParams; ++i)
    {
        p.loadFactoryPreset (0);
        for (int j = 0; j < numParams; ++j) set (p, j, paramInfo[j].def);
        set (p, pDelayTime, 250);
        set (p, i, paramInfo[i].min); const auto a = play (p, { 45, 57 }, 0.8f, 2.0);
        set (p, i, paramInfo[i].max); const auto b = play (p, { 45, 57 }, 0.8f, 2.0);
        const float d = difference (a, b);
        check (d > 0.01f && finite (b), juce::String ("parametro activo: ") + paramInfo[i].id + "  (dif " + juce::String (d, 3) + ")");
    }

    p.loadFactoryPreset (0); set (p, pTuning, 440);
    const auto soft = play (p, { 52 }, 0.2f), hard = play (p, { 52 }, 1.0f);
    check (rms (hard, 0, 0.3) > 1.5f * rms (soft, 0, 0.3), "la velocidad cambia la intensidad");
    set (p, pReverb, 0); set (p, pDelay, 0);
    const auto released = play (p, { 45 }, 0.8f, 3.0, 0.3);
    check (rms (released, 1.5, 2.0) < 0.05f * rms (released, 0, 0.3), "note off apaga la nota");
    {
        p.prepareToPlay (sr, 256);
        juce::MidiBuffer m = notes ({ 45 }, 0.8f, 0.3);
        m.addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), 0);
        check (rms (render (p, m, 2.0), 1.0, 1.5) > 0.005f, "pedal de sustain mantiene la nota");
        p.prepareToPlay (sr, 256); p.setMidiEnabled (false);
        check (rms (render (p, notes ({ 52 }), 0.5)) < 1.0e-5f, "MIDI OFF ignora la entrada externa");
        p.keyboardState.noteOn (1, 52, 0.8f);
        check (rms (render (p, {}, 0.5)) > 0.005f, "el teclado en pantalla suena");
        p.keyboardState.noteOff (1, 52, 0);
        p.setMidiEnabled (true);
        p.prepareToPlay (sr, 256);
        juce::MidiBuffer many; for (int n = 30; n < 100; ++n) many.addEvent (juce::MidiMessage::noteOn (1, n, 1.0f), n);
        check (finite (render (p, many, 0.5)), "70 notas a la vez: polifonia sin recorte digital");
    }
    for (double rate : { 44100.0, 96000.0, 192000.0 })
    {
        p.prepareToPlay (rate, 512);
        Audio b (2, 512); auto m = notes ({ 28, 64, 100 }, 1.0f, 0.001); p.processBlock (b, m);
        check (finite (b) && b.getMagnitude (0, 512) > 0.0f, "funciona a " + juce::String (rate) + " Hz");
    }

    // estado
    p.loadFactoryPreset (21); set (p, pBass, 7.5f); set (p, pTuning, 432); p.octave = 1; p.setMidiEnabled (false);
    juce::MemoryBlock state; p.getStateInformation (state);
    SabroliProcessor q; q.setStateInformation (state.getData(), (int) state.getSize());
    bool same = q.getCurrentProgram() == 21 && q.octave == 1 && ! q.isMidiEnabled();
    for (int i = 0; i < numParams; ++i) same = same && std::abs (get (p, i) - get (q, i)) < 0.02f;
    q.setCurrentProgram (21);                      // no debe pisar los cambios restaurados
    check (same && std::abs (get (q, pBass) - 7.5f) < 0.02f, "guardar y recuperar el estado del plugin");
    const auto file = out.getChildFile ("prueba.gsp");
    check (p.saveUserPreset (file), "guardar preset de usuario");
    q.loadFactoryPreset (0);
    check (q.loadUserPreset (file) && std::abs (get (q, pBass) - 7.5f) < 0.02f && q.presetDisplayName() == "prueba", "cargar preset de usuario");
    file.deleteFile();
    check (p.getName() == juce::String::fromUTF8 ("Guitarra Godin Sábroli"), "nombre del plugin con tilde");

    // demostracion de audio: arpegios y acordes con 5 presets
    {
        const int demo[] = { 0, 3, 7, 21, 29 };
        Audio all (2, (int) (sr * 8.0) * 5);
        SabroliProcessor d;
        for (int k = 0; k < 5; ++k)
        {
            d.loadFactoryPreset (demo[k]); d.prepareToPlay (sr, 256);
            juce::MidiBuffer m;
            auto add = [&m] (int n, double t, double len, float v)
            {
                m.addEvent (juce::MidiMessage::noteOn (1, n, v), (int) (t * sr));
                m.addEvent (juce::MidiMessage::noteOff (1, n), (int) ((t + len) * sr));
            };
            const int arp[] = { 45, 52, 57, 60, 64, 60, 57, 52, 40, 47, 52, 56, 59, 64, 68, 71 };
            for (int i = 0; i < 16; ++i) add (arp[i], 0.1 + i * 0.28, 0.9, i % 4 == 0 ? 0.85f : 0.6f);
            const int chord[] = { 45, 52, 57, 60, 64, 69 };
            for (int i = 0; i < 6; ++i) add (chord[i], 4.8 + i * 0.03, 2.0, 0.75f);
            const auto a = render (d, m, 8.0);
            for (int c = 0; c < 2; ++c) all.copyFrom (c, k * a.getNumSamples(), a, c, 0, a.getNumSamples());
        }
        writeWav (out.getChildFile ("demo_5_presets.wav"), all);
    }

    // interfaz
    {
        p.setMidiEnabled (true); p.octave = 0; p.editorWidth = 1536;
        p.loadFactoryPreset (0); set (p, pTuning, 440);
        std::unique_ptr<SabroliEditor> ed (dynamic_cast<SabroliEditor*> (p.createEditor()));
        check (ed != nullptr, "se crea la interfaz");
        auto shot = [&] (const char* name)
        {
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds());
            auto f = out.getChildFile (name); f.deleteFile();
            juce::FileOutputStream s (f); juce::PNGImageFormat().writeImageToStream (img, s);
        };
        shot ("interfaz.png");
        auto& k = ed->getView().getKeyboard();
        const float w = (float) k.getWidth() / PianoKeyboard::numWhite;
        check (k.noteAt ({ w * 0.3f, 120 }) == 36 && k.noteAt ({ w, 20 }) == 37 && k.noteAt ({ w * 7.5f, 120 }) == 48,
               "cada tecla corresponde a su nota");
        p.prepareToPlay (sr, 256);
        for (int n : { 48, 52, 55, 61 }) p.keyboardState.noteOn (1, n, 0.8f);
        shot ("interfaz_teclas.png");
        ed->getView().showSettings (true); shot ("interfaz_ajustes.png");
        ed->setSize (768, 512); ed->getView().showSettings (false); shot ("interfaz_pequena.png");
    }

    std::printf ("\n%s (%d fallos)\n", failures == 0 ? "TODAS LAS PRUEBAS PASAN" : "HAY FALLOS", failures);
    return failures == 0 ? 0 : 1;
}
