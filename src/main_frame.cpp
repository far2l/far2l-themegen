// main_frame.cpp - Native wxWidgets Desktop Workbench for far2l Theme Generator
#include "main_frame.hpp"
#include "inspector_dialog.hpp"
#include "presets.hpp"

#include <algorithm>
#include <array>
#include <wx/aboutdlg.h>
#include <wx/artprov.h>
#include <wx/clipbrd.h>
#include <wx/filedlg.h>
#include <wx/imaglist.h>
#include <wx/scrolwin.h>
#include <wx/splitter.h>
#include <wx/statline.h>

namespace {

inline wxString U8(const char* s) {
    return wxString::FromUTF8(s);
}

inline wxString U8(const std::string& s) {
    return wxString::FromUTF8(s.c_str());
}

wxBitmap MakeSplitSwatch(const far2l_color::Rgb& bg, const far2l_color::Rgb& fg) {
    wxBitmap bmp(16, 16);
    wxMemoryDC mdc(bmp);
    mdc.SetPen(*wxTRANSPARENT_PEN);
    mdc.SetBrush(wxBrush(wxColour(bg.r, bg.g, bg.b)));
    mdc.DrawRectangle(0, 0, 8, 16);
    mdc.SetBrush(wxBrush(wxColour(fg.r, fg.g, fg.b)));
    mdc.DrawRectangle(8, 0, 8, 16);
    mdc.SetPen(wxPen(wxColour(60, 64, 80), 1));
    mdc.SetBrush(*wxTRANSPARENT_BRUSH);
    mdc.DrawRectangle(0, 0, 16, 16);
    mdc.SelectObject(wxNullBitmap);
    return bmp;
}

wxString DeltaEGradeLabel(int targetDe) {
    if (targetDe >= 45) return "High (AAA)";
    if (targetDe >= 30) return "Good (AA)";
    return "Relaxed";
}

} // namespace

MainFrame::MainFrame()
    : wxFrame(nullptr, wxID_ANY, "far2l Theme Generator — C++17 & wxWidgets",
              wxDefaultPosition, wxSize(1280, 780)) {
    SetMinSize(wxSize(1020, 640));

    // Seed with first built-in preset (Catppuccin Macchiato)
    m_config = far2l_theme::GetBuiltinPresets().front().config;
    m_activePresetId = far2l_theme::GetBuiltinPresets().front().id;

    BuildMenuBar();
    BuildToolBar();

    CreateStatusBar(3);
    int widths[] = {-2, 220, 260};
    SetStatusWidths(3, widths);

    // Main notebook tabs
    m_mainTabs = new wxNotebook(this, wxID_ANY);
    m_mainTabs->AddPage(BuildStudioTab(m_mainTabs), "Terminal Studio", true);
    m_mainTabs->AddPage(BuildOutputTableTab(m_mainTabs), "Theme Table (~160 Keys)");
    m_mainTabs->AddPage(BuildRawOutputTab(m_mainTabs), "Raw .farcolors");
    m_mainTabs->AddPage(BuildGuideTab(m_mainTabs), "Color Science & Rules");

    auto* rootSizer = new wxBoxSizer(wxVERTICAL);
    rootSizer->Add(m_mainTabs, 1, wxEXPAND | wxALL, 4);
    SetSizer(rootSizer);

    // Accelerators / menu bindings
    Bind(wxEVT_MENU, &MainFrame::OnOpenProfile, this, ID_OPEN_PROFILE);
    Bind(wxEVT_MENU, &MainFrame::OnSaveProfile, this, ID_SAVE_PROFILE);
    Bind(wxEVT_MENU, &MainFrame::OnImportFarcolors, this, ID_IMPORT_FARCOLORS);
    Bind(wxEVT_MENU, &MainFrame::OnExportFarcolors, this, ID_EXPORT_FARCOLORS);
    Bind(wxEVT_MENU, &MainFrame::OnCopyAll, this, ID_COPY_ALL);
    Bind(wxEVT_MENU, &MainFrame::OnCopySelectedLine, this, ID_COPY_LINE);
    Bind(wxEVT_MENU, &MainFrame::OnUndo, this, wxID_UNDO);
    Bind(wxEVT_MENU, &MainFrame::OnRedo, this, wxID_REDO);
    Bind(wxEVT_MENU, &MainFrame::OnResetPreset, this, ID_RESET_PRESET);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { Close(); }, wxID_EXIT);
    Bind(wxEVT_MENU, &MainFrame::OnAbout, this, wxID_ABOUT);

    Bind(wxEVT_MENU, [this](wxCommandEvent&) { m_mainTabs->SetSelection(0); }, ID_TAB_STUDIO);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { m_mainTabs->SetSelection(1); }, ID_TAB_TABLE);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { m_mainTabs->SetSelection(2); }, ID_TAB_RAW);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { m_mainTabs->SetSelection(3); }, ID_TAB_GUIDE);

    // Toolbar bindings (same IDs for seamless sharing)
    Bind(wxEVT_TOOL, &MainFrame::OnUndo, this, wxID_UNDO);
    Bind(wxEVT_TOOL, &MainFrame::OnRedo, this, wxID_REDO);
    Bind(wxEVT_TOOL, &MainFrame::OnImportFarcolors, this, ID_IMPORT_FARCOLORS);
    Bind(wxEVT_TOOL, &MainFrame::OnCopyAll, this, ID_COPY_ALL);
    Bind(wxEVT_TOOL, &MainFrame::OnExportFarcolors, this, ID_EXPORT_FARCOLORS);

    // Preview events
    Bind(EVT_FAR2L_KEY_SELECTED, &MainFrame::OnPreviewKeySelected, this);
    Bind(EVT_FAR2L_KEY_HOVERED, &MainFrame::OnPreviewKeyHovered, this);

    SyncControlsFromConfig();
    RebuildTheme();
    UpdateStatusBar("Ready — click any preview element to inspect, double-click for full metrics.");
    Centre();
}

void MainFrame::BuildMenuBar() {
    auto* menuBar = new wxMenuBar();

    auto* fileMenu = new wxMenu();
    fileMenu->Append(ID_OPEN_PROFILE, "Open Seed Profile (.ini)...\tCtrl+O");
    fileMenu->Append(ID_SAVE_PROFILE, "Save Seed Profile (.ini)...");
    fileMenu->AppendSeparator();
    fileMenu->Append(ID_IMPORT_FARCOLORS, "Import .farcolors Theme...\tCtrl+I");
    fileMenu->Append(ID_EXPORT_FARCOLORS, "Export .farcolors Theme...\tCtrl+S");
    fileMenu->AppendSeparator();
    fileMenu->Append(wxID_EXIT, "Exit\tCtrl+Q");
    menuBar->Append(fileMenu, "&File");

    auto* editMenu = new wxMenu();
    editMenu->Append(wxID_UNDO, "Undo\tCtrl+Z");
    editMenu->Append(wxID_REDO, "Redo\tCtrl+Y");
    editMenu->AppendSeparator();
    editMenu->Append(ID_COPY_ALL, "Copy Full .farcolors\tCtrl+Shift+C");
    editMenu->Append(ID_COPY_LINE, "Copy Selected Key Line");
    editMenu->AppendSeparator();
    editMenu->Append(ID_RESET_PRESET, "Reset Current Preset");
    menuBar->Append(editMenu, "&Edit");

    auto* viewMenu = new wxMenu();
    viewMenu->Append(ID_TAB_STUDIO, "Terminal Studio\tCtrl+1");
    viewMenu->Append(ID_TAB_TABLE, "Theme Table (~160 Keys)\tCtrl+2");
    viewMenu->Append(ID_TAB_RAW, "Raw .farcolors Output\tCtrl+3");
    viewMenu->Append(ID_TAB_GUIDE, "Color Science & Rules\tCtrl+4");
    menuBar->Append(viewMenu, "&View");

    auto* helpMenu = new wxMenu();
    helpMenu->Append(wxID_ABOUT, "About far2l Theme Generator");
    menuBar->Append(helpMenu, "&Help");

    SetMenuBar(menuBar);
}

