#include "Decode.h"
#include <thumbcache.h>
#include <propsys.h>
#include <wrl/client.h>
#include <new>
using Microsoft::WRL::ComPtr;

HINSTANCE g_module = nullptr;
volatile LONG g_objects = 0;

namespace
{
// Keep compatibility with files the stock Windows image thumbnail provider can open.
constexpr CLSID WindowsImageThumbnail = {
    0xc7657c4a, 0x9f68, 0x40fa, {0xa4, 0xdf, 0x96, 0xbc, 0x08, 0xeb, 0x35, 0x51}};
class Thumbnail final : public IThumbnailProvider, public IInitializeWithStream
{
    LONG refs_ = 1;
    ComPtr<IStream> stream_;

  public:
    Thumbnail() noexcept { InterlockedIncrement(&g_objects); }
    ~Thumbnail()
    {
        stream_.Reset();
        InterlockedDecrement(&g_objects);
    }
    IFACEMETHODIMP QueryInterface(REFIID iid, void** out) override
    {
        if (!out)
            return E_POINTER;
        *out = nullptr;
        if (iid == IID_IUnknown || iid == __uuidof(IThumbnailProvider))
            *out = static_cast<IThumbnailProvider*>(this);
        else if (iid == __uuidof(IInitializeWithStream))
            *out = static_cast<IInitializeWithStream*>(this);
        else
            return E_NOINTERFACE;
        AddRef();
        return S_OK;
    }
    IFACEMETHODIMP_(ULONG) AddRef() override { return InterlockedIncrement(&refs_); }
    IFACEMETHODIMP_(ULONG) Release() override
    {
        LONG n = InterlockedDecrement(&refs_);
        if (n == 0)
            delete this;
        return n;
    }
    IFACEMETHODIMP Initialize(IStream* stream, DWORD) override
    {
        if (!stream)
            return E_INVALIDARG;
        if (stream_)
            return HRESULT_FROM_WIN32(ERROR_ALREADY_INITIALIZED);
        stream_ = stream;
        return S_OK;
    }
    IFACEMETHODIMP GetThumbnail(UINT size, HBITMAP* bitmap, WTS_ALPHATYPE* alpha) override
    {
        if (!bitmap || !alpha)
            return E_POINTER;
        *bitmap = nullptr;
        *alpha = WTSAT_UNKNOWN;
        if (!stream_)
            return E_UNEXPECTED;
        if (!size || size > 8192)
            return E_INVALIDARG;
        HRESULT hr = DecodeArw(stream_.Get(), size, size, false, bitmap);
        if (SUCCEEDED(hr) && *bitmap)
        {
            *alpha = WTSAT_RGB;
            return S_OK;
        }
        ComPtr<IInitializeWithStream> init;
        ComPtr<IThumbnailProvider> stock;
        if (SUCCEEDED(CoCreateInstance(WindowsImageThumbnail, nullptr, CLSCTX_INPROC_SERVER,
                                       IID_PPV_ARGS(&init))) &&
            SUCCEEDED(stream_->Seek({}, STREAM_SEEK_SET, nullptr)) &&
            SUCCEEDED(init->Initialize(stream_.Get(), STGM_READ)) && SUCCEEDED(init.As(&stock)))
            return stock->GetThumbnail(size, bitmap, alpha);
        return FAILED(hr) ? hr : E_FAIL;
    }
};

class Factory final : public IClassFactory
{
    LONG refs_ = 1;
    const bool preview_;

  public:
    explicit Factory(bool preview) noexcept : preview_(preview) { InterlockedIncrement(&g_objects); }
    ~Factory() { InterlockedDecrement(&g_objects); }
    IFACEMETHODIMP QueryInterface(REFIID iid, void** out) override
    {
        if (!out)
            return E_POINTER;
        *out = nullptr;
        if (iid != IID_IUnknown && iid != IID_IClassFactory)
            return E_NOINTERFACE;
        *out = static_cast<IClassFactory*>(this);
        AddRef();
        return S_OK;
    }
    IFACEMETHODIMP_(ULONG) AddRef() override { return InterlockedIncrement(&refs_); }
    IFACEMETHODIMP_(ULONG) Release() override
    {
        LONG n = InterlockedDecrement(&refs_);
        if (n == 0)
            delete this;
        return n;
    }
    IFACEMETHODIMP CreateInstance(IUnknown* outer, REFIID iid, void** out) override
    {
        if (!out)
            return E_POINTER;
        *out = nullptr;
        if (outer)
            return CLASS_E_NOAGGREGATION;
        if (preview_)
            return CreatePreview(iid, out);
        auto t = new (std::nothrow) Thumbnail();
        if (!t)
            return E_OUTOFMEMORY;
        const HRESULT hr = t->QueryInterface(iid, out);
        t->Release();
        return hr;
    }
    IFACEMETHODIMP LockServer(BOOL lock) override
    {
        if (lock)
            InterlockedIncrement(&g_objects);
        else
            InterlockedDecrement(&g_objects);
        return S_OK;
    }
};
} // namespace
BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
        g_module = h;
    return TRUE;
}
STDAPI DllGetClassObject(REFCLSID cls, REFIID iid, void** out)
{
    if (!out)
        return E_POINTER;
    *out = nullptr;
    if (cls != CLSID_ArwThumb && cls != CLSID_ArwPreview)
        return CLASS_E_CLASSNOTAVAILABLE;
    auto f = new (std::nothrow) Factory(cls == CLSID_ArwPreview);
    if (!f)
        return E_OUTOFMEMORY;
    const HRESULT hr = f->QueryInterface(iid, out);
    f->Release();
    return hr;
}
STDAPI DllCanUnloadNow()
{
    return InterlockedCompareExchange(&g_objects, 0, 0) == 0 ? S_OK : S_FALSE;
}
