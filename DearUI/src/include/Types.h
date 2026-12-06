#pragma once
#include <imgui.h>

namespace dui
{
enum class Easing
{
    Linear,
    EaseIn,
    EaseOut,
    EaseInOut,
    EaseOutCubic,
    EaseInOutCubic,
    EaseOutBack
};
enum class Transition
{
    None,
    Fade,
    SlideLeft,
    SlideRight,
    SlideUp,
    SlideDown,
    Scale,
    FadeSlideLeft,
    FadeSlideRight,
    FadeSlideUp,
    FadeSlideDown
};
struct AnimationConfig
{
    bool Enabled = true, ReducedMotion = false;
    float GlobalSpeed = 1.0f, HoverSpeed = 12.0f, ToggleSpeed = 12.0f, TabSpeed = 10.0f;
    float WindowSpeed = 10.0f, PopupSpeed = 12.0f, DefaultDuration = 0.25f;
};
struct ThemeConfig
{
    ImVec4 WindowBg, PanelBg, ChildBg, Primary, Secondary, Text, TextDisabled, Border, Hover,
        Active;
    ImVec4 ToggleOn, ToggleOff, ToggleKnob;
    float WindowRounding = 18, PanelRounding = 14, WidgetRounding = 10;
    float WindowPadding = 16, PanelPadding = 12, ItemSpacing = 8, FramePadding = 8, BorderSize = 1;
};
}  // namespace dui