void MainFrame::BuildToolBar() {
    m_toolbar = CreateToolBar(wxTB_HORIZONTAL | wxTB_TEXT);
    m_toolbar->AddTool(wxID_UNDO, "Undo", wxArtProvider::GetBitmap(wxART_UNDO, wxART_TOOLBAR));
    m_toolbar->AddTool(wxID_REDO, "Redo", wxArtProvider::GetBitmap(wxART_REDO, wxART_TOOLBAR));
    m_toolbar->AddSeparator();
    m_toolbar->AddTool(ID_IMPORT_FARCOLORS, "Import .farcolors", wxArtProvider::GetBitmap(wxART_FILE_OPEN, wxART_TOOLBAR));
    m_toolbar->AddTool(ID_COPY_ALL, "Copy Config", wxArtProvider::GetBitmap(wxART_COPY, wxART_TOOLBAR));
    m_toolbar->AddTool(ID_EXPORT_FARCOLORS, "Export .farcolors", wxArtProvider::GetBitmap(wxART_FILE_SAVE, wxART_TOOLBAR));
    m_toolbar->Realize();
}

wxPanel* MainFrame::BuildStudioTab(wxWindow* parent) {
    auto* tab = new wxPanel(parent);
    auto* sizer = new wxBoxSizer(wxVERTICAL);

    auto* splitter = new wxSplitterWindow(tab, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                          wxSP_3D | wxSP_LIVE_UPDATE);
    splitter->SetMinimumPaneSize(340);

    wxPanel* leftPane = BuildSeedEditorPane(splitter);
    wxPanel* rightPane = BuildPreviewPane(splitter);
    splitter->SplitVertically(leftPane, rightPane, 420);

    sizer->Add(splitter, 1, wxEXPAND | wxALL, 4);
    tab->SetSizer(sizer);
    return tab;
}

wxPanel* MainFrame::BuildColorBlockPage(
    wxWindow* parent,
    const std::vector<ColorRow>& rows
) {
    auto* page = new wxPanel(parent);
    auto* grid = new wxFlexGridSizer(3, 6, 8);
    grid->AddGrowableCol(0, 1);

    wxFont mono(wxFontInfo(9).Family(wxFONTFAMILY_TELETYPE));

    for (const auto& row : rows) {
        auto getterFn = row.getter;
        auto setterFn = row.setter;

        grid->Add(new wxStaticText(page, wxID_ANY, U8(row.label)), 1, wxALIGN_CENTER_VERTICAL);

        auto* picker = new wxColourPickerCtrl(page, wxID_ANY, *wxBLACK, wxDefaultPosition, wxSize(46, -1));
        auto* hexCtrl = new wxTextCtrl(page, wxID_ANY, "#000000", wxDefaultPosition, wxSize(82, -1), wxTE_PROCESS_ENTER);
        hexCtrl->SetFont(mono);

        grid->Add(picker, 0, wxALIGN_CENTER_VERTICAL);
        grid->Add(hexCtrl, 0, wxALIGN_CENTER_VERTICAL);

        ColorControlBinding binding{picker, hexCtrl, getterFn, setterFn};
        m_colorBindings.push_back(binding);

        picker->Bind(wxEVT_COLOURPICKER_CHANGED, [this, hexCtrl, setterFn](wxColourPickerEvent& evt) {
            if (m_updatingUi) return;
            const wxColour c = evt.GetColour();
            const far2l_color::Rgb rgb{c.Red(), c.Green(), c.Blue()};
            const std::string hex = rgb.ToHex();
            PushUndoState();
            m_usingImportedMap = false;
            setterFn(hex);
            m_updatingUi = true;
            hexCtrl->SetValue(U8(hex));
            m_updatingUi = false;
            RebuildTheme();
        });

        auto commitHex = [this, picker, hexCtrl, setterFn]() {
            if (m_updatingUi) return;
            const std::string val = std::string(hexCtrl->GetValue().ToUTF8());
            if (!far2l_color::IsValidHexColor(val)) return;
            const far2l_color::Rgb rgb = far2l_color::Rgb::FromHex(val);
            const std::string normalized = rgb.ToHex();
            PushUndoState();
            m_usingImportedMap = false;
            setterFn(normalized);
            m_updatingUi = true;
            picker->SetColour(wxColour(rgb.r, rgb.g, rgb.b));
            hexCtrl->ChangeValue(U8(normalized));
            m_updatingUi = false;
            RebuildTheme();
        };

        hexCtrl->Bind(wxEVT_TEXT_ENTER, [commitHex](wxCommandEvent&) { commitHex(); });
        hexCtrl->Bind(wxEVT_KILL_FOCUS, [commitHex](wxFocusEvent& e) { commitHex(); e.Skip(); });
    }

    auto* outer = new wxBoxSizer(wxVERTICAL);
    outer->Add(grid, 0, wxEXPAND | wxALL, 10);
    page->SetSizer(outer);
    return page;
}

