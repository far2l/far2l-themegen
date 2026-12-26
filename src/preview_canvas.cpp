// preview_canvas.cpp - Interactive buffered far2l terminal preview canvas
#include "preview_canvas.hpp"

#include <algorithm>
#include <array>
#include <wx/dcbuffer.h>

wxDEFINE_EVENT(EVT_FAR2L_KEY_SELECTED, wxCommandEvent);
wxDEFINE_EVENT(EVT_FAR2L_KEY_HOVERED, wxCommandEvent);

namespace {

inline wxString U8(const char* s) {
    return wxString::FromUTF8(s);
}

inline wxString U8(const std::string& s) {
    return wxString::FromUTF8(s.c_str());
}

} // namespace

Far2lPreviewCanvas::Far2lPreviewCanvas(wxWindow* parent, wxWindowID id)
    : wxPanel(parent, id, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE | wxBORDER_SIMPLE) {
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    SetMinSize(wxSize(Dip(640), Dip(420)));
    SetCursor(wxCursor(wxCURSOR_HAND));

    Bind(wxEVT_PAINT, &Far2lPreviewCanvas::OnPaint, this);
    Bind(wxEVT_LEFT_DOWN, &Far2lPreviewCanvas::OnLeftDown, this);
    Bind(wxEVT_LEFT_DCLICK, &Far2lPreviewCanvas::OnLeftDClick, this);
    Bind(wxEVT_MOTION, &Far2lPreviewCanvas::OnMouseMove, this);
    Bind(wxEVT_LEAVE_WINDOW, &Far2lPreviewCanvas::OnMouseLeave, this);
    Bind(wxEVT_SIZE, &Far2lPreviewCanvas::OnSize, this);
}

int Far2lPreviewCanvas::Dip(int v) const {
#if wxCHECK_VERSION(3, 1, 0)
    return FromDIP(v);
#else
    return v;
#endif
}

void Far2lPreviewCanvas::SetTheme(const far2l_theme::ThemeMap& theme) {
    m_theme = theme;
    Refresh();
}

void Far2lPreviewCanvas::SetSelectedKey(const std::string& key) {
    if (m_selectedKey != key) {
        m_selectedKey = key;
        Refresh();
    }
}

void Far2lPreviewCanvas::SetMode(PreviewMode mode) {
    m_mode = mode;
    if (mode == PreviewMode::Combined) {
        m_showMenu = true;
        m_showDialog = true;
        m_showWarnDialog = false;
    } else if (mode == PreviewMode::Panels) {
        m_showMenu = false;
        m_showDialog = false;
        m_showWarnDialog = false;
    } else if (mode == PreviewMode::Dialog) {
        m_showMenu = false;
        m_showDialog = true;
        m_showWarnDialog = false;
    } else if (mode == PreviewMode::WarnDialog) {
        m_showMenu = false;
        m_showDialog = false;
        m_showWarnDialog = true;
    } else if (mode == PreviewMode::Editor) {
        m_showMenu = false;
        m_showDialog = false;
        m_showWarnDialog = false;
    }
    Refresh();
}

void Far2lPreviewCanvas::SetShowMenu(bool show) {
    m_showMenu = show;
    Refresh();
}

void Far2lPreviewCanvas::SetShowDialog(bool show) {
    m_showDialog = show;
    if (show) m_showWarnDialog = false;
    Refresh();
}

void Far2lPreviewCanvas::SetShowWarnDialog(bool show) {
    m_showWarnDialog = show;
    if (show) m_showDialog = false;
    Refresh();
}

wxColour Far2lPreviewCanvas::GetColour(const std::string& key, bool isFg) const {
    auto it = m_theme.find(key);
    if (it == m_theme.end()) {
        return isFg ? wxColour(202, 211, 245) : wxColour(36, 39, 58);
    }
    const auto& rgb = isFg ? it->second.fg : it->second.bg;
    return wxColour(rgb.r, rgb.g, rgb.b);
}

void Far2lPreviewCanvas::RegisterHit(const wxRect& rc, const std::string& key) {
    m_hitRegions.push_back({rc, key});
}

std::string Far2lPreviewCanvas::HitTest(const wxPoint& pt) const {
    for (auto it = m_hitRegions.rbegin(); it != m_hitRegions.rend(); ++it) {
        if (it->rect.Contains(pt)) {
            return it->key;
        }
    }
    return "";
}

void Far2lPreviewCanvas::DrawHighlightOutline(wxDC& dc, const wxRect& rc, const std::string& key) {
    if (key == m_selectedKey) {
        dc.SetPen(wxPen(wxColour(56, 189, 248), Dip(2)));
        dc.SetBrush(*wxTRANSPARENT_BRUSH);
        dc.DrawRectangle(rc);
    } else if (key == m_hoveredKey) {
        dc.SetPen(wxPen(wxColour(125, 211, 252), 1, wxPENSTYLE_DOT));
        dc.SetBrush(*wxTRANSPARENT_BRUSH);
        dc.DrawRectangle(rc);
    }
}

void Far2lPreviewCanvas::DrawTextWithHit(wxDC& dc, const std::string& text, int x, int y,
                                         const std::string& key, bool bold) {
    wxFont baseFont = dc.GetFont();
    wxFont drawFont = baseFont;
    if (bold) drawFont.MakeBold();
    dc.SetFont(drawFont);

    const wxString wtext = U8(text);
    const wxSize sz = dc.GetTextExtent(wtext);
    const wxRect rc(x, y, sz.GetWidth(), sz.GetHeight());

    dc.SetTextForeground(GetColour(key, true));
    dc.DrawText(wtext, x, y);
    RegisterHit(rc, key);
    DrawHighlightOutline(dc, rc, key);

    dc.SetFont(baseFont);
}

