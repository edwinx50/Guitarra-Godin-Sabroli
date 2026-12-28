#pragma once
#include "../Params.h"

namespace sabroli
{
struct Preset { const char* name; float v[numPresetParams]; };
constexpr int numFactoryPresets = 30;
extern const Preset factoryPresets[numFactoryPresets];
}
