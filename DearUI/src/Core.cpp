#include <Core.h>
#include <Animation.h>
#include <imgui.h>

namespace dui
{
namespace
{
bool initialized = false, frameOpen = false;
ImGuiContext* owner = nullptr;
}  // namespace
bool Initialize()
{
    ImGuiContext* context = ImGui::GetCurrentContext();
    if (!context)
        return false;
    if (initialized && owner == context)
        return false;
    if (initialized)
    {
        Animation::Reset();
        frameOpen = false;
    }
    owner = context;
    initialized = true;
    return true;
}
void Shutdown()
{
    if (!initialized)
        return;
    if (frameOpen)
        EndFrame();
    Animation::Reset();
    initialized = false;
    frameOpen = false;
    owner = nullptr;
}
void BeginFrame()
{
    if (!IsInitialized() || frameOpen)
        return;
    frameOpen = true;
}
void EndFrame()
{
    if (!IsInitialized() || !frameOpen)
        return;
    Animation::Cleanup();
    frameOpen = false;
}
bool IsInitialized()
{
    return initialized && owner == ImGui::GetCurrentContext();
}
}  // namespace dui
