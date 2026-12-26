// far2l_theme_engine.cpp - Parametric far2l Theme Engine Implementation
#include "far2l_theme_engine.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <regex>
#include <sstream>

namespace far2l_theme {

using namespace far2l_color;

namespace {

std::string Trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

std::string InferCategory(const std::string& key) {
    const auto dot = key.find('.');
    if (dot == std::string::npos) return "Misc";
    const std::string prefix = key.substr(0, dot);
    if (prefix == "HMenu") return "Menu";
    if (prefix == "Not") return "Misc";
    return prefix;
}

} // namespace

ColorPair MakeColorPair(
    const Rgb& bg,
    const Rgb& fg,
    double minDeltaE,
    bool enforceDeltaE,
    bool isDark,
    const std::string& description,
    const std::string& category
) {
    Rgb finalFg = fg;
    if (enforceDeltaE) {
        finalFg = EnsureReadabilityDeltaE(bg, fg, minDeltaE, isDark);
    }

    const double dE = DeltaE2000(RgbToLab(bg), RgbToLab(finalFg));
    const double wcag = GetWcagContrast(bg, finalFg);

    return {
        bg,
        finalFg,
        MapToCrtColor(bg),
        MapToCrtColor(finalFg),
        dE,
        wcag,
        category,
        description
    };
}

ThemeMap GenerateFar2lTheme(const ThemeConfig& cfg) {
    ThemeMap entries;

    const bool isDark = cfg.isDark;
    const double minDE = static_cast<double>(cfg.minDeltaE);
    const bool enforce = cfg.enforceDeltaE;
    const double boxOff = static_cast<double>(cfg.box3dOffset);
    const double disDrop = static_cast<double>(cfg.disabledLuminanceDrop);
    const double btnBoost = static_cast<double>(cfg.buttonLuminanceBoost);
    const double defShift = static_cast<double>(cfg.defaultButtonShift);

    auto make = [&](const std::string& key,
                    const Rgb& bg,
                    const Rgb& fg,
                    const std::string& desc,
                    const std::string& cat) {
        entries[key] = MakeColorPair(bg, fg, minDE, enforce, isDark, desc, cat);
    };

    // -----------------------------------------------------------------------
    // 1. FILE PANELS
    // -----------------------------------------------------------------------
    const Rgb pBg = Rgb::FromHex(cfg.panel.background);
    const Rgb pFg = Rgb::FromHex(cfg.panel.foreground);
    const Rgb pBox = AdjustLuminance(pBg, isDark ? boxOff : -boxOff);
    const Rgb pHi = Rgb::FromHex(cfg.panel.highlight);
    const Rgb pCurBg = Rgb::FromHex(cfg.panel.cursorBg);
    const Rgb pCurFg = Rgb::FromHex(cfg.panel.cursorFg);
    const Rgb pInfo = Rgb::FromHex(cfg.panel.infoAccent);

    make("Panel.Box", pBg, pBox, "Frame border of the file panel", "Panel");
    make("Panel.Text", pBg, pFg, "Normal file and directory entries", "Panel");
    make("Panel.Text.Highlight", pBg, pHi, "Highlighted matching letters in file names", "Panel");
    make("Panel.Text.Selected", pBg, pHi, "Marked / selected files (e.g. via Insert)", "Panel");
    make("Panel.Text.Info", pBg, pInfo, "Panel status and column information text", "Panel");

    make("Panel.Cursor", pCurBg, pCurFg, "Active selection cursor bar", "Panel");
    make("Panel.Cursor.Selected", pCurBg, AdjustLuminance(pCurFg, isDark ? 15.0 : -15.0),
         "Cursor bar over already marked item", "Panel");

    make("Panel.Title", pBg, AdjustLuminance(pFg, isDark ? -10.0 : 10.0),
         "Panel path and title banner", "Panel");
    make("Panel.Title.Column", AdjustLuminance(pBg, isDark ? 8.0 : -8.0), pInfo,
         "Column header bar (Name, Size, Date)", "Panel");
    make("Panel.Title.Selected", pCurBg, AdjustLuminance(pCurFg, 10.0),
         "Active panel title indicator", "Panel");

    make("Panel.DragText", pCurBg, pInfo, "Drag & drop ghost text label", "Panel");
    make("Panel.Info.Selected", pBg, pInfo, "Selected files summary counter at bottom", "Panel");
    make("Panel.Info.Total", AdjustLuminance(pBg, isDark ? 8.0 : -8.0), pHi,
         "Total directory byte size info", "Panel");
    make("Panel.Info.Tota", AdjustLuminance(pBg, isDark ? 8.0 : -8.0), pHi,
         "Total directory byte size info alias", "Panel");
    make("Panel.ScreensNumber", pBg, pFg, "Multiple screens indicator", "Panel");
    make("Panel.Scrollbar", pBg, AdjustLuminance(pBox, isDark ? 10.0 : -10.0),
         "Panel vertical scrollbar track/thumb", "Panel");

    // -----------------------------------------------------------------------
    // 2. DIALOGS
    // -----------------------------------------------------------------------
    const Rgb dBg = Rgb::FromHex(cfg.dialog.background);
    const Rgb dFg = Rgb::FromHex(cfg.dialog.foreground);
    const Rgb dTitle = Rgb::FromHex(cfg.dialog.titleFg);
    const Rgb dHi = Rgb::FromHex(cfg.dialog.highlight);
    const Rgb dBox = AdjustLuminance(dBg, isDark ? boxOff : -boxOff);

    make("Dialog.Box", dBg, dBox, "Main dialog 3D window frame", "Dialog");
    make("Dialog.Box.Title", dBg, dTitle, "Dialog title bar text", "Dialog");
    make("Dialog.Box.Title.Highlight", AdjustLuminance(dBg, isDark ? 8.0 : -8.0), dHi,
         "Dialog title active highlight", "Dialog");
    make("Dialog.Text", dBg, dFg, "Normal static text labels in dialogs", "Dialog");
    make("Dialog.Text.Highlight", dBg, dHi, "Hotkeys and accelerator letters in dialog labels", "Dialog");

    const Rgb dDisabledFg = MakeDisabled(dFg, -disDrop);
    make("Dialog.Disabled", dBg, dDisabledFg, "Disabled text element inside dialogs", "Dialog");

    // Standard Buttons
    const Rgb dBtnBg = Rgb::FromHex(cfg.dialog.buttonBg);
    const Rgb dBtnFg = Rgb::FromHex(cfg.dialog.buttonFg);
    const SelectedPair dBtnSel = ComputeSelectedPair(dBtnBg, dBtnFg, minDE, enforce, isDark);

    make("Dialog.Button", dBtnBg, AdjustLuminance(dBtnFg, isDark ? btnBoost : -btnBoost),
         "Standard dialog push button", "Dialog");
    make("Dialog.Button.Highlight", dBtnBg, dHi, "Button hotkey accelerator letter", "Dialog");
    make("Dialog.Button.Selected", dBtnSel.bg, dBtnSel.fg, "Focused / pressed button state", "Dialog");
    make("Dialog.Button.Highlight.Selected", dBtnSel.bg, dHi, "Focused button hotkey accelerator", "Dialog");

    // Default Button (aggressively lightened on dark themes / darkened on light themes)
    const Rgb defBtnBg = AdjustLuminance(dBtnBg, isDark ? defShift : -(defShift + 2.0));
    const Rgb defBtnFg = AdjustLuminance(defBtnBg, isDark ? -50.0 : 50.0);
    const Rgb defBtnHigh = isDark ? Rgb{128, 32, 0} : Rgb{255, 255, 85};
    const SelectedPair defBtnSel = ComputeSelectedPair(defBtnBg, defBtnFg, minDE, enforce, isDark);

    make("Dialog.DefaultButton", defBtnBg, defBtnFg,
         "Default (Enter) button with distinct high-contrast background", "Dialog");
    make("Dialog.DefaultButton.Highlight", defBtnBg, defBtnHigh,
         "Default button hotkey accelerator", "Dialog");
    make("Dialog.DefaultButton.Selected", defBtnSel.bg, defBtnSel.fg,
         "Default button focused", "Dialog");
    make("Dialog.DefaultButton.Highlight.Selected", defBtnSel.bg, dHi,
         "Default button hotkey focused", "Dialog");

    // Edit fields (sunken / raised)
    const Rgb editBg = AdjustLuminance(dBg, isDark ? -20.0 : 25.0);
    const Rgb editFg = AdjustLuminance(dFg, isDark ? 15.0 : -15.0);
    const Rgb editUnchanged = MakeDisabled(editFg, -10.0, 0.4);
    const Rgb editDisabled = MakeDisabled(editFg, -18.0, 0.1);
    const SelectedPair editSel = ComputeSelectedPair(editBg, editFg, minDE, enforce, isDark);

    make("Dialog.Edit", editBg, editFg, "Text input edit box field", "Dialog");
    make("Dialog.Edit.Unchanged", editBg, editUnchanged, "Unmodified / default text in edit field", "Dialog");
    make("Dialog.Edit.Disabled", AdjustLuminance(dBg, isDark ? 5.0 : -5.0), editDisabled,
         "Disabled edit field", "Dialog");
    make("Dialog.Edit.Selected", editSel.bg, editSel.fg, "Text selection inside edit field", "Dialog");

    // Combo box
    const SelectedPair comboSel = ComputeSelectedPair(dBg, dFg, minDE, enforce, isDark);
    const Rgb arrowFg = AdjustLuminance(dFg, isDark ? btnBoost : -btnBoost);

    make("Dialog.Combo", dBg, dHi, "Combobox container", "Dialog");
    make("Dialog.Combo.Box", dBg, dBox, "Combobox frame border", "Dialog");
    make("Dialog.Combo.Title", dBg, dTitle, "Combobox title label", "Dialog");
    make("Dialog.Combo.Text", dBg, dFg, "Combobox current item text", "Dialog");
    make("Dialog.Combo.Highlight", dBg, dHi, "Combobox accelerator letter", "Dialog");
    make("Dialog.Combo.Disabled", editBg, dDisabledFg, "Combobox disabled state", "Dialog");
    make("Dialog.Combo.GrayText", dBtnBg, dDisabledFg, "Combobox secondary gray text", "Dialog");
    make("Dialog.Combo.Selected", comboSel.bg, comboSel.fg, "Combobox highlighted dropdown row", "Dialog");
    make("Dialog.Combo.Text.Selected", comboSel.bg, dHi, "Selected row text", "Dialog");
    make("Dialog.Combo.Highlight.Selected", comboSel.bg, AdjustLuminance(dHi, 10.0),
         "Selected row hotkey", "Dialog");
    make("Dialog.Combo.GrayText.Selected", dBg, dHi, "Selected secondary text", "Dialog");
    make("Dialog.Combo.Arrows", editBg, arrowFg, "Combobox dropdown toggle arrow", "Dialog");
    make("Dialog.Combo.Arrows.Disabled", AdjustLuminance(dBg, isDark ? 8.0 : -8.0), dDisabledFg,
         "Disabled dropdown arrow", "Dialog");
    make("Dialog.Combo.Arrows.Selected", comboSel.bg, arrowFg, "Focused dropdown arrow", "Dialog");
    make("Dialog.Combo.Scrollbar", dBg, dBox, "Combobox list scrollbar", "Dialog");

    // List box in dialog
    const Rgb listBg = AdjustLuminance(dBg, isDark ? 8.0 : -8.0);
    const SelectedPair listSel = ComputeSelectedPair(listBg, dFg, minDE, enforce, isDark);

    make("Dialog.List", listBg, dHi, "List box background and default marker", "Dialog");
    make("Dialog.List.Box", dBg, dTitle, "List box outer border frame", "Dialog");
    make("Dialog.List.Title", dBg, dBox, "List box title header", "Dialog");
    make("Dialog.List.Text", dBg, dFg, "List box item text", "Dialog");
    make("Dialog.List.Highlight", dBg, dHi, "List box item accelerator hotkey", "Dialog");
    make("Dialog.List.Disabled", listBg, dDisabledFg, "List box disabled item", "Dialog");
    make("Dialog.List.GrayText", dBtnBg, dDisabledFg, "List box secondary gray text", "Dialog");
    make("Dialog.List.Selected", listSel.bg, listSel.fg, "List box focused selected row", "Dialog");
    make("Dialog.List.Text.Selected", listSel.bg, dHi, "List box selected row text", "Dialog");
    make("Dialog.List.Highlight.Selected", listSel.bg, AdjustLuminance(dHi, 10.0),
         "List box selected row hotkey", "Dialog");
    make("Dialog.List.GrayText.Selected", editBg, AdjustLuminance(dFg, -10.0),
         "List box selected secondary text", "Dialog");
    make("Dialog.List.Arrows", AdjustLuminance(listBg, 12.0), arrowFg,
         "List box navigation scroll arrows", "Dialog");
    make("Dialog.List.Arrows.Disabled", listBg, dDisabledFg, "List box disabled scroll arrow", "Dialog");
    make("Dialog.List.Arrows.Selected", listSel.bg, arrowFg, "List box active scroll arrow", "Dialog");
    make("Dialog.List.Scrollbar", dBg, dBox, "List box scrollbar track & thumb", "Dialog");
    make("Dialog.OverflowArrow", editBg, dHi, "Edit field overflow indicator", "Dialog");

    // -----------------------------------------------------------------------
    // 3. WARNING / ERROR DIALOGS
    // -----------------------------------------------------------------------
    const Rgb wBg = Rgb::FromHex(cfg.warnDialog.background);
    const Rgb wFg = Rgb::FromHex(cfg.warnDialog.foreground);
    const Rgb wTitle = Rgb::FromHex(cfg.warnDialog.titleFg);
    const Rgb wHi = Rgb::FromHex(cfg.warnDialog.highlight);
    const Rgb wBox = AdjustLuminance(wBg, isDark ? boxOff : -boxOff);

    make("WarnDialog.Box", wBg, wFg, "Error/Warning dialog alert box frame", "WarnDialog");
    make("WarnDialog.Box.Title", wBg, wTitle, "Warning dialog title text", "WarnDialog");
    make("WarnDialog.Box.Title.Highlight", AdjustLuminance(wBg, 15.0), AdjustLuminance(wTitle, 10.0),
         "Warning dialog title highlight", "WarnDialog");
    make("WarnDialog.Text", wBg, wFg, "Warning prompt message text", "WarnDialog");
    make("WarnDialog.Text.Highlight", wBg, wHi, "Warning hotkey accelerator letter", "WarnDialog");

    const Rgb wDisabledFg = MakeDisabled(wFg, -disDrop);
    make("WarnDialog.Disabled", wBg, wDisabledFg, "Warning dialog disabled element", "WarnDialog");

    // Warning buttons
    const Rgb wBtnBg = Rgb::FromHex(cfg.warnDialog.buttonBg);
    const Rgb wBtnFg = Rgb::FromHex(cfg.warnDialog.buttonFg);
    const SelectedPair wBtnSel = ComputeSelectedPair(wBtnBg, wBtnFg, minDE, enforce, isDark);

    make("WarnDialog.Button", wBtnBg, AdjustLuminance(wBtnFg, isDark ? btnBoost : -btnBoost),
         "Warning action button", "WarnDialog");
    make("WarnDialog.Button.Highlight", wBtnBg, wHi, "Warning button accelerator letter", "WarnDialog");
    make("WarnDialog.Button.Selected", wBtnSel.bg, wBtnSel.fg, "Warning focused button", "WarnDialog");
    make("WarnDialog.Button.Highlight.Selected", wBtnSel.bg, wHi,
         "Warning focused button hotkey", "WarnDialog");

    // Warning Default Button (aggressive contrast)
    const Rgb wDefBtnBg = AdjustLuminance(wBtnBg, isDark ? defShift : -(defShift + 2.0));
    const Rgb wDefBtnFg = AdjustLuminance(wDefBtnBg, isDark ? -50.0 : 50.0);
    const Rgb wDefBtnHigh = isDark ? Rgb{128, 0, 0} : Rgb{255, 255, 85};
    const SelectedPair wDefBtnSel = ComputeSelectedPair(wDefBtnBg, wDefBtnFg, minDE, enforce, isDark);

    make("WarnDialog.DefaultButton", wDefBtnBg, wDefBtnFg,
         "Warning default confirmation button with aggressive contrast", "WarnDialog");
    make("WarnDialog.DefaultButton.Highlight", wDefBtnBg, wDefBtnHigh,
         "Warning default button hotkey", "WarnDialog");
    make("WarnDialog.DefaultButton.Selected", wDefBtnSel.bg, wDefBtnSel.fg,
         "Warning default button focused", "WarnDialog");
    make("WarnDialog.DefaultButton.Highlight.Selected", wDefBtnSel.bg, wHi,
         "Warning default button hotkey focused", "WarnDialog");

    // Warning Edit
    const Rgb wEditBg = AdjustLuminance(wBg, isDark ? -18.0 : 20.0);
    const Rgb wEditFg = AdjustLuminance(wFg, 15.0);
    const SelectedPair wEditSel = ComputeSelectedPair(wEditBg, wEditFg, minDE, enforce, isDark);

    make("WarnDialog.Edit", wEditBg, wEditFg, "Warning prompt edit input", "WarnDialog");
    make("WarnDialog.Edit.Unchanged", wEditBg, MakeDisabled(wEditFg, -10.0),
         "Warning prompt unmodified text", "WarnDialog");
    make("WarnDialog.Edit.Disabled", wEditBg, MakeDisabled(wEditFg, -20.0),
         "Warning disabled edit", "WarnDialog");
    make("WarnDialog.Edit.Selected", wEditSel.bg, wEditSel.fg,
         "Warning text selection in edit", "WarnDialog");

    // Warning Combo
    const SelectedPair wComboSel = ComputeSelectedPair(wBg, wFg, minDE, enforce, isDark);

    make("WarnDialog.Combo", wBg, wHi, "Warning combo container", "WarnDialog");
    make("WarnDialog.Combo.Box", wBg, wFg, "Warning combo frame border", "WarnDialog");
    make("WarnDialog.Combo.Title", wBg, wFg, "Warning combo title", "WarnDialog");
    make("WarnDialog.Combo.Text", wBg, AdjustLuminance(wFg, 10.0), "Warning combo text", "WarnDialog");
    make("WarnDialog.Combo.Highlight", wBg, wFg, "Warning combo accelerator", "WarnDialog");
    make("WarnDialog.Combo.Disabled", wEditBg, MakeDisabled(wFg, -15.0),
         "Warning combo disabled", "WarnDialog");
    make("WarnDialog.Combo.GrayText", AdjustLuminance(wBg, 8.0), wDisabledFg,
         "Warning combo secondary text", "WarnDialog");
    make("WarnDialog.Combo.Selected", wComboSel.bg, wComboSel.fg,
         "Warning combo selected row", "WarnDialog");
    make("WarnDialog.Combo.Text.Selected", wComboSel.bg, wHi,
         "Warning combo selected text", "WarnDialog");
    make("WarnDialog.Combo.Highlight.Selected", wComboSel.bg, AdjustLuminance(wHi, 10.0),
         "Warning combo selected hotkey", "WarnDialog");
    make("WarnDialog.Combo.GrayText.Selected", wBg, wHi,
         "Warning combo selected secondary", "WarnDialog");
    make("WarnDialog.Combo.Arrows", wBg, wHi, "Warning combo dropdown arrow", "WarnDialog");
    make("WarnDialog.Combo.Arrows.Disabled", AdjustLuminance(wBg, 8.0), MakeDisabled(wFg, -15.0),
         "Warning combo disabled arrow", "WarnDialog");
    make("WarnDialog.Combo.Arrows.Selected", wComboSel.bg, wHi,
         "Warning combo focused arrow", "WarnDialog");
    make("WarnDialog.Combo.Scrollbar", wBg, wBox, "Warning combo scrollbar", "WarnDialog");

    // Warning List
    make("WarnDialog.List", wBg, wFg, "Warning list box container", "WarnDialog");
    make("WarnDialog.List.Box", wBg, wFg, "Warning list box frame", "WarnDialog");
    make("WarnDialog.List.Title", wBg, wFg, "Warning list title", "WarnDialog");
    make("WarnDialog.List.Text", wFg, wBg, "Warning list inverted text item", "WarnDialog");
    make("WarnDialog.List.Highlight", wFg, Rgb{255, 255, 203}, "Warning list hotkey item", "WarnDialog");
    make("WarnDialog.List.Disabled", wFg, Rgb{105, 105, 105}, "Warning list disabled item", "WarnDialog");
    make("WarnDialog.List.GrayText", wBg, wFg, "Warning list gray text", "WarnDialog");
    make("WarnDialog.List.Selected", wBg, wFg, "Warning list selected row", "WarnDialog");
    make("WarnDialog.List.Text.Selected", AdjustLuminance(wBg, 15.0), AdjustLuminance(wFg, 5.0),
         "Warning list selected text", "WarnDialog");
    make("WarnDialog.List.Highlight.Selected", wBtnBg, wHi,
         "Warning list selected hotkey", "WarnDialog");
    make("WarnDialog.List.GrayText.Selected", AdjustLuminance(wBg, 10.0), wFg,
         "Warning list selected secondary", "WarnDialog");
    make("WarnDialog.List.Arrows", wBg, wFg, "Warning list scroll arrow", "WarnDialog");
    make("WarnDialog.List.Arrows.Disabled", AdjustLuminance(wFg, 10.0), MakeDisabled(wFg, -15.0),
         "Warning list disabled arrow", "WarnDialog");
    make("WarnDialog.List.Arrows.Selected", wBtnBg, wHi,
         "Warning list focused arrow", "WarnDialog");
    make("WarnDialog.List.Scrollbar", wBg, wBox, "Warning list scrollbar", "WarnDialog");
    make("WarnDialog.OverflowArrow", wEditBg, wFg, "Warning edit overflow arrow", "WarnDialog");

    // -----------------------------------------------------------------------
    // 4. MENUS & TOP HORIZONTAL MENU (HMenu)
    // -----------------------------------------------------------------------
    const Rgb mBg = Rgb::FromHex(cfg.menu.background);
    const Rgb mFg = Rgb::FromHex(cfg.menu.foreground);
    const Rgb mHi = Rgb::FromHex(cfg.menu.highlight);
    const Rgb mBox = AdjustLuminance(mBg, isDark ? boxOff : -boxOff);
    const Rgb mSelBg = Rgb::FromHex(cfg.menu.selectedBg);
    const Rgb mSelFg = Rgb::FromHex(cfg.menu.selectedFg);
    const Rgb mDisabledFg = MakeDisabled(mFg, -disDrop);
    const Rgb prefixFg = AdjustLuminance(mFg, isDark ? 10.0 : -10.0);
    const Rgb mArrowFg = AdjustLuminance(mFg, isDark ? btnBoost : -btnBoost);

    make("Menu.Box", mBg, mBox, "Dropdown menu border box", "Menu");
    make("Menu.Title", mBg, AdjustLuminance(mFg, 10.0), "Dropdown menu category title", "Menu");
    make("Menu.Text", mBg, mFg, "Standard menu command item text", "Menu");
    make("Menu.Highlight", mBg, mHi, "Menu item accelerator hotkey letter", "Menu");
    make("Menu.Text.Disabled", mBg, mDisabledFg, "Disabled unselectable menu item", "Menu");
    make("Menu.GrayText", mBg, mDisabledFg, "Secondary menu item info text", "Menu");
    make("Menu.Text.Selected", mSelBg, mSelFg, "Currently highlighted / active menu row", "Menu");
    make("Menu.Highlight.Selected", mSelBg, AdjustLuminance(mHi, 10.0),
         "Active menu item hotkey letter", "Menu");
    make("Menu.GrayText.Selected", mBg, mDisabledFg, "Active menu secondary info", "Menu");
    make("Menu.Prefix", mSelBg, prefixFg, "Checkmark / bullet prefix icon", "Menu");
    make("Menu.Prefix.Selected", AdjustLuminance(mBg, 8.0), AdjustLuminance(mSelFg, 10.0),
         "Selected item checkmark prefix", "Menu");
    make("Menu.Arrows", mBg, mArrowFg, "Submenu cascading pointer arrow", "Menu");
    make("Menu.Arrows.Disabled", AdjustLuminance(mBg, 8.0), mDisabledFg,
         "Disabled submenu arrow", "Menu");
    make("Menu.Arrows.Selected", AdjustLuminance(mBg, 15.0), mArrowFg,
         "Selected item submenu arrow", "Menu");
    make("Menu.Scrollbar", mBg, mBox, "Long menu dropdown scrollbar", "Menu");

    const Rgb hmBg = AdjustLuminance(mBg, isDark ? 8.0 : -8.0);
    make("HMenu.Text", hmBg, mFg, "Top menu bar inactive item", "Menu");
    make("HMenu.Highlight", hmBg, AdjustLuminance(mSelFg, 10.0),
         "Top menu bar hotkey letter", "Menu");
    make("HMenu.Text.Selected", mSelBg, mSelFg, "Top menu bar currently open menu", "Menu");
    make("HMenu.Highlight.Selected", mSelBg, mHi, "Top menu bar active hotkey", "Menu");

    // -----------------------------------------------------------------------
    // 5. EDITOR & VIEWER
    // -----------------------------------------------------------------------
    const Rgb edBg = Rgb::FromHex(cfg.editor.background);
    const Rgb edFg = Rgb::FromHex(cfg.editor.foreground);
    const Rgb edSelBg = Rgb::FromHex(cfg.editor.selectedBg);
    const Rgb edSelFg = Rgb::FromHex(cfg.editor.selectedFg);
    const Rgb edLines = Rgb::FromHex(cfg.editor.lineNumbers);
    const Rgb edStatBg = Rgb::FromHex(cfg.editor.statusBg);
    const Rgb edStatFg = Rgb::FromHex(cfg.editor.statusFg);

    make("Editor.Text", edBg, edFg, "Built-in file editor source code text", "Editor");
    make("Editor.LineNumber", edBg, edLines, "Editor left margin line numbers", "Editor");
    make("Editor.Text.Selected", edSelBg, edSelFg, "Selected block of code in editor", "Editor");
    make("Editor.Status", edStatBg, edStatFg, "Top status bar with file path & coordinates", "Editor");
    make("Editor.Scrollbar", edBg, AdjustLuminance(edBg, isDark ? 25.0 : -25.0),
         "Editor vertical scrollbar", "Editor");
    make("Editor.Clock", edBg, edLines, "Editor right clock display", "Editor");

    make("Viewer.Text", edStatBg, edStatFg, "Quick viewer text stream", "Viewer");
    make("Viewer.Text.Selected", edSelBg, edSelFg, "Selected text block in viewer", "Viewer");
    make("Viewer.Status", edStatBg, edStatFg, "Viewer top status bar", "Viewer");
    make("Viewer.Scrollbar", edBg, AdjustLuminance(edBg, isDark ? 25.0 : -25.0),
         "Viewer scrollbar", "Viewer");
    make("Viewer.Arrows", edStatBg, edFg, "Viewer scroll arrows", "Viewer");
    make("Viewer.Clock", edBg, edLines, "Viewer clock timestamp", "Viewer");

    // -----------------------------------------------------------------------
    // 6. COMMAND LINE & USER SCREEN
    // -----------------------------------------------------------------------
    const Rgb cmdBg = Rgb::FromHex(cfg.commandLine.background);
    const Rgb cmdFg = Rgb::FromHex(cfg.commandLine.foreground);
    const Rgb cmdPfx = Rgb::FromHex(cfg.commandLine.prefix);
    const Rgb cmdSelBg = Rgb::FromHex(cfg.commandLine.selectedBg);
    const Rgb cmdSelFg = Rgb::FromHex(cfg.commandLine.selectedFg);

    make("CommandLine", cmdBg, cmdFg, "Shell command prompt input text", "CommandLine");
    make("CommandLine.Prefix", cmdBg, cmdPfx, "Command prompt directory path prefix", "CommandLine");
    make("CommandLine.Selected", cmdSelBg, cmdSelFg,
         "Selected text inside command line prompt", "CommandLine");
    make("CommandLine.UserScreen", AdjustLuminance(cmdBg, isDark ? 8.0 : -8.0), cmdFg,
         "Terminal background when hiding panels (Ctrl-O)", "CommandLine");

    // -----------------------------------------------------------------------
    // 7. KEYBAR (Function Keys F1-F10)
    // -----------------------------------------------------------------------
    const Rgb kbBg = Rgb::FromHex(cfg.keybar.background);
    const Rgb kbNum = Rgb::FromHex(cfg.keybar.numFg);
    const Rgb kbText = Rgb::FromHex(cfg.keybar.textFg);
    const Rgb kbBtnBg = Rgb::FromHex(cfg.keybar.buttonBg);

    make("Keybar.Background", kbBg, cmdFg, "Keybar container background bar", "Keybar");
    make("Keybar.Num", kbBg, kbNum, "Function key numbers (1..10)", "Keybar");
    make("Keybar.Text", kbBtnBg, kbText, "Function key label button (Help, Copy, Edit)", "Keybar");

    // -----------------------------------------------------------------------
    // 8. HELP SYSTEM & MISC
    // -----------------------------------------------------------------------
    make("Help.Box", pBg, pBox, "Help dialog border frame", "Help");
    make("Help.Box.Title", dBg, dTitle, "Help window header title", "Help");
    make("Help.Text", pBg, pFg, "Help system article text", "Help");
    make("Help.Text.Highlight", pBg, AdjustLuminance(pHi, 10.0), "Help highlighted terms", "Help");
    make("Help.Topic", pBg, pInfo, "Help hyperlinks and topics", "Help");
    make("Help.Topic.Selected", pCurBg, pHi, "Active focused help link topic", "Help");
    make("Help.Scrollbar", pBg, AdjustLuminance(pBg, isDark ? 25.0 : -25.0),
         "Help system scrollbar", "Help");

    make("Clock", pBg, edLines, "Top-right corner system clock", "Misc");
    make("Not.Used", Rgb{0, 0, 0}, Rgb{101, 101, 101}, "Reserved slot in far2l palette", "Misc");

    return entries;
}

ThemeStats ComputeThemeStats(const ThemeMap& map) {
    ThemeStats stats;
    stats.totalKeys = map.size();
    if (map.empty()) return stats;

    double sum = 0.0;
    stats.minDeltaE = 1e9;
    for (const auto& kv : map) {
        const double dE = kv.second.deltaE;
        sum += dE;
        if (dE < stats.minDeltaE) stats.minDeltaE = dE;
        if (dE < 30.0) ++stats.lowContrastCount;
    }
    stats.avgDeltaE = std::round((sum / static_cast<double>(stats.totalKeys)) * 10.0) / 10.0;
    return stats;
}

std::string FormatColorLine(const std::string& key, const ColorPair& pair) {
    std::ostringstream ss;
    ss << key
       << "=background:" << pair.bg.ToHex()
       << " foreground:" << pair.fg.ToHex()
       << ", B_" << pair.backCrt << " | F_" << pair.foreCrt
       << "; back_rgb(" << static_cast<int>(pair.bg.r) << ", "
                        << static_cast<int>(pair.bg.g) << ", "
                        << static_cast<int>(pair.bg.b) << ")"
       << " | fore_rgb(" << static_cast<int>(pair.fg.r) << ", "
                         << static_cast<int>(pair.fg.g) << ", "
                         << static_cast<int>(pair.fg.b) << ")";
    return ss.str();
}

std::string FormatFar2lTheme(const ThemeMap& map) {
    std::ostringstream out;
    out << "[farcolors]\n";
    for (const auto& kv : map) {
        out << FormatColorLine(kv.first, kv.second) << '\n';
    }
    return out.str();
}

ThemeMap ParseFar2lTheme(const std::string& themeText) {
    ThemeMap result;
    std::istringstream iss(themeText);
    const std::regex re(
        R"(^\s*([A-Za-z0-9_.]+)\s*=\s*background:\s*(#[0-9a-fA-F]{6})\s+foreground:\s*(#[0-9a-fA-F]{6}))",
        std::regex::icase
    );

    std::string line;
    while (std::getline(iss, line)) {
        const std::string trimmed = Trim(line);
        if (trimmed.empty() || trimmed[0] == '[' || trimmed[0] == ';' || trimmed[0] == '#') {
            continue;
        }
        std::smatch match;
        if (std::regex_search(trimmed, match, re)) {
            const std::string key = match[1].str();
            const Rgb bg = Rgb::FromHex(match[2].str());
            const Rgb fg = Rgb::FromHex(match[3].str());
            result[key] = MakeColorPair(bg, fg, 30.0, false, true, "Imported " + key, InferCategory(key));
        }
    }
    return result;
}

bool SaveThemeToFile(const ThemeMap& map, const std::string& path) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;
    out << FormatFar2lTheme(map);
    return out.good();
}