wxPanel* MainFrame::BuildSeedEditorPane(wxWindow* parent) {
    auto* container = new wxPanel(parent);
    auto* containerSizer = new wxBoxSizer(wxVERTICAL);

    auto* scroll = new wxScrolledWindow(container, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxVSCROLL);
    scroll->SetScrollRate(0, 12);
    auto* root = new wxBoxSizer(wxVERTICAL);

    // 1. Preset & Mode Box
    auto* presetBox = new wxStaticBoxSizer(wxVERTICAL, scroll, "Preset & Polarity");
    auto* pHost = presetBox->GetStaticBox();

    auto* presetRow = new wxBoxSizer(wxHORIZONTAL);
    presetRow->Add(new wxStaticText(pHost, wxID_ANY, "Preset:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
    wxArrayString presetNames;
    for (const auto& p : far2l_theme::GetBuiltinPresets()) {
        presetNames.Add(U8(p.name));
    }
    m_presetChoice = new wxChoice(pHost, ID_PRESET_CHOICE, wxDefaultPosition, wxDefaultSize, presetNames);
    m_presetChoice->SetSelection(0);
    presetRow->Add(m_presetChoice, 1, wxEXPAND | wxRIGHT, 8);
    m_isDarkCheck = new wxCheckBox(pHost, ID_DARK_TOGGLE, "Dark Mode");
    presetRow->Add(m_isDarkCheck, 0, wxALIGN_CENTER_VERTICAL);
    presetBox->Add(presetRow, 0, wxEXPAND | wxALL, 6);
    root->Add(presetBox, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 6);

    // 2. CIEDE2000 Readability Auto-Tuning
    auto* deBox = new wxStaticBoxSizer(wxVERTICAL, scroll, U8("CIEDE2000 (ΔE₀₀) Readability Auto-Tuning"));
    auto* deHost = deBox->GetStaticBox();
    auto* deTop = new wxBoxSizer(wxHORIZONTAL);
    m_autoTuneCheck = new wxCheckBox(deHost, ID_AUTOTUNE_CHECK, "Enforce Minimum Contrast");
    m_deGradeLabel = new wxStaticText(deHost, wxID_ANY, "Good (AA)");
    m_deGradeLabel->SetForegroundColour(wxColour(16, 130, 80));
    deTop->Add(m_autoTuneCheck, 1, wxALIGN_CENTER_VERTICAL);
    deTop->Add(m_deGradeLabel, 0, wxALIGN_CENTER_VERTICAL);
    deBox->Add(deTop, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 6);

    auto* deSlideRow = new wxBoxSizer(wxHORIZONTAL);
    m_minDeSlider = new wxSlider(deHost, ID_MIN_DE_SLIDER, 32, 20, 65, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL);
    m_minDeSpin = new wxSpinCtrl(deHost, ID_MIN_DE_SPIN, "32", wxDefaultPosition, wxSize(60, -1), wxSP_ARROW_KEYS, 20, 65, 32);
    deSlideRow->Add(new wxStaticText(deHost, wxID_ANY, U8("Min ΔE₀₀:")), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
    deSlideRow->Add(m_minDeSlider, 1, wxEXPAND | wxRIGHT, 6);
    deSlideRow->Add(m_minDeSpin, 0, wxALIGN_CENTER_VERTICAL);
    deBox->Add(deSlideRow, 0, wxEXPAND | wxALL, 6);
    root->Add(deBox, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 6);

    // 3. Per-Block Seed Colors Notebook
    auto* blockBox = new wxStaticBoxSizer(wxVERTICAL, scroll, "Block Seed Colors");
    auto* blockHost = blockBox->GetStaticBox();
    auto* blockTabs = new wxNotebook(blockHost, wxID_ANY);

    blockTabs->AddPage(BuildColorBlockPage(blockTabs, {
        {"Panel Background",       [this]{ return m_config.panel.background; }, [this](const std::string& v){ m_config.panel.background = v; }},
        {"Foreground Text",        [this]{ return m_config.panel.foreground; }, [this](const std::string& v){ m_config.panel.foreground = v; }},
        {"Highlight / Accent",     [this]{ return m_config.panel.highlight; },  [this](const std::string& v){ m_config.panel.highlight = v; }},
        {"Cursor Bar Bg",          [this]{ return m_config.panel.cursorBg; },   [this](const std::string& v){ m_config.panel.cursorBg = v; }},
        {"Cursor Bar Fg",          [this]{ return m_config.panel.cursorFg; },   [this](const std::string& v){ m_config.panel.cursorFg = v; }},
        {"Info / Columns Accent",  [this]{ return m_config.panel.infoAccent; }, [this](const std::string& v){ m_config.panel.infoAccent = v; }}
    }), "Panel", true);

    blockTabs->AddPage(BuildColorBlockPage(blockTabs, {
        {"Dialog Background",      [this]{ return m_config.dialog.background; }, [this](const std::string& v){ m_config.dialog.background = v; }},
        {"Dialog Text",            [this]{ return m_config.dialog.foreground; }, [this](const std::string& v){ m_config.dialog.foreground = v; }},
        {"Highlight / Hotkeys",    [this]{ return m_config.dialog.highlight; },  [this](const std::string& v){ m_config.dialog.highlight = v; }},
        {"Title Header",           [this]{ return m_config.dialog.titleFg; },    [this](const std::string& v){ m_config.dialog.titleFg = v; }},
        {"Button Background",      [this]{ return m_config.dialog.buttonBg; },   [this](const std::string& v){ m_config.dialog.buttonBg = v; }},
        {"Button Text",            [this]{ return m_config.dialog.buttonFg; },   [this](const std::string& v){ m_config.dialog.buttonFg = v; }}
    }), "Dialog");

    blockTabs->AddPage(BuildColorBlockPage(blockTabs, {
        {"Alert Background",       [this]{ return m_config.warnDialog.background; }, [this](const std::string& v){ m_config.warnDialog.background = v; }},
        {"Alert Text",             [this]{ return m_config.warnDialog.foreground; }, [this](const std::string& v){ m_config.warnDialog.foreground = v; }},
        {"Alert Highlight",        [this]{ return m_config.warnDialog.highlight; },  [this](const std::string& v){ m_config.warnDialog.highlight = v; }},
        {"Alert Title",            [this]{ return m_config.warnDialog.titleFg; },    [this](const std::string& v){ m_config.warnDialog.titleFg = v; }},
        {"Alert Button Bg",        [this]{ return m_config.warnDialog.buttonBg; },   [this](const std::string& v){ m_config.warnDialog.buttonBg = v; }},
        {"Alert Button Fg",        [this]{ return m_config.warnDialog.buttonFg; },   [this](const std::string& v){ m_config.warnDialog.buttonFg = v; }}
    }), "Warn");

    blockTabs->AddPage(BuildColorBlockPage(blockTabs, {
        {"Menu Background",        [this]{ return m_config.menu.background; }, [this](const std::string& v){ m_config.menu.background = v; }},
        {"Menu Text",              [this]{ return m_config.menu.foreground; }, [this](const std::string& v){ m_config.menu.foreground = v; }},
        {"Menu Highlight",         [this]{ return m_config.menu.highlight; },  [this](const std::string& v){ m_config.menu.highlight = v; }},
        {"Selected Row Bg",        [this]{ return m_config.menu.selectedBg; }, [this](const std::string& v){ m_config.menu.selectedBg = v; }},
        {"Selected Row Fg",        [this]{ return m_config.menu.selectedFg; }, [this](const std::string& v){ m_config.menu.selectedFg = v; }}
    }), "Menu");

    blockTabs->AddPage(BuildColorBlockPage(blockTabs, {
        {"Editor Background",      [this]{ return m_config.editor.background; },  [this](const std::string& v){ m_config.editor.background = v; }},
        {"Editor Text",            [this]{ return m_config.editor.foreground; },  [this](const std::string& v){ m_config.editor.foreground = v; }},
        {"Line Numbers",           [this]{ return m_config.editor.lineNumbers; }, [this](const std::string& v){ m_config.editor.lineNumbers = v; }},
        {"Selected Block Bg",      [this]{ return m_config.editor.selectedBg; },  [this](const std::string& v){ m_config.editor.selectedBg = v; }},
        {"Selected Block Fg",      [this]{ return m_config.editor.selectedFg; },  [this](const std::string& v){ m_config.editor.selectedFg = v; }},
        {"Status Bar Bg",          [this]{ return m_config.editor.statusBg; },    [this](const std::string& v){ m_config.editor.statusBg = v; }},
        {"Status Bar Fg",          [this]{ return m_config.editor.statusFg; },    [this](const std::string& v){ m_config.editor.statusFg = v; }}
    }), "Editor");

    blockTabs->AddPage(BuildColorBlockPage(blockTabs, {
        {"Prompt Background",      [this]{ return m_config.commandLine.background; }, [this](const std::string& v){ m_config.commandLine.background = v; }},
        {"Command Text",           [this]{ return m_config.commandLine.foreground; }, [this](const std::string& v){ m_config.commandLine.foreground = v; }},
        {"Path Prefix",            [this]{ return m_config.commandLine.prefix; },     [this](const std::string& v){ m_config.commandLine.prefix = v; }},
        {"Selected Text Bg",       [this]{ return m_config.commandLine.selectedBg; }, [this](const std::string& v){ m_config.commandLine.selectedBg = v; }},
        {"Selected Text Fg",       [this]{ return m_config.commandLine.selectedFg; }, [this](const std::string& v){ m_config.commandLine.selectedFg = v; }}
    }), "Cmd");

    blockTabs->AddPage(BuildColorBlockPage(blockTabs, {
        {"Keybar Bar Bg",          [this]{ return m_config.keybar.background; }, [this](const std::string& v){ m_config.keybar.background = v; }},
        {"Function Key Number",    [this]{ return m_config.keybar.numFg; },      [this](const std::string& v){ m_config.keybar.numFg = v; }},
        {"Button Label Text",      [this]{ return m_config.keybar.textFg; },     [this](const std::string& v){ m_config.keybar.textFg = v; }},
        {"Button Label Bg",        [this]{ return m_config.keybar.buttonBg; },   [this](const std::string& v){ m_config.keybar.buttonBg = v; }}
    }), "Keybar");

    blockBox->Add(blockTabs, 0, wxEXPAND | wxALL, 6);
    root->Add(blockBox, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 6);

    // 4. Algorithmic Effects (KDE-style)
    auto* effBox = new wxStaticBoxSizer(wxVERTICAL, scroll, "Algorithmic Effects (LCH / LAB)");
    auto* effHost = effBox->GetStaticBox();
    auto* effGrid = new wxFlexGridSizer(3, 6, 8);
    effGrid->AddGrowableCol(1, 1);

    auto addSliderRow = [&](int id, const wxString& label, int val, int minV, int maxV,
                            wxSlider*& outSlider, wxStaticText*& outVal) {
        effGrid->Add(new wxStaticText(effHost, wxID_ANY, label), 0, wxALIGN_CENTER_VERTICAL);
        outSlider = new wxSlider(effHost, id, val, minV, maxV, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL);
        outVal = new wxStaticText(effHost, wxID_ANY, wxString::Format("%d%%", val), wxDefaultPosition, wxSize(46, -1), wxALIGN_RIGHT);
        effGrid->Add(outSlider, 1, wxEXPAND | wxALIGN_CENTER_VERTICAL);
        effGrid->Add(outVal, 0, wxALIGN_CENTER_VERTICAL);
    };

    addSliderRow(ID_BOX3D_SLIDER, "3D Box Bevel:", m_config.box3dOffset, 4, 25, m_box3dSlider, m_box3dVal);
    addSliderRow(ID_DIS_DROP_SLIDER, "Disabled Drop:", m_config.disabledLuminanceDrop, 4, 20, m_disDropSlider, m_disDropVal);
    addSliderRow(ID_BTN_BOOST_SLIDER, "Button Boost:", m_config.buttonLuminanceBoost, 5, 25, m_btnBoostSlider, m_btnBoostVal);
    addSliderRow(ID_DEF_BTN_SHIFT_SLIDER, "Default Btn Shift:", m_config.defaultButtonShift, 10, 45, m_defBtnShiftSlider, m_defBtnShiftVal);

    effBox->Add(effGrid, 0, wxEXPAND | wxALL, 6);
    root->Add(effBox, 0, wxEXPAND | wxALL, 6);

    scroll->SetSizer(root);
    scroll->FitInside();
    containerSizer->Add(scroll, 1, wxEXPAND);
    container->SetSizer(containerSizer);

    // Event bindings
    m_presetChoice->Bind(wxEVT_CHOICE, &MainFrame::OnPresetChanged, this);

    m_isDarkCheck->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& evt) {
        if (m_updatingUi) return;
        PushUndoState();
        m_usingImportedMap = false;
        m_config.isDark = evt.IsChecked();
        RebuildTheme();
    });

    m_autoTuneCheck->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& evt) {
        if (m_updatingUi) return;
        PushUndoState();
        m_usingImportedMap = false;
        m_config.enforceDeltaE = evt.IsChecked();
        RebuildTheme();
    });

    auto onMinDeChange = [this](int v) {
        if (m_updatingUi) return;
        m_updatingUi = true;
        m_minDeSlider->SetValue(v);
        m_minDeSpin->SetValue(v);
        m_deGradeLabel->SetLabel(DeltaEGradeLabel(v));
        m_updatingUi = false;
        m_usingImportedMap = false;
        m_config.minDeltaE = v;
        RebuildTheme();
    };
    m_minDeSlider->Bind(wxEVT_SLIDER, [onMinDeChange](wxCommandEvent& evt) { onMinDeChange(evt.GetInt()); });
    m_minDeSpin->Bind(wxEVT_SPINCTRL, [onMinDeChange](wxSpinEvent& evt) { onMinDeChange(evt.GetPosition()); });

    m_box3dSlider->Bind(wxEVT_SLIDER, [this](wxCommandEvent& evt) {
        if (m_updatingUi) return;
        m_usingImportedMap = false;
        m_config.box3dOffset = evt.GetInt();
        m_box3dVal->SetLabel(wxString::Format(U8("±%d%%"), evt.GetInt()));
        RebuildTheme();
    });
    m_disDropSlider->Bind(wxEVT_SLIDER, [this](wxCommandEvent& evt) {
        if (m_updatingUi) return;
        m_usingImportedMap = false;
        m_config.disabledLuminanceDrop = evt.GetInt();
        m_disDropVal->SetLabel(wxString::Format("-%d%%", evt.GetInt()));
        RebuildTheme();
    });
    m_btnBoostSlider->Bind(wxEVT_SLIDER, [this](wxCommandEvent& evt) {
        if (m_updatingUi) return;
        m_usingImportedMap = false;
        m_config.buttonLuminanceBoost = evt.GetInt();
        m_btnBoostVal->SetLabel(wxString::Format("+%d%%", evt.GetInt()));
        RebuildTheme();
    });
    m_defBtnShiftSlider->Bind(wxEVT_SLIDER, [this](wxCommandEvent& evt) {
        if (m_updatingUi) return;
        m_usingImportedMap = false;
        m_config.defaultButtonShift = evt.GetInt();
        m_defBtnShiftVal->SetLabel(wxString::Format(U8("±%d%%"), evt.GetInt()));
        RebuildTheme();
    });

    return container;
}

