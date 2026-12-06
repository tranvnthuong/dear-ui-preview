#include <Theme.h>
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <cmath>
#include <string>

namespace dui::Theme
{
namespace
{
ThemeConfig current = Neon();
float surfaceOpacity = 0.82f;
ImVec4 C(int r, int g, int b, int a = 255)
{
    return ImVec4(r / 255.f, g / 255.f, b / 255.f, a / 255.f);
}
bool Valid(const ThemeConfig& c)
{
    const ImVec4* colors[] = {&c.WindowBg,
        &c.PanelBg,
        &c.ChildBg,
        &c.Primary,
        &c.Secondary,
        &c.Text,
        &c.TextDisabled,
        &c.Border,
        &c.Hover,
        &c.Active,
        &c.ToggleOn,
        &c.ToggleOff,
        &c.ToggleKnob};
    for (const auto* p : colors)
    {
        const ImVec4& v = *p;
        if (!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z) ||
            !std::isfinite(v.w) || v.x < 0 || v.x > 1 || v.y < 0 || v.y > 1 || v.z < 0 || v.z > 1 ||
            v.w < 0 || v.w > 1)
            return false;
    }
    const float values[] = {c.WindowRounding,
        c.PanelRounding,
        c.WidgetRounding,
        c.WindowPadding,
        c.PanelPadding,
        c.ItemSpacing,
        c.FramePadding,
        c.BorderSize};
    for (float v : values)
        if (!std::isfinite(v) || v < 0 || v > 256)
            return false;
    return true;
}
}  // namespace
ThemeConfig Dark()
{
    ThemeConfig c{};
    c.WindowBg = C(24, 25, 31);
    c.PanelBg = C(32, 34, 42);
    c.ChildBg = C(29, 31, 38);
    c.Primary = C(95, 120, 255);
    c.Secondary = C(0, 200, 230);
    c.Text = C(240, 240, 246);
    c.TextDisabled = C(130, 134, 145);
    c.Border = C(76, 82, 105);
    c.Hover = C(60, 66, 91);
    c.Active = C(70, 75, 110);
    c.ToggleOn = C(140, 50, 255);
    c.ToggleOff = C(70, 73, 85);
    c.ToggleKnob = C(245, 245, 255);
    return c;
}
ThemeConfig Neon()
{
    auto c = Dark();
    c.WindowBg = C(10, 12, 25);
    c.PanelBg = C(18, 21, 42);
    c.ChildBg = C(15, 18, 36);
    c.Primary = C(140, 50, 255);
    c.Secondary = C(0, 200, 255);
    c.Text = C(240, 240, 255);
    c.Border = C(83, 66, 124);
    c.Hover = C(48, 39, 75);
    c.Active = C(70, 43, 110);
    return c;
}
ThemeConfig Cyberpunk()
{
    auto c = Neon();
    c.Primary = C(255, 45, 110);
    c.Secondary = C(0, 245, 220);
    c.Border = C(117, 57, 83);
    c.Hover = C(82, 34, 57);
    c.Active = C(117, 37, 70);
    c.ToggleOn = c.Primary;
    return c;
}
ThemeConfig Purple()
{
    auto c = Neon();
    c.Primary = C(160, 100, 255);
    c.Secondary = C(190, 130, 255);
    c.Border = C(94, 72, 139);
    c.Hover = C(63, 45, 91);
    c.Active = C(89, 58, 134);
    c.ToggleOn = c.Primary;
    return c;
}
void Apply(const ThemeConfig& in)
{
    if (!Valid(in))
        return;
    current = in;
    if (!ImGui::GetCurrentContext())
        return;
    ImVec4 windowBg = in.WindowBg, panelBg = in.PanelBg, childBg = in.ChildBg;
    windowBg.w *= surfaceOpacity;
    panelBg.w *= surfaceOpacity;
    childBg.w *= surfaceOpacity;
    ImVec4 widgetPanel = in.PanelBg;
    widgetPanel.w = 1.0f;
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = in.WindowRounding;
    s.ChildRounding = in.PanelRounding;
    s.FrameRounding = in.WidgetRounding;
    s.PopupRounding = in.WidgetRounding;
    s.WindowPadding = ImVec2(in.WindowPadding, in.WindowPadding);
    s.FramePadding = ImVec2(in.FramePadding, in.FramePadding * .65f);
    s.ItemSpacing = ImVec2(in.ItemSpacing, in.ItemSpacing);
    s.WindowBorderSize = in.BorderSize;
    s.ChildBorderSize = in.BorderSize;
    s.FrameBorderSize = in.BorderSize;
    s.GrabRounding = in.WidgetRounding;
    s.ScrollbarRounding = in.WidgetRounding;
    s.GrabMinSize = 14;
    auto& c = s.Colors;
    c[ImGuiCol_WindowBg] = windowBg;
    c[ImGuiCol_ChildBg] = childBg;
    c[ImGuiCol_PopupBg] = panelBg;
    c[ImGuiCol_Border] = in.Border;
    c[ImGuiCol_BorderShadow] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_Text] = in.Text;
    c[ImGuiCol_TextDisabled] = in.TextDisabled;
    c[ImGuiCol_Button] = widgetPanel;
    c[ImGuiCol_ButtonHovered] = in.Hover;
    c[ImGuiCol_ButtonActive] = in.Active;
    c[ImGuiCol_FrameBg] = widgetPanel;
    c[ImGuiCol_FrameBgHovered] = in.Hover;
    c[ImGuiCol_FrameBgActive] = in.Active;
    c[ImGuiCol_Header] = widgetPanel;
    c[ImGuiCol_HeaderHovered] = in.Hover;
    c[ImGuiCol_HeaderActive] = ImVec4(in.Primary.x, in.Primary.y, in.Primary.z, .82f);
    c[ImGuiCol_CheckMark] = in.Primary;
    c[ImGuiCol_SliderGrab] = in.Primary;
    c[ImGuiCol_SliderGrabActive] = in.Secondary;
    c[ImGuiCol_PlotHistogram] = in.Primary;
    c[ImGuiCol_PlotHistogramHovered] = in.Secondary;
    c[ImGuiCol_Separator] = in.Border;
    c[ImGuiCol_SeparatorHovered] = in.Primary;
    c[ImGuiCol_SeparatorActive] = in.Secondary;
    c[ImGuiCol_NavHighlight] = in.Secondary;
    c[ImGuiCol_Tab] = widgetPanel;
    c[ImGuiCol_TabHovered] = in.Hover;
    c[ImGuiCol_TabSelected] = in.Active;
    c[ImGuiCol_ScrollbarBg] = ImVec4(in.WindowBg.x, in.WindowBg.y, in.WindowBg.z, .25f);
    c[ImGuiCol_ScrollbarGrab] = in.Border;
    c[ImGuiCol_ScrollbarGrabHovered] = in.Hover;
    c[ImGuiCol_ScrollbarGrabActive] = in.Primary;
}
const ThemeConfig& Get()
{
    return current;
}
void SetSurfaceOpacity(float opacity)
{
    if (!std::isfinite(opacity))
        return;
    surfaceOpacity = std::clamp(opacity, 0.0f, 1.0f);
    Apply(current);
}
float GetSurfaceOpacity()
{
    return surfaceOpacity;
}
bool SaveToFile(const char* path)
{
    if (!path)
        return false;
    std::ofstream f(path);
    if (!f)
        return false;
    f << "DearUITheme 1\n" << std::setprecision(9);
    const ImVec4* colors[] = {&current.WindowBg,
        &current.PanelBg,
        &current.ChildBg,
        &current.Primary,
        &current.Secondary,
        &current.Text,
        &current.TextDisabled,
        &current.Border,
        &current.Hover,
        &current.Active,
        &current.ToggleOn,
        &current.ToggleOff,
        &current.ToggleKnob};
    for (const auto* c : colors) f << c->x << ' ' << c->y << ' ' << c->z << ' ' << c->w << '\n';
    f << current.WindowRounding << ' ' << current.PanelRounding << ' ' << current.WidgetRounding
      << ' ' << current.WindowPadding << ' ' << current.PanelPadding << ' ' << current.ItemSpacing
      << ' ' << current.FramePadding << ' ' << current.BorderSize << '\n';
    return bool(f);
}
bool LoadFromFile(const char* path)
{
    if (!path)
        return false;
    std::ifstream f(path);
    if (!f)
        return false;
    std::string magic;
    int version = 0;
    if (!(f >> magic >> version) || magic != "DearUITheme" || version != 1)
        return false;
    ThemeConfig c{};
    ImVec4* colors[] = {&c.WindowBg,
        &c.PanelBg,
        &c.ChildBg,
        &c.Primary,
        &c.Secondary,
        &c.Text,
        &c.TextDisabled,
        &c.Border,
        &c.Hover,
        &c.Active,
        &c.ToggleOn,
        &c.ToggleOff,
        &c.ToggleKnob};
    for (auto* v : colors)
        if (!(f >> v->x >> v->y >> v->z >> v->w))
            return false;
    if (!(f >> c.WindowRounding >> c.PanelRounding >> c.WidgetRounding >> c.WindowPadding >>
            c.PanelPadding >> c.ItemSpacing >> c.FramePadding >> c.BorderSize) ||
        !Valid(c))
        return false;
    Apply(c);
    return true;
}
}  // namespace dui::Theme
