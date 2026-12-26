// color_science.cpp - C++17 Color Science Engine Implementation
#include "color_science.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace far2l_color {

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kD65X = 95.047;
constexpr double kD65Y = 100.0;
constexpr double kD65Z = 108.883;
constexpr double kPow25_7 = 6103515625.0; // 25^7

double SrgbToLinear(uint8_t c) {
    const double v = static_cast<double>(c) / 255.0;
    return (v <= 0.04045) ? (v / 12.92) : std::pow((v + 0.055) / 1.055, 2.4);
}

uint8_t LinearToSrgb(double v) {
    const double clamped = std::clamp(v, 0.0, 1.0);
    const double srgb = (clamped <= 0.0031308)
        ? (12.92 * clamped)
        : (1.055 * std::pow(clamped, 1.0 / 2.4) - 0.055);
    return static_cast<uint8_t>(std::clamp(std::round(srgb * 255.0), 0.0, 255.0));
}

double FLab(double t) {
    constexpr double kDelta = 6.0 / 29.0;
    return (t > kDelta * kDelta * kDelta)
        ? std::cbrt(t)
        : (t / (3.0 * kDelta * kDelta) + 4.0 / 29.0);
}

double FLabInv(double t) {
    constexpr double kDelta = 6.0 / 29.0;
    return (t > kDelta)
        ? (t * t * t)
        : (3.0 * kDelta * kDelta * (t - 4.0 / 29.0));
}

double RoundTo(double value, int decimals) {
    const double factor = std::pow(10.0, decimals);
    return std::round(value * factor) / factor;
}

std::string NormalizeHex(const std::string& hexStr) {
    std::string s;
    for (char ch : hexStr) {
        if (!std::isspace(static_cast<unsigned char>(ch))) {
            s.push_back(ch);
        }
    }
    if (!s.empty() && s.front() == '#') {
        s.erase(s.begin());
    }
    if (s.size() == 3) {
        std::string expanded;
        expanded.reserve(6);
        for (char c : s) {
            expanded.push_back(c);
            expanded.push_back(c);
        }
        s = std::move(expanded);
    }
    return s;
}

struct CrtEntry {
    const char* name;
    Rgb rgb;
};

constexpr std::array<CrtEntry, 16> kCrtTable = {{
    {"BLACK",        {0, 0, 0}},
    {"BLUE",         {0, 0, 170}},
    {"GREEN",        {0, 170, 0}},
    {"CYAN",         {0, 170, 170}},
    {"RED",          {170, 0, 0}},
    {"MAGENTA",      {170, 0, 170}},
    {"BROWN",        {170, 85, 0}},
    {"LIGHTGRAY",    {170, 170, 170}},
    {"DARKGRAY",     {85, 85, 85}},
    {"LIGHTBLUE",    {85, 85, 255}},
    {"LIGHTGREEN",   {85, 255, 85}},
    {"LIGHTCYAN",    {85, 255, 255}},
    {"LIGHTRED",     {255, 85, 85}},
    {"LIGHTMAGENTA", {255, 85, 255}},
    {"YELLOW",       {255, 255, 85}},
    {"WHITE",        {255, 255, 255}}
}};

} // namespace

std::string Rgb::ToHex() const {
    std::ostringstream ss;
    ss << '#' << std::hex << std::setfill('0')
       << std::setw(2) << static_cast<int>(r)
       << std::setw(2) << static_cast<int>(g)
       << std::setw(2) << static_cast<int>(b);
    return ss.str();
}

bool IsValidHexColor(const std::string& hexStr) {
    const std::string s = NormalizeHex(hexStr);
    if (s.size() != 6) return false;
    return std::all_of(s.begin(), s.end(), [](unsigned char c) {
        return std::isxdigit(c) != 0;
    });
}

Rgb Rgb::FromHex(const std::string& hexStr, bool* ok) {
    const std::string s = NormalizeHex(hexStr);
    if (s.size() != 6 || !std::all_of(s.begin(), s.end(), [](unsigned char c) {
            return std::isxdigit(c) != 0;
        })) {
        if (ok) *ok = false;
        return {0, 0, 0};
    }
    uint32_t value = 0;
    std::istringstream ss(s);
    ss >> std::hex >> value;
    if (ok) *ok = !ss.fail();
    return {
        static_cast<uint8_t>((value >> 16) & 0xFFu),
        static_cast<uint8_t>((value >> 8) & 0xFFu),
        static_cast<uint8_t>(value & 0xFFu)
    };
}