wxPanel* MainFrame::BuildPreviewPane(wxWindow* parent) {
    auto* pane = new wxPanel(parent);
    auto* sizer = new wxBoxSizer(wxVERTICAL);

    // Preview toolbar strip
    auto* topBar = new wxBoxSizer(wxHORIZONTAL);
    topBar->Add(new wxStaticText(pane, wxID_ANY, "Preview:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);

    wxArrayString modes;
    modes.Add("Full Screen (Combined)");
    modes.Add("File Panels Only");
    modes.Add("Copy Dialog");
    modes.Add("Warning / Alert Dialog");
    modes.Add("Built-in Editor");
    m_previewModeChoice = new wxChoice(pane, ID_PREVIEW_MODE_CHOICE, wxDefaultPosition, wxDefaultSize, modes);
    m_previewModeChoice->SetSelection(0);
    topBar->Add(m_previewModeChoice, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 12);

    m_showMenuCheck = new wxCheckBox(pane, ID_SHOW_MENU_CHECK, "Menu");
    m_showMenuCheck->SetValue(true);
    m_showDialogCheck = new wxCheckBox(pane, ID_SHOW_DIALOG_CHECK, "Copy Dialog");
    m_showDialogCheck->SetValue(true);
    m_showWarnCheck = new wxCheckBox(pane, ID_SHOW_WARN_CHECK, "Warn Alert");
    m_showWarnCheck->SetValue(false);

    topBar->Add(m_showMenuCheck, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
    topBar->Add(m_showDialogCheck, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
    topBar->Add(m_showWarnCheck, 0, wxALIGN_CENTER_VERTICAL);
    topBar->AddStretchSpacer(1);
    sizer->Add(topBar, 0, wxEXPAND | wxALL, 6);

    // Buffered interactive preview canvas
    m_preview = new Far2lPreviewCanvas(pane);
    sizer->Add(m_preview, 1, wxEXPAND | wxLEFT | wxRIGHT, 6);

    // Quick Inspector bar beneath preview
    auto* qiBox = new wxStaticBoxSizer(wxHORIZONTAL, pane, "Selected Element Quick Inspector");
    auto* qiHost = qiBox->GetStaticBox();

    m_qiKey = new wxStaticText(qiHost, wxID_ANY, "Panel.Text");
    wxFont boldMono(wxFontInfo(9).Family(wxFONTFAMILY_TELETYPE).Bold());
    m_qiKey->SetFont(boldMono);

    m_qiBgSwatch = new wxPanel(qiHost, wxID_ANY, wxDefaultPosition, wxSize(18, 18), wxBORDER_SIMPLE);
    m_qiFgSwatch = new wxPanel(qiHost, wxID_ANY, wxDefaultPosition, wxSize(18, 18), wxBORDER_SIMPLE);
    m_qiHex = new wxStaticText(qiHost, wxID_ANY, "Bg: #24273a  Fg: #cad3f5");
    m_qiHex->SetFont(wxFontInfo(9).Family(wxFONTFAMILY_TELETYPE));
    m_qiCrt = new wxStaticText(qiHost, wxID_ANY, "B_BLACK | F_WHITE");
    m_qiCrt->SetFont(wxFontInfo(9).Family(wxFONTFAMILY_TELETYPE));
    m_qiContrast = new wxStaticText(qiHost, wxID_ANY, U8("ΔE₀₀: 0.0 (WCAG 1.0:1)"));
    m_qiInspectBtn = new wxButton(qiHost, ID_INSPECT_BTN, "Inspect Details...");

    qiBox->Add(m_qiKey, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);
    qiBox->Add(m_qiBgSwatch, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
    qiBox->Add(m_qiFgSwatch, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
    qiBox->Add(m_qiHex, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 12);
    qiBox->Add(m_qiCrt, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 12);
    qiBox->Add(m_qiContrast, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);
    qiBox->AddStretchSpacer(1);
    qiBox->Add(m_qiInspectBtn, 0, wxALIGN_CENTER_VERTICAL);

    sizer->Add(qiBox, 0, wxEXPAND | wxALL, 6);
    pane->SetSizer(sizer);

    // Event bindings
    m_previewModeChoice->Bind(wxEVT_CHOICE, &MainFrame::OnPreviewModeChanged, this);
    m_showMenuCheck->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& evt) {
        m_preview->SetShowMenu(evt.IsChecked());
    });
    m_showDialogCheck->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& evt) {
        m_preview->SetShowDialog(evt.IsChecked());
        if (evt.IsChecked()) m_showWarnCheck->SetValue(false);
    });
    m_showWarnCheck->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& evt) {
        m_preview->SetShowWarnDialog(evt.IsChecked());
        if (evt.IsChecked()) m_showDialogCheck->SetValue(false);
    });
    m_qiInspectBtn->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        OpenInspectorForKey(m_selectedKey);
    });

    return pane;
}