void Far2lPreviewCanvas::DrawTopMenuBar(wxDC& dc, const wxRect& rc) {
    const wxColour hmBg = GetColour("HMenu.Text", false);
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.SetBrush(wxBrush(hmBg));
    dc.DrawRectangle(rc);
    RegisterHit(rc, "HMenu.Text");

    int x = rc.GetLeft() + Dip(10);
    const int ty = rc.GetTop() + std::max(0, (rc.GetHeight() - dc.GetCharHeight()) / 2);

    auto drawMenuWord = [&](const std::string& first, const std::string& rest, bool selected) {
        const std::string bgKey = selected ? "HMenu.Text.Selected" : "HMenu.Text";
        const std::string hiKey = selected ? "HMenu.Highlight.Selected" : "HMenu.Highlight";

        const wxSize sFirst = dc.GetTextExtent(U8(first));
        const wxSize sRest = dc.GetTextExtent(U8(rest));
        const int pad = Dip(6);
        const wxRect itemRc(x - pad, rc.GetTop() + 1, sFirst.GetWidth() + sRest.GetWidth() + pad * 2, rc.GetHeight() - 2);

        dc.SetPen(*wxTRANSPARENT_PEN);
        dc.SetBrush(wxBrush(GetColour(bgKey, false)));
        dc.DrawRectangle(itemRc);
        RegisterHit(itemRc, bgKey);

        dc.SetTextForeground(GetColour(hiKey, true));
        dc.DrawText(U8(first), x, ty);
        RegisterHit(wxRect(x, ty, sFirst.GetWidth(), sFirst.GetHeight()), hiKey);

        dc.SetTextForeground(GetColour(bgKey, true));
        dc.DrawText(U8(rest), x + sFirst.GetWidth(), ty);

        DrawHighlightOutline(dc, itemRc, bgKey);
        x += sFirst.GetWidth() + sRest.GetWidth() + Dip(22);
    };

    drawMenuWord("L", "eft", false);
    drawMenuWord("F", "iles", m_showMenu && m_mode != PreviewMode::Editor);
    drawMenuWord("C", "ommands", false);
    drawMenuWord("O", "ptions", false);
    drawMenuWord("R", "ight", false);

    // Top-right system clock
    const wxString clockStr = U8("14:28");
    const wxSize cSz = dc.GetTextExtent(clockStr);
    const wxRect clockRc(rc.GetRight() - cSz.GetWidth() - Dip(14), rc.GetTop() + 1,
                         cSz.GetWidth() + Dip(12), rc.GetHeight() - 2);
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.SetBrush(wxBrush(GetColour("Clock", false)));
    dc.DrawRectangle(clockRc);
    wxFont origFont = dc.GetFont();
    wxFont boldF = origFont;
    boldF.MakeBold();
    dc.SetFont(boldF);
    dc.SetTextForeground(GetColour("Clock", true));
    dc.DrawText(clockStr, clockRc.GetLeft() + Dip(6), ty);
    dc.SetFont(origFont);

    RegisterHit(clockRc, "Clock");
    DrawHighlightOutline(dc, clockRc, "Clock");
}

void Far2lPreviewCanvas::DrawDualPanels(wxDC& dc, const wxRect& area) {
    const int gap = Dip(8);
    const int halfW = (area.GetWidth() - gap) / 2;
    const wxRect leftRc(area.GetLeft(), area.GetTop(), halfW, area.GetHeight());
    const wxRect rightRc(area.GetLeft() + halfW + gap, area.GetTop(), area.GetWidth() - halfW - gap, area.GetHeight());

    const int rowH = std::max(Dip(19), dc.GetCharHeight() + Dip(4));

    auto drawPanelFrame = [&](const wxRect& pr, const std::string& title, bool active) {
        const wxColour pBg = GetColour("Panel.Text", false);
        const wxColour pBox = GetColour("Panel.Box", true);

        dc.SetPen(wxPen(pBox, 1));
        dc.SetBrush(wxBrush(pBg));
        dc.DrawRectangle(pr);
        RegisterHit(pr, "Panel.Box");
        DrawHighlightOutline(dc, pr, "Panel.Box");

        // Title bar
        const wxRect titleRc(pr.GetLeft() + 2, pr.GetTop() + 2, pr.GetWidth() - 4, rowH);
        const std::string titleKey = active ? "Panel.Title.Selected" : "Panel.Title";
        dc.SetPen(*wxTRANSPARENT_PEN);
        dc.SetBrush(wxBrush(GetColour(titleKey, false)));
        dc.DrawRectangle(titleRc);

        const wxString titleTxt = U8(std::string("╔═ ") + title + " ═╗");
        const wxSize tSz = dc.GetTextExtent(titleTxt);
        const int tx = titleRc.GetLeft() + std::max(Dip(4), (titleRc.GetWidth() - tSz.GetWidth()) / 2);
        const int ty = titleRc.GetTop() + (titleRc.GetHeight() - tSz.GetHeight()) / 2;
        dc.SetTextForeground(GetColour(titleKey, true));
        dc.DrawText(titleTxt, tx, ty);
        RegisterHit(titleRc, titleKey);
        DrawHighlightOutline(dc, titleRc, titleKey);

        // Column header
        const wxRect colRc(pr.GetLeft() + 2, titleRc.GetBottom() + 1, pr.GetWidth() - 4, rowH);
        dc.SetPen(*wxTRANSPARENT_PEN);
        dc.SetBrush(wxBrush(GetColour("Panel.Title.Column", false)));
        dc.DrawRectangle(colRc);
        dc.SetTextForeground(GetColour("Panel.Title.Column", true));
        const int cty = colRc.GetTop() + (colRc.GetHeight() - dc.GetCharHeight()) / 2;
        dc.DrawText(U8("Name"), colRc.GetLeft() + Dip(6), cty);
        dc.DrawText(U8("Size"), colRc.GetLeft() + colRc.GetWidth() * 56 / 100, cty);
        dc.DrawText(U8("Date"), colRc.GetLeft() + colRc.GetWidth() * 78 / 100, cty);
        RegisterHit(colRc, "Panel.Title.Column");
        DrawHighlightOutline(dc, colRc, "Panel.Title.Column");

        // Divider line under column header
        dc.SetPen(wxPen(pBox, 1));
        dc.DrawLine(pr.GetLeft() + 1, colRc.GetBottom() + 1, pr.GetRight() - 1, colRc.GetBottom() + 1);
    };

    auto drawRow = [&](const wxRect& pr, int idx, const std::string& name, const std::string& size,
                       const std::string& date, const std::string& key, bool bold = false,
                       const std::string& highlightPrefix = "") {
        const int y = pr.GetTop() + 2 + rowH * 2 + 4 + idx * rowH;
        const wxRect bottomLimit(pr.GetLeft(), pr.GetBottom() - rowH - 3, pr.GetWidth(), rowH + 3);
        if (y + rowH > bottomLimit.GetTop()) return;

        const wxRect rowRc(pr.GetLeft() + 3, y, pr.GetWidth() - 6, rowH);
        dc.SetPen(*wxTRANSPARENT_PEN);
        dc.SetBrush(wxBrush(GetColour(key, false)));
        dc.DrawRectangle(rowRc);

        wxFont orig = dc.GetFont();
        if (bold) {
            wxFont bf = orig;
            bf.MakeBold();
            dc.SetFont(bf);
        }

        const int ty = rowRc.GetTop() + (rowRc.GetHeight() - dc.GetCharHeight()) / 2;
        if (!highlightPrefix.empty() && name.rfind(highlightPrefix, 0) == 0) {
            const wxSize hpSz = dc.GetTextExtent(U8(highlightPrefix));
            const wxRect hpRc(rowRc.GetLeft() + Dip(5), ty, hpSz.GetWidth(), hpSz.GetHeight());
            dc.SetTextForeground(GetColour("Panel.Text.Highlight", true));
            dc.DrawText(U8(highlightPrefix), hpRc.GetLeft(), ty);
            RegisterHit(hpRc, "Panel.Text.Highlight");

            dc.SetTextForeground(GetColour(key, true));
            dc.DrawText(U8(name.substr(highlightPrefix.size())), hpRc.GetRight(), ty);
        } else {
            dc.SetTextForeground(GetColour(key, true));
            dc.DrawText(U8(name), rowRc.GetLeft() + Dip(5), ty);
        }

        dc.SetTextForeground(GetColour(key, true));
        dc.DrawText(U8(size), rowRc.GetLeft() + rowRc.GetWidth() * 54 / 100, ty);
        dc.DrawText(U8(date), rowRc.GetLeft() + rowRc.GetWidth() * 76 / 100, ty);

        dc.SetFont(orig);
        RegisterHit(rowRc, key);
        DrawHighlightOutline(dc, rowRc, key);
    };

    // Left panel
    drawPanelFrame(leftRc, "C:\\far2l\\src", false);
    drawRow(leftRc, 0, "..", "<UP--DIR>", "10-31-26", "Panel.Text");
    drawRow(leftRc, 1, "CMakeLists.txt", "3,842", "11-01-26", "Panel.Cursor");
    drawRow(leftRc, 2, "* color_science.hpp", "12,410", "11-01-26", "Panel.Text.Selected", true);
    drawRow(leftRc, 3, "* far2l_theme.cpp", "24,930", "11-01-26", "Panel.Text.Selected", true);
    drawRow(leftRc, 4, "main_frame.cpp", "18,520", "11-01-26", "Panel.Text");
    drawRow(leftRc, 5, "README.md", "2,150", "10-29-26", "Panel.Text", false, "README");
    drawRow(leftRc, 6, "* build.sh", "1,240", "11-01-26", "Panel.Cursor.Selected", true);
    drawRow(leftRc, 7, "preview_canvas.cpp", "19,880", "12-26-26", "Panel.Text");
    drawRow(leftRc, 8, "inspector_dialog.cpp", "10,320", "12-26-26", "Panel.Text");

    // Left footer summary
    const wxRect lFoot(leftRc.GetLeft() + 2, leftRc.GetBottom() - rowH - 2, leftRc.GetWidth() - 4, rowH);
    dc.SetPen(wxPen(GetColour("Panel.Box", true), 1));
    dc.DrawLine(leftRc.GetLeft() + 1, lFoot.GetTop() - 1, leftRc.GetRight() - 1, lFoot.GetTop() - 1);
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.SetBrush(wxBrush(GetColour("Panel.Info.Selected", false)));
    dc.DrawRectangle(lFoot);
    const int lfty = lFoot.GetTop() + (lFoot.GetHeight() - dc.GetCharHeight()) / 2;
    dc.SetTextForeground(GetColour("Panel.Info.Selected", true));
    dc.DrawText(U8("37,340 in 2 files"), lFoot.GetLeft() + Dip(6), lfty);
    RegisterHit(lFoot, "Panel.Info.Selected");
    DrawHighlightOutline(dc, lFoot, "Panel.Info.Selected");

    const wxString freeStr = U8("42.1 MB free");
    const wxSize fSz = dc.GetTextExtent(freeStr);
    const wxRect totRc(lFoot.GetRight() - fSz.GetWidth() - Dip(8), lFoot.GetTop() + 1,
                       fSz.GetWidth() + Dip(6), lFoot.GetHeight() - 2);
    dc.SetBrush(wxBrush(GetColour("Panel.Info.Total", false)));
    dc.DrawRectangle(totRc);
    dc.SetTextForeground(GetColour("Panel.Info.Total", true));
    dc.DrawText(freeStr, totRc.GetLeft() + Dip(3), lfty);
    RegisterHit(totRc, "Panel.Info.Total");
    DrawHighlightOutline(dc, totRc, "Panel.Info.Total");

    // Right panel
    drawPanelFrame(rightRc, "D:\\backup\\themes", false);
    drawRow(rightRc, 0, "..", "<UP--DIR>", "10-31-26", "Panel.Text");
    drawRow(rightRc, 1, "catppuccin.farcolors", "16,210", "10-24-26", "Panel.Text");
    drawRow(rightRc, 2, "dracula.farcolors", "15,820", "10-18-26", "Panel.Text");
    drawRow(rightRc, 3, "nord.farcolors", "15,940", "10-12-26", "Panel.Text");
    drawRow(rightRc, 4, "gruvbox.farcolors", "15,710", "10-08-26", "Panel.Text");
    drawRow(rightRc, 5, "classic_blue.farcolors", "14,890", "09-30-26", "Panel.Text");

    const wxRect rFoot(rightRc.GetLeft() + 2, rightRc.GetBottom() - rowH - 2, rightRc.GetWidth() - 4, rowH);
    dc.SetPen(wxPen(GetColour("Panel.Box", true), 1));
    dc.DrawLine(rightRc.GetLeft() + 1, rFoot.GetTop() - 1, rightRc.GetRight() - 1, rFoot.GetTop() - 1);
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.SetBrush(wxBrush(GetColour("Panel.Text.Info", false)));
    dc.DrawRectangle(rFoot);
    dc.SetTextForeground(GetColour("Panel.Text.Info", true));
    dc.DrawText(U8("5 theme files"), rFoot.GetLeft() + Dip(6), lfty);
    const wxString rFree = U8("189.4 MB free");
    const wxSize rfSz = dc.GetTextExtent(rFree);
    dc.DrawText(rFree, rFoot.GetRight() - rfSz.GetWidth() - Dip(6), lfty);
    RegisterHit(rFoot, "Panel.Text.Info");
    DrawHighlightOutline(dc, rFoot, "Panel.Text.Info");
}

