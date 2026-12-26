// main.cpp - wxApp entry point for far2l Theme Generator
#include "main_frame.hpp"

#include <wx/wx.h>

class Far2lThemeApp : public wxApp {
public:
    bool OnInit() override {
        if (!wxApp::OnInit()) return false;
        SetAppName("far2l Theme Generator");
        SetVendorName("far2l");
        wxInitAllImageHandlers();

        auto* frame = new MainFrame();
        frame->Show(true);
        return true;
    }
};

wxIMPLEMENT_APP(Far2lThemeApp);
