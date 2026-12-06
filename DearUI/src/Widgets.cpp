#include <Widgets.h>
#include <Animation.h>
#include <Theme.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace dui
{
namespace
{
bool AnimatedButton(const char* label, bool small)
{
    if (!label)
        return false;
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImVec2 text = ImGui::CalcTextSize(label);
    ImVec2 pad = ImGui::GetStyle().FramePadding;
    if (small)
    {
        pad.x *= .5f;
        pad.y *= .5f;
    }
    const ImVec2 end(p.x + text.x + pad.x * 2, p.y + text.y + pad.y * 2);
    const bool hovered = ImGui::IsMouseHoveringRect(p, end);
    const ImGuiID id = ImGui::GetID(label);
    const ImVec4 bg =
        Animation::AnimateColor(id, hovered ? Theme::Get().Hover : Theme::Get().PanelBg);
    ImGui::PushStyleColor(ImGuiCol_Button, bg);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::Get().Hover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, Theme::Get().Active);
    const bool clicked = small ? ImGui::SmallButton(label) : ImGui::Button(label);
    ImGui::PopStyleColor(3);
    return clicked;
}

template <typename T>
bool DrawModernSlider(const char* label, T* value, T minimum, T maximum, bool integer)
{
    if (!label || !value || maximum <= minimum)
        return false;
    ImGui::PushID(label);
    const auto& theme = Theme::Get();
    const float available = std::max(1.0f, ImGui::GetContentRegionAvail().x);
    const char* labelEnd = std::strstr(label, "##");
    char valueText[48]{};
    if (integer)
        std::snprintf(valueText, sizeof(valueText), "%d", static_cast<int>(*value));
    else if (maximum - minimum <= static_cast<T>(10))
        std::snprintf(valueText, sizeof(valueText), "%.2f", static_cast<double>(*value));
    else
        std::snprintf(valueText, sizeof(valueText), "%.0f", static_cast<double>(*value));

    ImGui::BeginGroup();
    ImGui::TextUnformatted(label, labelEnd);
    const float valueWidth = ImGui::CalcTextSize(valueText).x;
    const float valueX = ImGui::GetWindowContentRegionMax().x - valueWidth;
    ImGui::SameLine();
    if (valueX > ImGui::GetCursorPosX())
        ImGui::SetCursorPosX(valueX);
    ImGui::TextColored(theme.TextDisabled, "%s", valueText);

    const float height = std::max(ImGui::GetFontSize() * .95f, ImGui::GetFrameHeight() * .52f);
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("##modern_slider", ImVec2(available, height));
    const bool hovered = ImGui::IsItemHovered();
    const bool active = ImGui::IsItemActive();
    const ImGuiID itemId = ImGui::GetItemID();
    bool changed = false;
    const float left = p.x + ImGui::GetFontSize() * .4f;
    const float right = p.x + available - ImGui::GetFontSize() * .4f;
    if (active && right > left)
    {
        const float t = std::clamp((ImGui::GetIO().MousePos.x - left) / (right - left), 0.0f, 1.0f);
        const T next = static_cast<T>(minimum + t * static_cast<float>(maximum - minimum));
        if (next != *value)
        {
            *value = next;
            changed = true;
        }
    }
    else if (ImGui::IsItemFocused())
    {
        const float step = integer ? 1.0f : (static_cast<float>(maximum - minimum) / 100.0f);
        if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow))
        {
            *value = static_cast<T>(
                std::max(static_cast<float>(minimum), static_cast<float>(*value) - step));
            changed = true;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_RightArrow))
        {
            *value = static_cast<T>(
                std::min(static_cast<float>(maximum), static_cast<float>(*value) + step));
            changed = true;
        }
    }
    const float t = std::clamp((static_cast<float>(*value) - static_cast<float>(minimum)) /
            static_cast<float>(maximum - minimum),
        0.0f,
        1.0f);
    const float cy = p.y + height * .5f;
    const float knobX = left + (right - left) * t;
    const float radius = std::max(5.5f, ImGui::GetFontSize() * .39f);
    const float track = std::max(3.0f, ImGui::GetFontSize() * .22f);
    const ImVec4 knobColor =
        Animation::AnimateColor(itemId ^ 0x18c3u, hovered ? theme.Secondary : ImVec4(1, 1, 1, 1));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddLine(
        ImVec2(left, cy), ImVec2(right, cy), ImGui::GetColorU32(theme.PanelBg), track + 2.0f);
    dl->AddLine(ImVec2(left, cy), ImVec2(knobX, cy), ImGui::GetColorU32(theme.Primary), track);
    dl->AddCircleFilled(ImVec2(knobX, cy),
        radius + (hovered ? 2.0f : 0.0f),
        ImGui::GetColorU32(
            ImVec4(theme.Primary.x, theme.Primary.y, theme.Primary.z, hovered ? .22f : .10f)));
    dl->AddCircleFilled(ImVec2(knobX, cy), radius, ImGui::GetColorU32(knobColor));
    ImGui::EndGroup();
    ImGui::PopID();
    return changed;
}
}  // namespace

