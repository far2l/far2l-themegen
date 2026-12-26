# far2l Theme Generator (C++17 & wxWidgets)

Native desktop application for designing **far2l** (Far Manager 2 Linux) color themes parametrically using **CIELAB / CIELCH / HSL** color effects, **CIEDE2000 (ΔE₀₀)** readability auto-tuning, and automatic **16-color CRT fallback** mapping (`B_CYAN | F_BLACK`).

## Features

- **Modern C++17 + wxWidgets 3.0/3.2** native cross-platform GUI (`wxFrame`, `wxMenuBar`, `wxToolBar`, `wxStatusBar`, `wxSplitterWindow`, `wxNotebook`, `wxScrolledWindow`, `wxColourPickerCtrl`, `wxSlider`, `wxSpinCtrl`, `wxChoice`, `wxCheckBox`, `wxSearchCtrl`, `wxListCtrl` with live dual-color swatch icons, `wxAutoBufferedPaintDC`, `wxFileDialog`, `wxFileConfig`, `wxClipboard`).
- **Parametric Block Seeds**: Edit only a few base colors across **Panels**, **Dialogs**, **Warning Dialogs**, **Menus**, **Editor/Viewer**, **Command Line**, and **Keybar** — all ~160 far2l attributes are generated automatically.
- **KDE-style Algorithmic Effects**:
  - 3D box bevel lines relative to block background
  - Desaturated & darkened disabled/grayed states
  - Warm hue-shifted highlight accents (+45° LCH)
  - Inverted-luminance tinted selection rows
  - Sunken/raised edit & combo boxes with unmodified text state
  - Aggressive default button luminance shift (±26–28%) for immediate visual prominence
- **CIEDE2000 (ΔE₀₀) Readability Auto-Tuning**: Automatically shifts foreground lightness in CIELCH space to meet your chosen minimum target ΔE₀₀, while reporting WCAG 2.1 contrast ratios.
- **Interactive Live Terminal Preview**:
  - Dual file panels, top horizontal menu, pulldown menu dropdown, Copy dialog, Warning alert dialog, command line, keybar, and editor view.
  - Menu and dialogs are laid out **side-by-side without overlapping** in Combined mode.
  - **Clean solid buttons without CGA `[` `]` braces**.
  - Hover hints and **click-to-inspect** on every drawn element.
- **7 Built-in Presets**: Catppuccin Macchiato, Classic Norton / FAR Blue, Dracula Dark, Nordic Frost, Gruvbox Retro Dark, Cyberpunk 2077 Night City, and Solarized Light.
- **Full Workflow Support**:
  - Undo / Redo seed history (`Ctrl+Z` / `Ctrl+Y`)
  - Save / Load seed profiles (`.ini`)
  - Import existing `.farcolors` themes
  - Export exact `[farcolors]` format (`Ctrl+S`) or copy to clipboard (`Ctrl+Shift+C`)
- **Headless CLI Tool (`far2l_theme_cli`)**: Generate themes, list presets, or run color-science self-tests without a display server.

## Project Layout

```text
far2l_theme_gen/
├── CMakeLists.txt
├── build.sh
├── README.md
└── src/
    ├── color_science.hpp / .cpp       # sRGB, XYZ (D65), CIELAB, CIELCH, HSL, CIEDE2000, WCAG, CRT-16
    ├── far2l_theme_engine.hpp / .cpp  # All ~160 far2l keys, effects, .farcolors formatter/parser, INI I/O
    ├── presets.hpp / .cpp             # 7 built-in theme presets
    ├── preview_canvas.hpp / .cpp      # Buffered interactive preview with hit-testing & hover hints
    ├── inspector_dialog.hpp / .cpp    # Detailed HEX/RGB/LAB/LCH/HSL/CRT/ΔE00 inspector modal
    ├── main_frame.hpp / .cpp          # Complete wxWidgets desktop workbench
    ├── main.cpp                       # wxApp entry point
    └── cli_main.cpp                   # Headless CLI generator & self-test runner
```

## Build Instructions

### Ubuntu / Debian
```bash
sudo apt install cmake g++ libwxgtk3.2-dev
chmod +x build.sh && ./build.sh
```
*(On older releases, use `libwxgtk3.0-gtk3-dev`.)*

### Fedora
```bash
sudo dnf install cmake gcc-c++ wxGTK-devel
cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j
```

### Arch Linux
```bash
sudo pacman -S cmake gcc wxwidgets-gtk3
cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j
```

### macOS (Homebrew)
```bash
brew install cmake wxwidgets
cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j
```

### Windows (vcpkg + MSVC)
```powershell
vcpkg install wxwidgets:x64-windows
cmake -B build -DCMAKE_TOOLCHAIN_FILE=C:\vcpkg\scripts\buildsystems\vcpkg.cmake
cmake --build build --config Release
```

### Headless CLI Only (no wxWidgets required)
```bash
cmake -B build -DBUILD_GUI=OFF -DBUILD_CLI=ON
cmake --build build -j
./build/far2l_theme_cli --list
./build/far2l_theme_cli --preset catppuccin-macchiato --out custom.farcolors
./build/far2l_theme_cli --self-test
```

## Installing Generated Themes in far2l

Copy your exported `.farcolors` file to your far2l palette/config directory (typically `~/.config/far2l/settings/` or via far2l **Options → Colors → Import**).