wxPanel* MainFrame::BuildOutputTableTab(wxWindow* parent) {
    auto* tab = new wxPanel(parent);
    auto* sizer = new wxBoxSizer(wxVERTICAL);

    auto* filterRow = new wxBoxSizer(wxHORIZONTAL);
    m_searchCtrl = new wxSearchCtrl(tab, ID_FILTER_SEARCH, wxEmptyString, wxDefaultPosition, wxSize(260, -1));
    m_searchCtrl->SetDescriptiveText("Search key (e.g. Dialog, Panel)...");
    m_searchCtrl->ShowCancelButton(true);

    wxArrayString cats;
    cats.Add("All Categories");
    cats.Add("Panel");
    cats.Add("Dialog");
    cats.Add("WarnDialog");
    cats.Add("Menu");
    cats.Add("Editor");
    cats.Add("Viewer");
    cats.Add("CommandLine");
    cats.Add("Keybar");
    cats.Add("Help");
    cats.Add("Misc");
    m_categoryChoice = new wxChoice(tab, ID_FILTER_CATEGORY, wxDefaultPosition, wxDefaultSize, cats);
    m_categoryChoice->SetSelection(0);

    m_tableStatsLabel = new wxStaticText(tab, wxID_ANY, "");
    filterRow->Add(m_searchCtrl, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
    filterRow->Add(m_categoryChoice, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 12);
    filterRow->AddStretchSpacer(1);
    filterRow->Add(m_tableStatsLabel, 0, wxALIGN_CENTER_VERTICAL);
    sizer->Add(filterRow, 0, wxEXPAND | wxALL, 8);

    m_keysList = new wxListCtrl(tab, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                wxLC_REPORT | wxLC_SINGLE_SEL | wxLC_HRULES);
    m_keysList->AppendColumn("Theme Key", wxLIST_FORMAT_LEFT, 270);
    m_keysList->AppendColumn("Category", wxLIST_FORMAT_LEFT, 100);
    m_keysList->AppendColumn("Background", wxLIST_FORMAT_LEFT, 100);
    m_keysList->AppendColumn("Foreground", wxLIST_FORMAT_LEFT, 100);
    m_keysList->AppendColumn("16-Color CRT Fallback", wxLIST_FORMAT_LEFT, 220);
    m_keysList->AppendColumn(U8("ΔE₀₀"), wxLIST_FORMAT_RIGHT, 80);
    m_keysList->AppendColumn("WCAG", wxLIST_FORMAT_RIGHT, 80);
    sizer->Add(m_keysList, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);

    tab->SetSizer(sizer);

    m_searchCtrl->Bind(wxEVT_TEXT, [this](wxCommandEvent&) { RefreshKeysTable(); });
    m_searchCtrl->Bind(wxEVT_SEARCHCTRL_CANCEL_BTN, [this](wxCommandEvent&) {
        m_searchCtrl->SetValue(wxEmptyString);
        RefreshKeysTable();
    });
    m_categoryChoice->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) { RefreshKeysTable(); });
    m_keysList->Bind(wxEVT_LIST_ITEM_SELECTED, &MainFrame::OnTableItemSelected, this);
    m_keysList->Bind(wxEVT_LIST_ITEM_ACTIVATED, &MainFrame::OnTableItemActivated, this);

    return tab;
}

