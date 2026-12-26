// main_frame.hpp - Native wxWidgets Desktop Workbench for far2l Theme Generator
#pragma once

#include "far2l_theme_engine.hpp"
#include "preview_canvas.hpp"

#include <functional>
#include <string>
#include <vector>
#include <wx/clrpicker.h>
#include <wx/listctrl.h>
#include <wx/notebook.h>
#include <wx/spinctrl.h>
#include <wx/srchctrl.h>
#include <wx/wx.h>

class MainFrame : public wxFrame {
public:
    MainFrame();

private:
    enum ControlId {
        ID_PRESET_CHOICE = wxID_HIGHEST + 1,
        ID_DARK_TOGGLE,
        ID_AUTOTUNE_CHECK,
        ID_MIN_DE_SLIDER,
        ID_MIN_DE_SPIN,
        ID_BOX3D_SLIDER,
        ID_DIS_DROP_SLIDER,
        ID_BTN_BOOST_SLIDER,
        ID_DEF_BTN_SHIFT_SLIDER,
        ID_PREVIEW_MODE_CHOICE,
        ID_SHOW_MENU_CHECK,
        ID_SHOW_DIALOG_CHECK,
        ID_SHOW_WARN_CHECK,
        ID_INSPECT_BTN,
        ID_OPEN_PROFILE,
        ID_SAVE_PROFILE,
        ID_IMPORT_FARCOLORS,
        ID_EXPORT_FARCOLORS,
        ID_COPY_ALL,
        ID_COPY_LINE,
        ID_RESET_PRESET,
        ID_FILTER_SEARCH,
        ID_FILTER_CATEGORY,
        ID_TAB_STUDIO,
        ID_TAB_TABLE,
        ID_TAB_RAW,
        ID_TAB_GUIDE
    };

    struct ColorRow {
        std::string label;
        std::function<std::string()> getter;
        std::function<void(const std::string&)> setter;
    };

    struct ColorControlBinding {
        wxColourPickerCtrl* picker = nullptr;
        wxTextCtrl* hexCtrl = nullptr;
        std::function<std::string()> getter;
        std::function<void(const std::string&)> setter;
    };

    // Theme state & undo/redo stack
    far2l_theme::ThemeConfig m_config;
    far2l_theme::ThemeMap m_theme;
    far2l_theme::ThemeMap m_importedOverride;
    bool m_usingImportedMap = false;
    std::string m_activePresetId = "catppuccin-macchiato";
    std::string m_selectedKey = "Panel.Text";

    std::vector<far2l_theme::ThemeConfig> m_undoStack;
    std::vector<far2l_theme::ThemeConfig> m_redoStack;
    bool m_updatingUi = false;

    // Top-level chrome
    wxToolBar* m_toolbar = nullptr;
    wxNotebook* m_mainTabs = nullptr;

    // Left Studio Controls
    wxChoice* m_presetChoice = nullptr;
    wxCheckBox* m_isDarkCheck = nullptr;
    wxCheckBox* m_autoTuneCheck = nullptr;
    wxSlider* m_minDeSlider = nullptr;
    wxSpinCtrl* m_minDeSpin = nullptr;
    wxStaticText* m_deGradeLabel = nullptr;

    wxSlider* m_box3dSlider = nullptr;
    wxStaticText* m_box3dVal = nullptr;
    wxSlider* m_disDropSlider = nullptr;
    wxStaticText* m_disDropVal = nullptr;
    wxSlider* m_btnBoostSlider = nullptr;
    wxStaticText* m_btnBoostVal = nullptr;
    wxSlider* m_defBtnShiftSlider = nullptr;
    wxStaticText* m_defBtnShiftVal = nullptr;

    std::vector<ColorControlBinding> m_colorBindings;

    // Right Preview Pane
    wxChoice* m_previewModeChoice = nullptr;
    wxCheckBox* m_showMenuCheck = nullptr;
    wxCheckBox* m_showDialogCheck = nullptr;
    wxCheckBox* m_showWarnCheck = nullptr;
    Far2lPreviewCanvas* m_preview = nullptr;

    // Quick Inspector bar beneath preview
    wxStaticText* m_qiKey = nullptr;
    wxPanel* m_qiBgSwatch = nullptr;
    wxPanel* m_qiFgSwatch = nullptr;
    wxStaticText* m_qiHex = nullptr;
    wxStaticText* m_qiCrt = nullptr;
    wxStaticText* m_qiContrast = nullptr;
    wxButton* m_qiInspectBtn = nullptr;

    // Output Table Tab
    wxSearchCtrl* m_searchCtrl = nullptr;
    wxChoice* m_categoryChoice = nullptr;
    wxStaticText* m_tableStatsLabel = nullptr;
    wxListCtrl* m_keysList = nullptr;
    std::vector<std::string> m_displayedKeys;

    // Raw .farcolors Tab
    wxTextCtrl* m_rawOutputCtrl = nullptr;
    wxStaticText* m_rawStatsLabel = nullptr;

    // Build UI sections
    void BuildMenuBar();
    void BuildToolBar();
    wxPanel* BuildStudioTab(wxWindow* parent);
    wxPanel* BuildSeedEditorPane(wxWindow* parent);
    wxPanel* BuildPreviewPane(wxWindow* parent);
    wxPanel* BuildOutputTableTab(wxWindow* parent);
    wxPanel* BuildRawOutputTab(wxWindow* parent);
    wxPanel* BuildGuideTab(wxWindow* parent);

    wxPanel* BuildColorBlockPage(
        wxWindow* parent,
        const std::vector<ColorRow>& rows
    );

    // State & refresh helpers
    void PushUndoState();
    void ApplyConfig(const far2l_theme::ThemeConfig& cfg, bool recordUndo = false);
    void SyncControlsFromConfig();
    void RebuildTheme();
    void RefreshQuickInspector();
    void RefreshKeysTable();
    void RefreshRawOutput();
    void UpdateStatusBar(const wxString& message = wxEmptyString);
    void OpenInspectorForKey(const std::string& key);
    void CopyTextToClipboard(const std::string& text, const wxString& statusMsg);

    // Event handlers
    void OnPresetChanged(wxCommandEvent& evt);
    void OnUndo(wxCommandEvent& evt);
    void OnRedo(wxCommandEvent& evt);
    void OnOpenProfile(wxCommandEvent& evt);
    void OnSaveProfile(wxCommandEvent& evt);
    void OnImportFarcolors(wxCommandEvent& evt);
    void OnExportFarcolors(wxCommandEvent& evt);
    void OnCopyAll(wxCommandEvent& evt);
    void OnCopySelectedLine(wxCommandEvent& evt);
    void OnResetPreset(wxCommandEvent& evt);
    void OnPreviewModeChanged(wxCommandEvent& evt);
    void OnPreviewKeySelected(wxCommandEvent& evt);
    void OnPreviewKeyHovered(wxCommandEvent& evt);
    void OnTableItemSelected(wxListEvent& evt);
    void OnTableItemActivated(wxListEvent& evt);
    void OnAbout(wxCommandEvent& evt);
};
