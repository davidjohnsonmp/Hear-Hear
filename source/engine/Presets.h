// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <vector>

namespace hh
{
struct Preset
{
    const char* name;
    const char* group;      // Guitar, Vocal, Texture, Rhythm
    const char* settings;   // as Engine::fromText reads them; anything left out is the default
};

// The first is "Init", the defaults with the XY pad wired up.
const std::vector<Preset>& factoryPresets();
} // namespace hh
