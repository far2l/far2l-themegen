// inspector_dialog.hpp - Detailed Color Pair Inspector Modal (wxWidgets)
#pragma once

#include "far2l_theme_engine.hpp"

#include <string>
#include <wx/wx.h>

class InspectorDialog : public wxDialog {
public:
    InspectorDialog(
        wxWindow* parent,
        const std::string& key,
        const far2l_theme::ColorPair& pair
    );

private:
    std::string m_key;
    std::string m_formattedLine;
    wxStaticText* m_copyFeedback = nullptr;

    void OnCopyLine(wxCommandEvent& evt);
};