void Far2lPreviewCanvas::DrawMenuOverlay(wxDC& dc, int x, int y, int w) {
    const int rowH = std::max(Dip(21), dc.GetCharHeight() + Dip(6));
    const int headerH = rowH + Dip(2);
    const int itemsCount = 6;
    const int h = headerH + itemsCount * rowH + Dip(8);

    const wxRect boxRc(x, y, w, h);
    // Cross-platform subtle drop shadow
    const wxColour pBg = GetColour("Panel.Text", false);
    const wxColour shadow(pBg.Red() / 2, pBg.Green() / 2, pBg.Blue() / 2);
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.SetBrush(wxBrush(shadow));
    dc.DrawRectangle(x + Dip(4), y + Dip(4), w, h);

    dc.SetPen(wxPen(GetColour("Menu.Box", true), Dip(1)));
    dc.SetBrush(wxBrush(GetColour("Menu.Text", false)));
    dc.DrawRectangle(boxRc);
    RegisterHit(boxRc, "Menu.Box");
    DrawHighlightOutline(dc, boxRc, "Menu.Box");

    // Title
    const wxRect titleRc(x + 2, y + 2, w - 4, headerH);
    dc.SetPen(wxPen(GetColour("Menu.Box", true), 1));
    dc.DrawLine(x + Dip(4), titleRc.GetBottom(), x + w - Dip(4), titleRc.GetBottom());
    const wxString tStr = U8("-- File Operations --");
    const wxSize tSz = dc.GetTextExtent(tStr);
    dc.SetTextForeground(GetColour("Menu.Title", true));
    dc.DrawText(tStr, titleRc.GetLeft() + (titleRc.GetWidth() - tSz.GetWidth()) / 2,
                titleRc.GetTop() + (titleRc.GetHeight() - tSz.GetHeight()) / 2);
    RegisterHit(titleRc, "Menu.Title");
    DrawHighlightOutline(dc, titleRc, "Menu.Title");

    struct MenuItemSpec {
        const char* prefix;
        const char* hi;
        const char* rest;
        const char* shortcut;
        bool selected;
        bool disabled;
        bool submenu;
    };

    const std::array<MenuItemSpec, 6> items = {{
        {"• ", "V", "iew", "F3", false, false, false},
        {"• ", "E", "dit", "F4", false, false, false},
        {"√ ", "C", "opy", "F5", true,  false, false},
        {"• ", "R", "ename / Move", "F6", false, false, false},
        {"• ", "M", "ake Folder", "►", false, false, true},
        {"• ", "",  "Delete to Trash", "Del", false, true, false}
    }};

    for (size_t i = 0; i < items.size(); ++i) {
        const auto& it = items[i];
        const wxRect rowRc(x + 3, y + headerH + Dip(4) + static_cast<int>(i) * rowH, w - 6, rowH);
        const std::string rowKey = it.selected ? "Menu.Text.Selected"
                                 : (it.disabled ? "Menu.Text.Disabled" : "Menu.Text");

        dc.SetPen(*wxTRANSPARENT_PEN);
        dc.SetBrush(wxBrush(GetColour(rowKey, false)));
        dc.DrawRectangle(rowRc);
        RegisterHit(rowRc, rowKey);

        int cx = rowRc.GetLeft() + Dip(8);
        const int ty = rowRc.GetTop() + (rowRc.GetHeight() - dc.GetCharHeight()) / 2;

        // Prefix
        const std::string pfxKey = it.selected ? "Menu.Prefix.Selected" : "Menu.Prefix";
        const wxString pfxStr = U8(it.prefix);
        const wxSize pfxSz = dc.GetTextExtent(pfxStr);
        dc.SetTextForeground(GetColour(pfxKey, true));
        dc.DrawText(pfxStr, cx, ty);
        RegisterHit(wxRect(cx, ty, pfxSz.GetWidth(), pfxSz.GetHeight()), pfxKey);
        cx += pfxSz.GetWidth();

        // Highlight letter
        if (it.hi[0] != '\0') {
            const std::string hiKey = it.selected ? "Menu.Highlight.Selected" : "Menu.Highlight";
            const wxString hiStr = U8(it.hi);
            const wxSize hiSz = dc.GetTextExtent(hiStr);
            dc.SetTextForeground(GetColour(hiKey, true));
            dc.DrawText(hiStr, cx, ty);
            RegisterHit(wxRect(cx, ty, hiSz.GetWidth(), hiSz.GetHeight()), hiKey);
            cx += hiSz.GetWidth();
        }

        // Rest of label
        dc.SetTextForeground(GetColour(rowKey, true));
        dc.DrawText(U8(it.rest), cx, ty);

        // Right shortcut or submenu arrow
        const wxString scStr = U8(it.shortcut);
        const wxSize scSz = dc.GetTextExtent(scStr);
        const std::string scKey = it.submenu ? "Menu.Arrows" : (it.disabled ? "Menu.GrayText" : rowKey);
        dc.SetTextForeground(GetColour(scKey, true));
        dc.DrawText(scStr, rowRc.GetRight() - scSz.GetWidth() - Dip(8), ty);
        if (it.submenu) {
            RegisterHit(wxRect(rowRc.GetRight() - scSz.GetWidth() - Dip(10), ty, scSz.GetWidth() + Dip(4), scSz.GetHeight()), "Menu.Arrows");
        }

        DrawHighlightOutline(dc, rowRc, rowKey);
    }
}

