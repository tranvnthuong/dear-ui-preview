#include <DearUI.h>
namespace dui_examples
{
void AnimationShowcase()
{
    static int tab = 0, transitionIndex = 9;
    static bool toggle = false;
    static const char* transitions[] = {"None",
        "Fade",
        "Slide left",
        "Slide right",
        "Slide up",
        "Slide down",
        "Scale",
        "Fade + slide left",
        "Fade + slide right",
        "Fade + slide up",
        "Fade + slide down"};
    static const dui::Transition modes[] = {dui::Transition::None,
        dui::Transition::Fade,
        dui::Transition::SlideLeft,
        dui::Transition::SlideRight,
        dui::Transition::SlideUp,
        dui::Transition::SlideDown,
        dui::Transition::Scale,
        dui::Transition::FadeSlideLeft,
        dui::Transition::FadeSlideRight,
        dui::Transition::FadeSlideUp,
        dui::Transition::FadeSlideDown};
    dui::BeginWindow("DearUI animation showcase");
    auto config = dui::Animation::GetConfig();
    ImGui::SliderFloat("Global speed", &config.GlobalSpeed, .1f, 3);
    ImGui::Checkbox("Animations enabled", &config.Enabled);
    ImGui::Checkbox("Reduced motion", &config.ReducedMotion);
    dui::Animation::Configure(config);
    dui::Combo("Content transition", &transitionIndex, transitions, 11);
    dui::Tab("Home", &tab, 0);
    ImGui::SameLine();
    dui::Tab("Widgets", &tab, 1);
    ImGui::SameLine();
    dui::Tab("Settings", &tab, 2);
    dui::Toggle("Animated toggle", &toggle);
    dui::BeginPanel("Animated panel", ImVec2(0, 100));
    dui::BeginAnimatedContent("motion", tab, modes[transitionIndex]);
    ImGui::Text("Selected content uses an entrance transition.");
    dui::EndAnimatedContent();
    dui::EndPanel();
    if (dui::Button("Open popup"))
        dui::OpenPopup("animation-popup");
    if (dui::BeginPopup("animation-popup"))
    {
        ImGui::Text("Popup uses native ImGui behavior.");
        dui::EndPopup();
    }
    dui::Button("Hover for tooltip");
    dui::Tooltip("Tooltip preserves native hover behavior.");
    dui::EndWindow();
}
}  // namespace dui_examples
