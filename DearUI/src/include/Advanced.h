#pragma once

namespace dui
{
bool TreeNode(const char*);
void TreePop();
bool CollapsingHeader(const char*);
bool BeginPopup(const char*);
void EndPopup();
void OpenPopup(const char*);
bool Tooltip(const char*);
bool BeginMenu(const char*);
void EndMenu();
bool MenuItem(const char*);
void BeginDisabled(bool disabled = true);
void EndDisabled();
}  // namespace dui
