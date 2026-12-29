#include "Bridge.h"
#include <cstring>
#include <memory>
#include <new>

namespace
{
// The ARW directories are little-endian TIFF. JPEG segment lengths are big-endian.
UINT Word(const BYTE* p) noexcept
{
    return p[0] | (UINT(p[1]) << 8);
}
UINT Dword(const BYTE* p) noexcept
{
    return Word(p) | (Word(p + 2) << 16);
}
UINT BigWord(const BYTE* p) noexcept
{
    return (UINT(p[0]) << 8) | p[1];
}

struct Source
{
    HANDLE file;
    ULONGLONG size;

    bool Contains(ULONGLONG offset, UINT count) const noexcept
    {
        return offset <= size && count <= size - offset;
    }
    bool Read(ULONGLONG offset, BYTE* destination, DWORD count) const noexcept
    {
        if (!Contains(offset, count))
            return false;
        LARGE_INTEGER pos{};
        pos.QuadPart = static_cast<LONGLONG>(offset);
        DWORD got = 0;
        return SetFilePointerEx(file, pos, nullptr, FILE_BEGIN) &&
               ReadFile(file, destination, count, &got, nullptr) && got == count;
    }
};

struct Directory
{
    UINT start = 0, bytes = 0, next = 0, make = 0, raw = 0, orientation = 1;
};

bool ReadDirectory(const Source& src, UINT offset, Directory& dir) noexcept
{
    constexpr UINT limit = 256;
    BYTE data[limit * 12 + 4];
    if (offset < 8 || !src.Read(offset, data, 2))
        return false;
    const UINT count = Word(data);
    if (!count || count > limit || !src.Read(offset + 2ull, data, 12 * count + 4))
        return false;
    for (UINT i = 0; i < count; ++i)
    {
        const BYTE* item = data + i * 12;
        const UINT tag = Word(item), type = Word(item + 2);
        const UINT n = Dword(item + 4), value = Dword(item + 8);
        if (type == 4 && n == 1)
        {
            if (tag == 0x0201)
                dir.start = value;
            if (tag == 0x0202)
                dir.bytes = value;
            if (tag == 0x014a)
                dir.raw = value;
        }
        else if (type == 3 && n == 1 && tag == 0x0112)
        {
            dir.orientation = Word(item + 8);
        }
        else if (type == 2 && n >= 5 && n <= 64 && tag == 0x010f)
        {
            dir.make = value;
        }
    }
    dir.next = Dword(data + 12 * count);
    return true;
}

struct Image
{
    std::unique_ptr<BYTE[]> data;
    UINT size = 0, width = 0, height = 0;

    // Inspect bounded marker segments only up to SOS. No decompression or
    // recompression. Drop old EXIF APP1 blocks so the orientation is unambiguous.
    bool Read(const Source& src, const Directory& dir, UINT maxBytes) noexcept
    {
        const UINT length = dir.bytes;
        if (dir.start < 8 || length < 32 || length > maxBytes || !src.Contains(dir.start, length))
            return false;
        data.reset(new (std::nothrow) BYTE[length]);
        BYTE* p = data.get();
        if (!p || !src.Read(dir.start, p, length) || BigWord(p) != 0xffd8 ||
            BigWord(p + length - 2) != 0xffd9)
            return false;

        UINT pos = 2, writePos = 2;
        for (UINT segment = 0; segment < 512 && pos < length - 2; ++segment)
        {
            const UINT start = pos;
            if (p[pos] != 0xff)
                return false;
            while (pos < length && p[pos] == 0xff)
                ++pos;
            if (length - pos < 3)
                return false;
            const BYTE marker = p[pos++];
            if (marker == 0 || marker == 1 || (marker >= 0xd0 && marker <= 0xd9))
                return false;
            const UINT count = BigWord(p + pos);
            if (count < 2 || count > length - pos - 2)
                return false;
            const bool exif = marker == 0xe1 && count >= 8 && std::memcmp(p + pos + 2, "Exif\0\0", 6) == 0;
            if (marker == 0xc0 || marker == 0xc1 || marker == 0xc2)
            {
                if (width || count < 11 || p[pos + 2] != 8)
                    return false;
                const UINT channels = p[pos + 7];
                if (!channels || channels > 4 || count != 8 + 3 * channels)
                    return false;
                height = BigWord(p + pos + 3);
                width = BigWord(p + pos + 5);
                if (!width || !height || width > 16384 || height > 16384 || width * height > 120000000u)
                    return false;
            }
            if (marker == 0xda)
            {
                if (!width || count < 8 || count != 6u + 2u * p[pos + 2] || pos + count >= length - 2)
                    return false;
                if (writePos != start)
                    std::memmove(p + writePos, p + start, length - start);
                size = writePos + (length - start);
                return true;
            }
            pos += count;
            if (!exif)
            {
                if (writePos != start)
                    std::memmove(p + writePos, p + start, pos - start);
                writePos += pos - start;
            }
        }
        return false;
    }
};

HRESULT WriteBytes(HANDLE output, const BYTE* bytes, DWORD count) noexcept
{
    DWORD done = 0;
    if (!WriteFile(output, bytes, count, &done, nullptr))
        return HRESULT_FROM_WIN32(GetLastError());
    return done == count ? S_OK : STG_E_WRITEFAULT;
}
} // namespace

