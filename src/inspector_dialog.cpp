// inspector_dialog.cpp - Detailed Color Pair Inspector Modal
#include "inspector_dialog.hpp"

#include <cmath>
#include <wx/clipbrd.h>
#include <wx/statline.h>

namespace {

inline wxString U8(const char* s) {
    return wxString::FromUTF8(s);
}

inline wxString U8(const std::string& s) {
    return wxString::FromUTF8(s.c_str());
}

wxPanel* BuildColorCard(wxWindow* parent, const wxString& title, const far2l_color::Rgb& rgb,
                        const std::string& crtPrefix, const std::string& crtName) {
    auto* card = new wxPanel(parent);
    auto* outer = new wxBoxSizer(wxVERTICAL);

    auto* boxSizer = new wxStaticBoxSizer(wxVERTICAL, card, title);
    auto* host = boxSizer->GetStaticBox();

    // Color swatch bar
    auto* swatch = new wxPanel(host, wxID_ANY, wxDefaultPosition, wxSize(-1, 28), wxBORDER_SIMPLE);
    swatch->SetBackgroundColour(wxColour(rgb.r, rgb.g, rgb.b));
    boxSizer->Add(swatch, 0, wxEXPAND | wxALL, 6);

    const auto lab = far2l_color::RgbToLab(rgb);
    const auto lch = far2l_color::LabToLch(lab);
    const auto hsl = far2l_color::RgbToHsl(rgb);

    auto* grid = new wxFlexGridSizer(2, 4, 12);
    grid->AddGrowableCol(1, 1);

    wxFont mono(wxFontInfo(9).Family(wxFONTFAMILY_TELETYPE));
    auto addRow = [&](const wxString& k, const wxString& v, bool accent = false) {
        grid->Add(new wxStaticText(host, wxID_ANY, k), 0, wxALIGN_CENTER_VERTICAL);
        auto* val = new wxStaticText(host, wxID_ANY, v);
        val->SetFont(mono);
        if (accent) {
            val->SetForegroundColour(wxColour(180, 100, 0));
        }
        grid->Add(val, 1, wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
    };

    addRow("HEX:", U8(rgb.ToHex()));
    addRow("RGB:", wxString::Format("%d, %d, %d", rgb.r, rgb.g, rgb.b));
    addRow("CIELAB:", wxString::Format("L:%.0f  a:%.0f  b:%.0f", lab.l, lab.a, lab.b));
    addRow("CIELCH:", wxString::Format("L:%.0f  C:%.0f  H:%.0f°", lch.l, lch.c, lch.h));
    addRow("HSL:", wxString::Format("%.0f°  %.0f%%  %.0f%%", hsl.h, hsl.s, hsl.l));
    addRow("CRT Fallback:", U8(crtPrefix + crtName), true);

    boxSizer->Add(grid, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);
    outer->Add(boxSizer, 1, wxEXPAND);
    card->SetSizer(outer);
    return card;
}

} // namespace

InspectorDialog::InspectorDialog(
    wxWindow* parent,
    const std::string& key,
    const far2l_theme::ColorPair& pair
) : wxDialog(parent, wxID_ANY, U8("Color Pair Inspector — " + key),
             wxDefaultPosition, wxSize(560, 460),
             wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER),
    m_key(key),
    m_formattedLine(far2l_theme::FormatColorLine(key, pair)) {

    auto* root = new wxBoxSizer(wxVERTICAL);

    // Header description
    wxFont titleFont = GetFont();
    titleFont.MakeBold().MakeLarger();
    auto* hdr = new wxStaticText(this, wxID_ANY, U8(key + (pair.category.empty() ? "" : "  [" + pair.category + "]")));
    hdr->SetFont(titleFont);
    root->Add(hdr, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 14);

    if (!pair.description.empty()) {
        auto* desc = new wxStaticText(this, wxID_ANY, U8(pair.description));
        root->Add(desc, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 4);
    }

    // Live sample swatch panel
    auto* sample = new wxPanel(this, wxID_ANY, wxDefaultPosition, wxSize(-1, 74), wxBORDER_SIMPLE);
    sample->SetBackgroundColour(wxColour(pair.bg.r, pair.bg.g, pair.bg.b));
    auto* sampleSizer = new wxBoxSizer(wxVERTICAL);
    sampleSizer->AddStretchSpacer(1);

    wxFont monoBold(wxFontInfo(11).Family(wxFONTFAMILY_TELETYPE).Bold());
    wxFont monoNorm(wxFontInfo(9).Family(wxFONTFAMILY_TELETYPE));
    auto* s1 = new wxStaticText(sample, wxID_ANY, U8("The quick brown fox jumps over the lazy dog"));
    s1->SetFont(monoBold);
    s1->SetForegroundColour(wxColour(pair.fg.r, pair.fg.g, pair.fg.b));
    auto* s2 = new wxStaticText(sample, wxID_ANY, U8("far2l • 0123456789  Copy  Cancel  ► ◄ ▼ ▲ √"));
    s2->SetFont(monoNorm);
    s2->SetForegroundColour(wxColour(pair.fg.r, pair.fg.g, pair.fg.b));

    sampleSizer->Add(s1, 0, wxALIGN_CENTER | wxALL, 2);
    sampleSizer->Add(s2, 0, wxALIGN_CENTER | wxALL, 2);
    sampleSizer->AddStretchSpacer(1);
    sample->SetSizer(sampleSizer);
    root->Add(sample, 0, wxEXPAND | wxALL, 12);

    // Side-by-side Background & Foreground cards
    auto* cardsRow = new wxBoxSizer(wxHORIZONTAL);
    cardsRow->Add(BuildColorCard(this, "Background", pair.bg, "B_", pair.backCrt), 1, wxEXPAND | wxRIGHT, 6);
    cardsRow->Add(BuildColorCard(this, "Foreground", pair.fg, "F_", pair.foreCrt), 1, wxEXPAND | wxLEFT, 6);
    root->Add(cardsRow, 0, wxEXPAND | wxLEFT | wxRIGHT, 12);

    // Readability metrics strip
    auto* metricBox = new wxStaticBoxSizer(wxHORIZONTAL, this, "Perceptual Readability");
    auto* mHost = metricBox->GetStaticBox();
    wxString grade = (pair.deltaE >= 45.0) ? "Excellent (AAA)"
                   : (pair.deltaE >= 30.0) ? "Readable (AA)"
                                           : "Low Contrast";
    auto* mLabel = new wxStaticText(
        mHost, wxID_ANY,
        wxString::Format(U8("CIEDE2000 (ΔE₀₀): %.2f   •   WCAG 2.1: %.1f:1   •   %s"),
                         pair.deltaE, pair.wcagContrast, grade)
    );
    wxFont metricFont = GetFont();
    metricFont.MakeBold();
    mLabel->SetFont(metricFont);
    if (pair.deltaE >= 45.0) mLabel->SetForegroundColour(wxColour(16, 130, 80));
    else if (pair.deltaE >= 30.0) mLabel->SetForegroundColour(wxColour(20, 110, 180));
    else mLabel->SetForegroundColour(wxColour(190, 50, 50));

    metricBox->Add(mLabel, 1, wxALIGN_CENTER_VERTICAL | wxALL, 8);
    root->Add(metricBox, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 12);

    // Exact .farcolors syntax output
    root->Add(new wxStaticText(this, wxID_ANY, "far2l Theme Syntax Line:"), 0, wxLEFT | wxRIGHT | wxTOP, 12);
    auto* lineCtrl = new wxTextCtrl(this, wxID_ANY, U8(m_formattedLine),
                                    wxDefaultPosition, wxDefaultSize, wxTE_READONLY);
    lineCtrl->SetFont(wxFontInfo(9).Family(wxFONTFAMILY_TELETYPE));
    root->Add(lineCtrl, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 4);

    // Bottom buttons
    auto* btnRow = new wxBoxSizer(wxHORIZONTAL);
    auto* copyBtn = new wxButton(this, wxID_COPY, "Copy Line");
    m_copyFeedback = new wxStaticText(this, wxID_ANY, "");
    btnRow->Add(copyBtn, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
    btnRow->Add(m_copyFeedback, 0, wxALIGN_CENTER_VERTICAL);
    btnRow->AddStretchSpacer(1);
    btnRow->Add(new wxButton(this, wxID_CLOSE, "Close"), 0);

    root->Add(new wxStaticLine(this), 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 12);
    root->Add(btnRow, 0, wxEXPAND | wxALL, 12);

    copyBtn->Bind(wxEVT_BUTTON, &InspectorDialog::OnCopyLine, this);
    Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { EndModal(wxID_CLOSE); }, wxID_CLOSE);

    SetSizerAndFit(root);
    SetMinSize(wxSize(540, 460));
    CentreOnParent();
}

void InspectorDialog::OnCopyLine(wxCommandEvent&) {
    if (wxTheClipboard->Open()) {
        wxTheClipboard->SetData(new wxTextDataObject(U8(m_formattedLine)));
        wxTheClipboard->Close();
        m_copyFeedback->SetLabel("Copied to clipboard!");
    }
}
