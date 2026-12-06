# DearUI Preview

DearUI Preview is a Windows desktop showcase for [DearUI](DearUI/README.md), a C++17 wrapper library for [Dear ImGui](https://github.com/ocornut/imgui). Browse a dashboard of themed widgets, layout components, and animation controls, or use the library in your own ImGui application.

![DearUI Preview showing the widget showcase](Screenshots/widgets.png)

## What’s included

- **DearUI library** (`DearUI/`): theme-aware widgets, layout helpers, animation utilities, icon helpers, and Dear ImGui wrappers.
- **Preview app** (`src/`): a native Win32 application using Direct3D 11 to demonstrate the library.
- **Dear ImGui source** (`imgui/`): vendored core and the Win32/Direct3D 11 backends used by the preview.
- **Component examples** (`DearUI/examples/`): standalone draw functions illustrating library features.

The preview includes Home, Widgets, Settings, and About pages. It demonstrates several themes, widget categories, animated page transitions, reduced-motion and animation-speed settings, and theme opacity and persistence controls.

## Requirements

- Windows
- CMake 3.20 or later
- Visual Studio C++ workload and Windows SDK

The root application uses the Win32 and Direct3D 11 ImGui backends, so it currently builds on Windows only. DearUI itself is a C++17 library; see the [library README](DearUI/README.md) for standalone integration options and API details.

## Build and run

From the repository root, configure and build with CMake:

```powershell
cmake -S . -B build
cmake --build build --config Release
```

Run `DearUI_Preview.exe` from the generated build output directory. CMake copies `src/background.jpg` beside the executable after building; keep it there for the preview background to load.

To build the DearUI component examples as a library target instead of the Windows preview, configure the `DearUI` subproject:

```powershell
cmake -S DearUI -B build-dearui -DDEARUI_BUILD_EXAMPLES=ON
cmake --build build-dearui --config Release
```

## Use DearUI in another project

Add this repository as a CMake subdirectory and link the exported target:

```cmake
add_subdirectory(path/to/dear-ui-preview/DearUI)
target_link_libraries(MyApplication PRIVATE DearUI::DearUI)
```

Include the umbrella header with `#include <DearUI.h>`. Your application owns the ImGui context and platform/renderer backends; DearUI provides `dui::Initialize`, frame hooks, and `dui::Shutdown` without creating or destroying the context. See [DearUI/README.md](DearUI/README.md) for lifecycle and usage examples.

## Project layout

```text
DearUI/          DearUI library, public headers, examples, and documentation
imgui/           Dear ImGui core and preview backends
src/             Win32 + Direct3D 11 preview application and background image
Screenshots/     Preview screenshots
```

## License

The project is available under the [MIT License](LICENSE). Dear ImGui is included under its own license in `imgui/LICENSE.txt`.
