#include "PluginEditor.h"
#include "BinaryData.h"

using namespace sabroli;

static juce::String utf (const char* s) { return juce::String::fromUTF8 (s); }

void IconButton::paintButton (juce::Graphics& g, bool over, bool isDown)
{
    auto r = getLocalBounds().toFloat();
    const auto c = r.getCentre();
    const auto ink = over ? theme::amber : theme::white;
    g.setColour (ink);

    if (icon == info)
    {
        g.drawEllipse (juce::Rectangle<float> (33, 33).withCentre (c), 2.4f);
        g.fillEllipse (c.x - 2.5f, c.y - 10, 5, 5);
        g.fillRect (c.x - 1.75f, c.y - 2, 3.5f, 12.0f);
        return;
    }
    if (icon != up && icon != down)
        theme::frame (g, r, 8.0f, juce::Colour (isDown ? 0xff101010 : 0xff2a2826), juce::Colour (0xff151413));
    else
        theme::frame (g, r, 5.0f, juce::Colour (0xff2a2826), juce::Colour (0xff151413));
    g.setColour (ink);

    juce::Path p;
    const juce::PathStrokeType thick (4.0f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded);
    switch (icon)
    {
        case previous: p.startNewSubPath (c.x + 5, c.y - 9); p.lineTo (c.x - 5, c.y); p.lineTo (c.x + 5, c.y + 9); g.strokePath (p, thick); break;
        case next:     p.startNewSubPath (c.x - 5, c.y - 9); p.lineTo (c.x + 5, c.y); p.lineTo (c.x - 5, c.y + 9); g.strokePath (p, thick); break;
        case save:
            p.startNewSubPath (c.x - 14, c.y - 14); p.lineTo (c.x + 8, c.y - 14); p.lineTo (c.x + 14, c.y - 8);
            p.lineTo (c.x + 14, c.y + 14); p.lineTo (c.x - 14, c.y + 14); p.closeSubPath();
            p.addRectangle (c.x - 8, c.y - 14, 14, 9);
            p.addRectangle (c.x - 9, c.y + 2, 18, 12);
            g.strokePath (p, juce::PathStrokeType (2.3f));
            break;
        case gear:
            for (int i = 0; i < 8; ++i)
            {
                const float a = juce::MathConstants<float>::twoPi * (float) i / 8.0f;
                g.drawLine ({ c.getPointOnCircumference (10.0f, a), c.getPointOnCircumference (16.0f, a) }, 5.0f);
            }
            g.drawEllipse (juce::Rectangle<float> (22, 22).withCentre (c), 3.0f);
            g.drawEllipse (juce::Rectangle<float> (8, 8).withCentre (c), 2.0f);
            break;
        case up:   p.addTriangle (c.x - 9, c.y + 5, c.x + 9, c.y + 5, c.x, c.y - 6); g.fillPath (p); break;
        case down: p.addTriangle (c.x - 9, c.y - 5, c.x + 9, c.y - 5, c.x, c.y + 6); g.fillPath (p); break;
        case midi:
            g.setFont (theme::font (18.0f));
            g.drawText ("MIDI", getLocalBounds().removeFromTop (getHeight() / 2), juce::Justification::centred);
            g.setColour (getToggleState() ? theme::amber : theme::metal.brighter (0.3f));
            g.setFont (theme::font (28.0f, true));
            g.drawText (getToggleState() ? "ON" : "OFF", getLocalBounds().removeFromBottom (getHeight() / 2 + 4), juce::Justification::centred);
            break;
        case info: break;
    }
}

SabroliView::Panel::Panel()
{
    addAndMakeVisible (close);
    close.onClick = [this] { if (onClose) onClose(); };
}
void SabroliView::Panel::paint (juce::Graphics& g)
{
    theme::frame (g, getLocalBounds().toFloat(), 12.0f, juce::Colour (0xfa1d1b1a), juce::Colour (0xfa0f0e0e));
    g.setColour (theme::gold);
    g.setFont (theme::font (28.0f, true));
    g.drawText (title, 30, 14, getWidth() - 60, 36, juce::Justification::centredLeft);
    g.setColour (theme::white);
    g.setFont (theme::font (20.0f));
    g.drawFittedText (text, getLocalBounds().reduced (30).withTrimmedTop (36).withTrimmedBottom (20),
                      juce::Justification::topLeft, 20);
}
void SabroliView::Panel::resized() { close.setBounds (getWidth() - 130, 14, 105, 34); }

