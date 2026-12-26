// color_science.hpp - C++17 Color Science Engine with CIEDE2000 & CRT-16 Mapping
#pragma once

#include <cstdint>
#include <string>

namespace far2l_color {

struct Rgb {
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;

    bool operator==(const Rgb& o) const { return r == o.r && g == o.g && b == o.b; }
    bool operator!=(const Rgb& o) const { return !(*this == o); }

    std::string ToHex() const;
    static Rgb FromHex(const std::string& hexStr, bool* ok = nullptr);
};

struct Xyz {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

struct Lab {
    double l = 0.0; // 0..100
    double a = 0.0; // -128..127
    double b = 0.0; // -128..127
};

struct Lch {
    double l = 0.0; // 0..100
    double c = 0.0; // 0..~150
    double h = 0.0; // 0..360 deg
};

struct Hsl {
    double h = 0.0; // 0..360 deg
    double s = 0.0; // 0..100 %
    double l = 0.0; // 0..100 %
};

// Standard D65 color-space conversions
Xyz RgbToXyz(const Rgb& rgb);
Rgb XyzToRgb(const Xyz& xyz);

Lab RgbToLab(const Rgb& rgb);
Rgb LabToRgb(const Lab& lab);

Lch LabToLch(const Lab& lab);
Lab LchToLab(const Lch& lch);

Lch RgbToLch(const Rgb& rgb);
Rgb LchToRgb(const Lch& lch);

Hsl RgbToHsl(const Rgb& rgb);
Rgb HslToRgb(const Hsl& hsl);

// Perceptual readability metrics
double DeltaE2000(const Lab& lab1, const Lab& lab2);
double RelativeLuminance(const Rgb& rgb);
double GetWcagContrast(const Rgb& c1, const Rgb& c2);

// Auto-adjust foreground luminance in CIELCH to meet target CIEDE2000 readability
Rgb EnsureReadabilityDeltaE(const Rgb& bg, const Rgb& fg, double minDeltaE = 32.0, bool isDark = true);

// KDE-style algorithmic color effects (computed in LCH/LAB)
Rgb AdjustLuminance(const Rgb& rgb, double deltaPercent);
Rgb MakeDisabled(const Rgb& rgb, double lumDelta = -8.0, double chromaMult = 0.25);
Rgb ComputeAccentHighlight(const Rgb& baseFg);

struct SelectedPair {
    Rgb bg;
    Rgb fg;
};

SelectedPair ComputeSelectedPair(
    const Rgb& baseBg,
    const Rgb& baseFg,
    double minDeltaE,
    bool enforceDeltaE,
    bool isDark
);

// Retro 16-color VGA/CRT console fallback matcher using CIEDE2000
std::string MapToCrtColor(const Rgb& rgb);
Rgb CrtColorToRgb(const std::string& crtName);

// Hex validation helper
bool IsValidHexColor(const std::string& hexStr);

} // namespace far2l_color
