#include <DearUI.h>
namespace dui_examples
{
void WidgetShowcase()
{
    static bool check = true, toggle = false, selected = false;
    static int radio = 0, choice = 0;
    static float amount = 35;
    static char text[128] = "Type here";
    static const char* options[] = {"First", "Second", "Third"};
    dui::BeginWindow("DearUI widget showcase");
    dui::Button("Button");
    dui::Checkbox("Checkbox", &check);
    dui::RadioButton("Radio A", &radio, 0);
    dui::RadioButton("Radio B", &radio, 1);
    dui::Toggle("Animated toggle", &toggle, "Uses the shared animation engine");
    dui::Selectable("Selectable row", &selected);
    dui::SliderFloat("Amount", &amount, 0, 100);
    dui::Combo("Options", &choice, options, 3);
    dui::InputText("Text", text, sizeof(text));
    dui::EndWindow();
}
}  // namespace dui_examples