SabroliView::SabroliView (SabroliProcessor& p) : proc (p), keyboard (p.keyboardState)
{
    stage = juce::ImageCache::getFromMemory (BinaryData::stage_png, BinaryData::stage_pngSize);
    brand = juce::ImageCache::getFromMemory (BinaryData::brand_png, BinaryData::brand_pngSize);

    const struct { int param, x; } knobs[] = { { pVolume, 137 }, { pTone, 377 }, { pReverb, 614 }, { pDelay, 836 }, { pTuning, 1405 } };
    for (auto k : knobs)
    {
        attach (controls[(size_t) k.param], k.param, juce::Slider::RotaryHorizontalVerticalDrag);
        controls[(size_t) k.param].slider.setBounds (k.x - 56, 682, 112, 112);
    }
    const struct { int param, x; } faders[] = { { pBass, 1022 }, { pMid, 1111 }, { pTreble, 1200 } };
    for (auto f : faders)
    {
        attach (controls[(size_t) f.param], f.param, juce::Slider::LinearVertical);
        controls[(size_t) f.param].slider.setBounds (f.x - 22, 678, 44, 114);
    }

    for (auto* b : { &prevB, &nextB, &saveB, &gearB, &infoB, &upB, &downB, &midiB }) addAndMakeVisible (b);
    prevB.setBounds (558, 29, 53, 51);
    nextB.setBounds (1021, 29, 53, 51);
    saveB.setBounds (1303, 29, 68, 53);
    gearB.setBounds (1391, 30, 54, 51);
    infoB.setBounds (1457, 33, 44, 44);
    upB.setBounds (42, 894, 33, 26);
    downB.setBounds (42, 956, 33, 26);
    midiB.setBounds (1435, 877, 67, 99);

    addAndMakeVisible (presetBox);
    presetBox.setBounds (627, 28, 377, 53);
    presetBox.setTooltip ("Seleccionar preset");
    presetBox.onChange = [this] { presetChosen(); };
    refreshPresetList();

    addAndMakeVisible (keyboard);
    keyboard.setBounds (108, 864, 1308, 129);

    prevB.onClick = [this] { step (-1); };
    nextB.onClick = [this] { step (1); };
    saveB.onClick = [this] { saveDialog(); };
    gearB.onClick = [this] { showSettings (! settingsPanel.isVisible()); };
    infoB.onClick = [this] { showInfo (! infoPanel.isVisible()); };
    upB.onClick   = [this] { changeOctave (1); };
    downB.onClick = [this] { changeOctave (-1); };
    midiB.onClick = [this] { proc.setMidiEnabled (! proc.isMidiEnabled()); timerCallback(); };

    addChildComponent (settingsPanel);
    addChildComponent (infoPanel);
    settingsPanel.setBounds (208, 120, 1120, 488);
    infoPanel.setBounds (318, 120, 900, 488);
    settingsPanel.title = "Ajustes de sonido";
    infoPanel.title = utf ("Guitarra Godin Sábroli  1.0");
    infoPanel.text = utf ("Instrumento virtual de guitarra de cuerdas de nylon, generado por modelado físico "
                          "(no usa muestras grabadas).\n\n"
                          "Teclado: clic o arrastrar. Cuanto más abajo en la tecla, más fuerte.\n"
                          "MIDI: velocidad, pedal de sustain (CC64) y pitch bend (±2 semitonos).\n"
                          "MIDI OFF ignora la entrada externa; el teclado en pantalla sigue activo.\n"
                          "Doble clic en un control lo devuelve a su valor inicial.\n\n"
                          "Guardar: crea un preset de usuario, visible al final de la lista.");
    settingsPanel.onClose = [this] { showSettings (false); };
    infoPanel.onClose = [this] { showInfo (false); };

    // Ajustes avanzados: dos columnas
    const int advanced[] = { pAttack, pRelease, pSustain, pPluck, pBright, pBody, pNoise, pWidth, pDelayTime, pDelayFb, pRoom, pChorus };
    for (int i = 0; i < 12; ++i)
    {
        const int param = advanced[i];
        auto& c = controls[(size_t) param];
        auto& label = settingLabels[(size_t) param];
        attach (c, param, juce::Slider::LinearHorizontal);
        removeChildComponent (&c.slider);
        settingsPanel.addAndMakeVisible (c.slider);
        settingsPanel.addAndMakeVisible (label);
        c.slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 90, 26);
        c.slider.setTextValueSuffix (" " + juce::String (paramInfo[param].unit));
        label.setText (utf (paramInfo[param].name), juce::dontSendNotification);
        label.setFont (theme::font (19.0f));
        const int col = i / 6, row = i % 6;
        label.setBounds (30 + col * 545, 80 + row * 62, 220, 34);
        c.slider.setBounds (250 + col * 545, 80 + row * 62, 290, 34);
    }

    timerCallback();
    startTimerHz (20);
}

