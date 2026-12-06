cmake_minimum_required(VERSION 3.16)
project(DearUI VERSION 0.1.0 LANGUAGES CXX)

option(DEARUI_BUILD_EXAMPLES "Build DearUI examples" OFF)
option(DEARUI_FETCH_IMGUI "Fetch Dear ImGui when no target/source directory is available" OFF)

if(TARGET imgui)
  # Use the existing unnamespaced target.
elseif(TARGET imgui::imgui)
  # Use the existing namespaced target.
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../imgui/imgui.cpp")
    set(_dearui_imgui_dir "${CMAKE_CURRENT_SOURCE_DIR}/../imgui")
    add_library(imgui STATIC
      "${_dearui_imgui_dir}/imgui.cpp" "${_dearui_imgui_dir}/imgui_draw.cpp"
      "${_dearui_imgui_dir}/imgui_tables.cpp" "${_dearui_imgui_dir}/imgui_widgets.cpp")
    target_include_directories(imgui PUBLIC "${_dearui_imgui_dir}")
    target_compile_features(imgui PUBLIC cxx_std_11)
    add_library(imgui::imgui ALIAS imgui)
elseif(DEARUI_FETCH_IMGUI)
    include(FetchContent)
    FetchContent_Declare(imgui GIT_REPOSITORY https://github.com/ocornut/imgui.git GIT_TAG v1.93.1 GIT_SHALLOW TRUE)
    FetchContent_GetProperties(imgui)
    if(NOT imgui_POPULATED)
      FetchContent_Populate(imgui)
    endif()
    set(_dearui_imgui_dir "${imgui_SOURCE_DIR}")
    add_library(imgui STATIC "${_dearui_imgui_dir}/imgui.cpp" "${_dearui_imgui_dir}/imgui_draw.cpp" "${_dearui_imgui_dir}/imgui_tables.cpp" "${_dearui_imgui_dir}/imgui_widgets.cpp")
    target_include_directories(imgui PUBLIC "${_dearui_imgui_dir}")
    target_compile_features(imgui PUBLIC cxx_std_11)
    add_library(imgui::imgui ALIAS imgui)
else()
    message(FATAL_ERROR "Dear ImGui target/source not found. Place ImGui in ../imgui, provide target imgui/imgui::imgui, or enable DEARUI_FETCH_IMGUI.")
endif()

add_library(DearUI
  src/Core.cpp src/Theme.cpp src/Animation.cpp src/Widgets.cpp
  src/Layout.cpp src/Advanced.cpp src/Icons.cpp)
add_library(DearUI::DearUI ALIAS DearUI)
target_compile_features(DearUI PUBLIC cxx_std_17)
set(DEARUI_PUBLIC_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src/include")
target_include_directories(DearUI PUBLIC
  "$<BUILD_INTERFACE:${DEARUI_PUBLIC_INCLUDE_DIR}>"
  "$<INSTALL_INTERFACE:include>"
  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
if(TARGET imgui::imgui)
  target_link_libraries(DearUI PUBLIC imgui::imgui)
else()
  target_link_libraries(DearUI PUBLIC imgui)
endif()

if(DEARUI_BUILD_EXAMPLES)
  add_library(DearUI_Examples STATIC examples/Basic.cpp examples/WidgetShowcase.cpp examples/AnimationShowcase.cpp examples/FullDashboard.cpp)
  target_link_libraries(DearUI_Examples PUBLIC DearUI::DearUI)
endif()

include(GNUInstallDirs)
install(TARGETS DearUI EXPORT DearUITargets ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY "${DEARUI_PUBLIC_INCLUDE_DIR}/" DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