void Far2lPreviewCanvas::DrawCopyDialog(wxDC& dc, const wxRect& rc) {
    // Cross-platform subtle drop shadow
    const wxColour pBg = GetColour("Panel.Text", false);
    const wxColour shadow(pBg.Red() / 2, pBg.Green() / 2, pBg.Blue() / 2);
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.SetBrush(wxBrush(shadow));
    dc.DrawRectangle(rc.GetLeft() + Dip(5), rc.GetTop() + Dip(5), rc.GetWidth(), rc.GetHeight());

    dc.SetPen(wxPen(GetColour("Dialog.Box", true), Dip(2)));
    dc.SetBrush(wxBrush(GetColour("Dialog.Text", false)));
    dc.DrawRectangle(rc);
    RegisterHit(rc, "Dialog.Box");
    DrawHighlightOutline(dc, rc, "Dialog.Box");

    const int pad = Dip(16);
    int y = rc.GetTop() + Dip(10);

    // Title
    const wxString tPre = U8("╔═ ");
    const wxString tHi = U8("C");
    const wxString tPost = U8("opy ═╗");
    wxFont boldF = dc.GetFont();
    boldF.MakeBold();
    dc.SetFont(boldF);
    const int totalTitleW = dc.GetTextExtent(tPre + tHi + tPost).GetWidth();
    int tx = rc.GetLeft() + (rc.GetWidth() - totalTitleW) / 2;
    const wxRect titleRc(tx - Dip(4), y, totalTitleW + Dip(8), dc.GetCharHeight() + Dip(2));
    dc.SetTextForeground(GetColour("Dialog.Box.Title", true));
    dc.DrawText(tPre, tx, y);
    tx += dc.GetTextExtent(tPre).GetWidth();
    dc.SetTextForeground(GetColour("Dialog.Box.Title.Highlight", true));
    dc.DrawText(tHi, tx, y);
    tx += dc.GetTextExtent(tHi).GetWidth();
    dc.SetTextForeground(GetColour("Dialog.Box.Title", true));
    dc.DrawText(tPost, tx, y);
    RegisterHit(titleRc, "Dialog.Box.Title");
    DrawHighlightOutline(dc, titleRc, "Dialog.Box.Title");

    wxFont normF = dc.GetFont();
    normF.SetWeight(wxFONTWEIGHT_NORMAL);
    dc.SetFont(normF);
    y += dc.GetCharHeight() + Dip(10);

    // Prompt text
    DrawTextWithHit(dc, "Copy ", rc.GetLeft() + pad, y, "Dialog.Text");
    int px = rc.GetLeft() + pad + dc.GetTextExtent(U8("Copy ")).GetWidth();
    DrawTextWithHit(dc, "1", px, y, "Dialog.Text.Highlight", true);
    px += dc.GetTextExtent(U8("1")).GetWidth();
    DrawTextWithHit(dc, " selected file to:", px, y, "Dialog.Text");
    y += dc.GetCharHeight() + Dip(6);

    // Edit field
    const wxRect editRc(rc.GetLeft() + pad, y, rc.GetWidth() - pad * 2, dc.GetCharHeight() + Dip(10));
    dc.SetPen(wxPen(GetColour("Dialog.Box", true), 1));
    dc.SetBrush(wxBrush(GetColour("Dialog.Edit", false)));
    dc.DrawRectangle(editRc);
    RegisterHit(editRc, "Dialog.Edit");

    const int ety = editRc.GetTop() + (editRc.GetHeight() - dc.GetCharHeight()) / 2;
    const wxString ePath = U8("D:\\backup\\themes\\color_science");
    dc.SetTextForeground(GetColour("Dialog.Edit", true));
    dc.DrawText(ePath, editRc.GetLeft() + Dip(6), ety);

    // Text selection inside edit field
    const int selX = editRc.GetLeft() + Dip(6) + dc.GetTextExtent(ePath).GetWidth();
    const wxString selTxt = U8(".hpp");
    const wxSize selSz = dc.GetTextExtent(selTxt);
    const wxRect selRc(selX, editRc.GetTop() + 2, selSz.GetWidth() + Dip(4), editRc.GetHeight() - 4);
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.SetBrush(wxBrush(GetColour("Dialog.Edit.Selected", false)));
    dc.DrawRectangle(selRc);
    dc.SetTextForeground(GetColour("Dialog.Edit.Selected", true));
    dc.DrawText(selTxt, selX + Dip(2), ety);
    RegisterHit(selRc, "Dialog.Edit.Selected");
    DrawHighlightOutline(dc, selRc, "Dialog.Edit.Selected");

    // Overflow arrow
    const wxString ovStr = U8("►");
    const wxSize ovSz = dc.GetTextExtent(ovStr);
    const wxRect ovRc(editRc.GetRight() - ovSz.GetWidth() - Dip(6), ety, ovSz.GetWidth() + Dip(2), ovSz.GetHeight());
    dc.SetTextForeground(GetColour("Dialog.OverflowArrow", true));
    dc.DrawText(ovStr, ovRc.GetLeft(), ety);
    RegisterHit(ovRc, "Dialog.OverflowArrow");
    DrawHighlightOutline(dc, editRc, "Dialog.Edit");
    y += editRc.GetHeight() + Dip(6);

    // Unmodified hint
    DrawTextWithHit(dc, "Default destination: Unmodified target path", rc.GetLeft() + pad, y, "Dialog.Edit.Unchanged");
    y += dc.GetCharHeight() + Dip(8);

    // Combo box
    const wxRect comboRc(rc.GetLeft() + pad, y, rc.GetWidth() - pad * 2, dc.GetCharHeight() + Dip(10));
    dc.SetPen(wxPen(GetColour("Dialog.Combo.Box", true), 1));
    dc.SetBrush(wxBrush(GetColour("Dialog.Combo.Text", false)));
    dc.DrawRectangle(comboRc);
    const int cty = comboRc.GetTop() + (comboRc.GetHeight() - dc.GetCharHeight()) / 2;
    dc.SetTextForeground(GetColour("Dialog.Combo.Highlight", true));
    dc.DrawText(U8("A"), comboRc.GetLeft() + Dip(6), cty);
    const int aW = dc.GetTextExtent(U8("A")).GetWidth();
    dc.SetTextForeground(GetColour("Dialog.Combo.Text", true));
    dc.DrawText(U8("lready existing: Overwrite prompt"), comboRc.GetLeft() + Dip(6) + aW, cty);
    RegisterHit(comboRc, "Dialog.Combo.Text");

    const wxString arrStr = U8("▼");
    const wxSize arrSz = dc.GetTextExtent(arrStr);
    const wxRect arrRc(comboRc.GetRight() - arrSz.GetWidth() - Dip(10), comboRc.GetTop() + 2,
                       arrSz.GetWidth() + Dip(8), comboRc.GetHeight() - 4);
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.SetBrush(wxBrush(GetColour("Dialog.Combo.Arrows", false)));
    dc.DrawRectangle(arrRc);
    dc.SetTextForeground(GetColour("Dialog.Combo.Arrows", true));
    dc.DrawText(arrStr, arrRc.GetLeft() + Dip(4), cty);
    RegisterHit(arrRc, "Dialog.Combo.Arrows");
    DrawHighlightOutline(dc, comboRc, "Dialog.Combo.Text");
    y += comboRc.GetHeight() + Dip(14);

    // Solid buttons WITHOUT CGA braces ([ / ])
    auto drawSolidBtn = [&](int bx, int bw, const std::string& hi, const std::string& rest,
                            const std::string& key, const std::string& hiKey, bool isBold) {
        const wxRect bRc(bx, y, bw, dc.GetCharHeight() + Dip(12));
        dc.SetPen(*wxTRANSPARENT_PEN);
        dc.SetBrush(wxBrush(GetColour(key, false)));
        dc.DrawRectangle(bRc);

        wxFont bf = dc.GetFont();
        if (isBold) bf.MakeBold();
        dc.SetFont(bf);
        const int tw = dc.GetTextExtent(U8(hi + rest)).GetWidth();
        const int btx = bRc.GetLeft() + (bRc.GetWidth() - tw) / 2;
        const int bty = bRc.GetTop() + (bRc.GetHeight() - dc.GetCharHeight()) / 2;

        if (!hi.empty()) {
            dc.SetTextForeground(GetColour(hiKey, true));
            dc.DrawText(U8(hi), btx, bty);
            dc.SetTextForeground(GetColour(key, true));
            dc.DrawText(U8(rest), btx + dc.GetTextExtent(U8(hi)).GetWidth(), bty);
        } else {
            dc.SetTextForeground(GetColour(key, true));
            dc.DrawText(U8(rest), btx, bty);
        }
        dc.SetFont(normF);

        RegisterHit(bRc, key);
        DrawHighlightOutline(dc, bRc, key);
    };

    const int bW = Dip(84);
    const int bGap = Dip(10);
    const int totalBtnW = bW * 3 + bGap * 2 + Dip(68);
    int bx = rc.GetLeft() + std::max(pad, (rc.GetWidth() - totalBtnW) / 2);

    drawSolidBtn(bx, bW, "C", "opy", "Dialog.DefaultButton", "Dialog.DefaultButton.Highlight", true);
    bx += bW + bGap;
    drawSolidBtn(bx, bW, "T", "ree", "Dialog.Button", "Dialog.Button.Highlight", false);
    bx += bW + bGap;
    drawSolidBtn(bx, bW, "", "Cancel", "Dialog.Button.Selected", "Dialog.Button.Highlight.Selected", false);
    bx += bW + Dip(12);
    DrawTextWithHit(dc, "(Paused)", bx, y + Dip(6), "Dialog.Disabled");
}

