//-----------------------------------------------------------------------------
// ImGui Cross-Platform Utilities
// Handles compatibility issues across AMD, NVIDIA, Intel and all Windows versions
//-----------------------------------------------------------------------------

#pragma once

#include <windows.h>
#include <d3d12.h>
#include <dxgi.h>
#include <wrl/client.h>

namespace ImGuiCompat {

    //---- Descriptor Heap Management (Critical for AMD) ----
    
    // Helper to safely create descriptor heaps with validation
    inline bool SafeCreateDescriptorHeap(
        ID3D12Device* device,
        D3D12_DESCRIPTOR_HEAP_TYPE type,
        UINT numDescriptors,
        D3D12_DESCRIPTOR_HEAP_FLAGS flags,
        ID3D12DescriptorHeap** outHeap,
        const char* debugName = nullptr)
    {
        if (!device || !outHeap) return false;
        
        D3D12_DESCRIPTOR_HEAP_DESC desc = {};
        desc.Type = type;
        desc.NumDescriptors = numDescriptors;
        desc.Flags = flags;
        desc.NodeMask = 0;
        
        HRESULT hr = device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(outHeap));
        if (FAILED(hr)) {
            if (debugName) {
                printf("ImGuiCompat::SafeCreateDescriptorHeap failed for '%s': 0x%X\n", debugName, hr);
            }
            return false;
        }
        
        // Set debug name for debugging
        if (debugName && *outHeap) {
            wchar_t wideName[256];
            MultiByteToWideChar(CP_ACP, 0, debugName, -1, wideName, 256);
            (*outHeap)->SetName(wideName);
        }
        
        return true;
    }

    //---- Command Allocator Per-Frame (AMD Fix) ----
    
    // This is critical for AMD compatibility
    // Each frame should have its own command allocator
    struct FrameResources {
        Microsoft::WRL::ComPtr<ID3D12CommandAllocator> CommandAllocator;
        Microsoft::WRL::ComPtr<ID3D12Resource> BackBuffer;
        D3D12_CPU_DESCRIPTOR_HANDLE RtvHandle;
        UINT64 FenceValue;
    };

    //---- Synchronization Helpers ----
    
    inline bool WaitForFence(
        ID3D12Fence* fence,
        UINT64 fenceValue,
        HANDLE fenceEvent,
        DWORD timeoutMs = INFINITE)
    {
        if (!fence || !fenceEvent) return false;
        
        if (fence->GetCompletedValue() < fenceValue) {
            HRESULT hr = fence->SetEventOnCompletion(fenceValue, fenceEvent);
            if (FAILED(hr)) {
                printf("ImGuiCompat::WaitForFence SetEventOnCompletion failed: 0x%X\n", hr);
                return false;
            }
            
            DWORD result = WaitForSingleObject(fenceEvent, timeoutMs);
            if (result == WAIT_TIMEOUT) {
                printf("ImGuiCompat::WaitForFence timeout after %u ms\n", timeoutMs);
                return false;
            }
            if (result != WAIT_OBJECT_0) {
                printf("ImGuiCompat::WaitForFence WaitForSingleObject failed: 0x%X\n", result);
                return false;
            }
        }
        
        return true;
    }

    //---- Memory Alignment Helpers ----
    
    // AMD cards sometimes require specific memory alignment
    inline UINT AlignUp(UINT value, UINT alignment) {
        return (value + alignment - 1) & ~(alignment - 1);
    }

    //---- Format Validation ----
    
    // Validate that format is supported by the device
    inline bool IsFormatSupported(
        ID3D12Device* device,
        DXGI_FORMAT format,
        D3D12_FORMAT_SUPPORT1 requiredSupport)
    {
        if (!device) return false;
        
        D3D12_FEATURE_DATA_FORMAT_SUPPORT formatSupport = { format };
        HRESULT hr = device->CheckFeatureSupport(D3D12_FEATURE_FORMAT_SUPPORT, &formatSupport, sizeof(formatSupport));
        
        if (FAILED(hr)) {
            printf("ImGuiCompat::IsFormatSupported CheckFeatureSupport failed: 0x%X\n", hr);
            return false;
        }
        
        return (formatSupport.Support1 & requiredSupport) == requiredSupport;
    }

    //---- Resource Barrier Helpers ----
    
    // Safely transition resource state with validation
    inline bool TransitionResource(
        ID3D12GraphicsCommandList* cmdList,
        ID3D12Resource* resource,
        D3D12_RESOURCE_STATES stateBefore,
        D3D12_RESOURCE_STATES stateAfter)
    {
        if (!cmdList || !resource) return false;
        
        if (stateBefore == stateAfter) return true;
        
        D3D12_RESOURCE_BARRIER barrier = {};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
        barrier.Transition.pResource = resource;
        barrier.Transition.StateBefore = stateBefore;
        barrier.Transition.StateAfter = stateAfter;
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        
        cmdList->ResourceBarrier(1, &barrier);
        return true;
    }

    //---- GPU Vendor Detection ----
    
    enum GPUVendor {
        GPU_VENDOR_UNKNOWN,
        GPU_VENDOR_NVIDIA,
        GPU_VENDOR_AMD,
        GPU_VENDOR_INTEL
    };

    inline GPUVendor DetectGPUVendor(IDXGIAdapter* adapter) {
        if (!adapter) return GPU_VENDOR_UNKNOWN;
        
        DXGI_ADAPTER_DESC desc;
        if (FAILED(adapter->GetDesc(&desc))) {
            return GPU_VENDOR_UNKNOWN;
        }
        
        // Check vendor ID
        switch (desc.VendorId) {
            case 0x10DE: return GPU_VENDOR_NVIDIA;   // NVIDIA
            case 0x1002: return GPU_VENDOR_AMD;      // AMD
            case 0x8086: return GPU_VENDOR_INTEL;    // Intel
            default:     return GPU_VENDOR_UNKNOWN;
        }
    }

    //---- Error Reporting ----
    
    inline const char* HResultToString(HRESULT hr) {
        switch (hr) {
            case S_OK:                              return "S_OK (Success)";
            case E_FAIL:                            return "E_FAIL (Generic failure)";
            case E_OUTOFMEMORY:                     return "E_OUTOFMEMORY (Out of memory)";
            case E_INVALIDARG:                      return "E_INVALIDARG (Invalid argument)";
            case D3D12_ERROR_ADAPTER_NOT_FOUND:     return "D3D12_ERROR_ADAPTER_NOT_FOUND";
            case D3D12_ERROR_DRIVER_INTERNAL_ERROR: return "D3D12_ERROR_DRIVER_INTERNAL_ERROR";
            case DXGI_ERROR_DEVICE_HUNG:            return "DXGI_ERROR_DEVICE_HUNG (AMD driver timeout)";
            case DXGI_ERROR_DEVICE_REMOVED:         return "DXGI_ERROR_DEVICE_REMOVED (GPU reset)";
            case DXGI_ERROR_NOT_FOUND:              return "DXGI_ERROR_NOT_FOUND";
            case DXGI_ERROR_INVALID_CALL:           return "DXGI_ERROR_INVALID_CALL";
            default:                                return "Unknown error";
        }
    }

} // namespace ImGuiCompat