// S_OK denotes a full preview from IFD2. S_FALSE denotes the usable IFD0
// fallback. Dimensions are reported in the viewer's display orientation.
HRESULT ExtractArw(HANDLE input, HANDLE output, UINT* width, UINT* height) noexcept
{
    if (!width || !height)
        return E_POINTER;
    *width = *height = 0;
    if (input == output || !input || !output || input == INVALID_HANDLE_VALUE ||
        output == INVALID_HANDLE_VALUE)
        return E_INVALIDARG;
    LARGE_INTEGER length{}, outputSize{};
    if (!GetFileSizeEx(input, &length) || !GetFileSizeEx(output, &outputSize))
        return HRESULT_FROM_WIN32(GetLastError());
    if (length.QuadPart < 8 || outputSize.QuadPart != 0)
        return E_INVALIDARG;
    const Source src{input, static_cast<ULONGLONG>(length.QuadPart)};
    BYTE header[8], make[5];
    Directory primary, small, detail;
    if (!src.Read(0, header, sizeof header) || Dword(header) != 0x002a4949 ||
        !ReadDirectory(src, Dword(header + 4), primary) || primary.make < 8 ||
        !src.Read(primary.make, make, sizeof make) || std::memcmp(make, "SONY", 5) != 0 || primary.raw < 8 ||
        !src.Contains(primary.raw, 2) || primary.orientation < 1 || primary.orientation > 8)
        return HRESULT_FROM_WIN32(ERROR_BAD_FORMAT);

    // Sony IFD1 is the tiny thumbnail. Follow exactly two links, never a
    // free-form scan for byte patterns in RAW pixel or maker-note data.
    Image large, normal;
    const bool hasLarge = ReadDirectory(src, primary.next, small) && ReadDirectory(src, small.next, detail) &&
                          detail.start != primary.start && large.Read(src, detail, 64u * 1024 * 1024);
    const bool hasNormal = normal.Read(src, primary, 16u * 1024 * 1024);
    if (!hasLarge && !hasNormal)
        return HRESULT_FROM_WIN32(ERROR_INVALID_DATA);
    const bool best = hasLarge && (!hasNormal || large.width * large.height >= normal.width * normal.height);
    const Image& image = best ? large : normal;
    const BYTE prefix[] = {0xff,
                           0xd8,
                           0xff,
                           0xe1,
                           0,
                           34,
                           'E',
                           'x',
                           'i',
                           'f',
                           0,
                           0,
                           'I',
                           'I',
                           42,
                           0,
                           8,
                           0,
                           0,
                           0,
                           1,
                           0,
                           0x12,
                           1,
                           3,
                           0,
                           1,
                           0,
                           0,
                           0,
                           static_cast<BYTE>(primary.orientation),
                           0,
                           0,
                           0,
                           0,
                           0,
                           0,
                           0};
    if (!SetFilePointerEx(output, {}, nullptr, FILE_BEGIN))
        return HRESULT_FROM_WIN32(GetLastError());
    HRESULT hr = WriteBytes(output, prefix, sizeof prefix);
    if (SUCCEEDED(hr))
        hr = WriteBytes(output, image.data.get() + 2, image.size - 2);
    if (FAILED(hr))
        return hr;
    const bool portrait = primary.orientation >= 5;
    *width = portrait ? image.height : image.width;
    *height = portrait ? image.width : image.height;
    return best ? S_OK : S_FALSE;
}
