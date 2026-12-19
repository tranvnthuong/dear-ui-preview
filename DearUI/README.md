# DearUI

DearUI is a C++17 wrapper framework for Dear ImGui. It keeps ImGui's immediate mode model and uses ImGui widgets, styles, IDs and draw lists. Your application remains responsible for creating the ImGui context and initializing platform and renderer backends.

## Modules

- **Core:** explicit initialization, frame hooks and shutdown; does not own the ImGui context.
- **Theme:** Dark, Neon, Cyberpunk and Purple configurations, style application and versioned text persistence.
- **Animation:** one ID-keyed, DeltaTime-driven state store with easing, speed controls, reduced motion and stale state cleanup.
- **Widgets:** styled API wrappers and an animated keyboard-navigable Toggle.
- **Layout:** windows, panels, headers, footers, tab controls and entrance transitions for newly selected content.
- **Advanced:** native ImGui popup, menu, tree, tooltip and disabled wrappers.
- **Icons:** text or Unicode icon helpers, with embedded Font Awesome 6 Solid and Brands font data.

## Build and link

The public headers live in `DearUI/src/include` and are exported through the `DearUI::DearUI` target, so consumers can keep including `<DearUI.h>` and the individual public headers. Embedded icon font bytes live in `DearUI/src/embedded` and are compiled into the library; no runtime font assets are required.

This repository provides ImGui 1.93.1 at `../imgui`. `add_subdirectory(DearUI)` creates the `DearUI::DearUI` target and links the local ImGui sources. As a standalone subproject it also accepts an existing `imgui`/`imgui::imgui` target, or `-DDEARUI_FETCH_IMGUI=ON` to fetch the pinned v1.93.1 release.

```cmake
add_subdirectory(DearUI)
target_link_libraries(MyApplication PRIVATE DearUI::DearUI)
```

DearUI's own component examples can be compiled with `-DDEARUI_BUILD_EXAMPLES=ON`; they are draw functions intended to be called from an ImGui frame. The repository root builds `DearUI_Preview`, a Win32 + Direct3D 11 app that exercises the library. Build with `cmake -S . -B build` and `cmake --build build --config Debug` on Windows with Visual Studio C++ and the Windows SDK.

## Lifecycle

```cpp
IMGUI_CHECKVERSION();
ImGui::CreateContext();
// Initialize your platform and renderer backends.
dui::Initialize();
dui::Theme::Apply(dui::Theme::Neon());

while (running) {
    // Backend NewFrame calls, then ImGui::NewFrame().
    dui::BeginFrame();
    dui::BeginWindow("Controls");
    static bool enabled = false;
    dui::Toggle("Enabled", &enabled);
    dui::EndWindow();
    dui::EndFrame();
    ImGui::Render();
    // Submit ImGui::GetDrawData() to the renderer.
}

dui::Shutdown();
// Shut down backends and destroy the ImGui context.
```

Lifecycle calls are safe when repeated or out of order; Begin/End frame calls are ignored unless initialized and paired. DearUI does not call `NewFrame`, `Render`, or create/destroy contexts.

## Themes

```cpp
dui::Theme::Apply(dui::Theme::Neon());
dui::ThemeConfig custom = dui::Theme::Get();
custom.Primary = ImVec4(0.4f, 0.2f, 1.0f, 1.0f);
dui::Theme::Apply(custom);
dui::Theme::SaveToFile("theme.dui");
dui::Theme::LoadFromFile("theme.dui");
```

Invalid color channels and non-finite theme values are rejected. `Apply` updates Dear ImGui's global style, so use it between frames and avoid changing the same style values elsewhere if you expect the theme to remain authoritative.

## Widgets and layout

`DearUI.h` includes the public modules. The widget API includes buttons, checkbox, radio, selectable, toggle, sliders, drags, text inputs, combo/listbox, progress, colors, text and basic spacing. Call `dui::Toggle(label, &value, description)` for the custom animated pill switch. Standard Dear ImGui functions can be mixed freely.

`BeginWindow`/`EndWindow`, `BeginPanel`/`EndPanel`, `BeginChild`/`EndChild`, groups, headers and footers preserve the matching ImGui pairing. Panels are styled fixed-layout cards with scrollbars hidden; use `BeginChild` for an explicitly scrollable region. A `Begin*` function that returns `false` still requires its matching `End*` when the underlying ImGui API requires it. `BeginTabItem` tracks whether `EndTabItem` is needed.

