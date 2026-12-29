#include "Decode.h"
#include <shlobj.h>
#include <shlwapi.h>
#include <thumbcache.h>
#include <wrl/client.h>
#include <cstdio>
#include <cwchar>
#include <string>
#include <algorithm>
using Microsoft::WRL::ComPtr;
using GetFactory = HRESULT(WINAPI*)(REFCLSID, REFIID, void**);
GetFactory getFactory;
bool verbose = true;
#define CHECK(call)                                                                                          \
    do                                                                                                       \
    {                                                                                                        \
        HRESULT h_ = (call);                                                                                 \
        if (FAILED(h_))                                                                                      \
        {                                                                                                    \
            printf("%s => %08lX\n", #call, h_);                                                              \
            return h_;                                                                                       \
        }                                                                                                    \
    } while (0)
template <class T> HRESULT make(REFCLSID cls, T** p)
{
    ComPtr<IClassFactory> cf;
    CHECK(getFactory(cls, IID_PPV_ARGS(&cf)));
    return cf->CreateInstance(nullptr, IID_PPV_ARGS(p));
}
HRESULT imageInfo(HBITMAP b, UINT maxSize)
{
    BITMAP info{};
    if (!b || !GetObjectW(b, sizeof info, &info))
        return E_FAIL;
    if (verbose)
        printf(" %ldx%ld %ubpp", info.bmWidth, info.bmHeight, info.bmBitsPixel);
    return info.bmWidth > 0 && info.bmHeight > 0 && std::max(info.bmWidth, info.bmHeight) <= LONG(maxSize)
               ? S_OK
               : E_FAIL;
}
HRESULT thumb(PCWSTR name, bool direct)
{
    ComPtr<IThumbnailProvider> provider;
    ComPtr<IStream> file;
    if (direct)
    {
        ComPtr<IInitializeWithStream> init;
        CHECK(make(CLSID_ArwThumb, init.GetAddressOf()));
        CHECK(SHCreateStreamOnFileEx(name, STGM_READ | STGM_SHARE_DENY_NONE, 0, FALSE, nullptr, &file));
        CHECK(init->Initialize(file.Get(), STGM_READ));
        CHECK(init.As(&provider));
    }
    else
    {
        ComPtr<IShellItem> item;
        CHECK(SHCreateItemFromParsingName(name, nullptr, IID_PPV_ARGS(&item)));
        CHECK(item->BindToHandler(nullptr, BHID_ThumbnailHandler, IID_PPV_ARGS(&provider)));
    }
    HBITMAP bitmap = nullptr;
    WTS_ALPHATYPE alpha{};
    CHECK(provider->GetThumbnail(256, &bitmap, &alpha));
    HRESULT hr = imageInfo(bitmap, 256);
    DeleteObject(bitmap);
    return hr;
}
HRESULT cacheThumb(PCWSTR name, bool prime)
{
    ComPtr<IShellItem> item;
    ComPtr<IThumbnailCache> cache;
    ComPtr<ISharedBitmap> shared;
    CHECK(SHCreateItemFromParsingName(name, nullptr, IID_PPV_ARGS(&item)));
    CHECK(CoCreateInstance(CLSID_LocalThumbnailCache, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&cache)));
    WTS_CACHEFLAGS flags{};
    CHECK(cache->GetThumbnail(item.Get(), 256, prime ? WTS_FORCEEXTRACTION : WTS_EXTRACTDONOTCACHE, &shared,
                              &flags, nullptr));
    SIZE sz{};
    CHECK(shared->GetSize(&sz));
    if (verbose)
        printf(" cache:%ldx%ld (flags %u)", sz.cx, sz.cy, unsigned(flags));
    if (sz.cx <= 0 || sz.cy <= 0)
        return E_FAIL;
    if (!prime)
    {
        ComPtr<IShellItemImageFactory> factory;
        CHECK(item.As(&factory));
        HBITMAP bm = nullptr;
        CHECK(factory->GetImage({96, 96}, SIIGBF_THUMBNAILONLY, &bm));
        HRESULT hr = imageInfo(bm, 96);
        DeleteObject(bm);
        return hr;
    }
    return S_OK;
}
HRESULT inspectWindow(HWND child, int w, int h)
{
    HDC dc = CreateCompatibleDC(nullptr);
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    DWORD* pixels = nullptr;
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, reinterpret_cast<void**>(&pixels), nullptr, 0);
    if (!bm || !pixels)
    {
        DeleteDC(dc);
        return E_FAIL;
    }
    HGDIOBJ old = SelectObject(dc, bm);
    SendMessageW(child, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(dc), PRF_CLIENT);
    GdiFlush();
    size_t changed = 0;
    int x0 = w, y0 = h, x1 = 0, y1 = 0;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
        {
            DWORD rgb = pixels[y * w + x] & 0xffffff;
            if (rgb != 0xfe01fd && rgb != 0)
            {
                changed++;
                x0 = std::min(x0, x);
                x1 = std::max(x1, x);
                y0 = std::min(y0, y);
                y1 = std::max(y1, y);
            }
        }
    if (verbose)
        printf(" painted:%dx%d", x1 - x0 + 1, y1 - y0 + 1);
    SelectObject(dc, old);
    DeleteObject(bm);
    DeleteDC(dc);
    return changed > static_cast<size_t>(w * h / 30) ? S_OK : E_FAIL;
}
HRESULT preview(PCWSTR name, HWND host, bool remote, int size)
{
    ComPtr<IPreviewHandler> pane;
    ComPtr<IInitializeWithStream> init;
    ComPtr<IStream> file;
    if (remote)
    {
        wchar_t guid[128]{};
        DWORD n = ARRAYSIZE(guid);
        CHECK(AssocQueryStringW(ASSOCF_NONE, ASSOCSTR_SHELLEXTENSION, L".arw",
                                L"{8895b1c6-b41f-4c1c-a562-0d564250836f}", guid, &n));
        CLSID found{};
        CHECK(CLSIDFromString(guid, &found));
        if (found != CLSID_ArwPreview)
            return E_NOINTERFACE;
        CHECK(CoCreateInstance(found, nullptr, CLSCTX_LOCAL_SERVER, IID_PPV_ARGS(&pane)));
    }
    else
    {
        CHECK(make(CLSID_ArwPreview, pane.GetAddressOf()));
    }
    CHECK(pane.As(&init));
    CHECK(SHCreateStreamOnFileEx(name, STGM_READ | STGM_SHARE_DENY_NONE, 0, FALSE, nullptr, &file));
    CHECK(init->Initialize(file.Get(), STGM_READ));
    RECT r{0, 0, size, size};
    CHECK(pane->SetWindow(host, &r));
    ComPtr<IPreviewHandlerVisuals> style;
    if (SUCCEEDED(pane.As(&style)))
        style->SetBackgroundColor(RGB(254, 1, 253));
    CHECK(pane->DoPreview());
    HWND child = GetWindow(host, GW_CHILD);
    HRESULT hr = IsWindow(child) ? S_OK : E_FAIL;
    if (SUCCEEDED(hr))
    {
        DWORD pid = 0;
        GetWindowThreadProcessId(child, &pid);
        if (remote)
        {
            printf(" preview host pid:%lu", pid);
            if (pid == GetCurrentProcessId())
                hr = E_FAIL;
        }
        else
            hr = inspectWindow(child, size, size);
        r.right = 320;
        r.bottom = 720;
        CHECK(pane->SetRect(&r));
        if (!remote && SUCCEEDED(hr))
            hr = inspectWindow(child, 320, 720);
    }
    CHECK(pane->Unload());
    if (IsWindow(child))
        return E_UNEXPECTED;
    return hr;
}
int wmain(int argc, wchar_t** argv)
{
    if (argc < 3)
    {
        puts("Check local|shell|batch|prime|large <one or more ARW files>");
        return 2;
    }
    if (FAILED(OleInitialize(nullptr)))
        return 2;
    std::wstring mode = argv[1];
    const bool local = mode == L"local" || mode == L"batch" || mode == L"large";
    verbose = (mode != L"batch" && mode != L"prime");
    HMODULE dll = nullptr;
    if (local)
    {
        wchar_t path[MAX_PATH]{};
        GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
        PathRemoveFileSpecW(path);
        PathAppendW(path, L"ArwShell.dll");
        dll = LoadLibraryExW(path, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32 | LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR);
        if (!dll)
        {
            printf("LoadLibrary %ld\n", GetLastError());
            return 2;
        }
        auto proc = GetProcAddress(dll, "DllGetClassObject");
        memcpy(&getFactory, &proc, sizeof proc);
        if (!getFactory)
            return 2;
    }
    HWND host =
        CreateWindowExW(0, L"STATIC", L"", WS_POPUP, 0, 0, 2304, 2304, nullptr, nullptr, nullptr, nullptr);
    int failures = 0;
    auto start = GetTickCount64();
    for (int i = 2; i < argc; i++)
    {
        if (verbose)
            printf("%ls:", PathFindFileNameW(argv[i]));
        bool ok = true;
        if (mode == L"prime")
            ok = SUCCEEDED(cacheThumb(argv[i], true));
        else
        {
            if (FAILED(thumb(argv[i], local)))
                ok = false;
            if (!local && FAILED(cacheThumb(argv[i], false)))
                ok = false;
            if (verbose && FAILED(preview(argv[i], host, !local, mode == L"large" ? 2200 : 640)))
                ok = false;
        }
        if (!ok)
        {
            printf(" FAILED %ls", PathFindFileNameW(argv[i]));
            failures++;
        }
        if (verbose || !ok)
            puts("");
    }
    if (dll)
    {
        using CanUnload = HRESULT(WINAPI*)();
        auto proc = GetProcAddress(dll, "DllCanUnloadNow");
        CanUnload unload = nullptr;
        memcpy(&unload, &proc, sizeof proc);
        if (!unload || unload() != S_OK)
        {
            puts("Unexpected outstanding references.");
            failures++;
        }
        else
            FreeLibrary(dll);
    }
    DestroyWindow(host);
    OleUninitialize();
    printf("Total %d, failures %d, %llu ms\n", argc - 2, failures, GetTickCount64() - start);
    return failures ? 1 : 0;
}
