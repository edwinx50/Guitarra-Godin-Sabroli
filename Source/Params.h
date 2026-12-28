#pragma once
// Lista unica de parametros. El orden coincide con las columnas de FactoryPresets.cpp.
namespace sabroli
{
enum ParamIndex
{
    pVolume, pTone, pReverb, pDelay, pBass, pMid, pTreble,
    pAttack, pRelease, pSustain, pPluck, pBright, pBody, pNoise, pWidth,
    pDelayTime, pDelayFb, pRoom, pChorus,
    pTuning,            // los presets no cambian la afinacion
    numParams
};
constexpr int numPresetParams = pTuning;

struct ParamInfo { const char* id; const char* name; float min, max, def, step; const char* unit; };

inline constexpr ParamInfo paramInfo[numParams] = {
    { "volume",    "Volumen",             -40.0f,  12.0f,   0.0f, 0.1f,  "dB" },
    { "tone",      "Tono",                  0.0f, 100.0f,  50.0f, 1.0f,  "%"  },
    { "reverb",    "Reverb",                0.0f, 100.0f,  30.0f, 1.0f,  "%"  },
    { "delay",     "Delay",                 0.0f, 100.0f,  20.0f, 1.0f,  "%"  },
    { "bass",      "Bajos",               -12.0f,  12.0f,   0.0f, 0.1f,  "dB" },
    { "mid",       "Medios",              -12.0f,  12.0f,   0.0f, 0.1f,  "dB" },
    { "treble",    "Agudos",              -12.0f,  12.0f,   0.0f, 0.1f,  "dB" },
    { "attack",    "Ataque",                0.5f,  80.0f,   2.0f, 0.1f,  "ms" },
    { "release",   "Release",              0.05f,   3.0f,  0.35f, 0.01f, "s"  },
    { "sustain",   "Sustain",               0.3f,   2.0f,   1.0f, 0.01f, "x"  },
    { "pluck",     "Posición de pulsación", 8.0f,  45.0f,  20.0f, 1.0f,  "%"  },
    { "bright",    "Brillo de cuerda",      0.0f, 100.0f,  50.0f, 1.0f,  "%"  },
    { "body",      "Cuerpo",                0.0f, 100.0f,  45.0f, 1.0f,  "%"  },
    { "noise",     "Ruido de dedo",         0.0f, 100.0f,  25.0f, 1.0f,  "%"  },
    { "width",     "Amplitud estéreo",      0.0f, 100.0f,  45.0f, 1.0f,  "%"  },
    { "delaytime", "Tiempo de delay",      60.0f, 900.0f, 360.0f, 1.0f,  "ms" },
    { "delayfb",   "Repeticiones",          0.0f,  75.0f,  30.0f, 1.0f,  "%"  },
    { "room",      "Tamaño de sala",        0.0f, 100.0f,  55.0f, 1.0f,  "%"  },
    { "chorus",    "Chorus",                0.0f, 100.0f,   0.0f, 1.0f,  "%"  },
    { "tuning",    "Afinación",           415.0f, 466.0f, 440.0f, 0.1f,  "Hz" },
};
}