bool LoadThemeFromFile(const std::string& path, ThemeMap& outMap) {
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) return false;
    std::ostringstream buffer;
    buffer << in.rdbuf();
    ThemeMap parsed = ParseFar2lTheme(buffer.str());
    if (parsed.empty()) return false;
    outMap = std::move(parsed);
    return true;
}

bool SaveSeedProfile(const ThemeConfig& cfg, const std::string& path) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    out << "[meta]\n"
        << "name=" << cfg.name << "\n"
        << "isDark=" << (cfg.isDark ? 1 : 0) << "\n"
        << "minDeltaE=" << cfg.minDeltaE << "\n"
        << "enforceDeltaE=" << (cfg.enforceDeltaE ? 1 : 0) << "\n"
        << "box3dOffset=" << cfg.box3dOffset << "\n"
        << "disabledLuminanceDrop=" << cfg.disabledLuminanceDrop << "\n"
        << "buttonLuminanceBoost=" << cfg.buttonLuminanceBoost << "\n"
        << "defaultButtonShift=" << cfg.defaultButtonShift << "\n\n";

    out << "[panel]\n"
        << "background=" << cfg.panel.background << "\n"
        << "foreground=" << cfg.panel.foreground << "\n"
        << "highlight=" << cfg.panel.highlight << "\n"
        << "cursorBg=" << cfg.panel.cursorBg << "\n"
        << "cursorFg=" << cfg.panel.cursorFg << "\n"
        << "infoAccent=" << cfg.panel.infoAccent << "\n\n";

    out << "[dialog]\n"
        << "background=" << cfg.dialog.background << "\n"
        << "foreground=" << cfg.dialog.foreground << "\n"
        << "highlight=" << cfg.dialog.highlight << "\n"
        << "buttonBg=" << cfg.dialog.buttonBg << "\n"
        << "buttonFg=" << cfg.dialog.buttonFg << "\n"
        << "titleFg=" << cfg.dialog.titleFg << "\n\n";

    out << "[warnDialog]\n"
        << "background=" << cfg.warnDialog.background << "\n"
        << "foreground=" << cfg.warnDialog.foreground << "\n"
        << "highlight=" << cfg.warnDialog.highlight << "\n"
        << "buttonBg=" << cfg.warnDialog.buttonBg << "\n"
        << "buttonFg=" << cfg.warnDialog.buttonFg << "\n"
        << "titleFg=" << cfg.warnDialog.titleFg << "\n\n";

    out << "[menu]\n"
        << "background=" << cfg.menu.background << "\n"
        << "foreground=" << cfg.menu.foreground << "\n"
        << "highlight=" << cfg.menu.highlight << "\n"
        << "selectedBg=" << cfg.menu.selectedBg << "\n"
        << "selectedFg=" << cfg.menu.selectedFg << "\n\n";

    out << "[editor]\n"
        << "background=" << cfg.editor.background << "\n"
        << "foreground=" << cfg.editor.foreground << "\n"
        << "selectedBg=" << cfg.editor.selectedBg << "\n"
        << "selectedFg=" << cfg.editor.selectedFg << "\n"
        << "lineNumbers=" << cfg.editor.lineNumbers << "\n"
        << "statusBg=" << cfg.editor.statusBg << "\n"
        << "statusFg=" << cfg.editor.statusFg << "\n\n";

    out << "[commandLine]\n"
        << "background=" << cfg.commandLine.background << "\n"
        << "foreground=" << cfg.commandLine.foreground << "\n"
        << "prefix=" << cfg.commandLine.prefix << "\n"
        << "selectedBg=" << cfg.commandLine.selectedBg << "\n"
        << "selectedFg=" << cfg.commandLine.selectedFg << "\n\n";

    out << "[keybar]\n"
        << "background=" << cfg.keybar.background << "\n"
        << "numFg=" << cfg.keybar.numFg << "\n"
        << "textFg=" << cfg.keybar.textFg << "\n"
        << "buttonBg=" << cfg.keybar.buttonBg << "\n";

    return out.good();
}

