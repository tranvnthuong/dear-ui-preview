#include <Layout.h>
#include <Animation.h>
#include <Theme.h>
#include <vector>
#include <algorithm>
#include <unordered_map>
#include <string>

namespace dui
{
namespace
{
struct TabState
{
    bool open = false;
};
struct ContentState
{
    int tab = -1;
    int lastFrame = 0;
};
struct TabLayoutState
{
    ImGuiID window = 0;
    int frame = -1;
    float right = 0;
    float y = 0;
};
struct SegmentedTabItem
{
    std::string label;
    ImVec2 min, max;
    int index = 0;
    int activeIndex = -1;
};
struct TabDragState
{
    ImGuiID window = 0;
    bool dragging = false;
    int preview = -1;
};
std::unordered_map<ImGuiID, TabDragState> tabDragStates;
std::vector<TabState> tabItems;
std::vector<ImGuiID> contentIds;
std::vector<bool> contentScales;
std::unordered_map<ImGuiID, ContentState> contentStates;
TabLayoutState lastTab;
std::vector<SegmentedTabItem> segmentedTabs;
ImGuiID segmentedTabId = 0;
bool segmentedTabsOpen = false;
}  // namespace
bool BeginWindow(const char* t, bool* o, ImGuiWindowFlags f)
{
    ImVec4 bg = Theme::Get().WindowBg;
    bg.w *= Theme::GetSurfaceOpacity();
    ImGui::PushStyleColor(ImGuiCol_WindowBg, bg);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, Theme::Get().WindowRounding);
    return ImGui::Begin(t, o, f);
}
void EndWindow()
{
    ImGui::End();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
}
bool BeginPanel(const char* t, const ImVec2& s)
{
    ImVec4 bg = Theme::Get().PanelBg;
    bg.w *= Theme::GetSurfaceOpacity();
    ImGui::PushStyleColor(ImGuiCol_ChildBg, bg);
    ImGui::PushStyleColor(ImGuiCol_Border, Theme::Get().Border);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, Theme::Get().PanelRounding);
    ImGui::PushStyleVar(
        ImGuiStyleVar_WindowPadding, ImVec2(Theme::Get().PanelPadding, Theme::Get().PanelPadding));
    bool visible = ImGui::BeginChild(t,
        s,
        ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
        ImGuiWindowFlags_NoScrollbar);
    if (visible && t && *t)
    {
        ImVec2 p = ImGui::GetWindowPos();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(ImVec2(p.x + 1, p.y + 12),
            ImVec2(p.x + 4, p.y + 42),
            ImGui::GetColorU32(Theme::Get().Primary),
            2);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2);
        ImGui::TextColored(Theme::Get().Text, "%s", t);
        ImGui::Separator();
    }
    return visible;
}
void EndPanel()
{
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
}
bool BeginChild(const char* id, const ImVec2& s, ImGuiChildFlags cf, ImGuiWindowFlags wf)
{
    return ImGui::BeginChild(id, s, cf, wf);
}
void EndChild()
{
    ImGui::EndChild();
}
void BeginGroup()
{
    ImGui::BeginGroup();
}
void EndGroup()
{
    ImGui::EndGroup();
}
void BeginContent()
{
    ImGui::BeginGroup();
}
void EndContent()
{
    ImGui::EndGroup();
}
void BeginHeader(const char* t)
{
    ImGui::BeginGroup();
    if (t)
        ImGui::TextColored(Theme::Get().Primary, "%s", t);
    ImGui::Separator();
}
void EndHeader()
{
    ImGui::EndGroup();
}
void BeginFooter()
{
    ImGui::Separator();
    ImGui::BeginGroup();
}
void EndFooter()
{
    ImGui::EndGroup();
}
bool BeginTabBar(const char* id)
{
    return ImGui::BeginTabBar(id);
}
void EndTabBar()
{
    ImGui::EndTabBar();
}
void BeginSegmentedTabs(const char* id)
{
    segmentedTabs.clear();
    segmentedTabId = ImGui::GetID(id ? id : "##segmented-tabs");
    segmentedTabsOpen = true;
}
void EndSegmentedTabs()
{
    if (segmentedTabs.empty())
    {
        segmentedTabId = 0;
        segmentedTabsOpen = false;
        return;
    }
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const auto& theme = Theme::Get();
    const float rounding = ImGui::GetStyle().FrameRounding;
    const float inset = std::max(2.0f, ImGui::GetStyle().FramePadding.y * 0.4f);
    const ImVec2 min(segmentedTabs.front().min.x - inset, segmentedTabs.front().min.y - inset);
    const ImVec2 max(segmentedTabs.back().max.x + inset, segmentedTabs.back().max.y + inset);
    drawList->AddRectFilled(min, max, ImGui::GetColorU32(theme.ChildBg), rounding);
    auto selected = std::find_if(segmentedTabs.begin(),
        segmentedTabs.end(),
        [](const auto& item) { return item.activeIndex == item.index; });
    if (selected != segmentedTabs.end())
    {
        const float expand = 1.5f;
        const ImVec2 targetSize(selected->max.x - selected->min.x + expand * 2,
            selected->max.y - selected->min.y + expand * 2);
        const ImVec2 targetPos(selected->min.x - expand, selected->min.y - expand);
        const ImVec2 at =
            Animation::AnimateVector(segmentedTabId, targetPos, Animation::GetConfig().TabSpeed);
        const ImVec2 size = Animation::AnimateVector(
            segmentedTabId ^ 0xa517u, targetSize, Animation::GetConfig().TabSpeed);
        ImVec4 active = theme.Primary;
        active.w *= 0.22f;
        drawList->AddRectFilled(
            at, ImVec2(at.x + size.x, at.y + size.y), ImGui::GetColorU32(active), rounding);
        ImVec4 border = theme.Primary;
        border.w *= 0.42f;
        drawList->AddRect(at,
            ImVec2(at.x + size.x, at.y + size.y),
            ImGui::GetColorU32(border),
            rounding,
            0,
            1.0f);
    }
    for (const auto& item : segmentedTabs)
    {
        const bool active = item.activeIndex == item.index;
        const ImVec4 target = active ? theme.Text : theme.TextDisabled;
        const ImVec4 color = Animation::AnimateColor(ImGui::GetID(item.label.c_str()), target);
        const ImVec2 textSize = ImGui::CalcTextSize(item.label.c_str());
        const float x = ImGui::GetStyle().FramePadding.x;
        drawList->AddText(
            ImVec2(item.min.x + x, item.min.y + ((item.max.y - item.min.y) - textSize.y) * 0.5f),
            ImGui::GetColorU32(color),
            item.label.c_str());
    }
    segmentedTabs.clear();
    segmentedTabId = 0;
    segmentedTabsOpen = false;
}
bool BeginTabItem(const char* l)
{
    bool b = ImGui::BeginTabItem(l);
    tabItems.push_back({b});
    return b;
}
void EndTabItem()
{
    if (tabItems.empty())
        return;
    bool b = tabItems.back().open;
    tabItems.pop_back();
    if (b)
        ImGui::EndTabItem();
}
bool Tab(const char* label, int* active, int index)
{
    if (!active || !label)
        return false;
    const ImGuiID windowId = ImGui::GetID("##DearUI_TabWindow");
    ImVec2 start = ImGui::GetCursorScreenPos();
    if (lastTab.frame == ImGui::GetFrameCount() && lastTab.window == windowId &&
        ImAbs(start.y - lastTab.y) < 1.0f)
    {
        start.x = lastTab.right;
        ImGui::SetCursorScreenPos(start);
    }
    const ImGuiID indicatorId = ImGui::GetID(active);
    const ImVec2 textSize = ImGui::CalcTextSize(label);
    const ImVec2 padding = ImGui::GetStyle().FramePadding;
    const float height = ImGui::GetFrameHeight() + padding.y * 0.5f;
    const ImVec2 size(textSize.x + padding.x * 2.5f, height);
    ImGui::PushID(label);
    ImGui::InvisibleButton("##tab", size);
    const ImVec2 itemMin = ImGui::GetItemRectMin();
    const ImVec2 itemMax = ImGui::GetItemRectMax();
    const bool hovered = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
    ImGui::PopID();
    lastTab = {windowId, ImGui::GetFrameCount(), itemMax.x, itemMin.y};
    auto& drag = tabDragStates[windowId];
    const bool mouseDown = ImGui::IsMouseDown(ImGuiMouseButton_Left);
    const bool mouseClicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);
    const bool mouseReleased = ImGui::IsMouseReleased(ImGuiMouseButton_Left);
    if (hovered && mouseClicked)
    {
        drag.dragging = true;
        drag.preview = index;
    }
    if (drag.dragging && mouseDown && hovered)
    {
        drag.preview = index;
    }
    if (drag.dragging && mouseReleased)
    {
        if (hovered)
            drag.preview = index;
        if (drag.preview >= 0)
            *active = drag.preview;
        drag.dragging = false;
        drag.preview = -1;
    }
    const int displayActive = drag.dragging && drag.preview >= 0 ? drag.preview : *active;
    const bool clicked = *active == index && mouseReleased;
    const bool selected = displayActive == index;
    if (segmentedTabsOpen)
    {
        segmentedTabs.push_back({label, itemMin, itemMax, index, displayActive});
        return clicked;
    }
    const auto& theme = Theme::Get();
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const float rounding = ImGui::GetStyle().FrameRounding;
    const ImVec4 trackColor = theme.ChildBg;
    const ImVec4 target = selected ? theme.Text : theme.TextDisabled;
    const ImVec4 color = Animation::AnimateColor(ImGui::GetID(label), target);
    drawList->AddRectFilled(itemMin, itemMax, ImGui::GetColorU32(trackColor), rounding);
    if (selected)
    {
        const ImVec2 targetMin(itemMin.x, itemMin.y);
        const ImVec2 at =
            Animation::AnimateVector(indicatorId, targetMin, Animation::GetConfig().TabSpeed);
        const ImVec2 animatedSize =
            Animation::AnimateVector(indicatorId ^ 0xa517u, size, Animation::GetConfig().TabSpeed);
        ImVec4 activeColor = theme.Primary;
        activeColor.w *= 0.22f;
        drawList->AddRectFilled(at,
            ImVec2(at.x + animatedSize.x, at.y + animatedSize.y),
            ImGui::GetColorU32(activeColor),
            rounding);
        ImVec4 borderColor = theme.Primary;
        borderColor.w *= 0.42f;
        drawList->AddRect(at,
            ImVec2(at.x + animatedSize.x, at.y + animatedSize.y),
            ImGui::GetColorU32(borderColor),
            rounding,
            0,
            1.0f);
    }
    drawList->AddText(ImVec2(itemMin.x + padding.x, itemMin.y + (height - textSize.y) * .5f),
        ImGui::GetColorU32(color),
        label);
    return clicked;
}
bool BeginAnimatedContent(const char* id, int active, Transition transition)
{
    ImGui::PushID(id ? id : "content");
    ImGuiID key = ImGui::GetID("transition");
    ImGui::PopID();
    if (contentStates.size() > 128)
    {
        int frame = ImGui::GetFrameCount();
        for (auto it = contentStates.begin(); it != contentStates.end();)
            if (frame - it->second.lastFrame > 600)
                it = contentStates.erase(it);
            else
                ++it;
    }
    auto& state = contentStates[key];
    state.lastFrame = ImGui::GetFrameCount();
    if (state.tab != active)
    {
        state.tab = active;
        Animation::RestartFloat(key, 0.f);
    }
    float progress = transition == Transition::None
        ? 1.f
        : Animation::AnimateFloat(
              key, 1.f, 1.f / std::max(.01f, Animation::GetConfig().DefaultDuration));
    float alpha = (transition == Transition::Fade || transition == Transition::Scale ||
                      transition >= Transition::FadeSlideLeft)
        ? progress
        : 1.f;
    ImVec2 origin = ImGui::GetCursorPos();
    float offset = 0;
    if (transition == Transition::SlideRight || transition == Transition::FadeSlideRight)
        offset = (1 - progress) * 24;
    else if (transition == Transition::SlideLeft || transition == Transition::FadeSlideLeft)
        offset = -(1 - progress) * 24;
    else if (transition == Transition::SlideDown || transition == Transition::FadeSlideDown)
        ImGui::SetCursorPosY(origin.y + (1 - progress) * 16);
    else if (transition == Transition::SlideUp || transition == Transition::FadeSlideUp)
        ImGui::SetCursorPosY(origin.y - (1 - progress) * 16);
    ImGui::SetCursorPosX(origin.x + offset);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * alpha);
    bool scaling = transition == Transition::Scale;
    if (scaling)
        ImGui::PushFont(nullptr, ImGui::GetFontSize() * (.8f + .2f * progress));
    contentScales.push_back(scaling);
    ImGui::PushID(active);
    contentIds.push_back(key);
    return true;
}
void EndAnimatedContent()
{
    if (contentIds.empty())
        return;
    contentIds.pop_back();
    ImGui::PopID();
    if (!contentScales.empty())
    {
        if (contentScales.back())
            ImGui::PopFont();
        contentScales.pop_back();
    }
    ImGui::PopStyleVar();
}
}  // namespace dui