void Far2lPreviewCanvas::DrawWarnDialog(wxDC& dc, const wxRect& rc) {
    const wxColour pBg = GetColour("Panel.Text", false);
    const wxColour shadow(pBg.Red() / 2, pBg.Green() / 2, pBg.Blue() / 2);
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.SetBrush(wxBrush(shadow));
    dc.DrawRectangle(rc.GetLeft() + Dip(5), rc.GetTop() + Dip(5), rc.GetWidth(), rc.GetHeight());

    dc.SetPen(wxPen(GetColour("WarnDialog.Box", true), Dip(2)));
    dc.SetBrush(wxBrush(GetColour("WarnDialog.Text", false)));
    dc.DrawRectangle(rc);
    RegisterHit(rc, "WarnDialog.Box");
    DrawHighlightOutline(dc, rc, "WarnDialog.Box");

    int y = rc.GetTop() + Dip(14);
    wxFont boldF = dc.GetFont();
    boldF.MakeBold();
    dc.SetFont(boldF);

    const wxString tPre = U8("╔═ ");
    const wxString tHi = U8("W");
    const wxString tPost = U8("arning ═╗");
    const int tw = dc.GetTextExtent(tPre + tHi + tPost).GetWidth();
    int tx = rc.GetLeft() + (rc.GetWidth() - tw) / 2;
    const wxRect titleRc(tx - Dip(4), y, tw + Dip(8), dc.GetCharHeight() + Dip(2));
    dc.SetTextForeground(GetColour("WarnDialog.Box.Title", true));
    dc.DrawText(tPre, tx, y);
    tx += dc.GetTextExtent(tPre).GetWidth();
    dc.SetTextForeground(GetColour("WarnDialog.Box.Title.Highlight", true));
    dc.DrawText(tHi, tx, y);
    tx += dc.GetTextExtent(tHi).GetWidth();
    dc.SetTextForeground(GetColour("WarnDialog.Box.Title", true));
    dc.DrawText(tPost, tx, y);
    RegisterHit(titleRc, "WarnDialog.Box.Title");
    DrawHighlightOutline(dc, titleRc, "WarnDialog.Box.Title");

    y += dc.GetCharHeight() + Dip(14);
    const wxString msg1 = U8("File 'color_science.hpp' already exists!");
    const int m1w = dc.GetTextExtent(msg1).GetWidth();
    dc.SetTextForeground(GetColour("WarnDialog.Text", true));
    dc.DrawText(msg1, rc.GetLeft() + (rc.GetWidth() - m1w) / 2, y);
    RegisterHit(wxRect(rc.GetLeft() + (rc.GetWidth() - m1w) / 2, y, m1w, dc.GetCharHeight()), "WarnDialog.Text");

    wxFont normF = dc.GetFont();
    normF.SetWeight(wxFONTWEIGHT_NORMAL);
    dc.SetFont(normF);
    y += dc.GetCharHeight() + Dip(10);

    const wxString p1 = U8("Do you wish to ");
    const wxString pHi = U8("O");
    const wxString p2 = U8("verwrite this file?");
    const int pw = dc.GetTextExtent(p1 + pHi + p2).GetWidth();
    int px = rc.GetLeft() + (rc.GetWidth() - pw) / 2;
    dc.SetTextForeground(GetColour("WarnDialog.Text", true));
    dc.DrawText(p1, px, y);
    px += dc.GetTextExtent(p1).GetWidth();
    dc.SetTextForeground(GetColour("WarnDialog.Text.Highlight", true));
    dc.DrawText(pHi, px, y);
    RegisterHit(wxRect(px, y, dc.GetTextExtent(pHi).GetWidth(), dc.GetCharHeight()), "WarnDialog.Text.Highlight");
    px += dc.GetTextExtent(pHi).GetWidth();
    dc.SetTextForeground(GetColour("WarnDialog.Text", true));
    dc.DrawText(p2, px, y);

    y += dc.GetCharHeight() + Dip(22);

    // Solid buttons WITHOUT CGA braces
    auto drawSolidBtn = [&](int bx, int bw, const std::string& hi, const std::string& rest,
                            const std::string& key, const std::string& hiKey, bool isBold) {
        const wxRect bRc(bx, y, bw, dc.GetCharHeight() + Dip(12));
        dc.SetPen(*wxTRANSPARENT_PEN);
        dc.SetBrush(wxBrush(GetColour(key, false)));
        dc.DrawRectangle(bRc);

        wxFont bf = dc.GetFont();
        if (isBold) bf.MakeBold();
        dc.SetFont(bf);
        const int btw = dc.GetTextExtent(U8(hi + rest)).GetWidth();
        const int btx = bRc.GetLeft() + (bRc.GetWidth() - btw) / 2;
        const int bty = bRc.GetTop() + (bRc.GetHeight() - dc.GetCharHeight()) / 2;

        if (!hi.empty()) {
            dc.SetTextForeground(GetColour(hiKey, true));
            dc.DrawText(U8(hi), btx, bty);
            dc.SetTextForeground(GetColour(key, true));
            dc.DrawText(U8(rest), btx + dc.GetTextExtent(U8(hi)).GetWidth(), bty);
        } else {
            dc.SetTextForeground(GetColour(key, true));
            dc.DrawText(U8(rest), btx, bty);
        }
        dc.SetFont(normF);
        RegisterHit(bRc, key);
        DrawHighlightOutline(dc, bRc, key);
    };

    const int bW1 = Dip(104), bW2 = Dip(68), bW3 = Dip(84), gap = Dip(10);
    int bx = rc.GetLeft() + (rc.GetWidth() - (bW1 + bW2 + bW3 + gap * 2)) / 2;
    drawSolidBtn(bx, bW1, "O", "verwrite", "WarnDialog.DefaultButton", "WarnDialog.DefaultButton.Highlight", true);
    bx += bW1 + gap;
    drawSolidBtn(bx, bW2, "A", "ll", "WarnDialog.Button", "WarnDialog.Button.Highlight", false);
    bx += bW2 + gap;
    drawSolidBtn(bx, bW3, "", "Cancel", "WarnDialog.Button.Selected", "WarnDialog.Button.Highlight.Selected", false);
}