Xyz RgbToXyz(const Rgb& rgb) {
    const double r = SrgbToLinear(rgb.r);
    const double g = SrgbToLinear(rgb.g);
    const double b = SrgbToLinear(rgb.b);
    return {
        (r * 0.4124564 + g * 0.3575761 + b * 0.1804375) * 100.0,
        (r * 0.2126729 + g * 0.7151522 + b * 0.0721750) * 100.0,
        (r * 0.0193339 + g * 0.1191920 + b * 0.9503041) * 100.0
    };
}

Rgb XyzToRgb(const Xyz& xyz) {
    const double x = xyz.x / 100.0;
    const double y = xyz.y / 100.0;
    const double z = xyz.z / 100.0;

    const double r = x *  3.2404542 + y * -1.5371385 + z * -0.4985314;
    const double g = x * -0.9692660 + y *  1.8760108 + z *  0.0415560;
    const double b = x *  0.0556434 + y * -0.2040259 + z *  1.0572252;
    return {LinearToSrgb(r), LinearToSrgb(g), LinearToSrgb(b)};
}

Lab RgbToLab(const Rgb& rgb) {
    const Xyz xyz = RgbToXyz(rgb);
    const double fx = FLab(xyz.x / kD65X);
    const double fy = FLab(xyz.y / kD65Y);
    const double fz = FLab(xyz.z / kD65Z);
    return {
        116.0 * fy - 16.0,
        500.0 * (fx - fy),
        200.0 * (fy - fz)
    };
}

Rgb LabToRgb(const Lab& lab) {
    const double fy = (lab.l + 16.0) / 116.0;
    const double fx = lab.a / 500.0 + fy;
    const double fz = fy - lab.b / 200.0;
    const Xyz xyz = {
        kD65X * FLabInv(fx),
        kD65Y * FLabInv(fy),
        kD65Z * FLabInv(fz)
    };
    return XyzToRgb(xyz);
}

Lch LabToLch(const Lab& lab) {
    const double c = std::hypot(lab.a, lab.b);
    double h = std::atan2(lab.b, lab.a) * 180.0 / kPi;
    if (h < 0.0) h += 360.0;
    return {lab.l, c, h};
}

Lab LchToLab(const Lch& lch) {
    const double rad = lch.h * kPi / 180.0;
    return {
        lch.l,
        lch.c * std::cos(rad),
        lch.c * std::sin(rad)
    };
}

Lch RgbToLch(const Rgb& rgb) {
    return LabToLch(RgbToLab(rgb));
}

Rgb LchToRgb(const Lch& lch) {
    return LabToRgb(LchToLab(lch));
}

Hsl RgbToHsl(const Rgb& rgb) {
    const double r = static_cast<double>(rgb.r) / 255.0;
    const double g = static_cast<double>(rgb.g) / 255.0;
    const double b = static_cast<double>(rgb.b) / 255.0;

    const double maxV = std::max({r, g, b});
    const double minV = std::min({r, g, b});
    double h = 0.0;
    double s = 0.0;
    const double l = (maxV + minV) * 0.5;

    if (maxV != minV) {
        const double d = maxV - minV;
        s = (l > 0.5) ? (d / (2.0 - maxV - minV)) : (d / (maxV + minV));
        if (maxV == r) {
            h = (g - b) / d + (g < b ? 6.0 : 0.0);
        } else if (maxV == g) {
            h = (b - r) / d + 2.0;
        } else {
            h = (r - g) / d + 4.0;
        }
        h *= 60.0;
    }

    return {std::round(h), std::round(s * 100.0), std::round(l * 100.0)};
}

Rgb HslToRgb(const Hsl& hsl) {
    const double h = std::fmod(std::fmod(hsl.h, 360.0) + 360.0, 360.0) / 360.0;
    const double s = std::clamp(hsl.s, 0.0, 100.0) / 100.0;
    const double l = std::clamp(hsl.l, 0.0, 100.0) / 100.0;

    if (s == 0.0) {
        const auto v = static_cast<uint8_t>(std::round(l * 255.0));
        return {v, v, v};
    }

    auto hue2rgb = [](double p, double q, double t) -> double {
        if (t < 0.0) t += 1.0;
        if (t > 1.0) t -= 1.0;
        if (t < 1.0 / 6.0) return p + (q - p) * 6.0 * t;
        if (t < 0.5) return q;
        if (t < 2.0 / 3.0) return p + (q - p) * (2.0 / 3.0 - t) * 6.0;
        return p;
    };

    const double q = (l < 0.5) ? (l * (1.0 + s)) : (l + s - l * s);
    const double p = 2.0 * l - q;

    return {
        static_cast<uint8_t>(std::clamp(std::round(hue2rgb(p, q, h + 1.0 / 3.0) * 255.0), 0.0, 255.0)),
        static_cast<uint8_t>(std::clamp(std::round(hue2rgb(p, q, h) * 255.0), 0.0, 255.0)),
        static_cast<uint8_t>(std::clamp(std::round(hue2rgb(p, q, h - 1.0 / 3.0) * 255.0), 0.0, 255.0))
    };
}

