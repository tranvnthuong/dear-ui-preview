#pragma once
#include "Types.h"
#include "imgui_internal.h"

namespace dui
{
namespace detail
{
void ClaimPanelDragForActiveWidget();
}
bool BeginWindow(const char*, bool* open = nullptr, ImGuiWindowFlags flags = 0);
void EndWindow();
bool BeginPanel(const char*, const ImVec2& size = ImVec2(0, 0), bool showTitle = true);
void EndPanel();
bool BeginChild(const char*,
    const ImVec2& size = ImVec2(0, 0),
    ImGuiChildFlags childFlags = 0,
    ImGuiWindowFlags windowFlags = 0);
void EndChild();
void BeginGroup();
void EndGroup();
void BeginContent();
void EndContent();
void BeginHeader(const char*);
void EndHeader();
void BeginFooter();
void EndFooter();
bool BeginTabBar(const char*);
void EndTabBar();
bool BeginTabItem(const char*);
void EndTabItem();
void BeginSegmentedTabs(const char* id);
void EndSegmentedTabs();
// Draws a theme-aware tab. Wrap a row in BeginSegmentedTabs()/EndSegmentedTabs() for a shared track.
bool Tab(const char*, int*, int, const char* icon = nullptr);
enum class SidebarItemStyle
{
    Square,
    Rectangle
};
bool BeginSidebar(const char* id,
    SidebarItemStyle itemStyle = SidebarItemStyle::Rectangle,
    const ImVec2& size = ImVec2(0, 0));
bool SidebarItem(const char* label,
    const char* icon,
    int* active,
    int index);
void EndSidebar();
bool BeginAnimatedContent(const char*, int, Transition transition = Transition::FadeSlideRight);
void EndAnimatedContent();
}  // namespace dui
