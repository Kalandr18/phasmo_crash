cmake_minimum_required(VERSION 3.20)
project(phasmo_crash LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "x64 only")
endif()

include(FetchContent)
FetchContent_Declare(minhook
  GIT_REPOSITORY https://github.com/TsudaKageyu/minhook.git
  GIT_TAG v1.3.3)
FetchContent_MakeAvailable(minhook)

FetchContent_Declare(imgui
  GIT_REPOSITORY https://github.com/ocornut/imgui.git
  GIT_TAG v1.90.4)
FetchContent_MakeAvailable(imgui)

add_library(imgui_backend STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp)
target_include_directories(imgui_backend PUBLIC
  ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui_backend PUBLIC d3d11 dxgi dxguid d3dcompiler)

add_library(phasmo_crash SHARED
  dllmain.cpp menu.cpp hooks.cpp il2cpp_resolver.cpp photon.cpp)
target_include_directories(phasmo_crash PRIVATE ${imgui_SOURCE_DIR})
target_link_libraries(phasmo_crash PRIVATE minhook imgui_backend)
target_compile_options(phasmo_crash PRIVATE /W4 /permissive- /GS-)
set_target_properties(phasmo_crash PROPERTIES OUTPUT_NAME "phasmo_crash")