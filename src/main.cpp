#include <DearUI.h>
#include <IconsFontAwesome6.h>
#include <IconsFontAwesome6Brands.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <d3d11.h>
#include <wincodec.h>
#include <Windows.h>
#include <Windowsx.h>
#include <algorithm>
#include <string>
#include <vector>

static ID3D11Device* g_device = nullptr;
static ID3D11DeviceContext* g_context = nullptr;
static IDXGISwapChain* g_swapChain = nullptr;
static ID3D11RenderTargetView* g_target = nullptr;
static ID3D11ShaderResourceView* g_backgroundView = nullptr;
static UINT g_backgroundWidth = 0, g_backgroundHeight = 0;
static HWND g_previewHwnd = nullptr;
static RECT g_expandedRect{};
static bool g_dashboardVisible = true;
static float g_windowOpacity = .72f;
static bool g_isFullscreen = false;
static RECT g_windowedRect{};
static DWORD g_windowedStyle = 0;
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

static void CreateTarget()
{
    ID3D11Texture2D* back = nullptr;
    if (SUCCEEDED(g_swapChain->GetBuffer(0, IID_PPV_ARGS(&back))))
    {
        g_device->CreateRenderTargetView(back, nullptr, &g_target);
        back->Release();
    }
}
static void CleanupTarget()
{
    if (g_target)
    {
        g_target->Release();
        g_target = nullptr;
    }
}
static bool LoadBackgroundTexture()
{
    if (!g_device)
        return false;
    wchar_t path[MAX_PATH]{};
    DWORD len = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (!len || len >= MAX_PATH)
        return false;
    wchar_t* slash = wcsrchr(path, L'\\');
    if (!slash)
        return false;
    slash[1] = 0;
    wcscat_s(path, L"background.jpg");
    IWICImagingFactory* factory = nullptr;
    IWICBitmapDecoder* decoder = nullptr;
    IWICBitmapFrameDecode* frame = nullptr;
    IWICFormatConverter* converter = nullptr;
    bool loaded = false;
    if (SUCCEEDED(CoCreateInstance(
            CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) &&
        SUCCEEDED(factory->CreateDecoderFromFilename(
            path, nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder)) &&
        SUCCEEDED(decoder->GetFrame(0, &frame)) &&
        SUCCEEDED(factory->CreateFormatConverter(&converter)) &&
        SUCCEEDED(converter->Initialize(frame,
            GUID_WICPixelFormat32bppRGBA,
            WICBitmapDitherTypeNone,
            nullptr,
            0,
            WICBitmapPaletteTypeCustom)))
    {
        UINT width = 0, height = 0;
        if (SUCCEEDED(converter->GetSize(&width, &height)) && width && height && width < 16384 &&
            height < 16384)
        {
            std::vector<BYTE> pixels(static_cast<size_t>(width) * height * 4);
            if (SUCCEEDED(converter->CopyPixels(
                    nullptr, width * 4, static_cast<UINT>(pixels.size()), pixels.data())))
            {
                D3D11_TEXTURE2D_DESC desc{};
                desc.Width = width;
                desc.Height = height;
                desc.MipLevels = 1;
                desc.ArraySize = 1;
                desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
                desc.SampleDesc.Count = 1;
                desc.Usage = D3D11_USAGE_DEFAULT;
                desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
                D3D11_SUBRESOURCE_DATA initial{pixels.data(), width * 4, 0};
                ID3D11Texture2D* texture = nullptr;
                if (SUCCEEDED(g_device->CreateTexture2D(&desc, &initial, &texture)))
                {
                    loaded = SUCCEEDED(
                        g_device->CreateShaderResourceView(texture, nullptr, &g_backgroundView));
                    if (loaded)
                    {
                        g_backgroundWidth = width;
                        g_backgroundHeight = height;
                    }
                    texture->Release();
                }
            }
        }
    }
    if (converter)
        converter->Release();
    if (frame)
        frame->Release();
    if (decoder)
        decoder->Release();
    if (factory)
        factory->Release();
    return loaded;
}

static void ReleaseBackgroundTexture()
{
    if (g_backgroundView)
    {
        g_backgroundView->Release();
        g_backgroundView = nullptr;
    }
}

static bool CreateDevice(HWND hwnd)
{
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    D3D_FEATURE_LEVEL level;
    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0};
    if (FAILED(D3D11CreateDeviceAndSwapChain(nullptr,
            D3D_DRIVER_TYPE_HARDWARE,
            nullptr,
            0,
            levels,
            2,
            D3D11_SDK_VERSION,
            &sd,
            &g_swapChain,
            &g_device,
            &level,
            &g_context)))
        return false;
    CreateTarget();
    return true;
}

static void DestroyDevice()
{
    CleanupTarget();
    if (g_swapChain)
        g_swapChain->Release();
    if (g_context)
        g_context->Release();
    if (g_device)
        g_device->Release();
}