wxPanel* MainFrame::BuildRawOutputTab(wxWindow* parent) {
    auto* tab = new wxPanel(parent);
    auto* sizer = new wxBoxSizer(wxVERTICAL);

    auto* bar = new wxBoxSizer(wxHORIZONTAL);
    m_rawStatsLabel = new wxStaticText(tab, wxID_ANY, "");
    auto* importBtn = new wxButton(tab, ID_IMPORT_FARCOLORS, "Import .farcolors...");
    auto* copyBtn = new wxButton(tab, ID_COPY_ALL, "Copy All");
    auto* exportBtn = new wxButton(tab, ID_EXPORT_FARCOLORS, "Save .farcolors...");
    bar->Add(m_rawStatsLabel, 1, wxALIGN_CENTER_VERTICAL);
    bar->Add(importBtn, 0, wxRIGHT, 6);
    bar->Add(copyBtn, 0, wxRIGHT, 6);
    bar->Add(exportBtn, 0);
    sizer->Add(bar, 0, wxEXPAND | wxALL, 8);

    m_rawOutputCtrl = new wxTextCtrl(tab, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize,
                                     wxTE_MULTILINE | wxTE_READONLY | wxTE_DONTWRAP);
    m_rawOutputCtrl->SetFont(wxFontInfo(9).Family(wxFONTFAMILY_TELETYPE));
    sizer->Add(m_rawOutputCtrl, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);

    tab->SetSizer(sizer);

    importBtn->Bind(wxEVT_BUTTON, &MainFrame::OnImportFarcolors, this);
    copyBtn->Bind(wxEVT_BUTTON, &MainFrame::OnCopyAll, this);
    exportBtn->Bind(wxEVT_BUTTON, &MainFrame::OnExportFarcolors, this);

    return tab;
}

wxPanel* MainFrame::BuildGuideTab(wxWindow* parent) {
    auto* tab = new wxPanel(parent);
    auto* sizer = new wxBoxSizer(wxVERTICAL);

    const char* guideText =
        "far2l Parametric Theme Generator — Color Science & Rules\n"
        "=========================================================\n\n"
        "1. CIEDE2000 (ΔE₀₀) Readability Auto-Tuning\n"
        "   Computes perceptual color difference in CIELAB space (weighting lightness SL,\n"
        "   chroma SC, hue SH, and neutral rotation RT). When Auto-Tuning is enabled,\n"
        "   foreground lightness is adjusted iteratively in CIELCH until the target\n"
        "   ΔE₀₀ threshold is satisfied (32+ recommended, 45+ high contrast).\n\n"
        "2. Retro 16-Color CRT Fallback (B_CYAN | F_BLACK)\n"
        "   Every generated 24-bit RGB color is matched against the classic 16-color\n"
        "   DOS/VGA BIOS palette using CIEDE2000 nearest-neighbor distance so themes\n"
        "   remain usable even in legacy 16-color terminals.\n\n"
        "3. KDE-Style Algorithmic Effects\n"
        "   • 3D Box Bevel: Close to the container background (±4% to ±25% L*).\n"
        "   • Disabled / Grayed: Desaturated (chroma × 0.25) and darkened (-4% to -20% L*).\n"
        "   • Highlight Accent: Warm hue shift (+45° LCH) with boosted chroma.\n"
        "   • Selected Rows: Opposite luminance tinted toward the base foreground hue.\n"
        "   • Edit & Combo Fields: Sunken/raised significantly with dimmed unmodified state.\n"
        "   • Default Buttons: Aggressive luminance shift (±26% to ±28% default) so solid\n"
        "     buttons stand out clearly without CGA [ ] bracket characters.\n\n"
        "4. Keyboard Shortcuts\n"
        "   • Ctrl+O : Open seed profile (.ini)\n"
        "   • Ctrl+I : Import existing .farcolors theme\n"
        "   • Ctrl+S : Export .farcolors theme\n"
        "   • Ctrl+Shift+C : Copy full [farcolors] output to clipboard\n"
        "   • Ctrl+Z / Ctrl+Y : Undo / Redo seed changes\n"
        "   • Double-click any preview region or table row to open the full Inspector.\n";

    auto* txt = new wxTextCtrl(tab, wxID_ANY, U8(guideText), wxDefaultPosition, wxDefaultSize,
                               wxTE_MULTILINE | wxTE_READONLY | wxBORDER_NONE);
    txt->SetFont(wxFontInfo(10).Family(wxFONTFAMILY_TELETYPE));
    sizer->Add(txt, 1, wxEXPAND | wxALL, 12);
    tab->SetSizer(sizer);
    return tab;
}

void MainFrame::PushUndoState() {
    m_undoStack.push_back(m_config);
    if (m_undoStack.size() > 64) {
        m_undoStack.erase(m_undoStack.begin());
    }
    m_redoStack.clear();
}

void MainFrame::ApplyConfig(const far2l_theme::ThemeConfig& cfg, bool recordUndo) {
    if (recordUndo) {
        PushUndoState();
    }
    m_usingImportedMap = false;
    m_config = cfg;
    SyncControlsFromConfig();
    RebuildTheme();
}