Panels support mouse or touch drag scrolling from their empty background. A panel title is shown by default; pass `false` as the third argument to hide it while keeping the first argument as the panel ID:

```cpp
dui::BeginPanel("preview-content", ImVec2(320, 240), false);
// Add panel content here.
dui::EndPanel();
```

Use `BeginSidebar`/`EndSidebar` to create a theme-styled navigation panel. Choose one style when calling `BeginSidebar`: `Rectangle` places each icon beside its label, while `Square` stacks and centers them and automatically uses a narrower panel with tighter horizontal padding. The selected item gets a rounded active surface with an appear and slide animation.

```cpp
static int section = 0;
if (dui::BeginSidebar(
        "settings-sidebar", dui::SidebarItemStyle::Rectangle, ImVec2(120, 0)))
{
    dui::SidebarItem("Overview", ICON_FA_CHART_LINE, &section, 0);
    dui::SidebarItem("Projects", ICON_FA_FOLDER, &section, 1);
}
dui::EndSidebar();
```

```cpp
static int page = 0;
dui::Tab("Home", &page, 0);
ImGui::SameLine();
dui::Tab("Settings", &page, 1);
dui::BeginAnimatedContent("page", page, dui::Transition::FadeSlideRight);
// Draw the selected page here.
dui::EndAnimatedContent();
```

Tab content uses an entrance transition; outgoing content disappears immediately because Dear ImGui does not retain the previous frame. Transitions animate newly selected content with alpha and/or cursor offset. Scale uses a small font-size entrance approximation so it stays backend-independent; it does not transform cached draw data or use an offscreen render target.

## Animation

All animation helpers share an ID-keyed state table. IDs are derived from ImGui's current ID scope, so same-label controls under different `PushID` scopes remain independent. States unused for 600 frames are removed. `Animation::Configure` controls `Enabled`, `ReducedMotion`, `GlobalSpeed`, per-category speeds and `DefaultDuration`; `SetEnabled`, `SetReducedMotion` and `SetSpeed` are convenience controls. Disabled or reduced motion snaps values to their targets. Helpers use `ImGui::GetIO().DeltaTime` and exponential smoothing, so they don't count frames.

The easing enum provides Linear, EaseIn, EaseOut, EaseInOut, EaseOutCubic, EaseInOutCubic and EaseOutBack for `Animation::AnimateFloat`. Color and vector helpers use the shared smoothing configuration. Motion is deliberately lightweight: no threads, timer, separate rendering loop, blur, or external animation dependency.

## Icons and limitations

`Icon`, `IconButton` and `IconTextButton` accept a `const char*` glyph, so callers can pass UTF-8 directly or use the generated IconFontCppHeaders macros. Font Awesome 6 Solid is intended for general UI symbols; Font Awesome 6 Brands is intended for social/service marks. The Solid and Brands font bytes are embedded in `src/embedded` and require no runtime font files. Public icon headers are in `src/include` and are exposed by the `DearUI::DearUI` target.

```cpp
#include <IconsFontAwesome6.h>
#include <IconsFontAwesome6Brands.h>

ImFont* uiFont = io.Fonts->AddFontDefaultVector();
io.FontDefault = uiFont;
dui::Icons::MergeFontAwesome6(io.Fonts, uiFont, 18.0f);
dui::Icons::MergeFontAwesome6Brands(io.Fonts, uiFont, 18.0f);

dui::IconButton(ICON_FA_HEART, "favorite");
dui::IconTextButton(ICON_FA_PLAY, "Run", "run");
dui::IconTextButton(ICON_FA_DISCORD, "Discord", "discord");
dui::Icon(ICON_FA_GEAR, dui::Theme::Get().Secondary);
```

The preview configures both merged fonts when it creates its ImGui font atlas. Applications can do the same during their own ImGui setup. `SetIconSize` and `SetIconColor` set the defaults for DearUI's icon draw helpers; an explicit color can be passed to `Icon`. No DearUI-specific icon enum or wrapper type is required.

`dui::Theme::SetSurfaceOpacity(float)` adjusts window and panel background opacity while leaving widget colors at full opacity. Its value is clamped to `[0, 1]`, applies immediately to the current theme, and is preserved when another theme is applied.

DearUI currently applies theme colors globally through `ImGuiStyle`; it does not isolate themes per ImGui context. Window and popup lifecycle remains native ImGui behavior. Visual effects use lightweight entrances and color transitions rather than render-to-texture crossfades. For a complete runnable sample, build and launch the root `DearUI_Preview` target.

## License

DearUI is distributed under the [MIT License](LICENSE).
