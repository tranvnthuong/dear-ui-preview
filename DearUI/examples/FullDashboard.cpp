#include <DearUI.h>
namespace dui_examples
{
void WidgetShowcase();
}
namespace dui_examples
{
void FullDashboard()
{
    static int tab = 0;
    static bool active = true;
    static float progress = .65f;
    dui::BeginWindow("DearUI dashboard");
    dui::BeginHeader("DearUI Control Center");
    dui::Text("Live framework component preview");
    dui::EndHeader();
    dui::BeginTabBar("dashboard-tabs");
    dui::Tab("Home", &tab, 0);
    ImGui::SameLine();
    dui::Tab("Widgets", &tab, 1);
    ImGui::SameLine();
    dui::Tab("Settings", &tab, 2);
    ImGui::SameLine();
    dui::Tab("About", &tab, 3);
    dui::EndTabBar();
    dui::BeginAnimatedContent("dashboard-content", tab);
    if (tab == 0)
    {
        dui::BeginPanel("Service", ImVec2(300, 220));
        dui::Toggle("Running", &active);
        dui::ProgressBar(progress, ImVec2(-1, 0), "65%");
        dui::EndPanel();
    }
    else if (tab == 1)
    {
        dui_examples::WidgetShowcase();
    }
    else if (tab == 2)
    {
        if (dui::Button("Apply Neon"))
            dui::Theme::Apply(dui::Theme::Neon());
    }
    else
    {
        dui::Text("DearUI framework dashboard example");
    }
    dui::EndAnimatedContent();
    dui::EndWindow();
}
}  // namespace dui_examples
