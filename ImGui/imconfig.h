//-----------------------------------------------------------------------------
// COMPILE-TIME OPTIONS FOR DEAR IMGUI
// Cross-Platform & GPU Compatibility Configuration
// Optimized for: AMD, NVIDIA, Intel - all budget tiers
//-----------------------------------------------------------------------------

#pragma once

//---- Cross-Platform Memory & Performance
// Disable asserts in release builds but keep in debug
#ifdef _DEBUG
    // Keep default assert for debugging
#else
    #define IM_ASSERT(_EXPR) ((void)0)  // Disable expensive asserts in release
#endif

//---- DLL Compatibility (Important for AMD memory heap issues)
// Note: IMGUI_API should be empty or __declspec(dllexport) for DLL, NOT extern
#define IMGUI_API  // Leave empty for static linking

//---- Disable obsolete functions to avoid confusion
#define IMGUI_DISABLE_OBSOLETE_FUNCTIONS

//---- Memory Management: Use custom allocators if needed
// ImGui will use malloc/free by default, which is fine for most systems
// Define this if you want to provide custom allocators
// #define IM_ALLOC_FUNC(_size) CustomMalloc(_size)
// #define IM_FREE_FUNC(_ptr)   CustomFree(_ptr)

//---- Stability & Compatibility Flags
#define IMGUI_USE_WCHAR32                          // Use 32-bit wide chars for better Unicode support
#define IMGUI_IMPL_VULKAN_NO_PROTOTYPES           // Avoid linking issues

//---- Win32 Integration (Required for D3D12 + Windows)
// #define IMGUI_DISABLE_WIN32_DEFAULT_CLIPBOARD_FUNCTIONS   // Uncomment if you have clipboard issues
// #define IMGUI_DISABLE_WIN32_DEFAULT_IME_FUNCTIONS         // Uncomment if you have IME issues
// #define IMGUI_DISABLE_WIN32_FUNCTIONS                     // Generally NOT recommended

//---- File I/O: Keep enabled for full functionality
// Only disable if you have specific file I/O issues
// #define IMGUI_DISABLE_DEFAULT_FILE_FUNCTIONS

//---- Format & Math: Keep enabled for full functionality
// #define IMGUI_DISABLE_DEFAULT_FORMAT_FUNCTIONS
// #define IMGUI_DISABLE_DEFAULT_MATH_FUNCTIONS

//---- Mouse Input Optimization
#define IMGUI_DISABLE_OBSOLETE_KEYIO              // Use new keyboard API

//---- AMD-Specific Workarounds
// These settings help with AMD GPU compatibility
#define IMGUI_IMPL_DX12_USE_DESCRIPTOR_HEAPS      // Use separate descriptor heaps (crucial for AMD)

//---- Performance & Stability
#define IMGUI_DISABLE_METRICS_WINDOW              // Reduce memory footprint
#define IMGUI_DISABLE_DEMO_WINDOWS                // Reduce binary size

//---- Input: Enable all input sources for maximum compatibility
// Keyboard, Mouse, Gamepad support all enabled by default
// #define IMGUI_ENABLE_FREETYPE                     // Enhanced font rendering (disabled for compatibility)
// #define IMGUI_ENABLE_FREETYPE_LUNASVG           // SVG support (optional)

//---- Config Flags: Set defaults for better compatibility
// These can be overridden at runtime with ImGuiIO
#define IMGUI_HAS_TABLE                           // Enable ImGui tables
#define IMGUI_HAS_IMSTR                           // String handling improvements

//---- Type Definitions for Cross-Platform
// On most platforms, these are already correct
// Uncomment only if you have specific platform requirements
// #define ImDrawIdx unsigned int           // 32-bit indices for large meshes
// #define ImTextureID void*                // Texture ID type

//---- Optional: Include user configuration
// This allows you to override settings without editing this file
#include "imgui_platform_config.h"

//---- Pack colors to BGRA8 instead of RGBA8 (to avoid converting from one to another)
//#define IMGUI_USE_BGRA_PACKED_COLOR

//---- Use 32-bit for ImWchar (default is 16-bit) to support unicode planes 1-16. (e.g. point beyond 0xFFFF like emoticons, dingbats, symbols, shapes, ancient languages, etc...)
//#define IMGUI_USE_WCHAR32

