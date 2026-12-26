// cli_main.cpp - Headless CLI generator and color-science self-test tool
#include "far2l_theme_engine.hpp"
#include "presets.hpp"

#include <cmath>
#include <iostream>
#include <string>

using namespace far2l_theme;
using namespace far2l_color;

namespace {

int RunSelfTest() {
    int failures = 0;
    auto check = [&](bool cond, const std::string& msg) {
        if (!cond) {
            std::cerr << "[FAIL] " << msg << '\n';
            ++failures;
        }
    };

    // 1. Hex round-trip
    const Rgb sample = Rgb::FromHex("#24273a");
    check(sample.r == 36 && sample.g == 39 && sample.b == 58, "Hex parsing #24273a");
    check(sample.ToHex() == "#24273a", "Hex formatting round-trip");

    // 2. LAB <-> RGB round-trip
    const Rgb labRt = LabToRgb(RgbToLab(sample));
    check(std::abs(int(labRt.r) - int(sample.r)) <= 1 &&
          std::abs(int(labRt.g) - int(sample.g)) <= 1 &&
          std::abs(int(labRt.b) - int(sample.b)) <= 1,
          "RGB <-> CIELAB round-trip");

    // 3. HSL <-> RGB round-trip
    const Rgb hslRt = HslToRgb(RgbToHsl(Rgb{237, 135, 150}));
    check(std::abs(int(hslRt.r) - 237) <= 3 &&
          std::abs(int(hslRt.g) - 135) <= 3 &&
          std::abs(int(hslRt.b) - 150) <= 3,
          "RGB <-> HSL round-trip");

    // 4. CIEDE2000 sanity (identical = 0, black vs white ~ 100)
    check(DeltaE2000(RgbToLab(sample), RgbToLab(sample)) < 0.01, "CIEDE2000 identical == 0");
    const double bwDe = DeltaE2000(RgbToLab({0, 0, 0}), RgbToLab({255, 255, 255}));
    check(bwDe > 95.0 && bwDe <= 105.0, "CIEDE2000 black/white ~ 100");

    // 5. All presets generate > 150 keys and parse back cleanly
    for (const auto& preset : GetBuiltinPresets()) {
        const ThemeMap theme = GenerateFar2lTheme(preset.config);
        check(theme.size() >= 150, preset.id + " key count >= 150 (got " + std::to_string(theme.size()) + ")");
        const std::string formatted = FormatFar2lTheme(theme);
        check(formatted.rfind("[farcolors]\n", 0) == 0, preset.id + " starts with [farcolors]");
        const ThemeMap reparsed = ParseFar2lTheme(formatted);
        check(reparsed.size() == theme.size(), preset.id + " parse round-trip count matches");

        // Verify default button luminance diverges noticeably from standard button
        const auto& stdBtn = theme.at("Dialog.Button");
        const auto& defBtn = theme.at("Dialog.DefaultButton");
        const double btnDeltaL = std::abs(RgbToLab(defBtn.bg).l - RgbToLab(stdBtn.bg).l);
        check(btnDeltaL >= 15.0, preset.id + " default button has aggressive bg shift (dL=" + std::to_string(btnDeltaL) + ")");
    }

    if (failures == 0) {
        std::cout << "[PASS] All C++17 color-science and theme-engine checks succeeded.\n";
    }
    return failures == 0 ? 0 : 1;
}

void PrintUsage(const char* argv0) {
    std::cout << "Usage:\n"
              << "  " << argv0 << " --list\n"
              << "  " << argv0 << " --preset <id> [--out <file.farcolors>]\n"
              << "  " << argv0 << " --profile <seed.ini> [--out <file.farcolors>]\n"
              << "  " << argv0 << " --self-test\n";
}

} // namespace

int main(int argc, char** argv) {
    std::string presetId = "catppuccin-macchiato";
    std::string profilePath;
    std::string outPath;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--list") {
            for (const auto& p : GetBuiltinPresets()) {
                std::cout << p.id << " - " << p.name << " (" << (p.config.isDark ? "dark" : "light") << ")\n";
            }
            return 0;
        } else if (arg == "--self-test") {
            return RunSelfTest();
        } else if (arg == "--preset" && i + 1 < argc) {
            presetId = argv[++i];
        } else if (arg == "--profile" && i + 1 < argc) {
            profilePath = argv[++i];
        } else if (arg == "--out" && i + 1 < argc) {
            outPath = argv[++i];
        } else {
            PrintUsage(argv[0]);
            return 1;
        }
    }

    ThemeConfig cfg = GetBuiltinPresets().front().config;
    if (!profilePath.empty()) {
        if (!LoadSeedProfile(profilePath, cfg)) {
            std::cerr << "Failed to load seed profile: " << profilePath << '\n';
            return 1;
        }
    } else if (const auto* preset = FindPresetById(presetId)) {
        cfg = preset->config;
    } else {
        std::cerr << "Unknown preset: " << presetId << '\n';
        return 1;
    }

    const ThemeMap theme = GenerateFar2lTheme(cfg);
    if (!outPath.empty()) {
        if (!SaveThemeToFile(theme, outPath)) {
            std::cerr << "Failed to write output file: " << outPath << '\n';
            return 1;
        }
        const ThemeStats stats = ComputeThemeStats(theme);
        std::cout << "Wrote " << stats.totalKeys << " entries to " << outPath
                  << " (avg dE00=" << stats.avgDeltaE
                  << ", low-contrast=" << stats.lowContrastCount << ")\n";
    } else {
        std::cout << FormatFar2lTheme(theme);
    }

    return 0;
}