void MainFrame::SyncControlsFromConfig() {
    m_updatingUi = true;
    m_isDarkCheck->SetValue(m_config.isDark);
    m_autoTuneCheck->SetValue(m_config.enforceDeltaE);
    m_minDeSlider->SetValue(m_config.minDeltaE);
    m_minDeSpin->SetValue(m_config.minDeltaE);
    m_deGradeLabel->SetLabel(DeltaEGradeLabel(m_config.minDeltaE));

    m_box3dSlider->SetValue(m_config.box3dOffset);
    m_box3dVal->SetLabel(wxString::Format(U8("±%d%%"), m_config.box3dOffset));
    m_disDropSlider->SetValue(m_config.disabledLuminanceDrop);
    m_disDropVal->SetLabel(wxString::Format("-%d%%", m_config.disabledLuminanceDrop));
    m_btnBoostSlider->SetValue(m_config.buttonLuminanceBoost);
    m_btnBoostVal->SetLabel(wxString::Format("+%d%%", m_config.buttonLuminanceBoost));
    m_defBtnShiftSlider->SetValue(m_config.defaultButtonShift);
    m_defBtnShiftVal->SetLabel(wxString::Format(U8("±%d%%"), m_config.defaultButtonShift));

    for (auto& b : m_colorBindings) {
        const std::string hex = b.getter();
        const far2l_color::Rgb rgb = far2l_color::Rgb::FromHex(hex);
        b.picker->SetColour(wxColour(rgb.r, rgb.g, rgb.b));
        b.hexCtrl->ChangeValue(U8(rgb.ToHex()));
    }
    m_updatingUi = false;
}

void MainFrame::RebuildTheme() {
    m_theme = m_usingImportedMap ? m_importedOverride : far2l_theme::GenerateFar2lTheme(m_config);
    m_preview->SetTheme(m_theme);
    RefreshQuickInspector();
    RefreshKeysTable();
    RefreshRawOutput();
    UpdateStatusBar();
}

void MainFrame::RefreshQuickInspector() {
    auto it = m_theme.find(m_selectedKey);
    if (it == m_theme.end()) return;
    const auto& pair = it->second;

    m_qiKey->SetLabel(U8(m_selectedKey));
    m_qiBgSwatch->SetBackgroundColour(wxColour(pair.bg.r, pair.bg.g, pair.bg.b));
    m_qiBgSwatch->Refresh();
    m_qiFgSwatch->SetBackgroundColour(wxColour(pair.fg.r, pair.fg.g, pair.fg.b));
    m_qiFgSwatch->Refresh();

    m_qiHex->SetLabel(U8("Bg: " + pair.bg.ToHex() + "  Fg: " + pair.fg.ToHex()));
    m_qiCrt->SetLabel(U8("B_" + pair.backCrt + " | F_" + pair.foreCrt));
    m_qiContrast->SetLabel(wxString::Format(U8("ΔE₀₀: %.2f (WCAG %.1f:1)"), pair.deltaE, pair.wcagContrast));
    if (pair.deltaE >= 45.0) m_qiContrast->SetForegroundColour(wxColour(16, 130, 80));
    else if (pair.deltaE >= 30.0) m_qiContrast->SetForegroundColour(wxColour(20, 110, 180));
    else m_qiContrast->SetForegroundColour(wxColour(190, 50, 50));

    m_qiKey->GetParent()->Layout();
}

void MainFrame::RefreshKeysTable() {
    if (!m_keysList) return;

    const wxString query = m_searchCtrl->GetValue().Lower();
    const wxString selCat = m_categoryChoice->GetStringSelection();
    const bool filterCat = (selCat != "All Categories");

    m_keysList->Freeze();
    m_keysList->DeleteAllItems();
    m_displayedKeys.clear();

    auto* imgList = new wxImageList(16, 16, false, static_cast<int>(m_theme.size()));
    m_keysList->AssignImageList(imgList, wxIMAGE_LIST_SMALL);

    long row = 0;
    for (const auto& [key, pair] : m_theme) {
        if (!query.IsEmpty() && !U8(key).Lower().Contains(query)) {
            continue;
        }
        if (filterCat && U8(pair.category) != selCat) {
            continue;
        }

        const int imgIdx = imgList->Add(MakeSplitSwatch(pair.bg, pair.fg));
        const long idx = m_keysList->InsertItem(row, U8(key), imgIdx);
        m_keysList->SetItem(idx, 1, U8(pair.category));
        m_keysList->SetItem(idx, 2, U8(pair.bg.ToHex()));
        m_keysList->SetItem(idx, 3, U8(pair.fg.ToHex()));
        m_keysList->SetItem(idx, 4, U8("B_" + pair.backCrt + " | F_" + pair.foreCrt));
        m_keysList->SetItem(idx, 5, wxString::Format("%.2f", pair.deltaE));
        m_keysList->SetItem(idx, 6, wxString::Format("%.1f:1", pair.wcagContrast));
        if (pair.deltaE < 30.0) {
            m_keysList->SetItemTextColour(idx, wxColour(190, 50, 50));
        }

        m_displayedKeys.push_back(key);
        ++row;
    }

    m_keysList->Thaw();

    const auto stats = far2l_theme::ComputeThemeStats(m_theme);
    m_tableStatsLabel->SetLabel(wxString::Format(
        U8("Showing %zu / %zu keys   •   Avg ΔE₀₀: %.1f   •   Low contrast (<30): %zu"),
        m_displayedKeys.size(), stats.totalKeys, stats.avgDeltaE, stats.lowContrastCount
    ));
}

void MainFrame::RefreshRawOutput() {
    if (!m_rawOutputCtrl) return;
    m_rawOutputCtrl->ChangeValue(U8(far2l_theme::FormatFar2lTheme(m_theme)));
    const auto stats = far2l_theme::ComputeThemeStats(m_theme);
    m_rawStatsLabel->SetLabel(wxString::Format(
        U8("%zu keys   •   Avg ΔE₀₀: %.1f   •   Exact [farcolors] format"),
        stats.totalKeys, stats.avgDeltaE
    ));
}

void MainFrame::UpdateStatusBar(const wxString& message) {
    if (!message.IsEmpty()) {
        SetStatusText(message, 0);
    }
    const wxString modeStr = m_usingImportedMap
        ? "Imported .farcolors"
        : wxString::Format(U8("%s (%s)"), U8(m_config.name), m_config.isDark ? "Dark" : "Light");
    SetStatusText(modeStr, 1);

    const auto stats = far2l_theme::ComputeThemeStats(m_theme);
    SetStatusText(wxString::Format(
        U8("%zu keys  |  Avg ΔE₀₀: %.1f  |  Warn: %zu"),
        stats.totalKeys, stats.avgDeltaE, stats.lowContrastCount
    ), 2);
}

void MainFrame::OpenInspectorForKey(const std::string& key) {
    auto it = m_theme.find(key);
    if (it == m_theme.end()) return;
    InspectorDialog dlg(this, key, it->second);
    dlg.ShowModal();
}

void MainFrame::CopyTextToClipboard(const std::string& text, const wxString& statusMsg) {
    if (wxTheClipboard->Open()) {
        wxTheClipboard->SetData(new wxTextDataObject(U8(text)));
        wxTheClipboard->Close();
        UpdateStatusBar(statusMsg);
    } else {
        wxMessageBox("Could not open clipboard.", "Clipboard Error", wxOK | wxICON_ERROR, this);
    }
}

void MainFrame::OnPresetChanged(wxCommandEvent& evt) {
    const int idx = evt.GetSelection();
    const auto& presets = far2l_theme::GetBuiltinPresets();
    if (idx >= 0 && static_cast<size_t>(idx) < presets.size()) {
        m_activePresetId = presets[idx].id;
        ApplyConfig(presets[idx].config, true);
        UpdateStatusBar(U8("Loaded preset: " + presets[idx].name));
    }
}