void Far2lPreviewCanvas::DrawEditorView(wxDC& dc, const wxRect& area) {
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.SetBrush(wxBrush(GetColour("Editor.Text", false)));
    dc.DrawRectangle(area);
    RegisterHit(area, "Editor.Text");

    const int barH = dc.GetCharHeight() + Dip(8);
    const wxRect statusRc(area.GetLeft() + Dip(6), area.GetTop() + Dip(6),
                          area.GetWidth() - Dip(12), barH);
    dc.SetPen(wxPen(GetColour("Editor.Status", true), 1));
    dc.SetBrush(wxBrush(GetColour("Editor.Status", false)));
    dc.DrawRectangle(statusRc);
    const int sty = statusRc.GetTop() + (statusRc.GetHeight() - dc.GetCharHeight()) / 2;
    dc.SetTextForeground(GetColour("Editor.Status", true));
    dc.DrawText(U8("far2l_theme_engine.cpp [UTF-8]"), statusRc.GetLeft() + Dip(8), sty);
    dc.DrawText(U8("Line: 42, Col: 18"), statusRc.GetLeft() + statusRc.GetWidth() / 2 - Dip(50), sty);
    RegisterHit(statusRc, "Editor.Status");
    DrawHighlightOutline(dc, statusRc, "Editor.Status");

    const wxString eClk = U8("14:28");
    const wxSize eClkSz = dc.GetTextExtent(eClk);
    const wxRect eClkRc(statusRc.GetRight() - eClkSz.GetWidth() - Dip(12), statusRc.GetTop() + 1,
                        eClkSz.GetWidth() + Dip(8), statusRc.GetHeight() - 2);
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.SetBrush(wxBrush(GetColour("Editor.Clock", false)));
    dc.DrawRectangle(eClkRc);
    dc.SetTextForeground(GetColour("Editor.Clock", true));
    dc.DrawText(eClk, eClkRc.GetLeft() + Dip(4), sty);
    RegisterHit(eClkRc, "Editor.Clock");

    // Scrollbar
    const int sbW = Dip(18);
    const wxRect sbRc(area.GetRight() - sbW - Dip(6), statusRc.GetBottom() + Dip(6),
                      sbW, area.GetBottom() - statusRc.GetBottom() - Dip(12));
    dc.SetBrush(wxBrush(GetColour("Editor.Scrollbar", false)));
    dc.SetPen(wxPen(GetColour("Editor.Scrollbar", true), 1));
    dc.DrawRectangle(sbRc);
    dc.SetTextForeground(GetColour("Editor.Scrollbar", true));
    dc.DrawText(U8("▲"), sbRc.GetLeft() + Dip(3), sbRc.GetTop() + Dip(2));
    dc.DrawText(U8("▼"), sbRc.GetLeft() + Dip(3), sbRc.GetBottom() - dc.GetCharHeight() - Dip(2));
    dc.SetBrush(wxBrush(GetColour("Editor.Scrollbar", true)));
    dc.DrawRectangle(sbRc.GetLeft() + Dip(3), sbRc.GetTop() + sbRc.GetHeight() / 4, sbRc.GetWidth() - Dip(6), Dip(38));
    RegisterHit(sbRc, "Editor.Scrollbar");

    // Code lines
    const std::array<const char*, 9> lines = {{
        "// far2l parametric theme engine (C++17)",
        "#include \"color_science.hpp\"",
        "",
        "ThemeMap GenerateFar2lTheme(const ThemeConfig& cfg) {",
        "    double dE = DeltaE2000(bgLab, fgLab);",
        "    if (dE >= cfg.minDeltaE) return fg;",
        "    return EnsureReadabilityDeltaE(bg, fg, cfg.minDeltaE);",
        "}",
        "// Click any UI region to inspect HEX / LAB / LCH / CRT"
    }};

    const int lineH = dc.GetCharHeight() + Dip(6);
    const int gutterW = Dip(52);
    int y = statusRc.GetBottom() + Dip(12);
    for (size_t i = 0; i < lines.size(); ++i) {
        const std::string ln = std::to_string(38 + i) + " │";
        const wxRect gRc(area.GetLeft() + Dip(8), y, gutterW, lineH);
        dc.SetTextForeground(GetColour("Editor.LineNumber", true));
        dc.DrawText(U8(ln), gRc.GetLeft(), y + Dip(2));
        RegisterHit(gRc, "Editor.LineNumber");

        const wxRect cRc(area.GetLeft() + Dip(8) + gutterW, y,
                         area.GetWidth() - gutterW - sbW - Dip(24), lineH);
        const bool isSelected = (i == 4);
        const std::string lineKey = isSelected ? "Editor.Text.Selected" : "Editor.Text";
        if (isSelected) {
            dc.SetPen(*wxTRANSPARENT_PEN);
            dc.SetBrush(wxBrush(GetColour(lineKey, false)));
            dc.DrawRectangle(cRc);
        }
        dc.SetTextForeground(GetColour(lineKey, true));
        dc.DrawText(U8(lines[i]), cRc.GetLeft() + Dip(4), y + Dip(2));
        if (isSelected) {
            RegisterHit(cRc, lineKey);
            DrawHighlightOutline(dc, cRc, lineKey);
        }
        y += lineH;
    }
}