double DeltaE2000(const Lab& lab1, const Lab& lab2) {
    constexpr double kL = 1.0;
    constexpr double kC = 1.0;
    constexpr double kH = 1.0;

    const double c1 = std::hypot(lab1.a, lab1.b);
    const double c2 = std::hypot(lab2.a, lab2.b);
    const double cBar = (c1 + c2) * 0.5;

    const double cBar7 = std::pow(cBar, 7);
    const double g = 0.5 * (1.0 - std::sqrt(cBar7 / (cBar7 + kPow25_7)));

    const double a1p = (1.0 + g) * lab1.a;
    const double a2p = (1.0 + g) * lab2.a;

    const double c1p = std::hypot(a1p, lab1.b);
    const double c2p = std::hypot(a2p, lab2.b);

    double h1p = std::atan2(lab1.b, a1p) * 180.0 / kPi;
    if (h1p < 0.0) h1p += 360.0;
    double h2p = std::atan2(lab2.b, a2p) * 180.0 / kPi;
    if (h2p < 0.0) h2p += 360.0;

    const double deltaLp = lab2.l - lab1.l;
    const double deltaCp = c2p - c1p;

    double deltahp = 0.0;
    if (c1p * c2p != 0.0) {
        if (std::abs(h2p - h1p) <= 180.0) {
            deltahp = h2p - h1p;
        } else if (h2p - h1p > 180.0) {
            deltahp = h2p - h1p - 360.0;
        } else {
            deltahp = h2p - h1p + 360.0;
        }
    }

    const double deltaHp = 2.0 * std::sqrt(c1p * c2p) * std::sin((deltahp * 0.5) * kPi / 180.0);

    const double lBarp = (lab1.l + lab2.l) * 0.5;
    const double cBarp = (c1p + c2p) * 0.5;

    double hBarp = 0.0;
    if (c1p * c2p == 0.0) {
        hBarp = h1p + h2p;
    } else if (std::abs(h1p - h2p) <= 180.0) {
        hBarp = (h1p + h2p) * 0.5;
    } else if (h1p + h2p < 360.0) {
        hBarp = (h1p + h2p + 360.0) * 0.5;
    } else {
        hBarp = (h1p + h2p - 360.0) * 0.5;
    }

    const double t = 1.0
        - 0.17 * std::cos((hBarp - 30.0) * kPi / 180.0)
        + 0.24 * std::cos((2.0 * hBarp) * kPi / 180.0)
        + 0.32 * std::cos((3.0 * hBarp + 6.0) * kPi / 180.0)
        - 0.20 * std::cos((4.0 * hBarp - 63.0) * kPi / 180.0);

    const double deltaTheta = 30.0 * std::exp(-std::pow((hBarp - 275.0) / 25.0, 2));
    const double cBarp7 = std::pow(cBarp, 7);
    const double rc = 2.0 * std::sqrt(cBarp7 / (cBarp7 + kPow25_7));

    const double sl = 1.0 + (0.015 * std::pow(lBarp - 50.0, 2)) / std::sqrt(20.0 + std::pow(lBarp - 50.0, 2));
    const double sc = 1.0 + 0.045 * cBarp;
    const double sh = 1.0 + 0.015 * cBarp * t;
    const double rt = -std::sin((2.0 * deltaTheta) * kPi / 180.0) * rc;

    const double termL = deltaLp / (kL * sl);
    const double termC = deltaCp / (kC * sc);
    const double termH = deltaHp / (kH * sh);

    const double dE = std::sqrt(std::max(0.0, termL * termL + termC * termC + termH * termH + rt * termC * termH));
    return RoundTo(dE, 2);
}

double RelativeLuminance(const Rgb& rgb) {
    const double r = SrgbToLinear(rgb.r);
    const double g = SrgbToLinear(rgb.g);
    const double b = SrgbToLinear(rgb.b);
    return 0.2126 * r + 0.7152 * g + 0.0722 * b;
}

