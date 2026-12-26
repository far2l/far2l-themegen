// presets.cpp - Built-in far2l Theme Presets (all 7 presets from prototype)
#include "presets.hpp"

namespace far2l_theme {

const std::vector<ThemePreset>& GetBuiltinPresets() {
    static const std::vector<ThemePreset> kPresets = {
        {
            "catppuccin-macchiato",
            "Catppuccin Macchiato",
            "Soothing pastel theme matching the official far2l Macchiato blueprint",
            "Catppuccin Community",
            {
                "Catppuccin Macchiato", true, 32, true, 12, 8, 14, 26,
                {"#24273a", "#cad3f5", "#ed8796", "#494d64", "#a6da95", "#eed49f"},
                {"#363a4f", "#cad3f5", "#ed8796", "#5b6078", "#b7bdf8", "#f4dbd6"},
                {"#363a4f", "#ed8796", "#eed49f", "#5b6078", "#b7bdf8", "#ed8796"},
                {"#363a4f", "#cad3f5", "#ed8796", "#24273a", "#f5a97f"},
                {"#24273a", "#cad3f5", "#494d64", "#f5a97f", "#7dc4e4", "#363a4f", "#b7bdf8"},
                {"#24273a", "#f5bde6", "#8aadf4", "#24273a", "#f5a97f"},
                {"#24273a", "#f4dbd6", "#91d7e3", "#5b6078"}
            }
        },
        {
            "classic-far-blue",
            "Classic Norton / FAR Blue",
            "Orthodox file manager heritage: cobalt blue panels, cyan text, red alerts",
            "FAR Manager Heritage",
            {
                "Classic Far Blue", true, 35, true, 15, 10, 16, 26,
                {"#000080", "#00ffff", "#ffff00", "#00aaaa", "#000000", "#ffff55"},
                {"#303848", "#ffffff", "#ffff55", "#485468", "#00ffff", "#ffffff"},
                {"#800000", "#ffffff", "#ffff00", "#a80000", "#ffffff", "#ffff55"},
                {"#303848", "#ffffff", "#00ffff", "#000080", "#ffff00"},
                {"#000080", "#ffffff", "#00aaaa", "#000000", "#00ffff", "#00aaaa", "#000000"},
                {"#000080", "#ffffff", "#00ffff", "#00aaaa", "#000000"},
                {"#000000", "#ffffff", "#000000", "#00aaaa"}
            }
        },
        {
            "dracula",
            "Dracula Dark",
            "Dark gothic theme with vibrant cyan, pink highlights, and purple base",
            "Zeno Rocha",
            {
                "Dracula", true, 34, true, 10, 8, 14, 26,
                {"#282a36", "#f8f8f2", "#ff79c6", "#44475a", "#50fa7b", "#f1fa8c"},
                {"#21222c", "#f8f8f2", "#ff79c6", "#44475a", "#8be9fd", "#bd93f9"},
                {"#441d24", "#ff5555", "#f1fa8c", "#66242c", "#f8f8f2", "#ff5555"},
                {"#21222c", "#f8f8f2", "#8be9fd", "#44475a", "#50fa7b"},
                {"#282a36", "#f8f8f2", "#44475a", "#f1fa8c", "#6272a4", "#44475a", "#8be9fd"},
                {"#282a36", "#f8f8f2", "#bd93f9", "#44475a", "#50fa7b"},
                {"#191a21", "#ff79c6", "#282a36", "#8be9fd"}
            }
        },
        {
            "nord",
            "Nordic Frost",
            "Arctic, north-bluish palette tuned for long-session eye ergonomics",
            "Arctic Ice Studio",
            {
                "Nordic Frost", true, 32, true, 10, 8, 12, 26,
                {"#2e3440", "#eceff4", "#88c0d0", "#434c5e", "#8fbcbb", "#ebcb8b"},
                {"#3b4252", "#eceff4", "#88c0d0", "#4c566a", "#81a1c1", "#d8dee9"},
                {"#3b3236", "#bf616a", "#ebcb8b", "#4c393e", "#d8dee9", "#bf616a"},
                {"#3b4252", "#eceff4", "#81a1c1", "#434c5e", "#88c0d0"},
                {"#2e3440", "#eceff4", "#434c5e", "#88c0d0", "#4c566a", "#3b4252", "#88c0d0"},
                {"#2e3440", "#eceff4", "#81a1c1", "#434c5e", "#88c0d0"},
                {"#242933", "#88c0d0", "#2e3440", "#81a1c1"}
            }
        },
        {
            "gruvbox-dark",
            "Gruvbox Retro Dark",
            "Warm retro groove theme with earthen tones, cream text, and amber accents",
            "Pavel Pertsev",
            {
                "Gruvbox Retro Dark", true, 35, true, 12, 8, 15, 26,
                {"#282828", "#ebdbb2", "#fabd2f", "#504945", "#b8bb26", "#fe8019"},
                {"#3c3836", "#ebdbb2", "#fabd2f", "#504945", "#8ec07c", "#d5c4a1"},
                {"#3d2524", "#fb4934", "#fabd2f", "#542d2a", "#ebdbb2", "#fb4934"},
                {"#3c3836", "#ebdbb2", "#fabd2f", "#504945", "#b8bb26"},
                {"#282828", "#ebdbb2", "#504945", "#fabd2f", "#7c6f64", "#3c3836", "#8ec07c"},
                {"#282828", "#ebdbb2", "#83a598", "#504945", "#fabd2f"},
                {"#1d2021", "#fe8019", "#282828", "#83a598"}
            }
        },
        {
            "cyberpunk-neon",
            "Cyberpunk 2077 Night City",
            "High-contrast neon yellow, cyan, and deep obsidian dark matrix",
            "Cyberpunk Aesthetic",
            {
                "Cyberpunk Neon", true, 40, true, 16, 10, 18, 26,
                {"#0d0f18", "#00f0ff", "#fee801", "#23293e", "#00f0ff", "#ff0055"},
                {"#151928", "#e6e8ee", "#fee801", "#272e47", "#00f0ff", "#fee801"},
                {"#2b0914", "#ff0055", "#fee801", "#4a1224", "#ffffff", "#ff0055"},
                {"#151928", "#e6e8ee", "#00f0ff", "#fee801", "#0d0f18"},
                {"#0d0f18", "#00f0ff", "#272e47", "#fee801", "#47537a", "#151928", "#fee801"},
                {"#0d0f18", "#00f0ff", "#fee801", "#272e47", "#ff0055"},
                {"#08090f", "#ff0055", "#0d0f18", "#fee801"}
            }
        },
        {
            "solarized-light",
            "Solarized Light",
            "Precision engineered warm light background with muted cyan and amber contrast",
            "Ethan Schoonover",
            {
                "Solarized Light", false, 32, true, 12, 8, 12, 26,
                {"#fdf6e3", "#586e75", "#b58900", "#eee8d5", "#268bd2", "#cb4b16"},
                {"#eee8d5", "#073642", "#b58900", "#e0dac8", "#268bd2", "#002b36"},
                {"#fbe7e4", "#dc322f", "#b58900", "#f5cdc7", "#dc322f", "#dc322f"},
                {"#eee8d5", "#073642", "#268bd2", "#268bd2", "#fdf6e3"},
                {"#fdf6e3", "#586e75", "#eee8d5", "#268bd2", "#93a1a1", "#eee8d5", "#268bd2"},
                {"#fdf6e3", "#073642", "#268bd2", "#eee8d5", "#cb4b16"},
                {"#eee8d5", "#cb4b16", "#fdf6e3", "#586e75"}
            }
        }
    };
    return kPresets;
}

const ThemePreset* FindPresetById(const std::string& id) {
    for (const auto& preset : GetBuiltinPresets()) {
        if (preset.id == id) return &preset;
    }
    return nullptr;
}

} // namespace far2l_theme
