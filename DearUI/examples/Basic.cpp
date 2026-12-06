#include <DearUI.h>
namespace dui_examples
{
void Basic()
{
    static bool enabled = true;
    static float value = .5f;
    dui::BeginWindow("DearUI basic example");
    dui::Text("The host owns the ImGui context and renderer backends.");
    dui::Toggle("Enabled", &enabled);
    dui::SliderFloat("Value", &value, 0, 1);
    dui::EndWindow();
}
}  // namespace dui_examples
