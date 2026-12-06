#pragma once
#include "Types.h"

namespace dui
{
bool IconButton(const char* icon, const char* id);
bool IconTextButton(const char* icon, const char* label);
void Icon(const char* icon, const ImVec4& color);
bool IconButton(const char* icon);
bool IconButton(const char* icon, const char* id, const ImVec2& size);
bool IconTextButton(const char* icon, const char* label, const char* id);
void Icon(const char* icon);
void SetIconColor(const ImVec4& color);
const ImVec4& GetIconColor();
void SetIconSize(float size);
float GetIconSize();

namespace Icons
{
ImFont* MergeFontAwesome6(ImFontAtlas* atlas, ImFont* mergeInto, float size);
ImFont* MergeFontAwesome6Brands(ImFontAtlas* atlas, ImFont* mergeInto, float size);
}  // namespace Icons
}  // namespace dui
