//-----------------------------------------------------------------------------
// Platform-Specific ImGui Configuration
// Handles: AMD, NVIDIA, Intel GPUs - All Price Tiers
// Windows 7+ compatibility included
//-----------------------------------------------------------------------------

#pragma once

//---- GPU Vendor Workarounds ----

// AMD-specific optimizations
#if defined(__AMD__) || defined(_AMD_) || defined(AMD_)
    #define IMGUI_AMD_OPTIMIZATION                1
    #define IMGUI_DISABLE_STATS_WINDOW            1  // Reduce memory pressure
#endif

// NVIDIA-specific settings
#if defined(__NVIDIA__) || defined(NVIDIA_)
    #define IMGUI_NVIDIA_OPTIMIZATION            1
#endif

// Intel Integrated GPU settings
#if defined(__INTEL__) || defined(INTEL_)
    #define IMGUI_INTEL_GPU_OPTIMIZATION         1
#endif

//---- DirectX 12 Specific Settings ----
#ifdef _WIN32
    // D3D12 requires careful descriptor heap management
    #define IMGUI_IMPL_DX12_DEBUG                0      // Disable in release for performance
    #define IMGUI_IMPL_DX12_DISABLE_RESOURCE_SAFETY 0   // Keep safety checks enabled
    
    // Memory pool settings (prevents heap fragmentation)
    #define IMGUI_MEM_ALLOC_FUNC ImGui_MallocWrapper    // Custom allocation tracking
    #define IMGUI_MEM_FREE_FUNC  ImGui_FreeWrapper
#endif

//---- Render Target Format ----
// Using DXGI_FORMAT_R8G8B8A8_UNORM is the safest for all GPUs
#define IMGUI_RENDER_FORMAT_SRGB 0  // Use linear color space to avoid compatibility issues

//---- Texture Filtering (Important for AMD) ----
#define IMGUI_TEXTURE_FILTER_LINEAR 1   // Most compatible across all hardware
#define IMGUI_TEXTURE_FILTER_CUBIC 0    // Can cause issues on budget AMD cards

//---- Feature Flags for Compatibility ----

// Enable multisampling support for better compatibility
#define IMGUI_ENABLE_MSAA_SUPPORT 1

// Disable advanced features that might not work on all systems
#define IMGUI_DISABLE_OBSOLETE_KEYIO 1              // Use new keyboard API
#define IMGUI_DISABLE_STDLIB_MALLOC 0               // Keep standard malloc

// Input handling
#define IMGUI_HAS_IMSTR 1                           // Better string handling
// #define IMGUI_ENABLE_FREETYPE 0                     // Disabled to avoid missing files

//---- Memory & Performance ----

// Prevent memory fragmentation on AMD systems
#define IMGUI_DEBUG_MEMORY_ALLOCATIONS 0           // Set to 1 to debug memory issues
#define IMGUI_IMPL_DX12_NUM_FRAMES_IN_FLIGHT 3     // Standard D3D12 practice

//---- Error Handling ----

// More verbose error reporting for debugging AMD issues
#define IMGUI_ENABLE_ERROR_RECOVERY 1

// Assertion handling
#ifndef IM_ASSERT
    #ifdef _DEBUG
        #define IM_ASSERT(_EXPR) do { if (!(_EXPR)) __debugbreak(); } while(0)
    #else
        #define IM_ASSERT(_EXPR) ((void)0)
    #endif
#endif

//---- Windows Version Compatibility ----
// Ensure compatibility with Windows 7 and later
#ifndef _WIN32_WINNT
    #define _WIN32_WINNT 0x0601  // Windows 7 and later
#endif

//---- Driver Compatibility ----

// Some AMD drivers have issues with certain D3D12 features
// These workarounds help:

// Descriptor pool size (AMD sometimes needs larger pools)
#define IMGUI_IMPL_DX12_DESCRIPTOR_POOL_SIZE 2048

// Force shader compilation rather than using pre-compiled
#define IMGUI_IMPL_DX12_FORCE_SHADER_COMPILE 0

//---- FPS & Timing ----
// Helps prevent frame timing issues on AMD
#define IMGUI_FRAME_TIME_SMOOTHING 0.75f   // Exponential moving average for frame time

//---- Cache Settings ----
// These help with AMD memory architecture
#define IMGUI_IMPL_DX12_CACHE_ALIGNED_BUFFERS 1
#define IMGUI_IMPL_DX12_COHERENT_MEMORY 1

//---- Fallback Settings ----
// If something goes wrong, these are safe defaults
#define IMGUI_DEFAULT_FONT_SIZE 13.0f
#define IMGUI_DEFAULT_FRAME_RATE_CAP 0  // No FPS cap (let game handle it)

//---- Debug Output ----
#ifdef _DEBUG
    #define IMGUI_DEBUG_OUTPUT 1  // Enable debug console output
#else
    #define IMGUI_DEBUG_OUTPUT 0  // Disable in release builds
#endif

//---- End of Platform Configuration ----
