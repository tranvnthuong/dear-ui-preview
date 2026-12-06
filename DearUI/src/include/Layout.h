#pragma once
#include "Types.h"
#include "imgui_internal.h"

namespace dui
{
bool BeginWindow(const char*, bool* open = nullptr, ImGuiWindowFlags flags = 0);
void EndWindow();
bool BeginPanel(const char*, const ImVec2& size = ImVec2(0, 0));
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
bool Tab(const char*, int*, int);
bool BeginAnimatedContent(const char*, int, Transition transition = Transition::FadeSlideRight);
void EndAnimatedContent();
}  // namespace dui