SabroliView::~SabroliView() = default;

void SabroliView::attach (Control& c, int param, juce::Slider::SliderStyle style)
{
    c.slider.setSliderStyle (style);
    c.slider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    if (style == juce::Slider::RotaryHorizontalVerticalDrag)
        c.slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    addAndMakeVisible (c.slider);
    c.link = std::make_unique<Attachment> (proc.apvts, paramInfo[param].id, c.slider);
    c.slider.setDoubleClickReturnValue (true, paramInfo[param].def);
    c.slider.setTooltip (utf (paramInfo[param].name));
    c.slider.onValueChange = [this] { repaint (0, 640, getWidth(), 200); };
}

void SabroliView::paint (juce::Graphics& g)
{
    g.fillAll (theme::background);
    theme::frame (g, { 3, 3, 1530, 1018 }, 14.0f, theme::background, theme::background);
    theme::frame (g, { 11, 10, 1514, 92 }, 8.0f);
    g.setOpacity (1.0f);
    g.drawImage (brand, juce::Rectangle<float> (28, 24, 478, 68));
    g.drawImage (stage, juce::Rectangle<float> (12, 105, 1512, 515));
    g.setColour (theme::metal);
    g.drawRect (juce::Rectangle<float> (11, 104, 1514, 517), 1.0f);

    g.setColour (theme::amber);
    g.setFont (theme::font (22.0f));
    g.drawText ("Presets: " + juce::String (numFactoryPresets), 1105, 38, 150, 32, juce::Justification::centredLeft);

    theme::frame (g, { 11, 625, 1514, 224 }, 8.0f);
    g.setColour (theme::metal.withAlpha (0.8f));
    for (int x : { 254, 495, 729, 950, 1284 }) g.fillRect (x, 655, 1, 168);

    g.setColour (theme::white);
    g.setFont (theme::font (19.0f));
    const struct { const char* t; int x; } titles[] = { { "VOLUMEN", 137 }, { "TONO", 377 }, { "REVERB", 614 },
                                                        { "DELAY", 836 }, { "EQ", 1111 }, { "AFINACIÓN", 1405 } };
    for (auto t : titles) g.drawText (utf (t.t), t.x - 80, 643, 160, 28, juce::Justification::centred);

    auto val = [this] (int i) { return (float) controls[(size_t) i].slider.getValue(); };
    const float vol = val (pVolume), hz = val (pTuning);
    const struct { juce::String t; int x; } values[] = {
        { (std::abs (vol) < 0.05f ? juce::String ("0") : juce::String (vol, 1)) + " dB", 137 },
        { juce::String (juce::roundToInt (val (pTone))) + " %", 377 },
        { juce::String (juce::roundToInt (val (pReverb))) + " %", 614 },
        { juce::String (juce::roundToInt (val (pDelay))) + " %", 836 },
        { (std::abs (hz - std::round (hz)) < 0.05f ? juce::String (juce::roundToInt (hz)) : juce::String (hz, 1)) + " Hz", 1405 } };
    g.setFont (theme::font (18.0f));
    for (auto& v : values) g.drawText (v.t, v.x - 70, 801, 140, 28, juce::Justification::centred);
    g.drawText ("Bajos", 980, 801, 84, 28, juce::Justification::centred);
    g.drawText ("Medios", 1069, 801, 84, 28, juce::Justification::centred);
    g.drawText ("Agudos", 1158, 801, 88, 28, juce::Justification::centred);

    theme::frame (g, { 11, 852, 1514, 160 }, 8.0f);
    theme::frame (g, { 30, 864, 57, 129 }, 7.0f);
    g.setColour (theme::white);
    g.setFont (theme::font (19.0f));
    const int o = proc.octave.load();
    g.drawText ((o > 0 ? "+" : "") + juce::String (o), 30, 868, 57, 24, juce::Justification::centred);
    g.setFont (theme::font (13.0f));
    g.drawText ("OCT", 30, 926, 57, 22, juce::Justification::centred);
}