static LRESULT WINAPI WndProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (ImGui_ImplWin32_WndProcHandler(h, m, w, l))
        return 1;
    switch (m)
    {
        case WM_SIZE:
            if (g_device && w != SIZE_MINIMIZED)
            {
                CleanupTarget();
                g_swapChain->ResizeBuffers(
                    0, (UINT)LOWORD(l), (UINT)HIWORD(l), DXGI_FORMAT_UNKNOWN, 0);
                CreateTarget();
            }
            return 0;
        case WM_SYSCOMMAND:
            if ((w & 0xfff0) == SC_KEYMENU)
                return 0;
            break;
        case WM_NCHITTEST:
        {
            POINT p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};

            RECT rc;
            GetWindowRect(h, &rc);

            const int border = 8;

            bool left = p.x < rc.left + border;
            bool right = p.x >= rc.right - border;
            bool top = p.y < rc.top + border;
            bool bottom = p.y >= rc.bottom - border;

            if (top && left)
                return HTTOPLEFT;
            if (top && right)
                return HTTOPRIGHT;
            if (bottom && left)
                return HTBOTTOMLEFT;
            if (bottom && right)
                return HTBOTTOMRIGHT;
            if (left)
                return HTLEFT;
            if (right)
                return HTRIGHT;
            if (top)
                return HTTOP;
            if (bottom)
                return HTBOTTOM;

            if (p.y < rc.top + border + 30)
                return HTCAPTION;

            return HTCLIENT;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(h, m, w, l);
}

namespace
{
void ToggleFullscreen();

const ImVec4 Navy(0.025f, 0.035f, 0.085f, 1), Card(0.035f, 0.045f, 0.10f, 1),
    Subtle(0.10f, 0.11f, 0.20f, 1), Muted(0.62f, 0.65f, 0.80f, 1);
void TextDim(const char* text)
{
    ImGui::TextColored(Muted, "%s", text);
}

void GradientRule(ImDrawList* dl, ImVec2 a, ImVec2 b, float thickness = 2)
{
    const auto& theme = dui::Theme::Get();
    ImU32 primary = ImGui::GetColorU32(theme.Primary),
          secondary = ImGui::GetColorU32(theme.Secondary);
    dl->AddRectFilledMultiColor(a, b, primary, secondary, secondary, primary);
    if (thickness < 2)
        dl->AddRectFilled(a, b, ImGui::GetColorU32(theme.Border));
}

void DrawOuterFrame()
{
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetWindowPos(), s = ImGui::GetWindowSize();
    const auto& theme = dui::Theme::Get();
    ImVec2 a(p.x + 8, p.y + 8), b(p.x + s.x - 8, p.y + s.y - 8);
    ImVec4 border = theme.Border;
    border.w = .55f;
    dl->AddRect(a, b, ImGui::GetColorU32(border), theme.WindowRounding);
    float mid = (a.x + b.x) * .5f;
    dl->AddLine(ImVec2(a.x + 18, a.y), ImVec2(mid, a.y), ImGui::GetColorU32(theme.Primary), 2);
    dl->AddLine(ImVec2(mid, a.y), ImVec2(b.x - 18, a.y), ImGui::GetColorU32(theme.Secondary), 2);
    dl->AddLine(
        ImVec2(a.x, b.y - 90), ImVec2(a.x, b.y - 18), ImGui::GetColorU32(theme.Secondary), 2);
    dl->AddLine(ImVec2(a.x + 18, b.y), ImVec2(mid, b.y), ImGui::GetColorU32(theme.Secondary), 2);
    dl->AddLine(ImVec2(mid, b.y), ImVec2(b.x - 18, b.y), ImGui::GetColorU32(theme.Primary), 2);
    dl->AddLine(ImVec2(b.x, b.y - 90), ImVec2(b.x, b.y - 18), ImGui::GetColorU32(theme.Primary), 2);
}

bool HeaderAction(const char* label, const char* glyph, int* active, int index, bool compact)
{
    std::string tab = compact ? glyph : (std::string(glyph) + "  " + label);
    return dui::Tab(tab.c_str(), active, index);
}

void Header(int* active, bool* closeRequested)
{
    const float width = ImGui::GetContentRegionAvail().x, font = ImGui::GetFontSize();
    const bool compact = width < font * 58.0f, micro = width < font * 37.0f;
    const float brandWidth = font * (micro ? 6.0f : (compact ? 13.0f : 17.2f));
    ImGui::BeginGroup();
    ImGui::BeginChild("brand", ImVec2(brandWidth, 72), ImGuiChildFlags_None);
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddTriangleFilled(ImVec2(p.x + 28, p.y + 5),
        ImVec2(p.x + 5, p.y + 52),
        ImVec2(p.x + 51, p.y + 52),
        ImGui::GetColorU32(dui::Theme::Get().Primary));
    dl->AddTriangleFilled(ImVec2(p.x + 28, p.y + 17),
        ImVec2(p.x + 18, p.y + 43),
        ImVec2(p.x + 38, p.y + 43),
        ImGui::GetColorU32(dui::Theme::Get().WindowBg));
    if (!micro)
    {
        ImGui::SetCursorPos(ImVec2(68, 6));
        ImGui::PushFont(nullptr, 24);
        ImGui::TextColored(dui::Theme::Get().Primary, "Dear ImGUI");
        ImGui::PopFont();
        ImGui::SetCursorPos(ImVec2(69, 40));
        TextDim("Custom UI Preview");
    }
    ImGui::EndChild();
    ImGui::SameLine(0, 20);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(14.0f, 7.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 12.0f);
    const float tabOffsetY = 12.0f;
    dui::BeginSegmentedTabs("main-navigation");
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + tabOffsetY);
    HeaderAction("Home", ICON_FA_HOUSE, active, 0, compact);
    ImGui::SameLine();
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + tabOffsetY);
    HeaderAction("Widgets", ICON_FA_CUBES_STACKED, active, 1, compact);
    ImGui::SameLine();
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + tabOffsetY);
    HeaderAction("Dashboard", ICON_FA_CHART_PIE, active, 2, compact);
    ImGui::SameLine();
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + tabOffsetY);
    HeaderAction("Settings", ICON_FA_GEAR, active, 3, compact);
    ImGui::SameLine();
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + tabOffsetY);
    HeaderAction("About", ICON_FA_CIRCLE_INFO, active, 4, compact);
    dui::EndSegmentedTabs();
    ImGui::PopStyleVar(2);
    ImGui::SameLine((std::max)(ImGui::GetCursorPosX() + ImGui::GetStyle().ItemSpacing.x,
        ImGui::GetWindowContentRegionMax().x - 150));
    if (dui::GhostButton(ICON_FA_WINDOW_MINIMIZE, ImVec2(42, 42)))
    {
        ShowWindow(g_previewHwnd, SW_MINIMIZE);
    }
    ImGui::SameLine(0, 6);
    if (dui::GhostButton(g_isFullscreen ? ICON_FA_COMPRESS : ICON_FA_EXPAND, ImVec2(42, 42)))
    {
        ToggleFullscreen();
    }
    ImGui::SameLine(0, 6);
    if (dui::GhostButton(ICON_FA_XMARK, ImVec2(42, 42)))
    {
        *closeRequested = true;
    }
    ImGui::EndGroup();
    ImGui::Spacing();
    ImVec2 a = ImGui::GetCursorScreenPos();
    GradientRule(
        ImGui::GetWindowDrawList(), a, ImVec2(a.x + ImGui::GetContentRegionAvail().x, a.y + 2));
    ImGui::Dummy(ImVec2(1, 10));
}

