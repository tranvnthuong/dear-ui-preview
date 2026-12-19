#pragma once
#include "Types.h"

namespace dui::Animation
{
void Configure(const AnimationConfig&);
const AnimationConfig& GetConfig();
void SetEnabled(bool);
void SetReducedMotion(bool);
void SetSpeed(float);
bool IsEnabled();
float GetDeltaTime();
void Cleanup();
void Reset();
float AnimateFloat(
    ImGuiID id, float target, float speed = -1.0f, Easing easing = Easing::EaseOutCubic);
ImVec4 AnimateColor(ImGuiID id, const ImVec4& target, float speed = -1.0f);
ImVec2 AnimateVector(ImGuiID id, const ImVec2& target, float speed = -1.0f);
void RestartFloat(ImGuiID id, float startValue);
void SnapFloat(ImGuiID id, float value);
void SnapVector(ImGuiID id, const ImVec2& value);
}  // namespace dui::Animation
