#pragma once
#include_next <d3d12.h>
#if defined(COBJMACROS) && defined(_WIN32)
// D3D12Core.dll's x64 ABI writes descriptor handles to an out-pointer in RDX.
// Some older SDK headers declare a 1-argument by-value prototype, so cast to the
// ABI-accurate two-parameter function pointer type.
typedef void (__stdcall *blood_d3d12_cpu_desc_h_fn)(ID3D12DescriptorHeap *self, D3D12_CPU_DESCRIPTOR_HANDLE *out_h);
typedef void (__stdcall *blood_d3d12_gpu_desc_h_fn)(ID3D12DescriptorHeap *self, D3D12_GPU_DESCRIPTOR_HANDLE *out_h);
#undef ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart
#define ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(This, Out) \
    ((blood_d3d12_cpu_desc_h_fn)(void *)(This)->lpVtbl->GetCPUDescriptorHandleForHeapStart)((This), (Out))
#undef ID3D12DescriptorHeap_GetGPUDescriptorHandleForHeapStart
#define ID3D12DescriptorHeap_GetGPUDescriptorHandleForHeapStart(This, Out) \
    ((blood_d3d12_gpu_desc_h_fn)(void *)(This)->lpVtbl->GetGPUDescriptorHandleForHeapStart)((This), (Out))
#endif
