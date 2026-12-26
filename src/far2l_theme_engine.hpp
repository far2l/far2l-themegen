// far2l_theme_engine.hpp - Parametric far2l Theme Engine (C++17)
#pragma once

#include "color_science.hpp"

#include <map>
#include <string>

namespace far2l_theme {

struct ColorPair {
    far2l_color::Rgb bg;
    far2l_color::Rgb fg;
    std::string backCrt;
    std::string foreCrt;
    double deltaE = 0.0;
    double wcagContrast = 1.0;
    std::string category;
    std::string description;
};

using ThemeMap = std::map<std::string, ColorPair>;

struct BlockSeedPanel {
    std::string background = "#24273a";
    std::string foreground = "#cad3f5";
    std::string highlight  = "#ed8796";
    std::string cursorBg   = "#494d64";
    std::string cursorFg   = "#a6da95";
    std::string infoAccent = "#eed49f";
};

struct BlockSeedDialog {
    std::string background = "#363a4f";
    std::string foreground = "#cad3f5";
    std::string highlight  = "#ed8796";
    std::string buttonBg   = "#5b6078";
    std::string buttonFg   = "#b7bdf8";
    std::string titleFg    = "#f4dbd6";
};

struct BlockSeedWarnDialog {
    std::string background = "#363a4f";
    std::string foreground = "#ed8796";
    std::string highlight  = "#eed49f";
    std::string buttonBg   = "#5b6078";
    std::string buttonFg   = "#b7bdf8";
    std::string titleFg    = "#ed8796";
};

struct BlockSeedMenu {
    std::string background = "#363a4f";
    std::string foreground = "#cad3f5";
    std::string highlight  = "#ed8796";
    std::string selectedBg = "#24273a";
    std::string selectedFg = "#f5a97f";
};

struct BlockSeedEditor {
    std::string background  = "#24273a";
    std::string foreground  = "#cad3f5";
    std::string selectedBg  = "#494d64";
    std::string selectedFg  = "#f5a97f";
    std::string lineNumbers = "#7dc4e4";
    std::string statusBg    = "#363a4f";
    std::string statusFg    = "#b7bdf8";
};

struct BlockSeedCommandLine {
    std::string background = "#24273a";
    std::string foreground = "#f5bde6";
    std::string prefix     = "#8aadf4";
    std::string selectedBg = "#24273a";
    std::string selectedFg = "#f5a97f";
};

struct BlockSeedKeybar {
    std::string background = "#24273a";
    std::string numFg      = "#f4dbd6";
    std::string textFg     = "#91d7e3";
    std::string buttonBg   = "#5b6078";
};

struct ThemeConfig {
    std::string name = "Catppuccin Macchiato";
    bool isDark = true;
    int minDeltaE = 32;
    bool enforceDeltaE = true;
    int box3dOffset = 12;
    int disabledLuminanceDrop = 8;
    int buttonLuminanceBoost = 14;
    int defaultButtonShift = 26; // aggressive contrast shift for DefaultButton (dark: +, light: -)

    BlockSeedPanel panel;
    BlockSeedDialog dialog;
    BlockSeedWarnDialog warnDialog;
    BlockSeedMenu menu;
    BlockSeedEditor editor;
    BlockSeedCommandLine commandLine;
    BlockSeedKeybar keybar;
};

struct ThemeStats {
    size_t totalKeys = 0;
    double avgDeltaE = 0.0;
    double minDeltaE = 0.0;
    size_t lowContrastCount = 0; // deltaE < 30.0
};

ColorPair MakeColorPair(
    const far2l_color::Rgb& bg,
    const far2l_color::Rgb& fg,
    double minDeltaE,
    bool enforceDeltaE,
    bool isDark,
    const std::string& description = "",
    const std::string& category = ""
);

ThemeMap GenerateFar2lTheme(const ThemeConfig& cfg);
ThemeStats ComputeThemeStats(const ThemeMap& map);

std::string FormatColorLine(const std::string& key, const ColorPair& pair);
std::string FormatFar2lTheme(const ThemeMap& map);
ThemeMap ParseFar2lTheme(const std::string& themeText);

bool SaveThemeToFile(const ThemeMap& map, const std::string& path);
bool LoadThemeFromFile(const std::string& path, ThemeMap& outMap);

bool SaveSeedProfile(const ThemeConfig& cfg, const std::string& path);
bool LoadSeedProfile(const std::string& path, ThemeConfig& outCfg);

} // namespace far2l_theme