void Far2lPreviewCanvas::DrawCommandLine(wxDC& dc, const wxRect& rc) {
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.SetBrush(wxBrush(GetColour("CommandLine", false)));
    dc.DrawRectangle(rc);
    dc.SetPen(wxPen(GetColour("Panel.Box", true), 1));
    dc.DrawLine(rc.GetLeft(), rc.GetTop(), rc.GetRight(), rc.GetTop());

    const int ty = rc.GetTop() + (rc.GetHeight() - dc.GetCharHeight()) / 2;
    const wxString pfx = U8("C:\\far2l\\src> ");
    const wxSize pfxSz = dc.GetTextExtent(pfx);
    wxFont boldF = dc.GetFont();
    boldF.MakeBold();
    dc.SetFont(boldF);
    dc.SetTextForeground(GetColour("CommandLine.Prefix", true));
    dc.DrawText(pfx, rc.GetLeft() + Dip(8), ty);
    wxFont normF = dc.GetFont();
    normF.SetWeight(wxFONTWEIGHT_NORMAL);
    dc.SetFont(normF);
    RegisterHit(wxRect(rc.GetLeft() + Dip(6), rc.GetTop(), pfxSz.GetWidth() + Dip(4), rc.GetHeight()), "CommandLine.Prefix");

    const wxString cmd = U8("cmake --build build --target far2l_theme_gen");
    const wxSize cmdSz = dc.GetTextExtent(cmd);
    const int cx = rc.GetLeft() + Dip(8) + pfxSz.GetWidth() + Dip(2);
    dc.SetTextForeground(GetColour("CommandLine", true));
    dc.DrawText(cmd, cx, ty);
    RegisterHit(wxRect(cx, rc.GetTop(), cmdSz.GetWidth() + Dip(8), rc.GetHeight()), "CommandLine");

    // Block cursor
    const wxRect curRc(cx + cmdSz.GetWidth() + Dip(4), ty + 1, Dip(8), dc.GetCharHeight() - 2);
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.SetBrush(wxBrush(GetColour("CommandLine", true)));
    dc.DrawRectangle(curRc);
}

void Far2lPreviewCanvas::DrawKeybar(wxDC& dc, const wxRect& rc) {
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.SetBrush(wxBrush(GetColour("Keybar.Background", false)));
    dc.DrawRectangle(rc);
    RegisterHit(rc, "Keybar.Background");

    const std::array<const char*, 10> labels = {{
        "Help", "User", "View", "Edit", "Copy", "RenMov", "Mkdir", "Delete", "Menu", "Quit"
    }};

    const int gap = Dip(2);
    const int totalW = rc.GetWidth() - gap * 11;
    const int kw = std::max(Dip(40), totalW / 10);

    for (int i = 0; i < 10; ++i) {
        const int x = rc.GetLeft() + gap + i * (kw + gap);
        const wxRect cellRc(x, rc.GetTop() + Dip(2), kw, rc.GetHeight() - Dip(4));
        dc.SetPen(*wxTRANSPARENT_PEN);
        dc.SetBrush(wxBrush(GetColour("Keybar.Text", false)));
        dc.DrawRectangle(cellRc);

        const wxString numStr = wxString::Format("%d", i + 1);
        const wxString lblStr = U8(labels[i]);
        const wxSize numSz = dc.GetTextExtent(numStr);
        const int ty = cellRc.GetTop() + (cellRc.GetHeight() - dc.GetCharHeight()) / 2;

        wxFont boldF = dc.GetFont();
        boldF.MakeBold();
        dc.SetFont(boldF);
        dc.SetTextForeground(GetColour("Keybar.Num", true));
        dc.DrawText(numStr, cellRc.GetLeft() + Dip(4), ty);
        wxFont normF = dc.GetFont();
        normF.SetWeight(wxFONTWEIGHT_NORMAL);
        dc.SetFont(normF);

        RegisterHit(wxRect(cellRc.GetLeft() + Dip(2), cellRc.GetTop(), numSz.GetWidth() + Dip(4), cellRc.GetHeight()), "Keybar.Num");

        dc.SetTextForeground(GetColour("Keybar.Text", true));
        dc.DrawText(lblStr, cellRc.GetLeft() + numSz.GetWidth() + Dip(7), ty);
        RegisterHit(wxRect(cellRc.GetLeft() + numSz.GetWidth() + Dip(6), cellRc.GetTop(),
                           cellRc.GetWidth() - numSz.GetWidth() - Dip(6), cellRc.GetHeight()), "Keybar.Text");

        DrawHighlightOutline(dc, cellRc, "Keybar.Text");
    }
}

