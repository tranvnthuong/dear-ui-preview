#include <Icons.h>
#include <Theme.h>
#include <Animation.h>
#include <IconsFontAwesome6.h>
#include <IconsFontAwesome6Brands.h>
#include "embedded/fa_solid.h"
#include "embedded/fa_brands.h"
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <string>

namespace dui
{
namespace
{
float iconSize = 18.f;
ImVec4 iconColor = ImVec4(1, 1, 1, 1);
}  // namespace
void SetIconSize(float s)
{
    iconSize = std::max(6.f, std::min(s, 128.f));
}
float GetIconSize()
{
    return iconSize;
}
void SetIconColor(const ImVec4& c)
{
    iconColor = c;
}
const ImVec4& GetIconColor()
{
    return iconColor;
}
void Icon(const char* icon, const ImVec4& color)
{
    if (!icon)
        return;
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImFont* font = ImGui::GetFont();
    ImVec2 size = font->CalcTextSizeA(iconSize, FLT_MAX, 0, icon);
    ImGui::GetWindowDrawList()->AddText(font, iconSize, p, ImGui::GetColorU32(color), icon);
    ImGui::Dummy(size);
}
void Icon(const char* icon)
{
    Icon(icon, iconColor);
}
bool IconButton(const char* icon, const char* id, const ImVec2& requestedSize)
{
    if (!icon)
        return false;
    ImGui::PushID(id ? id : icon);
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImVec2 box(requestedSize.x > 0 ? requestedSize.x : iconSize + 14,
        requestedSize.y > 0 ? requestedSize.y : iconSize + 10);
    bool hit = ImGui::InvisibleButton("##icon", box);
    bool hover = ImGui::IsItemHovered();
    ImGuiID anim = ImGui::GetItemID();
    ImVec4 color = Animation::AnimateColor(anim, hover ? Theme::Get().Secondary : iconColor);
    if (hover)
    {
        ImGui::GetWindowDrawList()->AddRect(p,
            ImVec2(p.x + box.x, p.y + box.y),
            ImGui::GetColorU32(Theme::Get().Border),
            ImGui::GetStyle().FrameRounding);
    }
    ImVec2 text = ImGui::GetFont()->CalcTextSizeA(iconSize, FLT_MAX, 0, icon);
    ImVec2 at(p.x + (box.x - text.x) * .5f, p.y + (box.y - text.y) * .5f);
    ImGui::GetWindowDrawList()->AddText(
        ImGui::GetFont(), iconSize, at, ImGui::GetColorU32(color), icon);
    ImGui::PopID();
    return hit;
}
bool IconButton(const char* icon, const char* id)
{
    return IconButton(icon, id, ImVec2(0, 0));
}
bool IconButton(const char* icon)
{
    return IconButton(icon, icon, ImVec2(0, 0));
}
bool IconTextButton(const char* icon, const char* label, const char* id)
{
    ImGui::PushID(id ? id : label);
    std::string buttonLabel;
    if (icon)
        buttonLabel = std::string(icon) + "  ";
    buttonLabel += label ? label : "";
    bool hit = ImGui::Button(buttonLabel.c_str());
    ImGui::PopID();
    return hit;
}
bool IconTextButton(const char* icon, const char* label)
{
    return IconTextButton(icon, label, label);
}
namespace Icons
{
ImFont* MergeFontAwesome6(ImFontAtlas* atlas, ImFont* mergeInto, float size)
{
    if (!atlas || !std::isfinite(size) || size <= 0)
        return nullptr;
    static const ImWchar ranges[] = {ICON_MIN_FA, ICON_MAX_FA, 0};
    ImFontConfig config;
    config.MergeMode = mergeInto != nullptr;
    config.FontDataOwnedByAtlas = false;
    config.PixelSnapH = true;
    return atlas->AddFontFromMemoryTTF(
        fa_solid_ttf, static_cast<int>(fa_solid_ttf_len), size, &config, ranges);
}
ImFont* MergeFontAwesome6Brands(ImFontAtlas* atlas, ImFont* mergeInto, float size)
{
    if (!atlas || !std::isfinite(size) || size <= 0)
        return nullptr;
    static const ImWchar ranges[] = {ICON_MIN_FAB, ICON_MAX_FAB, 0};
    ImFontConfig config;
    config.MergeMode = mergeInto != nullptr;
    config.FontDataOwnedByAtlas = false;
    config.PixelSnapH = true;
    return atlas->AddFontFromMemoryTTF(
        fa_brands_ttf, static_cast<int>(fa_brands_ttf_len), size, &config, ranges);
}
}  // namespace Icons
}  // namespace dui
