#pragma once
#include "../PluginProcessor.h"
#include "Theme.h"
#include "Keyboard.h"

// Boton cuadrado con icono dibujado
class IconButton : public juce::Button
{
public:
    enum Icon { previous, next, save, gear, info, up, down, midi };
    IconButton (Icon i, const juce::String& tip) : juce::Button (tip), icon (i) { setTooltip (tip); }
    void paintButton (juce::Graphics&, bool over, bool isDown) override;
private:
    Icon icon;
};

// Lienzo fijo de 1536 x 1024 (como la referencia) que se escala con la ventana
class SabroliView : public juce::Component, private juce::Timer
{
public:
    explicit SabroliView (SabroliProcessor&);
    ~SabroliView() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    void showSettings (bool);
    void showInfo (bool);
    PianoKeyboard& getKeyboard() { return keyboard; }

private:
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    struct Control { juce::Slider slider; std::unique_ptr<Attachment> link; };

    class Panel : public juce::Component
    {
    public:
        juce::String title, text;
        std::function<void()> onClose;
        juce::TextButton close { "Cerrar" };
        Panel();
        void paint (juce::Graphics&) override;
        void resized() override;
    };

    void attach (Control&, int param, juce::Slider::SliderStyle);
    void refreshPresetList();
    void presetChosen();
    void step (int delta);
    void saveDialog();
    void changeOctave (int delta);
    void timerCallback() override;

    SabroliProcessor& proc;
    juce::Image stage, brand;
    std::array<Control, sabroli::numParams> controls;
    std::array<juce::Label, sabroli::numParams> settingLabels;
    IconButton prevB { IconButton::previous, "Preset anterior" }, nextB { IconButton::next, "Preset siguiente" },
               saveB { IconButton::save, "Guardar preset" }, gearB { IconButton::gear, "Ajustes de sonido" },
               infoB { IconButton::info, juce::String::fromUTF8 ("Información") }, upB { IconButton::up, "Octava arriba" },
               downB { IconButton::down, "Octava abajo" }, midiB { IconButton::midi, "Entrada MIDI" };
    juce::ComboBox presetBox;
    juce::Array<juce::File> userFiles;
    PianoKeyboard keyboard;
    Panel settingsPanel, infoPanel;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String shownName;
    int shownOctave = 99;
};

class SabroliEditor : public juce::AudioProcessorEditor
{
public:
    explicit SabroliEditor (SabroliProcessor&);
    ~SabroliEditor() override;
    void resized() override;
    SabroliView& getView() { return view; }

private:
    SabroliProcessor& proc;
    theme::Look look;
    SabroliView view;
    juce::TooltipWindow tooltips { this };
};