void Far2lPreviewCanvas::OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    m_hitRegions.clear();

    const wxSize sz = GetClientSize();
    const wxColour bg = GetColour("Panel.Text", false);
    dc.SetBackground(wxBrush(bg));
    dc.Clear();

    wxFont mono(wxFontInfo(9).Family(wxFONTFAMILY_TELETYPE));
    dc.SetFont(mono);

    const int menuH = std::max(Dip(24), dc.GetCharHeight() + Dip(8));
    const int cmdH = std::max(Dip(24), dc.GetCharHeight() + Dip(8));
    const int keybarH = std::max(Dip(24), dc.GetCharHeight() + Dip(8));

    const wxRect topMenuRc(0, 0, sz.GetWidth(), menuH);
    const wxRect keybarRc(0, sz.GetHeight() - keybarH, sz.GetWidth(), keybarH);
    const wxRect cmdRc(0, keybarRc.GetTop() - cmdH, sz.GetWidth(), cmdH);
    const wxRect bodyRc(Dip(6), topMenuRc.GetBottom() + Dip(4),
                        sz.GetWidth() - Dip(12), cmdRc.GetTop() - topMenuRc.GetBottom() - Dip(8));

    DrawTopMenuBar(dc, topMenuRc);

    if (m_mode == PreviewMode::Editor) {
        DrawEditorView(dc, bodyRc);
    } else {
        DrawDualPanels(dc, bodyRc);

        // Non-overlapping placement of Menu (left) and Dialog/WarnDialog (right)
        const int menuW = std::min(Dip(215), std::max(Dip(175), sz.GetWidth() / 3));
        const int menuX = Dip(24);
        const int menuY = topMenuRc.GetBottom() + Dip(2);

        if (m_showMenu) {
            DrawMenuOverlay(dc, menuX, menuY, menuW);
        }

        if (m_showDialog) {
            if (m_mode == PreviewMode::Dialog) {
                const int dW = std::min(Dip(480), bodyRc.GetWidth() - Dip(24));
                const int dH = Dip(228);
                const wxRect dlgRc(bodyRc.GetLeft() + (bodyRc.GetWidth() - dW) / 2,
                                   bodyRc.GetTop() + std::max(Dip(16), (bodyRc.GetHeight() - dH) / 2),
                                   dW, dH);
                DrawCopyDialog(dc, dlgRc);
            } else {
                const int rightStart = m_showMenu ? (menuX + menuW + Dip(18)) : (bodyRc.GetLeft() + Dip(20));
                const int availW = std::max(Dip(280), sz.GetWidth() - rightStart - Dip(14));
                const int dW = std::min(Dip(465), availW);
                const int dH = Dip(228);
                const wxRect dlgRc(std::max(rightStart, sz.GetWidth() - dW - Dip(14)),
                                   topMenuRc.GetBottom() + Dip(10),
                                   dW, dH);
                DrawCopyDialog(dc, dlgRc);
            }
        }

        if (m_showWarnDialog) {
            if (m_mode == PreviewMode::WarnDialog) {
                const int wW = std::min(Dip(430), bodyRc.GetWidth() - Dip(24));
                const int wH = Dip(176);
                const wxRect wRc(bodyRc.GetLeft() + (bodyRc.GetWidth() - wW) / 2,
                                 bodyRc.GetTop() + std::max(Dip(24), (bodyRc.GetHeight() - wH) / 2),
                                 wW, wH);
                DrawWarnDialog(dc, wRc);
            } else {
                const int rightStart = m_showMenu ? (menuX + menuW + Dip(18)) : (bodyRc.GetLeft() + Dip(20));
                const int availW = std::max(Dip(280), sz.GetWidth() - rightStart - Dip(14));
                const int wW = std::min(Dip(430), availW);
                const int wH = Dip(176);
                const wxRect wRc(std::max(rightStart, sz.GetWidth() - wW - Dip(14)),
                                 topMenuRc.GetBottom() + Dip(18),
                                 wW, wH);
                DrawWarnDialog(dc, wRc);
            }
        }
    }

    DrawCommandLine(dc, cmdRc);
    DrawKeybar(dc, keybarRc);
}

void Far2lPreviewCanvas::OnLeftDown(wxMouseEvent& evt) {
    const std::string key = HitTest(evt.GetPosition());
    if (!key.empty()) {
        m_selectedKey = key;
        Refresh();
        wxCommandEvent selEvt(EVT_FAR2L_KEY_SELECTED, GetId());
        selEvt.SetString(U8(key));
        selEvt.SetInt(0); // single-click: select + update quick bar
        wxPostEvent(this, selEvt);
    }
    evt.Skip();
}

void Far2lPreviewCanvas::OnLeftDClick(wxMouseEvent& evt) {
    const std::string key = HitTest(evt.GetPosition());
    if (!key.empty()) {
        m_selectedKey = key;
        Refresh();
        wxCommandEvent selEvt(EVT_FAR2L_KEY_SELECTED, GetId());
        selEvt.SetString(U8(key));
        selEvt.SetInt(1); // double-click: open full InspectorDialog
        wxPostEvent(this, selEvt);
    }
    evt.Skip();
}

void Far2lPreviewCanvas::OnMouseMove(wxMouseEvent& evt) {
    const std::string key = HitTest(evt.GetPosition());
    if (key != m_hoveredKey) {
        m_hoveredKey = key;
        Refresh(false);
        wxCommandEvent hovEvt(EVT_FAR2L_KEY_HOVERED, GetId());
        hovEvt.SetString(U8(key));
        wxPostEvent(this, hovEvt);
    }
    evt.Skip();
}

void Far2lPreviewCanvas::OnMouseLeave(wxMouseEvent& evt) {
    if (!m_hoveredKey.empty()) {
        m_hoveredKey.clear();
        Refresh(false);
        wxCommandEvent hovEvt(EVT_FAR2L_KEY_HOVERED, GetId());
        hovEvt.SetString(wxEmptyString);
        wxPostEvent(this, hovEvt);
    }
    evt.Skip();
}

void Far2lPreviewCanvas::OnSize(wxSizeEvent& evt) {
    Refresh();
    evt.Skip();
}