double GetWcagContrast(const Rgb& c1, const Rgb& c2) {
    const double l1 = RelativeLuminance(c1);
    const double l2 = RelativeLuminance(c2);
    const double lighter = std::max(l1, l2);
    const double darker = std::min(l1, l2);
    return RoundTo((lighter + 0.05) / (darker + 0.05), 1);
}

Rgb EnsureReadabilityDeltaE(const Rgb& bg, const Rgb& fg, double minDeltaE, bool isDark) {
    const Lab bgLab = RgbToLab(bg);
    Lch fgLch = RgbToLch(fg);
    Lab fgLab = LchToLab(fgLch);

    double currentDe = DeltaE2000(bgLab, fgLab);
    if (currentDe >= minDeltaE) {
        return fg;
    }

    const bool pushLighter = (bgLab.l < 50.0) || isDark;
    const double step = pushLighter ? 2.5 : -2.5;

    for (int iter = 0; iter < 36 && currentDe < minDeltaE; ++iter) {
        fgLch.l += step;
        if (fgLch.l >= 98.0 || fgLch.l <= 6.0) {
            fgLch.l = std::clamp(fgLch.l, 5.0, 98.0);
            break;
        }
        fgLab = LchToLab(fgLch);
        currentDe = DeltaE2000(bgLab, fgLab);
    }

    return LchToRgb(fgLch);
}

Rgb AdjustLuminance(const Rgb& rgb, double deltaPercent) {
    Lch lch = RgbToLch(rgb);
    lch.l = std::clamp(lch.l + deltaPercent, 0.0, 100.0);
    return LchToRgb(lch);
}

Rgb MakeDisabled(const Rgb& rgb, double lumDelta, double chromaMult) {
    Lch lch = RgbToLch(rgb);
    lch.c *= chromaMult;
    lch.l = std::clamp(lch.l + lumDelta, 5.0, 95.0);
    return LchToRgb(lch);
}

Rgb ComputeAccentHighlight(const Rgb& baseFg) {
    Lch lch = RgbToLch(baseFg);
    lch.h = std::fmod(lch.h + 45.0, 360.0);
    lch.c = std::max(lch.c * 1.25, 45.0);
    lch.l = std::clamp(lch.l + 10.0, 65.0, 92.0);
    return LchToRgb(lch);
}

SelectedPair ComputeSelectedPair(
    const Rgb& baseBg,
    const Rgb& baseFg,
    double minDeltaE,
    bool enforceDeltaE,
    bool isDark
) {
    const Lch fgLch = RgbToLch(baseFg);
    const Lch bgLch = RgbToLch(baseBg);

    Lch selBgLch;
    selBgLch.l = isDark
        ? std::min(65.0, std::max(30.0, fgLch.l * 0.6 + 15.0))
        : std::max(25.0, std::min(65.0, fgLch.l * 0.5));
    selBgLch.c = std::min(fgLch.c, 35.0);
    selBgLch.h = fgLch.h;
    const Rgb selectedBg = LchToRgb(selBgLch);

    Lch selFgLch;
    selFgLch.l = (selBgLch.l > 50.0)
        ? std::max(10.0, selBgLch.l - 45.0)
        : std::min(95.0, selBgLch.l + 45.0);
    selFgLch.c = std::max(20.0, bgLch.c * 1.2);
    selFgLch.h = std::fmod(bgLch.h + 180.0, 360.0);
    Rgb selectedFg = LchToRgb(selFgLch);

    if (enforceDeltaE) {
        selectedFg = EnsureReadabilityDeltaE(selectedBg, selectedFg, minDeltaE, selBgLch.l <= 50.0);
    }

    return {selectedBg, selectedFg};
}

std::string MapToCrtColor(const Rgb& rgb) {
    const Lab lab = RgbToLab(rgb);
    std::string closest = "BLACK";
    double bestDe = 1e12;

    for (const auto& entry : kCrtTable) {
        const double dE = DeltaE2000(lab, RgbToLab(entry.rgb));
        if (dE < bestDe) {
            bestDe = dE;
            closest = entry.name;
        }
    }
    return closest;
}

Rgb CrtColorToRgb(const std::string& crtName) {
    for (const auto& entry : kCrtTable) {
        if (crtName == entry.name) {
            return entry.rgb;
        }
    }
    return {0, 0, 0};
}

} // namespace far2l_color
