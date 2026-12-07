#pragma once
#include "Types.h"
#include <cstddef>

namespace dui
{
bool Button(const char*);
bool SmallButton(const char*);
bool GhostButton(const char*, const ImVec2& size = ImVec2(0, 0));
bool Checkbox(const char*, bool*);
bool RadioButton(const char*, int*, int);
bool Selectable(const char*, bool*);
bool Toggle(const char*, bool*, const char* description = nullptr);
bool ToggleButton(const char*, bool*);
bool SliderFloat(const char*, float*, float, float);
bool SliderFloat(const char*, float*, float, float, const char* format);
bool SliderInt(const char*, int*, int, int);
bool SliderInt(const char*, int*, int, int, const char* format);
bool DragFloat(const char*, float*, float, float, float);
bool DragInt(const char*, int*, float, int, int);
bool InputText(const char*, char*, size_t);
bool InputInt(const char*, int*);
bool InputFloat(const char*, float*);
bool InputTextMultiline(const char*, char*, size_t, const ImVec2& size = ImVec2(0, 0));
bool Combo(const char*, int*, const char* const[], int);
bool ListBox(const char*, int*, const char* const[], int);
void ProgressBar(float, const ImVec2& size = ImVec2(-1, 0), const char* overlay = nullptr);
bool ColorEdit(const char*, float[4]);
bool ColorPicker(const char*, float[4]);
void Text(const char*);
void TextColored(const ImVec4&, const char*);
void Separator();
void SameLine();
void Spacing();
void Dummy(const ImVec2&);
void SetTooltip(const char*);
}  // namespace dui