//---- Avoid multiple STB libraries implementations, or redefine path/filenames to prioritize another version
// By default the embedded implementations are declared static and not available outside of Dear ImGui sources files.
//#define IMGUI_STB_TRUETYPE_FILENAME   "my_folder/stb_truetype.h"
//#define IMGUI_STB_RECT_PACK_FILENAME  "my_folder/stb_rect_pack.h"
//#define IMGUI_DISABLE_STB_TRUETYPE_IMPLEMENTATION
//#define IMGUI_DISABLE_STB_RECT_PACK_IMPLEMENTATION

//---- Use stb_printf's faster implementation of vsnprintf instead of the one from libc (unless IMGUI_DISABLE_DEFAULT_FORMAT_FUNCTIONS is defined)
// Requires 'stb_sprintf.h' to be available in the include path. Compatibility checks of arguments and formats done by clang and GCC will be disabled in order to support the extra formats provided by STB sprintf.
// #define IMGUI_USE_STB_SPRINTF

//---- Use FreeType to build and rasterize the font atlas (instead of stb_truetype which is embedded by default in Dear ImGui)
// Requires FreeType headers to be available in the include path. Requires program to be compiled with 'misc/freetype/imgui_freetype.cpp' (in this repository) + the FreeType library (not provided).
// On Windows you may use vcpkg with 'vcpkg install freetype' + 'vcpkg integrate install'.
//#define IMGUI_ENABLE_FREETYPE

//---- Use stb_truetype to build and rasterize the font atlas (default)
// The only purpose of this define is if you want force compilation of the stb_truetype backend ALONG with the FreeType backend.
//#define IMGUI_ENABLE_STB_TRUETYPE

//---- Define constructor and implicit cast operators to convert back<>forth between your math types and ImVec2/ImVec4.
// This will be inlined as part of ImVec2 and ImVec4 class declarations.
/*
#define IM_VEC2_CLASS_EXTRA                                                 \
        ImVec2(const MyVec2& f) { x = f.x; y = f.y; }                       \
        operator MyVec2() const { return MyVec2(x,y); }

#define IM_VEC4_CLASS_EXTRA                                                 \
        ImVec4(const MyVec4& f) { x = f.x; y = f.y; z = f.z; w = f.w; }     \
        operator MyVec4() const { return MyVec4(x,y,z,w); }
*/

//---- Use 32-bit vertex indices (default is 16-bit) is one way to allow large meshes with more than 64K vertices.
// Your renderer backend will need to support it (most example renderer backends support both 16/32-bit indices).
// Another way to allow large meshes while keeping 16-bit indices is to handle ImDrawCmd::VtxOffset in your renderer.
// Read about ImGuiBackendFlags_RendererHasVtxOffset for details.
//#define ImDrawIdx unsigned int

//---- Override ImDrawCallback signature (will need to modify renderer backends accordingly)
//struct ImDrawList;
//struct ImDrawCmd;
//typedef void (*MyImDrawCallback)(const ImDrawList* draw_list, const ImDrawCmd* cmd, void* my_renderer_user_data);
//#define ImDrawCallback MyImDrawCallback

//---- Debug Tools: Macro to break in Debugger
// (use 'Metrics->Tools->Item Picker' to pick widgets with the mouse and break into them for easy debugging.)
//#define IM_DEBUG_BREAK  IM_ASSERT(0)
//#define IM_DEBUG_BREAK  __debugbreak()

//---- Debug Tools: Have the Item Picker break in the ItemAdd() function instead of ItemHoverable(),
// (which comes earlier in the code, will catch a few extra items, allow picking items other than Hovered one.)
// This adds a small runtime cost which is why it is not enabled by default.
//#define IMGUI_DEBUG_TOOL_ITEM_PICKER_EX

//---- Debug Tools: Enable slower asserts
//#define IMGUI_DEBUG_PARANOID

//---- Tip: You can add extra functions within the ImGui:: namespace, here or in your own headers files.
/*
namespace ImGui
{
    void MyFunction(const char* name, const MyMatrix44& v);
}
*/
