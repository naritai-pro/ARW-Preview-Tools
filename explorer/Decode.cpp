#include "Decode.h"

#include <wincodec.h>
#include <wrl/client.h>
#include <algorithm>
#include <cstring>
#include <memory>
#include <new>

namespace
{
using Microsoft::WRL::ComPtr;

// Little-endian classic TIFF only. Do not cast unaligned EXIF data to structs.
UINT Read16(const BYTE* p) noexcept
{
    return p[0] | (static_cast<UINT>(p[1]) << 8);
}
UINT Read32(const BYTE* p) noexcept
{
    return Read16(p) | (Read16(p + 2) << 16);
}

struct Input
{
    IStream* stream;
    ULONGLONG size;

    bool Contains(ULONGLONG offset, UINT length) const noexcept
    {
        return offset <= size && length <= size - offset;
    }
    bool Read(ULONGLONG offset, void* data, UINT length) const noexcept
    {
        if (!Contains(offset, length))
            return false;
        LARGE_INTEGER pos{};
        pos.QuadPart = static_cast<LONGLONG>(offset);
        ULONG read = 0;
        return SUCCEEDED(stream->Seek(pos, STREAM_SEEK_SET, nullptr)) &&
               SUCCEEDED(stream->Read(data, length, &read)) && read == length;
    }
};

struct Directory
{
    UINT jpeg = 0, bytes = 0, next = 0, orientation = 1;
    UINT make = 0, subIfd = 0;
};

bool ReadDirectory(const Input& input, UINT offset, Directory& out) noexcept
{
    constexpr UINT maxEntries = 256;
    BYTE data[12 * maxEntries + 4];
    if (offset < 8 || !input.Read(offset, data, 2))
        return false;
    const UINT count = Read16(data);
    if (!count || count > maxEntries || !input.Read(offset + 2ull, data, 12 * count + 4))
        return false;
    out.next = Read32(data + count * 12);
    for (UINT i = 0; i < count; ++i)
    {
        const BYTE* entry = data + i * 12;
        const UINT tag = Read16(entry), type = Read16(entry + 2);
        const UINT n = Read32(entry + 4), value = Read32(entry + 8);
        if (type == 4 && n == 1)
        {
            if (tag == 0x0201)
                out.jpeg = value;
            if (tag == 0x0202)
                out.bytes = value;
            if (tag == 0x014A)
                out.subIfd = value;
        }
        else if (tag == 0x0112 && type == 3 && n == 1)
        {
            out.orientation = Read16(entry + 8);
        }
        else if (tag == 0x010F && type == 2 && n >= 5 && n <= 64)
        {
            out.make = value;
        }
    }
    return true;
}

// Hand only the selected range to Microsoft's JPEG decoder. The RAW pixels
// never enter a WIC decoder. Retain the buffer until the frame is released.
struct Jpeg
{
    std::unique_ptr<BYTE[]> buffer;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    UINT width = 0, height = 0;

    HRESULT Open(IWICImagingFactory* factory, const Input& input, const Directory& dir, bool large) noexcept
    {
        const UINT length = dir.bytes;
        const UINT limit = (large ? 48u : 8u) * 1024 * 1024;
        if (dir.jpeg < 8 || length < 16 || length > limit || !input.Contains(dir.jpeg, length))
            return WINCODEC_ERR_BADIMAGE;
        buffer.reset(new (std::nothrow) BYTE[length]);
        if (!buffer)
            return E_OUTOFMEMORY;
        if (!input.Read(dir.jpeg, buffer.get(), length))
            return STG_E_READFAULT;
        if (buffer[0] != 0xff || buffer[1] != 0xd8 || buffer[2] != 0xff || buffer[length - 2] != 0xff ||
            buffer[length - 1] != 0xd9)
            return WINCODEC_ERR_BADIMAGE;

        HRESULT hr = factory->CreateStream(&stream);
        if (SUCCEEDED(hr))
            hr = stream->InitializeFromMemory(buffer.get(), length);
        if (SUCCEEDED(hr))
            hr =
                CoCreateInstance(CLSID_WICJpegDecoder, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&decoder));
        if (SUCCEEDED(hr))
            hr = decoder->Initialize(stream.Get(), WICDecodeMetadataCacheOnDemand);
        if (SUCCEEDED(hr))
            hr = decoder->GetFrame(0, &frame);
        if (SUCCEEDED(hr))
            hr = frame->GetSize(&width, &height);
        if (FAILED(hr))
            return hr;
        if (!width || !height || width > 16384 || height > 16384 ||
            width * height > (large ? 80000000u : 12000000u))
            return WINCODEC_ERR_BADIMAGE;
        return S_OK;
    }
};

HRESULT Transform(IWICImagingFactory* factory, ComPtr<IWICBitmapSource>& source,
                  WICBitmapTransformOptions operation) noexcept
{
    ComPtr<IWICBitmapFlipRotator> rotator;
    HRESULT hr = factory->CreateBitmapFlipRotator(&rotator);
    if (SUCCEEDED(hr))
        hr = rotator->Initialize(source.Get(), operation);
    if (SUCCEEDED(hr))
        source = rotator;
    return hr;
}