void SabroliView::resized() {}

void SabroliView::refreshPresetList()
{
    presetBox.clear (juce::dontSendNotification);
    for (int i = 0; i < numFactoryPresets; ++i)
        presetBox.addItem (juce::String (i + 1).paddedLeft ('0', 2) + ". " + utf (factoryPresets[i].name), i + 1);
    userFiles = SabroliProcessor::userPresetFolder().findChildFiles (juce::File::findFiles, false, "*.gsp");
    userFiles.sort();
    if (! userFiles.isEmpty())
    {
        presetBox.addSectionHeading ("Presets de usuario");
        for (int i = 0; i < userFiles.size(); ++i)
            presetBox.addItem (userFiles[i].getFileNameWithoutExtension(), 1000 + i);
    }
    shownName.clear();
}

void SabroliView::presetChosen()
{
    const int id = presetBox.getSelectedId();
    if (id >= 1000) proc.loadUserPreset (userFiles[id - 1000]);
    else if (id > 0) proc.setCurrentProgram (id - 1), proc.loadFactoryPreset (id - 1);
    shownName.clear();
    timerCallback();
}

void SabroliView::step (int delta)
{
    const int i = (proc.getCurrentProgram() + delta + numFactoryPresets) % numFactoryPresets;
    proc.setCurrentProgram (i);
    proc.loadFactoryPreset (i);
    timerCallback();
}

void SabroliView::saveDialog()
{
    auto folder = SabroliProcessor::userPresetFolder();
    folder.createDirectory();
    chooser = std::make_unique<juce::FileChooser> ("Guardar preset", folder.getChildFile ("Mi preset.gsp"), "*.gsp");
    juce::Component::SafePointer<SabroliView> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [safe] (const juce::FileChooser& fc)
                          {
                              if (safe == nullptr || fc.getResult() == juce::File()) return;
                              safe->proc.saveUserPreset (fc.getResult().withFileExtension ("gsp"));
                              safe->refreshPresetList();
                              safe->timerCallback();
                          });
}

void SabroliView::changeOctave (int delta)
{
    proc.octave = juce::jlimit (-2, 2, proc.octave.load() + delta);
    timerCallback();
}

void SabroliView::showSettings (bool show)
{
    infoPanel.setVisible (false);
    settingsPanel.setVisible (show);
    settingsPanel.toFront (false);
}
void SabroliView::showInfo (bool show)
{
    settingsPanel.setVisible (false);
    infoPanel.setVisible (show);
    infoPanel.toFront (false);
}

void SabroliView::timerCallback()
{
    const auto name = proc.presetDisplayName();
    if (name != shownName)
    {
        shownName = name;
        presetBox.setText (name, juce::dontSendNotification);
    }
    if (shownOctave != proc.octave.load())
    {
        shownOctave = proc.octave.load();
        keyboard.setOctave (shownOctave);
        repaint (30, 864, 60, 130);
    }
    midiB.setToggleState (proc.isMidiEnabled(), juce::dontSendNotification);
}

SabroliEditor::SabroliEditor (SabroliProcessor& p) : AudioProcessorEditor (p), proc (p), view (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (view);
    const int w = proc.editorWidth.load();
    setResizable (true, true);
    setResizeLimits (768, 512, 2304, 1536);
    getConstrainer()->setFixedAspectRatio (1.5);
    setSize (w, juce::roundToInt (w / 1.5));
}

SabroliEditor::~SabroliEditor() { setLookAndFeel (nullptr); }

void SabroliEditor::resized()
{
    view.setBounds (0, 0, 1536, 1024);
    view.setTransform (juce::AffineTransform::scale ((float) getWidth() / 1536.0f));
    proc.editorWidth = getWidth();
}
