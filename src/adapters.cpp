#include "app.h"
#include <dxgi1_2.h>
#include <cwchar>
#include <cwctype>

static bool contains(const wchar_t *text, const wchar_t *part) {
    if (!text || !part) return false;
    for (const wchar_t *start = text; *start; ++start) {
        size_t i = 0;
        while (part[i] && start[i] &&
               towlower(start[i]) == towlower(part[i])) i++;
        if (!part[i]) return true;
    }
    return false;
}

static GpuKind classify(const DXGI_ADAPTER_DESC1 &desc) {
    const wchar_t *name = desc.Description;

    if (desc.VendorId == 0x10DE ||
        contains(name, L"GTX") || contains(name, L"RTX") ||
        contains(name, L"Quadro") || contains(name, L"Radeon RX") ||
        (desc.DedicatedVideoMemory > 0 && contains(name, L"Intel Arc")))
        return GPU_KIND_DISCRETE;

    if (desc.DedicatedVideoMemory == 0 ||
        contains(name, L"UHD Graphics") || contains(name, L"HD Graphics") ||
        contains(name, L"Iris") || contains(name, L"Radeon(TM) Graphics") ||
        contains(name, L"Radeon 6") || contains(name, L"Radeon 7") ||
        contains(name, L"Vega"))
        return GPU_KIND_INTEGRATED;

    if (desc.DedicatedVideoMemory > 0)
        return GPU_KIND_DISCRETE;
    return GPU_KIND_UNKNOWN;
}

unsigned adapters_enumerate(GpuSnapshot *gpus, unsigned capacity) {
    if (!gpus || !capacity) return 0;

    IDXGIFactory1 *factory = nullptr;
    if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory1),
                                  reinterpret_cast<void **>(&factory))))
        return 0;

    unsigned count = 0;
    for (UINT index = 0; count < capacity; index++) {
        IDXGIAdapter1 *adapter = nullptr;
        if (factory->EnumAdapters1(index, &adapter) == DXGI_ERROR_NOT_FOUND)
            break;
        if (!adapter) continue;

        DXGI_ADAPTER_DESC1 desc = {};
        if (SUCCEEDED(adapter->GetDesc1(&desc)) &&
            !(desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) {
            GpuSnapshot &gpu = gpus[count++];
            gpu = {};
            gpu.vendor_id = desc.VendorId;
            gpu.kind = classify(desc);
            wcsncpy_s(gpu.name, desc.Description, _TRUNCATE);
        }
        adapter->Release();
    }

    factory->Release();
    return count;
}