void DrawHostBackground(const ImVec2& size)
{
    if (!g_backgroundView || !g_backgroundWidth || !g_backgroundHeight)
        return;
    const float viewAspect = size.x / (std::max)(1.0f, size.y),
                imageAspect =
                    static_cast<float>(g_backgroundWidth) / static_cast<float>(g_backgroundHeight);
    ImVec2 uv0(0, 0), uv1(1, 1);
    if (imageAspect > viewAspect)
    {
        float visible = viewAspect / imageAspect;
        uv0.x = (1 - visible) * .5f;
        uv1.x = 1 - uv0.x;
    }
    else
    {
        float visible = imageAspect / viewAspect;
        uv0.y = (1 - visible) * .5f;
        uv1.y = 1 - uv0.y;
    }
    ImGui::GetBackgroundDrawList()->AddImage(
        ImTextureRef(static_cast<ImTextureID>(reinterpret_cast<intptr_t>(g_backgroundView))),
        ImVec2(0, 0),
        size,
        uv0,
        uv1,
        IM_COL32(255, 255, 255, 255));
}
void ToggleFullscreen()
{
    if (!g_previewHwnd)
        return;

    if (!g_isFullscreen)
    {
        GetWindowRect(g_previewHwnd, &g_windowedRect);

        g_windowedStyle = GetWindowLongW(g_previewHwnd, GWL_STYLE);

        MONITORINFO mi{};
        mi.cbSize = sizeof(mi);

        GetMonitorInfoW(MonitorFromWindow(g_previewHwnd, MONITOR_DEFAULTTONEAREST), &mi);

        SetWindowLongW(g_previewHwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);

        SetWindowPos(g_previewHwnd,
            HWND_TOP,
            mi.rcMonitor.left,
            mi.rcMonitor.top,
            mi.rcMonitor.right - mi.rcMonitor.left,
            mi.rcMonitor.bottom - mi.rcMonitor.top,
            SWP_FRAMECHANGED);

        g_isFullscreen = true;
    }
    else
    {
        SetWindowLongW(g_previewHwnd, GWL_STYLE, g_windowedStyle);

        SetWindowPos(g_previewHwnd,
            nullptr,
            g_windowedRect.left,
            g_windowedRect.top,
            g_windowedRect.right - g_windowedRect.left,
            g_windowedRect.bottom - g_windowedRect.top,
            SWP_NOZORDER | SWP_FRAMECHANGED);

        g_isFullscreen = false;
    }
}
void Landscape(float height)
{
    ImVec2 p = ImGui::GetCursorScreenPos(), s(ImGui::GetContentRegionAvail().x, height);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 q(p.x + s.x, p.y + s.y);
    dl->AddRectFilledMultiColor(p,
        q,
        IM_COL32(21, 20, 72, 255),
        IM_COL32(34, 38, 115, 255),
        IM_COL32(8, 17, 65, 255),
        IM_COL32(15, 11, 57, 255));
    dl->AddCircleFilled(
        ImVec2(p.x + s.x * .75f, p.y + s.y * .34f), s.y * .18f, IM_COL32(155, 170, 255, 255));
    dl->AddCircleFilled(
        ImVec2(p.x + s.x * .75f - 5, p.y + s.y * .32f), s.y * .16f, IM_COL32(71, 80, 165, 255));
    ImVec2 m1(p.x + s.x * .36f, p.y + s.y * .30f), m2(p.x + s.x * .62f, p.y + s.y * .85f);
    dl->AddTriangleFilled(
        ImVec2(p.x + s.x * .02f, p.y + s.y * .82f), m1, m2, IM_COL32(43, 43, 125, 255));
    dl->AddTriangleFilled(
        m1, ImVec2(p.x + s.x * .46f, p.y + s.y * .48f), m2, IM_COL32(103, 65, 213, 255));
    dl->AddTriangleFilled(ImVec2(p.x + s.x * .36f, p.y + s.y * .82f),
        ImVec2(p.x + s.x * .72f, p.y + s.y * .43f),
        ImVec2(p.x + s.x * .98f, p.y + s.y * .83f),
        IM_COL32(35, 39, 119, 255));
    dl->AddTriangleFilled(ImVec2(p.x, p.y + s.y * .9f),
        ImVec2(p.x + s.x * .5f, p.y + s.y * .68f),
        ImVec2(p.x + s.x, p.y + s.y * .9f),
        IM_COL32(23, 24, 83, 255));
    dl->AddRect(p, q, IM_COL32(99, 77, 198, 170), 8);
    ImGui::Dummy(s);
}
void WidgetCard(int category, const ImVec2& size)
{
    static bool enabled = true, check = true, select = true;
    static int radio = 0, combo = 0, list = 1;
    static float slider = 75, progress = .68f, drag = 42;
    static char input[80] = "";
    static const char* opts[] = {"Option 1", "Option 2", "Option 3"};
    static const char* rows[] = {"Apple", "Banana", "Cherry", "Durian"};
    if (category == 0)
    {
        dui::BeginPanel("Basic Widgets", size);
        ImGui::TextColored(dui::Theme::Get().Secondary, "Buttons");
        dui::IconTextButton(ICON_FA_PLAY, "Button", "play-action");
        ImGui::SameLine();
        dui::IconTextButton(ICON_FA_SQUARE, "Small Button", "small-action");
        ImGui::SameLine();
        dui::IconButton(ICON_FA_HEART, "favorite");
        ImGui::Spacing();
        ImGui::TextColored(dui::Theme::Get().Secondary, "Checkbox and Radio");
        dui::Checkbox("Checkbox", &check);
        ImGui::SameLine();
        dui::RadioButton("Radio 1", &radio, 0);
        ImGui::SameLine();
        dui::RadioButton("Radio 2", &radio, 1);
        ImGui::Spacing();
        dui::Toggle("Animated Toggle", &enabled);
        ImGui::Spacing();
        dui::Selectable("Selectable item", &select);
        ImGui::Separator();
        ImGui::Columns(2, "selectors", false);
        ImGui::Text("Combo Box");
        dui::Combo("##selector-combo", &combo, opts, 3);
        ImGui::NextColumn();
        ImGui::Text("List Box");
        dui::ListBox("##selector-list", &list, rows, 4);
        ImGui::Columns(1);
        dui::EndPanel();
    }
    else if (category == 1)
    {
        dui::BeginPanel("Input Widgets", size);
        ImGui::Text("Input Text");
        dui::InputText("##input-text", input, sizeof(input));
        static char multiline[256] = "Multiline text";
        ImGui::Text("Multiline Notes");
        dui::InputTextMultiline("##notes", multiline, sizeof(multiline), ImVec2(-1, 75));
        ImGui::Text("Integer");
        dui::InputInt("##input-int", &list);
        ImGui::Text("Float");
        dui::InputFloat("##input-float", &drag);
        static float tint[4] = {.55f, .22f, 1, 1};
        ImGui::Text("Color Editor");
        dui::ColorEdit("##color-edit", tint);
        if (dui::TreeNode("Open Color Picker"))
        {
            dui::ColorPicker("##color-picker", tint);
            dui::TreePop();
        }
        dui::EndPanel();
    }
    else if (category == 2)
    {
        dui::BeginPanel("Selection Widgets", size);
        dui::Combo("Quality", &combo, opts, 3);
        dui::ListBox("Available items", &list, rows, 4);
        dui::Checkbox("Enabled", &check);
        dui::RadioButton("First", &radio, 0);
        dui::RadioButton("Second", &radio, 1);
        dui::Selectable("Pinned selection", &select);
        dui::EndPanel();
    }
    else if (category == 3)
    {
        dui::BeginPanel("Layout Widgets", size);
        dui::BeginHeader("Header component");
        dui::Text("Content can be grouped into reusable sections.");
        dui::EndHeader();
        dui::BeginContent();
        dui::Button("Contained action");
        dui::EndContent();
        dui::BeginFooter();
        TextDim("Footer component");
        dui::EndFooter();
        dui::EndPanel();
    }
    else if (category == 4)
    {
        dui::BeginPanel("Advanced Widgets", size);
        if (dui::TreeNode("Parent Node"))
        {
            dui::Text("Child Node 1");
            dui::Text("Child Node 2");
            dui::TreePop();
        }
        if (dui::CollapsingHeader("Collapsing Header"))
            dui::Text("Expanded content");
        if (dui::Button("Open Popup"))
            dui::OpenPopup("demo-popup");
        if (dui::BeginPopup("demo-popup"))
        {
            dui::Text("Native popup with DearUI theme");
            dui::EndPopup();
        }
        dui::Button("Hover for tooltip");
        dui::Tooltip("Tooltip keeps native ImGui hover behavior.");
        dui::EndPanel();
    }
    else if (category == 5)
    {
        dui::BeginPanel("Misc Widgets", size);
        dui::SliderFloat("Slider", &slider, 0, 100, "Value: %.0f");
        char overlay[32];
        sprintf(overlay, "%.0f%%", slider);
        ImGui::Text("Progress overlay");
        dui::ProgressBar(slider / 100.0f, ImVec2(-1, 22), overlay);
        dui::DragFloat("Drag Float", &drag, .1f, 0, 100);
        dui::Separator();
        dui::Text("Text formatting");
        dui::TextColored(dui::Theme::Get().Secondary, "Accent colored text");
        dui::Spacing();
        dui::Dummy(ImVec2(1, 8));
        dui::EndPanel();
    }
    else
    {
        dui::BeginPanel("All Components", size);
        dui::SliderFloat("Slider", &slider, 0, 100);
        dui::ProgressBar(progress, ImVec2(-1, 22));
        dui::DragFloat("Drag", &drag, .1f, 0, 100);
        dui::Toggle("Toggle", &enabled);
        dui::EndPanel();
    }
}
void RightDemo(const ImVec2& size)
{
    dui::BeginPanel("Demo Panel", size);
    Landscape(150);
    ImGui::Spacing();
    ImGui::TextColored(ImVec4(.76f, .56f, 1, 1), "Hello, Dear ImGUI!");
    TextDim("Modern dark UI built with DearUI.");
    TextDim("Smooth controls and neon accents.");
    dui::Separator();
    ImGui::TextColored(dui::Theme::Get().Secondary, "%s  Tooltip Example", ICON_FA_CIRCLE_QUESTION);
    dui::Button("Show tooltip");
    dui::Tooltip("A fully interactive native ImGui tooltip.");
    dui::Separator();
    ImGui::TextColored(dui::Theme::Get().Secondary, "%s  Tree Node", ICON_FA_LAYER_GROUP);
    if (dui::TreeNode("Parent Node"))
    {
        dui::Text("-  Child Node 1");
        dui::Text("-  Child Node 2");
        dui::TreePop();
    }
    dui::EndPanel();
}
void HomePage()
{
    static bool check = true, toggle = true;
    static int radio = 0, quality = 0, homeTab = 0;
    static float slider = 75, progress = .68f;
    static char input[80] = "";
    static const char* options[] = {"Option 1", "Option 2", "Option 3"};
    const float gap = ImGui::GetStyle().ItemSpacing.x;
    const float full = ImGui::GetContentRegionAvail().x;
    const bool wide = full >= ImGui::GetFontSize() * 52.0f;
    auto controls = []()
    {
        dui::Button("Button");
        dui::SmallButton("Small Button");
        dui::Checkbox("Checkbox", &check);
        ImGui::PushID("home-radio-1");
        dui::RadioButton("Radio Button", &radio, 0);
        ImGui::PopID();
        ImGui::PushID("home-radio-2");
        dui::RadioButton("Radio Button", &radio, 1);
        ImGui::PopID();
        dui::Toggle("Toggle", &toggle);
    };
    auto showcase = []()
    {
        dui::SliderFloat("Slider", &slider, 0, 100);
        ImGui::Spacing();
        ImGui::Text("Progress Bar");
        dui::ProgressBar(progress, ImVec2(-1, 12), "");
        ImGui::Spacing();
        ImGui::Text("Combo Box");
        dui::Combo("##home-combo", &quality, options, 3);
        ImGui::Text("Input Text");
        dui::InputText("##home-input", input, sizeof(input));
    };
    auto demo = []()
    {
        Landscape(ImGui::GetFontSize() * 9.0f);
        ImGui::Spacing();
        ImGui::TextColored(dui::Theme::Get().Primary, "Custom Dear ImGUI UI");
        TextDim("Modern | Responsive | Beautiful");
    };
    ImGui::PushID("home-top");
    if (wide &&
        ImGui::BeginTable("home-top-grid",
            3,
            ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoSavedSettings))
    {
        ImGui::TableNextColumn();
        dui::BeginPanel("Controls", ImVec2(-1, ImGui::GetFontSize() * 21));
        controls();
        dui::EndPanel();
        ImGui::TableNextColumn();
        dui::BeginPanel("Widgets Showcase", ImVec2(-1, ImGui::GetFontSize() * 21));
        showcase();
        dui::EndPanel();
        ImGui::TableNextColumn();
        dui::BeginPanel("Demo Window", ImVec2(-1, ImGui::GetFontSize() * 21));
        demo();
        dui::EndPanel();
        ImGui::EndTable();
    }
    else
    {
        dui::BeginPanel("Controls", ImVec2(-1, ImGui::GetFontSize() * 14));
        controls();
        dui::EndPanel();
        dui::Spacing();
        dui::BeginPanel("Widgets Showcase", ImVec2(-1, ImGui::GetFontSize() * 21));
        showcase();
        dui::EndPanel();
        dui::Spacing();
        dui::BeginPanel("Demo Window", ImVec2(-1, ImGui::GetFontSize() * 16));
        demo();
        dui::EndPanel();
    }
    ImGui::PopID();
    ImGui::Spacing();
    ImGui::PushID("home-bottom");
    if (full >= ImGui::GetFontSize() * 38.0f &&
        ImGui::BeginTable("home-bottom-grid",
            2,
            ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoSavedSettings))
    {
        ImGui::TableNextColumn();
        dui::BeginPanel("Tabs Example", ImVec2(-1, ImGui::GetFontSize() * 10));
        dui::BeginSegmentedTabs("showcase-tabs");
        for (int i = 0; i < 4; i++)
        {
            if (i)
                ImGui::SameLine();
            dui::Tab(("Tab " + std::to_string(i + 1)).c_str(), &homeTab, i);
        }
        dui::EndSegmentedTabs();
        ImGui::Separator();
        ImGui::Text("This is tab content.");
        dui::EndPanel();
        ImGui::TableNextColumn();
        dui::BeginPanel("Notifications", ImVec2(-1, ImGui::GetFontSize() * 10));
        ImGui::TextColored(ImVec4(.25f, .90f, .63f, 1), "Custom UI loaded successfully!");
        TextDim("Just now");
        ImGui::TextColored(dui::Theme::Get().Secondary, "Enjoy your Dear ImGUI!");
        TextDim("Welcome to the preview");
        dui::EndPanel();
        ImGui::EndTable();
    }
    else
    {
        dui::BeginPanel("Tabs Example", ImVec2(-1, ImGui::GetFontSize() * 10));
        dui::BeginSegmentedTabs("showcase-tabs");
        for (int i = 0; i < 4; i++)
        {
            if (i)
                ImGui::SameLine();
            dui::Tab(("Tab " + std::to_string(i + 1)).c_str(), &homeTab, i);
        }
        dui::EndSegmentedTabs();
        ImGui::Separator();
        ImGui::Text("This is tab content.");
        dui::EndPanel();
        dui::Spacing();
        dui::BeginPanel("Notifications", ImVec2(-1, ImGui::GetFontSize() * 10));
        ImGui::Text("Custom UI loaded successfully!");
        ImGui::Text("Enjoy your Dear ImGUI!");
        dui::EndPanel();
    }
    ImGui::PopID();
}
void WidgetsPage()
{
    static int category = 0;
    static const char* names[] = {"Basic Widgets",
        "Input Widgets",
        "Selection Widgets",
        "Layout Widgets",
        "Advanced Widgets",
        "Misc Widgets",
        "All Components"};
    static const char* glyphs[] = {ICON_FA_TABLE_CELLS,
        ICON_FA_KEYBOARD,
        ICON_FA_LIST_CHECK,
        ICON_FA_TABLE_COLUMNS,
        ICON_FA_STAR,
        ICON_FA_PUZZLE_PIECE,
        ICON_FA_CUBES_STACKED};
    const float full = ImGui::GetContentRegionAvail().x,
                contentH = ImGui::GetContentRegionAvail().y, gap = ImGui::GetStyle().ItemSpacing.x;
    const bool wide = full >= ImGui::GetFontSize() * 52.0f;
    auto categories = [&]()
    {
        for (int i = 0; i < 7; i++)
        {
            ImGui::PushStyleColor(
                ImGuiCol_Button, category == i ? dui::Theme::Get().Active : ImVec4(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_Text, category == i ? dui::Theme::Get().Text : Muted);
            if (ImGui::Button((std::string(glyphs[i]) + "   " + names[i]).c_str(),
                    ImVec2(-1, ImGui::GetFrameHeight() + ImGui::GetStyle().FramePadding.y)))
                category = i;
            ImGui::PopStyleColor(2);
        }
        dui::Spacing();
        ImGui::Separator();
        ImGui::TextColored(dui::Theme::Get().Primary, "%s  Dear ImGUI", ICON_FA_HEART);
        TextDim("A friendly UI library built for C++.");
    };
    if (wide &&
        ImGui::BeginTable("widgets-layout",
            3,
            ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoSavedSettings))
    {
        ImGui::TableSetupColumn(
            "categories", ImGuiTableColumnFlags_WidthFixed, ImGui::GetFontSize() * 12);
        ImGui::TableSetupColumn("component", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("demo", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableNextColumn();
        dui::BeginPanel("Widget Categories", ImVec2(-1, contentH));
        categories();
        dui::EndPanel();
        ImGui::TableNextColumn();
        WidgetCard(category, ImVec2(-1, contentH));
        ImGui::TableNextColumn();
        RightDemo(ImVec2(-1, contentH));
        ImGui::EndTable();
    }
    else
    {
        dui::BeginPanel("Widget Categories", ImVec2(-1, ImGui::GetFontSize() * 22));
        categories();
        dui::EndPanel();
        dui::Spacing();
        WidgetCard(category, ImVec2(-1, contentH));
        dui::Spacing();
        RightDemo(ImVec2(-1, contentH));
    }
}
void DashboardPage()
{
    static int activeSection = 0;
    const float font = ImGui::GetFontSize();
    const float contentHeight = ImGui::GetContentRegionAvail().y;
    if (!ImGui::BeginTable("dashboard-layout",
            2,
            ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoSavedSettings))
        return;

    ImGui::TableSetupColumn("dashboard-sidebar", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableSetupColumn("dashboard-content", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableNextColumn();
    if (dui::BeginSidebar(
            "dashboard-sidebar", dui::SidebarItemStyle::Square, ImVec2(120.0f, contentHeight)))
    {
        dui::SidebarItem("Overview", ICON_FA_CHART_LINE, &activeSection, 0);
        dui::SidebarItem("Analytics", ICON_FA_CHART_PIE, &activeSection, 1);
        dui::SidebarItem("Projects", ICON_FA_FOLDER, &activeSection, 2);
        dui::SidebarItem("Calendar", ICON_FA_CALENDAR_DAYS, &activeSection, 3);
        dui::Spacing();
        dui::Separator();
        dui::SidebarItem("Profile", ICON_FA_CIRCLE_USER, &activeSection, 4);
        dui::SidebarItem("Message", ICON_FA_MESSAGE, &activeSection, 5);
        dui::SidebarItem("Setting", ICON_FA_GEAR, &activeSection, 6);
    }
    dui::EndSidebar();

    ImGui::TableNextColumn();
    static const char* sections[] = {
        "Overview", "Analytics", "Projects", "Calendar", "Profile", "Message", "Setting"};
    if (dui::BeginPanel("Dashboard", ImVec2(-1, contentHeight), false))
    {
        ImGui::TextColored(dui::Theme::Get().Secondary, "%s", sections[activeSection]);
        ImGui::Text("Your workspace at a glance.");
        if (activeSection == 0)
        {
            dui::Spacing();
            if (ImGui::BeginTable("dashboard-summary", 3, ImGuiTableFlags_SizingStretchSame))
            {
                ImGui::TableNextColumn();
                dui::BeginPanel("Active projects", ImVec2(-1, font * 6.5f));
                ImGui::TextColored(dui::Theme::Get().Primary, "12");
                ImGui::Text("Projects");
                dui::EndPanel();
                ImGui::TableNextColumn();
                dui::BeginPanel("Tasks completed", ImVec2(-1, font * 6.5f));
                ImGui::TextColored(dui::Theme::Get().Secondary, "84%%");
                ImGui::Text("Completion");
                dui::EndPanel();
                ImGui::TableNextColumn();
                dui::BeginPanel("Upcoming", ImVec2(-1, font * 6.5f));
                ImGui::TextColored(dui::Theme::Get().Text, "3");
                ImGui::Text("Events this week");
                dui::EndPanel();
                ImGui::EndTable();
            }
        }
        dui::Spacing();
        dui::BeginHeader("Recent activity");
        ImGui::Text("Workspace is ready. Use the sidebar to switch sections.");
        dui::EndHeader();
        dui::EndPanel();
    }
    ImGui::EndTable();
}
void SettingsPage()
{
    static bool reduced = false;
    static float speed = 1;
    dui::BeginPanel("Appearance and Motion", ImVec2(0, 0));
    ImGui::Text("Theme");
    const bool themeButtonsFit = ImGui::GetContentRegionAvail().x >= ImGui::GetFontSize() * 22.0f;
    if (dui::Button("Neon"))
        dui::Theme::Apply(dui::Theme::Neon());
    if (themeButtonsFit)
        ImGui::SameLine();
    if (dui::Button("Cyberpunk"))
        dui::Theme::Apply(dui::Theme::Cyberpunk());
    if (themeButtonsFit)
        ImGui::SameLine();
    if (dui::Button("Purple"))
        dui::Theme::Apply(dui::Theme::Purple());
    dui::Separator();
    dui::SliderFloat("Animation speed", &speed, .1f, 3, "%.1fx");
    dui::Animation::SetSpeed(speed);
    if (dui::SliderFloat("Window opacity", &g_windowOpacity, 0.0f, 1.0f, "%.2f%%"))
        dui::Theme::SetSurfaceOpacity(g_windowOpacity);
    ImGui::Checkbox("Reduced motion", &reduced);
    dui::Animation::SetReducedMotion(reduced);
    if (dui::Button("Save theme"))
        dui::Theme::SaveToFile("dearui-theme.dui");
    ImGui::SameLine();
    if (dui::Button("Load theme"))
        dui::Theme::LoadFromFile("dearui-theme.dui");
    dui::EndPanel();
}
void DrawLauncher(bool* closeRequested)
{
    ImGuiIO& io = ImGui::GetIO();
    DrawHostBackground(io.DisplaySize);
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
        ImVec2(dui::Theme::Get().WindowPadding + 10, dui::Theme::Get().WindowPadding + 8));
    ImVec4 bg = dui::Theme::Get().WindowBg;
    bg.w = .88f;
    ImGui::PushStyleColor(ImGuiCol_WindowBg, bg);
    ImGui::Begin("##DearUICompact",
        nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoSavedSettings);
    ImGui::TextColored(dui::Theme::Get().Primary, "DearUI Preview");
    ImGui::SameLine();
    if (dui::GhostButton(ICON_FA_XMARK, ImVec2(42, ImGui::GetFrameHeight())))
        *closeRequested = true;
    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
}
void DrawDashboard(bool* closeRequested)
{
    ImGuiIO& io = ImGui::GetIO();
    DrawHostBackground(io.DisplaySize);
    if (!g_dashboardVisible)
    {
        DrawLauncher(closeRequested);
        return;
    }
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
        ImVec2(dui::Theme::Get().WindowPadding + 12, dui::Theme::Get().WindowPadding + 8));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, dui::Theme::Get().WindowRounding);
    ImVec4 root = dui::Theme::Get().WindowBg;
    root.w *= dui::Theme::GetSurfaceOpacity();
    ImGui::PushStyleColor(ImGuiCol_WindowBg, root);
    ImGui::Begin("##DearUIRoot",
        nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus |
            ImGuiWindowFlags_NoNavFocus);
    DrawOuterFrame();
    static int page = 0;
    Header(&page, closeRequested);
    const float footerHeight =
        ImGui::GetFrameHeight() + ImGui::GetStyle().ItemSpacing.y + ImGui::GetFontSize() + 10;
    const float pageHeight = (std::max)(0.0f, ImGui::GetContentRegionAvail().y - footerHeight);
    ImGui::BeginChild(
        "page-content", ImVec2(0, pageHeight), ImGuiChildFlags_None, ImGuiWindowFlags_None);
    dui::BeginAnimatedContent("main-page", page, dui::Transition::Fade);
    if (page == 0)
        HomePage();
    else if (page == 1)
        WidgetsPage();
    else if (page == 2)
        DashboardPage();
    else if (page == 3)
        SettingsPage();
    else
    {
        dui::BeginPanel("About DearUI", ImVec2(0, 0));
        ImGui::TextColored(dui::Theme::Get().Secondary, "DearUI Framework");
        ImGui::Text("A C++17 animated wrapper around Dear ImGui.");
        ImGui::Text("Core, Theme, Widgets, Layout, Advanced, Icons and centralized Animation.");
        dui::EndPanel();
    }
    dui::EndAnimatedContent();
    ImGui::EndChild();
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
    dui::IconButton(ICON_FA_YOUTUBE, "social-youtube", ImVec2(42, 34));
    ImGui::SameLine();
    dui::IconButton(ICON_FA_DISCORD, "social-discord", ImVec2(42, 34));
    ImGui::SameLine();
    if (dui::IconButton(ICON_FA_GITHUB, "social-github", ImVec2(42, 34)))
    {
        ImGui::GetPlatformIO().Platform_OpenInShellFn(
            ImGui::GetCurrentContext(), "https://github.com/tranvnthuong/dear-ui");
    }
    if (ImGui::GetContentRegionAvail().x > ImGui::GetFontSize() * 30.0f)
    {
        ImGui::SameLine((std::max)(ImGui::GetCursorPosX() + ImGui::GetStyle().ItemSpacing.x,
            ImGui::GetWindowContentRegionMax().x - 280));
        ImGui::TextColored(Muted, "Build Beautiful UI with Dear ImGUI ♥");
    }
    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
}
}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    WNDCLASSEX wc{sizeof(wc),
        CS_CLASSDC,
        WndProc,
        0,
        0,
        instance,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        L"DearUIPreview",
        nullptr};
    RegisterClassEx(&wc);
    HWND hwnd = CreateWindowEx(0,
        wc.lpszClassName,
        L"DearUI Preview",
        WS_POPUP | WS_VISIBLE,
        100,
        80,
        1180,
        780,
        nullptr,
        nullptr,
        wc.hInstance,
        nullptr);
    g_previewHwnd = hwnd;
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (!CreateDevice(hwnd))
    {
        DestroyDevice();
        CoUninitialize();
        UnregisterClass(wc.lpszClassName, wc.hInstance);
        return 1;
    }
    LoadBackgroundTexture();
    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;
    ImFont* uiFont = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 18.0f);
    if (!uiFont)
        uiFont = io.Fonts->AddFontDefaultVector();
    if (uiFont)
    {
        io.FontDefault = uiFont;
        dui::Icons::MergeFontAwesome6(io.Fonts, uiFont, 18.0f);
        dui::Icons::MergeFontAwesome6Brands(io.Fonts, uiFont, 18.0f);
    }
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_device, g_context);
    dui::Initialize();
    dui::Theme::Apply(dui::Theme::Neon());
    dui::Theme::SetSurfaceOpacity(g_windowOpacity);
    bool done = false;
    while (!done)
    {
        MSG msg;
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            if (msg.message == WM_QUIT)
                done = true;
        }
        if (done)
            break;
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        dui::BeginFrame();
        DrawDashboard(&done);
        dui::EndFrame();
        ImGui::Render();
        const float clear[4] = {.018f, .022f, .06f, 1};
        g_context->OMSetRenderTargets(1, &g_target, nullptr);
        g_context->ClearRenderTargetView(g_target, clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        g_swapChain->Present(1, 0);
    }
    dui::Shutdown();
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    ReleaseBackgroundTexture();
    DestroyDevice();
    DestroyWindow(hwnd);
    CoUninitialize();
    UnregisterClass(wc.lpszClassName, wc.hInstance);
    return 0;
}
