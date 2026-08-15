// Theme.cpp - dark modern theme
#include "imgui.h"
#include "App.h"

void ApplyTheme() {
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = 6.0f;
    s.ChildRounding = 6.0f;
    s.FrameRounding = 5.0f;
    s.PopupRounding = 6.0f;
    s.GrabRounding = 4.0f;
    s.ScrollbarRounding = 8.0f;
    s.TabRounding = 5.0f;
    s.WindowPadding = ImVec2(10, 10);
    s.FramePadding = ImVec2(8, 4);
    s.ItemSpacing = ImVec2(8, 6);
    s.ScrollbarSize = 12.0f;
    s.GrabMinSize = 8.0f;
    s.WindowBorderSize = 1.0f;
    s.ChildBorderSize = 1.0f;
    s.FrameBorderSize = 0.0f;
    s.AntiAliasedLines = true;
    s.AntiAliasedFill = true;
    s.CurveTessellationTol = 0.35f;

    ImVec4* c = s.Colors;
    auto rgba = [](int r, int g, int b, int a) {
        return ImVec4(r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f);
    };

    const ImVec4 bg0 = rgba(10, 12, 16, 255);      // app background
    const ImVec4 bg1 = rgba(18, 21, 28, 255);      // panels
    const ImVec4 bg2 = rgba(26, 30, 39, 255);      // widgets
    const ImVec4 bg3 = rgba(35, 41, 53, 255);      // hovered widgets
    const ImVec4 border = rgba(48, 55, 70, 190);
    const ImVec4 accent = rgba(59, 130, 246, 255); // blue
    const ImVec4 accentHi = rgba(96, 165, 250, 255);
    const ImVec4 text = rgba(226, 232, 240, 255);
    const ImVec4 textDim = rgba(148, 163, 184, 255);

    c[ImGuiCol_Text] = text;
    c[ImGuiCol_TextDisabled] = textDim;
    c[ImGuiCol_WindowBg] = bg0;
    c[ImGuiCol_ChildBg] = bg1;
    c[ImGuiCol_PopupBg] = rgba(20, 24, 32, 247);
    c[ImGuiCol_Border] = border;
    c[ImGuiCol_BorderShadow] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_FrameBg] = bg2;
    c[ImGuiCol_FrameBgHovered] = bg3;
    c[ImGuiCol_FrameBgActive] = bg3;
    c[ImGuiCol_TitleBg] = bg1;
    c[ImGuiCol_TitleBgActive] = bg1;
    c[ImGuiCol_TitleBgCollapsed] = bg1;
    c[ImGuiCol_MenuBarBg] = bg1;
    c[ImGuiCol_ScrollbarBg] = ImVec4(bg1.x, bg1.y, bg1.z, 150.0f / 255.0f);
    c[ImGuiCol_ScrollbarGrab] = bg3;
    c[ImGuiCol_ScrollbarGrabHovered] = rgba(50, 58, 74, 255);
    c[ImGuiCol_ScrollbarGrabActive] = accent;
    c[ImGuiCol_CheckMark] = accentHi;
    c[ImGuiCol_SliderGrab] = accent;
    c[ImGuiCol_SliderGrabActive] = accentHi;
    c[ImGuiCol_Button] = bg2;
    c[ImGuiCol_ButtonHovered] = bg3;
    c[ImGuiCol_ButtonActive] = accent;
    c[ImGuiCol_Header] = bg2;
    c[ImGuiCol_HeaderHovered] = bg3;
    c[ImGuiCol_HeaderActive] = accent;
    c[ImGuiCol_Separator] = border;
    c[ImGuiCol_SeparatorHovered] = accent;
    c[ImGuiCol_SeparatorActive] = accentHi;
    c[ImGuiCol_ResizeGrip] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ResizeGripHovered] = accent;
    c[ImGuiCol_ResizeGripActive] = accentHi;
    c[ImGuiCol_Tab] = bg1;
    c[ImGuiCol_TabHovered] = bg3;
    c[ImGuiCol_TabActive] = bg2;
    c[ImGuiCol_TabUnfocused] = bg1;
    c[ImGuiCol_TabUnfocusedActive] = bg2;
    c[ImGuiCol_PlotLines] = accentHi;
    c[ImGuiCol_PlotLinesHovered] = accentHi;
    c[ImGuiCol_PlotHistogram] = accent;
    c[ImGuiCol_PlotHistogramHovered] = accentHi;
    c[ImGuiCol_TableHeaderBg] = bg2;
    c[ImGuiCol_TableBorderStrong] = border;
    c[ImGuiCol_TableBorderLight] = ImVec4(border.x, border.y, border.z, 120.0f / 255.0f);
    c[ImGuiCol_TableRowBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_TableRowBgAlt] = ImVec4(1, 1, 1, 4.0f / 255.0f);
    c[ImGuiCol_TextSelectedBg] = rgba(59, 130, 246, 90);
    c[ImGuiCol_DragDropTarget] = accentHi;
    c[ImGuiCol_NavCursor] = accentHi;
    c[ImGuiCol_ModalWindowDimBg] = ImVec4(0, 0, 0, 160.0f / 255.0f);
}
