#pragma once
#include "Types.h"

namespace dui::Theme
{
void Apply(const ThemeConfig&);
const ThemeConfig& Get();
// Controls opacity of window and panel backgrounds without fading widget colors.
void SetSurfaceOpacity(float opacity);
float GetSurfaceOpacity();
ThemeConfig Dark();
ThemeConfig Neon();
ThemeConfig Cyberpunk();
ThemeConfig Purple();
bool SaveToFile(const char* path);
bool LoadFromFile(const char* path);
}  // namespace dui::Theme