bool Button(const char* label)
{
    return AnimatedButton(label, false);
}
bool SmallButton(const char* label)
{
    return AnimatedButton(label, true);
}
bool GhostButton(const char* label, const ImVec2& requestedSize)
{
    if (!label)
        return false;
    ImGui::PushID(label);
    const ImVec2 text = ImGui::CalcTextSize(label);
    const ImVec2 pad = ImGui::GetStyle().FramePadding;
    const ImVec2 size(requestedSize.x > 0 ? requestedSize.x : text.x + pad.x * 2,
        requestedSize.y > 0 ? requestedSize.y : text.y + pad.y * 2);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const bool clicked = ImGui::InvisibleButton("##ghost", size);
    const bool hovered = ImGui::IsItemHovered();
    const ImGuiID id = ImGui::GetItemID();
    ImVec4 bg = Animation::AnimateColor(id, hovered ? Theme::Get().Hover : ImVec4(0, 0, 0, 0));
    ImVec4 fg =
        Animation::AnimateColor(id ^ 0x61a7u, hovered ? Theme::Get().Secondary : Theme::Get().Text);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(p,
        ImVec2(p.x + size.x, p.y + size.y),
        ImGui::GetColorU32(bg),
        ImGui::GetStyle().FrameRounding);
    dl->AddText(ImVec2(p.x + (size.x - text.x) * .5f, p.y + (size.y - text.y) * .5f),
        ImGui::GetColorU32(fg),
        label);
    ImGui::PopID();
    return clicked;
}
bool Checkbox(const char* label, bool* value)
{
    return ImGui::Checkbox(label, value);
}
bool RadioButton(const char* label, int* value, int button)
{
    return ImGui::RadioButton(label, value, button);
}
bool Selectable(const char* label, bool* value)
{
    if (!value)
        return false;
    bool changed = ImGui::Selectable(label, *value);
    if (changed)
        *value = !*value;
    return changed;
}
bool Toggle(const char* label, bool* value, const char* description)
{
    if (!label || !value)
        return false;
    const auto& theme = Theme::Get();
    ImGui::PushID(label);
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const float height = ImGui::GetFrameHeight();
    const float trackHeight = std::max(ImGui::GetFontSize() * 1.08f, 18.0f);
    const float trackWidth = trackHeight * 1.95f;
    const float totalWidth = std::max(ImGui::GetContentRegionAvail().x, trackWidth);
    const bool changed = ImGui::InvisibleButton("##toggle", ImVec2(totalWidth, height));
    if (changed)
        *value = !*value;
    const bool hovered = ImGui::IsItemHovered();
    const ImGuiID id = ImGui::GetItemID();
    const float t =
        Animation::AnimateFloat(id, *value ? 1.0f : 0.0f, Animation::GetConfig().ToggleSpeed);
    ImVec4 bg = Animation::AnimateColor(id ^ 0x72d1u, *value ? theme.ToggleOn : theme.ToggleOff);
    if (hovered)
    {
        bg.x = std::min(1.0f, bg.x + .06f);
        bg.y = std::min(1.0f, bg.y + .06f);
        bg.z = std::min(1.0f, bg.z + .06f);
    }
    const char* labelEnd = std::strstr(label, "##");
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddText(ImVec2(pos.x, pos.y + (height - ImGui::GetTextLineHeight()) * .5f),
        ImGui::GetColorU32(theme.Text),
        label,
        labelEnd);
    const float x = pos.x + totalWidth - trackWidth;
    const float y = pos.y + (height - trackHeight) * .5f;
    dl->AddRectFilled(ImVec2(x, y),
        ImVec2(x + trackWidth, y + trackHeight),
        ImGui::GetColorU32(bg),
        trackHeight * .5f);
    const float knobRadius = trackHeight * .38f;
    const float knobX = x + knobRadius + 1.5f + t * (trackWidth - knobRadius * 2.0f - 3.0f);
    dl->AddCircleFilled(
        ImVec2(knobX, y + trackHeight * .5f), knobRadius, ImGui::GetColorU32(theme.ToggleKnob));
    if (description && hovered)
        ImGui::SetTooltip("%s", description);
    ImGui::PopID();
    return changed;
}
bool ToggleButton(const char* id, bool* value)
{
    if (!id || !value)
        return false;
    ImGui::PushID(id);
    bool hit = Toggle("##toggle", value);
    ImGui::PopID();
    return hit;
}
bool SliderFloat(const char* label, float* value, float min, float max)
{
    return DrawModernSlider(label, value, min, max, false);
}
bool SliderInt(const char* label, int* value, int min, int max)
{
    return DrawModernSlider(label, value, min, max, true);
}
bool DragFloat(const char* label, float* value, float speed, float min, float max)
{
    return ImGui::DragFloat(label, value, speed, min, max);
}
bool DragInt(const char* label, int* value, float speed, int min, int max)
{
    return ImGui::DragInt(label, value, speed, min, max);
}
bool InputText(const char* label, char* buffer, size_t size)
{
    return ImGui::InputText(label, buffer, size);
}
bool InputInt(const char* label, int* value)
{
    return ImGui::InputInt(label, value);
}
bool InputFloat(const char* label, float* value)
{
    return ImGui::InputFloat(label, value);
}
bool InputTextMultiline(const char* label, char* buffer, size_t size, const ImVec2& dimensions)
{
    return ImGui::InputTextMultiline(label, buffer, size, dimensions);
}
bool Combo(const char* label, int* current, const char* const items[], int count)
{
    return ImGui::Combo(label, current, items, count);
}
bool ListBox(const char* label, int* current, const char* const items[], int count)
{
    return ImGui::ListBox(label, current, items, count);
}
void ProgressBar(float fraction, const ImVec2& size, const char* overlay)
{
    ImGui::ProgressBar(std::clamp(fraction, 0.0f, 1.0f), size, overlay);
}
bool ColorEdit(const char* label, float color[4])
{
    return ImGui::ColorEdit4(label, color);
}
bool ColorPicker(const char* label, float color[4])
{
    return ImGui::ColorPicker4(label, color);
}
void Text(const char* text)
{
    ImGui::TextUnformatted(text ? text : "");
}
void TextColored(const ImVec4& color, const char* text)
{
    ImGui::TextColored(color, "%s", text ? text : "");
}
void Separator()
{
    ImGui::Separator();
}
void SameLine()
{
    ImGui::SameLine();
}
void Spacing()
{
    ImGui::Spacing();
}
void Dummy(const ImVec2& size)
{
    ImGui::Dummy(size);
}
void SetTooltip(const char* text)
{
    if (text)
        ImGui::SetTooltip("%s", text);
}
}  // namespace dui