bool LoadSeedProfile(const std::string& path, ThemeConfig& outCfg) {
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) return false;

    ThemeConfig cfg = outCfg;
    std::string section;
    std::string line;
    bool loadedAny = false;

    auto setHex = [&](std::string& target, const std::string& val) {
        if (IsValidHexColor(val)) {
            target = Rgb::FromHex(val).ToHex();
            loadedAny = true;
        }
    };

    while (std::getline(in, line)) {
        const std::string t = Trim(line);
        if (t.empty() || t[0] == ';' || t[0] == '#') continue;
        if (t.front() == '[' && t.back() == ']') {
            section = t.substr(1, t.size() - 2);
            continue;
        }
        const auto eq = t.find('=');
        if (eq == std::string::npos) continue;
        const std::string k = Trim(t.substr(0, eq));
        const std::string v = Trim(t.substr(eq + 1));

        try {
            if (section == "meta") {
                if (k == "name") cfg.name = v;
                else if (k == "isDark") cfg.isDark = (std::stoi(v) != 0);
                else if (k == "minDeltaE") cfg.minDeltaE = std::clamp(std::stoi(v), 20, 65);
                else if (k == "enforceDeltaE") cfg.enforceDeltaE = (std::stoi(v) != 0);
                else if (k == "box3dOffset") cfg.box3dOffset = std::clamp(std::stoi(v), 4, 25);
                else if (k == "disabledLuminanceDrop") cfg.disabledLuminanceDrop = std::clamp(std::stoi(v), 4, 20);
                else if (k == "buttonLuminanceBoost") cfg.buttonLuminanceBoost = std::clamp(std::stoi(v), 5, 25);
                else if (k == "defaultButtonShift") cfg.defaultButtonShift = std::clamp(std::stoi(v), 10, 45);
                loadedAny = true;
            } else if (section == "panel") {
                if (k == "background") setHex(cfg.panel.background, v);
                else if (k == "foreground") setHex(cfg.panel.foreground, v);
                else if (k == "highlight") setHex(cfg.panel.highlight, v);
                else if (k == "cursorBg") setHex(cfg.panel.cursorBg, v);
                else if (k == "cursorFg") setHex(cfg.panel.cursorFg, v);
                else if (k == "infoAccent") setHex(cfg.panel.infoAccent, v);
            } else if (section == "dialog") {
                if (k == "background") setHex(cfg.dialog.background, v);
                else if (k == "foreground") setHex(cfg.dialog.foreground, v);
                else if (k == "highlight") setHex(cfg.dialog.highlight, v);
                else if (k == "buttonBg") setHex(cfg.dialog.buttonBg, v);
                else if (k == "buttonFg") setHex(cfg.dialog.buttonFg, v);
                else if (k == "titleFg") setHex(cfg.dialog.titleFg, v);
            } else if (section == "warnDialog") {
                if (k == "background") setHex(cfg.warnDialog.background, v);
                else if (k == "foreground") setHex(cfg.warnDialog.foreground, v);
                else if (k == "highlight") setHex(cfg.warnDialog.highlight, v);
                else if (k == "buttonBg") setHex(cfg.warnDialog.buttonBg, v);
                else if (k == "buttonFg") setHex(cfg.warnDialog.buttonFg, v);
                else if (k == "titleFg") setHex(cfg.warnDialog.titleFg, v);
            } else if (section == "menu") {
                if (k == "background") setHex(cfg.menu.background, v);
                else if (k == "foreground") setHex(cfg.menu.foreground, v);
                else if (k == "highlight") setHex(cfg.menu.highlight, v);
                else if (k == "selectedBg") setHex(cfg.menu.selectedBg, v);
                else if (k == "selectedFg") setHex(cfg.menu.selectedFg, v);
            } else if (section == "editor") {
                if (k == "background") setHex(cfg.editor.background, v);
                else if (k == "foreground") setHex(cfg.editor.foreground, v);
                else if (k == "selectedBg") setHex(cfg.editor.selectedBg, v);
                else if (k == "selectedFg") setHex(cfg.editor.selectedFg, v);
                else if (k == "lineNumbers") setHex(cfg.editor.lineNumbers, v);
                else if (k == "statusBg") setHex(cfg.editor.statusBg, v);
                else if (k == "statusFg") setHex(cfg.editor.statusFg, v);
            } else if (section == "commandLine") {
                if (k == "background") setHex(cfg.commandLine.background, v);
                else if (k == "foreground") setHex(cfg.commandLine.foreground, v);
                else if (k == "prefix") setHex(cfg.commandLine.prefix, v);
                else if (k == "selectedBg") setHex(cfg.commandLine.selectedBg, v);
                else if (k == "selectedFg") setHex(cfg.commandLine.selectedFg, v);
            } else if (section == "keybar") {
                if (k == "background") setHex(cfg.keybar.background, v);
                else if (k == "numFg") setHex(cfg.keybar.numFg, v);
                else if (k == "textFg") setHex(cfg.keybar.textFg, v);
                else if (k == "buttonBg") setHex(cfg.keybar.buttonBg, v);
            }
        } catch (...) {
            // Skip malformed numeric fields gracefully
        }
    }

    if (loadedAny) {
        outCfg = std::move(cfg);
    }
    return loadedAny;
}

} // namespace far2l_theme
