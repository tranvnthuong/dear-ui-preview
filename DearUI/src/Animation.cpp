#include <Animation.h>
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace dui::Animation
{
namespace
{
struct State
{
    float value = 0;
    ImVec4 color = ImVec4(0, 0, 0, 0);
    ImVec2 vector = ImVec2(0, 0);
    unsigned int last = 0;
    bool initialized = false;
};
AnimationConfig config;
std::unordered_map<ImGuiID, State> states;
float Ease(float x, Easing e)
{
    x = std::clamp(x, 0.0f, 1.0f);
    switch (e)
    {
        case Easing::Linear:
            return x;
        case Easing::EaseIn:
            return x * x;
        case Easing::EaseOut:
            return 1 - (1 - x) * (1 - x);
        case Easing::EaseInOut:
            return x * x * (3 - 2 * x);
        case Easing::EaseOutCubic:
            return 1 - std::pow(1 - x, 3);
        case Easing::EaseInOutCubic:
            return x < .5f ? 4 * x * x * x : 1 - std::pow(-2 * x + 2, 3) / 2;
        case Easing::EaseOutBack:
        {
            const float c = 1.70158f;
            return 1 + (c + 1) * std::pow(x - 1, 3) + c * std::pow(x - 1, 2);
        }
    }
    return x;
}
float Step(float cur, float goal, float speed)
{
    const float dt = GetDeltaTime();
    const float alpha = 1 - std::exp(-std::max(0.01f, speed) * dt);
    const float out = cur + (goal - cur) * alpha;
    return std::abs(goal - out) < 0.001f ? goal : out;
}
State& Get(ImGuiID id)
{
    auto& s = states[id];
    s.last = ImGui::GetFrameCount();
    if (states.size() > 2048)
        Cleanup();
    return s;
}
}  // namespace
void Configure(const AnimationConfig& c)
{
    config = c;
    auto safe = [](float v, float fallback)
    { return std::isfinite(v) ? std::clamp(v, 0.01f, 20.0f) : fallback; };
    config.GlobalSpeed = safe(c.GlobalSpeed, 1.0f);
    config.HoverSpeed = safe(c.HoverSpeed, 12.0f);
    config.ToggleSpeed = safe(c.ToggleSpeed, 12.0f);
    config.TabSpeed = safe(c.TabSpeed, 10.0f);
    config.WindowSpeed = safe(c.WindowSpeed, 10.0f);
    config.PopupSpeed = safe(c.PopupSpeed, 12.0f);
    config.DefaultDuration = safe(c.DefaultDuration, .25f);
}
const AnimationConfig& GetConfig()
{
    return config;
}
void SetEnabled(bool v)
{
    config.Enabled = v;
}
void SetReducedMotion(bool v)
{
    config.ReducedMotion = v;
}
void SetSpeed(float v)
{
    config.GlobalSpeed = std::isfinite(v) ? std::clamp(v, 0.01f, 20.0f) : 1.f;
}
bool IsEnabled()
{
    return config.Enabled && !config.ReducedMotion;
}
float GetDeltaTime()
{
    return ImGui::GetCurrentContext() ? std::clamp(ImGui::GetIO().DeltaTime, 0.0f, 0.1f) : 0.0f;
}
void Cleanup()
{
    const unsigned int frame = ImGui::GetFrameCount();
    for (auto it = states.begin(); it != states.end();)
        if (frame - it->second.last > 600)
            it = states.erase(it);
        else
            ++it;
}
void Reset()
{
    states.clear();
}
float AnimateFloat(ImGuiID id, float target, float speed, Easing easing)
{
    auto& s = Get(id);
    if (!s.initialized)
    {
        s.value = target;
        s.initialized = true;
    }
    if (!IsEnabled())
    {
        s.value = target;
        return target;
    }
    float alpha = 1 -
        std::exp(-std::max(0.01f, speed < 0 ? config.HoverSpeed : speed) * config.GlobalSpeed *
            GetDeltaTime());
    s.value += (target - s.value) * Ease(alpha, easing);
    if (std::abs(s.value - target) < .001f)
        s.value = target;
    return s.value;
}
ImVec4 AnimateColor(ImGuiID id, const ImVec4& t, float speed)
{
    auto& s = Get(id);
    if (!s.initialized)
    {
        s.color = t;
        s.initialized = true;
    }
    if (!IsEnabled())
    {
        s.color = t;
        return t;
    }
    const float a = 1 -
        std::exp(-std::max(.01f, speed < 0 ? config.HoverSpeed : speed) * config.GlobalSpeed *
            GetDeltaTime());
    s.color.x += (t.x - s.color.x) * a;
    s.color.y += (t.y - s.color.y) * a;
    s.color.z += (t.z - s.color.z) * a;
    s.color.w += (t.w - s.color.w) * a;
    return s.color;
}
ImVec2 AnimateVector(ImGuiID id, const ImVec2& t, float speed)
{
    auto& s = Get(id);
    if (!s.initialized)
    {
        s.vector = t;
        s.initialized = true;
    }
    if (!IsEnabled())
    {
        s.vector = t;
        return t;
    }
    const float a = 1 -
        std::exp(-std::max(.01f, speed < 0 ? config.HoverSpeed : speed) * config.GlobalSpeed *
            GetDeltaTime());
    s.vector.x += (t.x - s.vector.x) * a;
    s.vector.y += (t.y - s.vector.y) * a;
    return s.vector;
}
void RestartFloat(ImGuiID id, float value)
{
    auto& s = Get(id);
    s.value = value;
    s.initialized = true;
}
void SnapFloat(ImGuiID id, float value)
{
    auto& s = Get(id);
    s.value = value;
    s.initialized = true;
}
void SnapVector(ImGuiID id, const ImVec2& value)
{
    auto& s = Get(id);
    s.vector = value;
    s.initialized = true;
}
}  // namespace dui::Animation
