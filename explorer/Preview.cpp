#include "Decode.h"
#include <shobjidl.h>
#include <propsys.h>
#include <ocidl.h>
#include <commctrl.h>
#include <algorithm>
#include <new>
#include <utility>

#pragma comment(lib, "Comctl32.lib")

namespace
{

HRESULT LastErrorOrFailure() noexcept
{
    const DWORD error = GetLastError();
    return error ? HRESULT_FROM_WIN32(error) : E_FAIL;
}

int Extent(LONG start, LONG end) noexcept
{
    return static_cast<int>(std::clamp<LONGLONG>(LONGLONG(end) - start, 0, 32767));
}

// This is an apartment-threaded object. The host supplies the stream, so the
// preview can run in the default low-integrity prevhost without opening paths.
class Preview final : public IPreviewHandler,
                      public IInitializeWithStream,
                      public IObjectWithSite,
                      public IPreviewHandlerVisuals
{
    static constexpr UINT_PTR resizeTimer = 1;
    LONG refs_ = 1;
    IUnknown* site_ = nullptr;
    IStream* stream_ = nullptr;
    HWND parent_ = nullptr;
    HWND child_ = nullptr;
    RECT bounds_{};
    COLORREF background_ = GetSysColor(COLOR_WINDOW);
    HBITMAP image_ = nullptr;
    int width_ = 0, height_ = 0;
    int requestedWidth_ = 0, requestedHeight_ = 0;
    unsigned generation_ = 0;

    ~Preview()
    {
        Unload();
        if (site_)
            site_->Release();
        InterlockedDecrement(&g_objects);
    }

    HRESULT Decode(int width, int height) noexcept
    {
        if (!stream_)
            return E_UNEXPECTED;
        // A shell host may send a zero-sized rectangle while laying out its
        // panes. Keep a usable initial preview in this case.
        width = std::clamp(width, 512, 4096);
        height = std::clamp(height, 512, 4096);
        if (image_ && width <= requestedWidth_ && height <= requestedHeight_)
            return S_OK;
        if (image_ && (width <= width_ || height <= height_))
            return S_OK;

        const unsigned ticket = ++generation_;
        IStream* input = stream_;
        input->AddRef();
        HBITMAP next = nullptr;
        HRESULT hr = DecodeArw(input, static_cast<UINT>(width), static_cast<UINT>(height), true, &next);
        input->Release();
        // Calls on a marshalled stream may reenter this apartment.
        if (ticket != generation_)
            hr = E_ABORT;
        BITMAP info{};
        if (SUCCEEDED(hr) &&
            (!next || !GetObjectW(next, sizeof(info), &info) || info.bmWidth <= 0 || info.bmHeight <= 0))
            hr = E_FAIL;
        if (FAILED(hr))
        {
            if (next)
                DeleteObject(next);
            return hr;
        }
        if (image_)
            DeleteObject(image_);
        image_ = next;
        width_ = info.bmWidth;
        height_ = info.bmHeight;
        requestedWidth_ = width;
        requestedHeight_ = height;
        return S_OK;
    }

    void Paint(HWND window, HDC dc) const noexcept
    {
        RECT rect{};
        if (!dc || !GetClientRect(window, &rect) || IsRectEmpty(&rect))
            return;
        const int state = SaveDC(dc);
        SetDCBrushColor(dc, background_);
        FillRect(dc, &rect, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
        if (image_)
        {
            const HDC src = CreateCompatibleDC(dc);
            if (src)
            {
                const HGDIOBJ previous = SelectObject(src, image_);
                if (previous)
                {
                    int w = rect.right, h = rect.bottom;
                    if (LONGLONG(w) * height_ > LONGLONG(h) * width_)
                        w = std::max(1, MulDiv(h, width_, height_));
                    else
                        h = std::max(1, MulDiv(w, height_, width_));
                    SetStretchBltMode(dc, HALFTONE);
                    SetBrushOrgEx(dc, 0, 0, nullptr);
                    StretchBlt(dc, (rect.right - w) / 2, (rect.bottom - h) / 2, w, h, src, 0, 0, width_,
                               height_, SRCCOPY);
                    SelectObject(src, previous);
                }
                DeleteDC(src);
            }
        }
        if (state)
            RestoreDC(dc, state);
    }

    static LRESULT CALLBACK OnMessage(HWND window, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id,
                                      DWORD_PTR data) noexcept
    {
        auto* self = reinterpret_cast<Preview*>(data);
        switch (msg)
        {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            self->Paint(window, BeginPaint(window, &ps));
            EndPaint(window, &ps);
            return 0;
        }
        case WM_PRINTCLIENT:
            self->Paint(window, reinterpret_cast<HDC>(wp));
            return 0;
        case WM_SIZE:
            // Stretch immediately. Defer any larger decode until dragging stops.
            InvalidateRect(window, nullptr, FALSE);
            SetTimer(window, resizeTimer, 180, nullptr);
            return 0;
        case WM_TIMER:
            if (wp == resizeTimer)
            {
                KillTimer(window, resizeTimer);
                RECT r{};
                if (GetClientRect(window, &r) && !IsRectEmpty(&r))
                {
                    self->AddRef();
                    if (SUCCEEDED(self->Decode(r.right, r.bottom)) && self->child_ == window)
                        InvalidateRect(window, nullptr, FALSE);
                    self->Release();
                }
                return 0;
            }
            break;
        case WM_LBUTTONDOWN:
            ::SetFocus(window);
            return 0;
        case WM_NCDESTROY:
            KillTimer(window, resizeTimer);
            RemoveWindowSubclass(window, OnMessage, id);
            if (window == self->child_)
                self->child_ = nullptr;
            break;
        }
        return DefSubclassProc(window, msg, wp, lp);
    }

    void ClosePane() noexcept
    {
        if (const HWND window = std::exchange(child_, nullptr))
        {
            KillTimer(window, resizeTimer);
            RemoveWindowSubclass(window, OnMessage, 1);
            DestroyWindow(window);
        }
    }

  public:
    Preview() noexcept { InterlockedIncrement(&g_objects); }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** out) override
    {
        if (!out)
            return E_POINTER;
        *out = nullptr;
        if (iid == __uuidof(IUnknown) || iid == __uuidof(IPreviewHandler))
            *out = static_cast<IPreviewHandler*>(this);
        else if (iid == __uuidof(IInitializeWithStream))
            *out = static_cast<IInitializeWithStream*>(this);
        else if (iid == __uuidof(IObjectWithSite))
            *out = static_cast<IObjectWithSite*>(this);
        else if (iid == __uuidof(IPreviewHandlerVisuals))
            *out = static_cast<IPreviewHandlerVisuals*>(this);
        else
            return E_NOINTERFACE;
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&refs_); }
    ULONG STDMETHODCALLTYPE Release() override
    {
        const LONG refs = InterlockedDecrement(&refs_);
        if (!refs)
            delete this;
        return static_cast<ULONG>(refs);
    }
    HRESULT STDMETHODCALLTYPE Initialize(IStream* stream, DWORD) override
    {
        if (!stream)
            return E_POINTER;
        if (stream_)
            return HRESULT_FROM_WIN32(ERROR_ALREADY_INITIALIZED);
        stream->AddRef();
        stream_ = stream;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE SetSite(IUnknown* site) override
    {
        if (site)
            site->AddRef();
        if (auto* prior = std::exchange(site_, site))
            prior->Release();
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetSite(REFIID iid, void** out) override
    {
        if (!out)
            return E_POINTER;
        *out = nullptr;
        return site_ ? site_->QueryInterface(iid, out) : E_FAIL;
    }
    HRESULT STDMETHODCALLTYPE SetWindow(HWND parent, const RECT* rect) override
    {
        if (!parent || !IsWindow(parent))
            return E_INVALIDARG;
        if (!rect)
            return E_POINTER;
        if (child_ && parent_ != parent && !SetParent(child_, parent))
            return LastErrorOrFailure();
        parent_ = parent;
        return SetRect(rect);
    }
    HRESULT STDMETHODCALLTYPE SetRect(const RECT* rect) override
    {
        if (!rect)
            return E_POINTER;
        bounds_ = *rect;
        if (child_ && !SetWindowPos(child_, nullptr, rect->left, rect->top, Extent(rect->left, rect->right),
                                    Extent(rect->top, rect->bottom), SWP_NOZORDER | SWP_NOACTIVATE))
            return LastErrorOrFailure();
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE DoPreview() override
    {
        if (!stream_ || !parent_ || !IsWindow(parent_))
            return E_UNEXPECTED;
        if (child_)
            return S_OK;
        const int w = Extent(bounds_.left, bounds_.right);
        const int h = Extent(bounds_.top, bounds_.bottom);
        HRESULT hr = Decode(w, h);
        if (FAILED(hr))
            return hr;
        // Subclass a system control only for its lifetime. A custom class
        // registered by a DLL could retain a WndProc after the DLL unloads.
        child_ = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_CLIPSIBLINGS | SS_NOTIFY, bounds_.left,
                                 bounds_.top, w, h, parent_, nullptr, g_module, nullptr);
        if (!child_)
            return LastErrorOrFailure();
        if (!SetWindowSubclass(child_, OnMessage, 1, reinterpret_cast<DWORD_PTR>(this)))
        {
            hr = LastErrorOrFailure();
            ClosePane();
            return hr;
        }
        ShowWindow(child_, SW_SHOWNOACTIVATE);
        InvalidateRect(child_, nullptr, FALSE);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE Unload() override
    {
        ++generation_;
        ClosePane();
        if (image_)
            DeleteObject(std::exchange(image_, nullptr));
        width_ = height_ = requestedWidth_ = requestedHeight_ = 0;
        if (auto* input = std::exchange(stream_, nullptr))
            input->Release();
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE SetFocus() override
    {
        if (!child_)
            return S_FALSE;
        ::SetFocus(child_);
        return GetFocus() == child_ ? S_OK : S_FALSE;
    }
    HRESULT STDMETHODCALLTYPE QueryFocus(HWND* focused) override
    {
        if (!focused)
            return E_POINTER;
        *focused = GetFocus();
        return *focused ? S_OK : S_FALSE;
    }
    HRESULT STDMETHODCALLTYPE TranslateAccelerator(MSG* msg) override
    {
        if (!msg)
            return E_POINTER;
        IPreviewHandlerFrame* frame = nullptr;
        if (FAILED(GetSite(IID_PPV_ARGS(&frame))))
            return S_FALSE;
        const HRESULT hr = frame->TranslateAccelerator(msg);
        frame->Release();
        return hr;
    }
    HRESULT STDMETHODCALLTYPE SetBackgroundColor(COLORREF color) override
    {
        background_ = (color & 0xff000000u) ? GetSysColor(COLOR_WINDOW) : color;
        if (child_)
            InvalidateRect(child_, nullptr, FALSE);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE SetFont(const LOGFONTW*) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE SetTextColor(COLORREF) override { return S_OK; }
};

} // namespace

HRESULT CreatePreview(REFIID riid, void** out) noexcept
{
    if (!out)
        return E_POINTER;
    *out = nullptr;
    auto* instance = new (std::nothrow) Preview();
    if (!instance)
        return E_OUTOFMEMORY;
    const HRESULT hr = instance->QueryInterface(riid, out);
    instance->Release();
    return hr;
}
