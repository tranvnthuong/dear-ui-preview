#include <Advanced.h>
#include <imgui.h>

namespace dui
{
bool TreeNode(const char* l)
{
    return ImGui::TreeNode(l);
}
void TreePop()
{
    ImGui::TreePop();
}
bool CollapsingHeader(const char* l)
{
    return ImGui::CollapsingHeader(l);
}
bool BeginPopup(const char* i)
{
    return ImGui::BeginPopup(i);
}
void EndPopup()
{
    ImGui::EndPopup();
}
void OpenPopup(const char* i)
{
    ImGui::OpenPopup(i);
}
bool Tooltip(const char* t)
{
    if (!ImGui::IsItemHovered())
        return false;
    ImGui::SetTooltip("%s", t ? t : "");
    return true;
}
bool BeginMenu(const char* l)
{
    return ImGui::BeginMenu(l);
}
void EndMenu()
{
    ImGui::EndMenu();
}
bool MenuItem(const char* l)
{
    return ImGui::MenuItem(l);
}
void BeginDisabled(bool d)
{
    ImGui::BeginDisabled(d);
}
void EndDisabled()
{
    ImGui::EndDisabled();
}
}  // namespace dui
