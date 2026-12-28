# Corrige el nombre con tilde ("Sábroli") en la fabrica VST3 de JUCE.
set(f "${JUCE_SOURCE}/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp")
file(READ "${f}" txt)
if(NOT txt MATCHES "SABROLI_UTF8")
    string(REPLACE "infoW.fromAscii (info);"
        "infoW.fromAscii (info);\n            juce::String::fromUTF8 (info.name).copyToUTF16 (reinterpret_cast<juce::CharPointer_UTF16::CharType*> (infoW.name), sizeof (infoW.name)); // SABROLI_UTF8"
        txt "${txt}")
    file(WRITE "${f}" "${txt}")
endif()
