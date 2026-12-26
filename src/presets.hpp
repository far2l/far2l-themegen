// presets.hpp - Built-in far2l Theme Presets
#pragma once

#include "far2l_theme_engine.hpp"

#include <string>
#include <vector>

namespace far2l_theme {

struct ThemePreset {
    std::string id;
    std::string name;
    std::string description;
    std::string author;
    ThemeConfig config;
};

const std::vector<ThemePreset>& GetBuiltinPresets();
const ThemePreset* FindPresetById(const std::string& id);

} // namespace far2l_theme