void MainFrame::OnUndo(wxCommandEvent&) {
    if (m_undoStack.empty()) return;
    m_redoStack.push_back(m_config);
    const auto prev = m_undoStack.back();
    m_undoStack.pop_back();
    ApplyConfig(prev, false);
    UpdateStatusBar("Undid last change.");
}

void MainFrame::OnRedo(wxCommandEvent&) {
    if (m_redoStack.empty()) return;
    m_undoStack.push_back(m_config);
    const auto next = m_redoStack.back();
    m_redoStack.pop_back();
    ApplyConfig(next, false);
    UpdateStatusBar("Redid change.");
}

void MainFrame::OnResetPreset(wxCommandEvent&) {
    if (const auto* preset = far2l_theme::FindPresetById(m_activePresetId)) {
        ApplyConfig(preset->config, true);
        UpdateStatusBar(U8("Reset to preset: " + preset->name));
    }
}

void MainFrame::OnOpenProfile(wxCommandEvent&) {
    wxFileDialog dlg(this, "Open Seed Profile", "", "",
                     "Seed Profile (*.ini)|*.ini|All files (*.*)|*.*",
                     wxFD_OPEN | wxFD_FILE_MUST_EXIST);
    if (dlg.ShowModal() != wxID_OK) return;

    far2l_theme::ThemeConfig loaded = m_config;
    if (far2l_theme::LoadSeedProfile(std::string(dlg.GetPath().ToUTF8()), loaded)) {
        ApplyConfig(loaded, true);
        UpdateStatusBar("Loaded seed profile: " + dlg.GetFilename());
    } else {
        wxMessageBox("Failed to parse seed profile file.", "Load Error", wxOK | wxICON_ERROR, this);
    }
}

void MainFrame::OnSaveProfile(wxCommandEvent&) {
    wxFileDialog dlg(this, "Save Seed Profile", "", "theme_seeds.ini",
                     "Seed Profile (*.ini)|*.ini",
                     wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
    if (dlg.ShowModal() != wxID_OK) return;

    if (far2l_theme::SaveSeedProfile(m_config, std::string(dlg.GetPath().ToUTF8()))) {
        UpdateStatusBar("Saved seed profile: " + dlg.GetFilename());
    } else {
        wxMessageBox("Failed to save seed profile file.", "Save Error", wxOK | wxICON_ERROR, this);
    }
}

void MainFrame::OnImportFarcolors(wxCommandEvent&) {
    wxFileDialog dlg(this, "Import .farcolors Theme", "", "",
                     "far2l Themes (*.farcolors;*.ini)|*.farcolors;*.ini|All files (*.*)|*.*",
                     wxFD_OPEN | wxFD_FILE_MUST_EXIST);
    if (dlg.ShowModal() != wxID_OK) return;

    far2l_theme::ThemeMap imported;
    if (far2l_theme::LoadThemeFromFile(std::string(dlg.GetPath().ToUTF8()), imported)) {
        m_importedOverride = std::move(imported);
        m_usingImportedMap = true;
        RebuildTheme();
        UpdateStatusBar(wxString::Format("Imported %zu keys from %s (edit any seed to resume parametric mode).",
                                         m_theme.size(), dlg.GetFilename()));
    } else {
        wxMessageBox("No valid [farcolors] entries found in selected file.",
                     "Import Error", wxOK | wxICON_WARNING, this);
    }
}

void MainFrame::OnExportFarcolors(wxCommandEvent&) {
    wxFileDialog dlg(this, "Export far2l Theme", "", "custom.farcolors",
                     "far2l Themes (*.farcolors)|*.farcolors|All files (*.*)|*.*",
                     wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
    if (dlg.ShowModal() != wxID_OK) return;

    if (far2l_theme::SaveThemeToFile(m_theme, std::string(dlg.GetPath().ToUTF8()))) {
        UpdateStatusBar("Exported " + dlg.GetFilename() + " successfully.");
    } else {
        wxMessageBox("Failed to write .farcolors file.", "Export Error", wxOK | wxICON_ERROR, this);
    }
}

void MainFrame::OnCopyAll(wxCommandEvent&) {
    CopyTextToClipboard(far2l_theme::FormatFar2lTheme(m_theme),
                        wxString::Format("Copied %zu far2l color entries to clipboard.", m_theme.size()));
}

void MainFrame::OnCopySelectedLine(wxCommandEvent&) {
    auto it = m_theme.find(m_selectedKey);
    if (it == m_theme.end()) return;
    CopyTextToClipboard(far2l_theme::FormatColorLine(m_selectedKey, it->second),
                        U8("Copied line for " + m_selectedKey));
}

void MainFrame::OnPreviewModeChanged(wxCommandEvent& evt) {
    const auto mode = static_cast<PreviewMode>(evt.GetSelection());
    m_preview->SetMode(mode);
    m_showMenuCheck->SetValue(m_preview->GetShowMenu());
    m_showDialogCheck->SetValue(m_preview->GetShowDialog());
    m_showWarnCheck->SetValue(m_preview->GetShowWarnDialog());
}

void MainFrame::OnPreviewKeySelected(wxCommandEvent& evt) {
    const std::string key = std::string(evt.GetString().ToUTF8());
    if (key.empty()) return;
    m_selectedKey = key;
    RefreshQuickInspector();
    if (evt.GetInt() == 1) {
        OpenInspectorForKey(key);
    }
}

void MainFrame::OnPreviewKeyHovered(wxCommandEvent& evt) {
    const wxString key = evt.GetString();
    if (key.IsEmpty()) {
        SetStatusText("Ready", 0);
    } else {
        SetStatusText(U8("Hover: " + std::string(key.ToUTF8()) + "  (click to select, double-click to inspect)"), 0);
    }
}

void MainFrame::OnTableItemSelected(wxListEvent& evt) {
    const long idx = evt.GetIndex();
    if (idx >= 0 && static_cast<size_t>(idx) < m_displayedKeys.size()) {
        m_selectedKey = m_displayedKeys[idx];
        m_preview->SetSelectedKey(m_selectedKey);
        RefreshQuickInspector();
    }
}

void MainFrame::OnTableItemActivated(wxListEvent& evt) {
    const long idx = evt.GetIndex();
    if (idx >= 0 && static_cast<size_t>(idx) < m_displayedKeys.size()) {
        m_selectedKey = m_displayedKeys[idx];
        m_preview->SetSelectedKey(m_selectedKey);
        RefreshQuickInspector();
        OpenInspectorForKey(m_selectedKey);
    }
}

void MainFrame::OnAbout(wxCommandEvent&) {
    wxAboutDialogInfo info;
    info.SetName("far2l Theme Generator");
    info.SetVersion("1.0.0");
    info.SetDescription(
        "Parametric desktop theme studio for far2l (Far Manager 2 Linux).\n"
        "Computes ~160 color entries using CIELAB/CIELCH/HSL effects,\n"
        "CIEDE2000 readability auto-tuning, and 16-color CRT fallback."
    );
    info.AddDeveloper("Built with C++17 & wxWidgets");
    wxAboutBox(info, this);
}