// The requested box has already been mapped into the camera's orientation.
HRESULT Render(IWICImagingFactory* factory, const Jpeg& jpeg, UINT maxWidth, UINT maxHeight, UINT orientation,
               HBITMAP* result) noexcept
{
    const double scale = std::min({1.0, double(maxWidth) / jpeg.width, double(maxHeight) / jpeg.height});
    ComPtr<IWICBitmapSource> source = jpeg.frame;
    HRESULT hr = S_OK;
    if (scale < 1.0)
    {
        const UINT w = std::max(1u, static_cast<UINT>(jpeg.width * scale + 0.5));
        const UINT h = std::max(1u, static_cast<UINT>(jpeg.height * scale + 0.5));
        ComPtr<IWICBitmapScaler> scaler;
        hr = factory->CreateBitmapScaler(&scaler);
        if (SUCCEEDED(hr))
            hr = scaler->Initialize(source.Get(), w, h, WICBitmapInterpolationModeFant);
        if (FAILED(hr))
            return hr;
        source = scaler;
    }
    // Resize before rotating to avoid a full sensor-sized rotation buffer.
    constexpr WICBitmapTransformOptions transforms[] = {
        WICBitmapTransformRotate0,      WICBitmapTransformFlipHorizontal, WICBitmapTransformRotate180,
        WICBitmapTransformFlipVertical, WICBitmapTransformRotate90,       WICBitmapTransformRotate90,
        WICBitmapTransformRotate90,     WICBitmapTransformRotate270};
    if (orientation != 1)
    {
        // WIC rotates by reading columns/backwards. Cache the scaled pixels once
        // to avoid restarting the sequential JPEG decoder for each scan line.
        ComPtr<IWICBitmap> pixels;
        hr = factory->CreateBitmapFromSource(source.Get(), WICBitmapCacheOnLoad, &pixels);
        if (FAILED(hr))
            return hr;
        source = pixels;
        hr = Transform(factory, source, transforms[orientation - 1]);
        if (FAILED(hr))
            return hr;
        if (orientation == 5 || orientation == 7)
        {
            hr = Transform(factory, source,
                           orientation == 5 ? WICBitmapTransformFlipHorizontal
                                            : WICBitmapTransformFlipVertical);
            if (FAILED(hr))
                return hr;
        }
    }
    ComPtr<IWICFormatConverter> converter;
    hr = factory->CreateFormatConverter(&converter);
    if (SUCCEEDED(hr))
        hr = converter->Initialize(source.Get(), GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone,
                                   nullptr, 0.0, WICBitmapPaletteTypeCustom);
    UINT width = 0, height = 0;
    if (SUCCEEDED(hr))
        hr = converter->GetSize(&width, &height);
    if (FAILED(hr))
        return hr;
    if (orientation >= 5)
        std::swap(maxWidth, maxHeight);
    if (!width || !height || width > maxWidth || height > maxHeight)
        return WINCODEC_ERR_BADIMAGE;
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = static_cast<LONG>(width);
    info.bmiHeader.biHeight = -static_cast<LONG>(height);
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP bitmap = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!bitmap)
        return E_OUTOFMEMORY;
    hr = converter->CopyPixels(nullptr, width * 4, width * height * 4, static_cast<BYTE*>(bits));
    if (FAILED(hr))
    {
        DeleteObject(bitmap);
        return hr;
    }
    *result = bitmap;
    return S_OK;
}

HRESULT Decode(const Input& input, UINT width, UINT height, bool highQuality, HBITMAP* result) noexcept
{
    BYTE header[8], make[5];
    Directory primary;
    if (!input.Read(0, header, 8) || Read32(header) != 0x002a4949 ||
        !ReadDirectory(input, Read32(header + 4), primary) || !primary.make ||
        !input.Read(primary.make, make, 5) || std::memcmp(make, "SONY", 5) != 0 || primary.subIfd < 8 ||
        !input.Contains(primary.subIfd, 2) || primary.orientation < 1 || primary.orientation > 8)
        return WINCODEC_ERR_UNKNOWNIMAGEFORMAT;
    if (primary.orientation >= 5)
        std::swap(width, height);
    ComPtr<IWICImagingFactory> factory;
    HRESULT hr =
        CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
    if (FAILED(hr))
        return hr;
    Jpeg normal;
    hr = normal.Open(factory.Get(), input, primary, false);
    // IFD0 contains the preview, IFD1 the tiny thumbnail, IFD2 the large JPEG.
    // Follow just two links and use the exact TIFF offsets, never scan for JPEGs.
    if (highQuality && (FAILED(hr) || (width > normal.width && height > normal.height)))
    {
        Directory thumb, large;
        Jpeg detail;
        if (ReadDirectory(input, primary.next, thumb) && ReadDirectory(input, thumb.next, large) &&
            large.jpeg != primary.jpeg && SUCCEEDED(detail.Open(factory.Get(), input, large, true)) &&
            (FAILED(hr) || (detail.width > normal.width && detail.height > normal.height)) &&
            SUCCEEDED(Render(factory.Get(), detail, width, height, primary.orientation, result)))
            return S_OK;
    }
    if (FAILED(hr))
        return hr;
    return Render(factory.Get(), normal, width, height, primary.orientation, result);
}
} // namespace

HRESULT DecodeArw(IStream* stream, UINT maxWidth, UINT maxHeight, bool highQuality, HBITMAP* result) noexcept
{
    if (!result)
        return E_POINTER;
    *result = nullptr;
    if (!stream || !maxWidth || !maxHeight)
        return E_INVALIDARG;
    STATSTG stat{};
    HRESULT hr = stream->Stat(&stat, STATFLAG_NONAME);
    if (FAILED(hr))
        return hr;
    ULARGE_INTEGER old{};
    hr = stream->Seek({}, STREAM_SEEK_CUR, &old);
    if (FAILED(hr))
        return hr;
    // Bound even an invalid caller's request to a 100 MiB output DIB.
    hr = Decode({stream, stat.cbSize.QuadPart}, std::min(maxWidth, 5120u), std::min(maxHeight, 5120u),
                highQuality, result);
    LARGE_INTEGER restore{};
    restore.QuadPart = static_cast<LONGLONG>(old.QuadPart);
    stream->Seek(restore, STREAM_SEEK_SET, nullptr);
    return hr;
}
