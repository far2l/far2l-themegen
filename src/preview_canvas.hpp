// preview_canvas.hpp - Interactive buffered far2l terminal preview canvas (wxWidgets)
#pragma once

#include "far2l_theme_engine.hpp"

#include <string>
#include <vector>
#include <wx/wx.h>

wxDECLARE_EVENT(EVT_FAR2L_KEY_SELECTED, wxCommandEvent);
wxDECLARE_EVENT(EVT_FAR2L_KEY_HOVERED, wxCommandEvent);

enum class PreviewMode {
    Combined = 0,
    Panels,
    Dialog,
    WarnDialog,
    Editor
};

class Far2lPreviewCanvas : public wxPanel {
public:
    explicit Far2lPreviewCanvas(wxWindow* parent, wxWindowID id = wxID_ANY);

    void SetTheme(const far2l_theme::ThemeMap& theme);
    void SetSelectedKey(const std::string& key);
    const std::string& GetSelectedKey() const { return m_selectedKey; }

    void SetMode(PreviewMode mode);
    PreviewMode GetMode() const { return m_mode; }

    void SetShowMenu(bool show);
    void SetShowDialog(bool show);
    void SetShowWarnDialog(bool show);

    bool GetShowMenu() const { return m_showMenu; }
    bool GetShowDialog() const { return m_showDialog; }
    bool GetShowWarnDialog() const { return m_showWarnDialog; }

private:
    struct HitRegion {
        wxRect rect;
        std::string key;
    };

    far2l_theme::ThemeMap m_theme;
    std::string m_selectedKey = "Panel.Text";
    std::string m_hoveredKey;

    PreviewMode m_mode = PreviewMode::Combined;
    bool m_showMenu = true;
    bool m_showDialog = true;
    bool m_showWarnDialog = false;

    std::vector<HitRegion> m_hitRegions;

    int Dip(int v) const;
    wxColour GetColour(const std::string& key, bool isFg) const;
    void RegisterHit(const wxRect& rc, const std::string& key);
    std::string HitTest(const wxPoint& pt) const;

    void DrawHighlightOutline(wxDC& dc, const wxRect& rc, const std::string& key);
    void DrawTextWithHit(wxDC& dc, const std::string& text, int x, int y,
                         const std::string& key, bool bold = false);
    void DrawDualPanels(wxDC& dc, const wxRect& area);
    void DrawMenuOverlay(wxDC& dc, int x, int y, int w);
    void DrawCopyDialog(wxDC& dc, const wxRect& rc);
    void DrawWarnDialog(wxDC& dc, const wxRect& rc);
    void DrawEditorView(wxDC& dc, const wxRect& area);
    void DrawTopMenuBar(wxDC& dc, const wxRect& rc);
    void DrawCommandLine(wxDC& dc, const wxRect& rc);
    void DrawKeybar(wxDC& dc, const wxRect& rc);

    void OnPaint(wxPaintEvent& evt);
    void OnLeftDown(wxMouseEvent& evt);
    void OnLeftDClick(wxMouseEvent& evt);
    void OnMouseMove(wxMouseEvent& evt);
    void OnMouseLeave(wxMouseEvent& evt);
    void OnSize(wxSizeEvent& evt);
};
