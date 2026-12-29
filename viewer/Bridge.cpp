#include "Bridge.h"
#include <shlobj.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <appmodel.h>
#include <bcrypt.h>
#include <filesystem>
#include <string>
#include <array>
#include <vector>
#include <algorithm>
#include <memory>

namespace
{
namespace fs = std::filesystem;
constexpr wchar_t title[] = L"ARW High Resolution Preview";
constexpr wchar_t photos[] = L"Microsoft.Windows.Photos_8wekyb3d8bbwe!App";
constexpr wchar_t suffix[] = L"_ARW.jpg";
struct File
{
    HANDLE handle = INVALID_HANDLE_VALUE;
    explicit File(HANDLE h) : handle(h) {}
    File(const File&) = delete;
    void close()
    {
        if (handle != INVALID_HANDLE_VALUE)
            CloseHandle(handle);
        handle = INVALID_HANDLE_VALUE;
    }
    ~File() { close(); }
};
struct Temp
{
    fs::path path;
    ~Temp()
    {
        if (!path.empty())
            DeleteFileW(path.c_str());
    }
};
HRESULT lastError()
{
    const auto e = GetLastError();
    return e ? HRESULT_FROM_WIN32(e) : E_FAIL;
}
bool directory(const fs::path& name, bool create = false)
{
    if (create && !CreateDirectoryW(name.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
        return false;
    const DWORD flags = GetFileAttributesW(name.c_str());
    return flags != INVALID_FILE_ATTRIBUTES &&
           (flags & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) == FILE_ATTRIBUTE_DIRECTORY;
}
bool ordinary(const fs::path& name)
{
    const DWORD flags = GetFileAttributesW(name.c_str());
    return flags != INVALID_FILE_ATTRIBUTES &&
           !(flags & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT));
}
fs::path cacheDir()
{
    PWSTR local = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local)))
        return {};
    std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> owned(local, &CoTaskMemFree);
    fs::path base = fs::path(local) / L"ArwPhotoBridge";
    fs::path cache = base / L"Cache";
    return directory(base, true) && directory(cache, true) ? cache : fs::path{};
}
// Content identity prevents a stale image when a camera reuses the same name.
// Only remove an unmodified cache entry that still matches its directory name.
std::wstring fingerprint(const fs::path& path)
{
    if (!ordinary(path))
        return {};
    File file(CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                          FILE_FLAG_SEQUENTIAL_SCAN | FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
    if (file.handle == INVALID_HANDLE_VALUE)
        return {};
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file.handle, &size) || size.QuadPart < 16 || size.QuadPart > 100ll * 1024 * 1024)
        return {};
    std::array<BYTE, 65536> block;
    BCRYPT_HASH_HANDLE h = nullptr;
    if (BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE, &h, nullptr, 0, nullptr, 0, 0) < 0)
        return {};
    std::array<BYTE, 32> digest{};
    bool ok = true;
    for (;;)
    {
        DWORD got = 0;
        if (!ReadFile(file.handle, block.data(), DWORD(block.size()), &got, nullptr))
        {
            ok = false;
            break;
        }
        if (!got)
            break;
        if (BCryptHashData(h, block.data(), got, 0) < 0)
        {
            ok = false;
            break;
        }
    }
    if (ok)
        ok = BCryptFinishHash(h, digest.data(), ULONG(digest.size()), 0) >= 0;
    BCryptDestroyHash(h);
    if (!ok)
        return {};
    const wchar_t digits[] = L"0123456789abcdef";
    std::wstring result;
    for (BYTE b : digest)
    {
        result += digits[b >> 4];
        result += digits[b & 15];
    }
    return result;
}

void trim(const fs::path& cache, const fs::path& keep, bool all)
{
    struct Entry
    {
        fs::path path;
        ULONGLONG time;
        ULONGLONG size;
    };
    std::vector<Entry> entries;
    ULONGLONG total = 0;
    FILETIME clock{};
    GetSystemTimeAsFileTime(&clock);
    const ULONGLONG now = (ULONGLONG(clock.dwHighDateTime) << 32) | clock.dwLowDateTime;
    constexpr ULONGLONG day = 86400ull * 10000000;
    for (const auto& sub : fs::directory_iterator(cache, fs::directory_options::skip_permission_denied))
    {
        const std::wstring key = sub.path().filename().wstring();
        if (key.size() != 64 || key.find_first_not_of(L"0123456789abcdef") != std::wstring::npos ||
            !directory(sub.path()))
            continue;
        for (const auto& file :
             fs::directory_iterator(sub.path(), fs::directory_options::skip_permission_denied))
        {
            const auto name = file.path().filename().wstring();
            if (name.size() <= wcslen(suffix) ||
                name.compare(name.size() - wcslen(suffix), wcslen(suffix), suffix))
                continue;
            WIN32_FILE_ATTRIBUTE_DATA a{};
            if (!GetFileAttributesExW(file.path().c_str(), GetFileExInfoStandard, &a) ||
                (a.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)))
                continue;
            const ULONGLONG size = (ULONGLONG(a.nFileSizeHigh) << 32) | a.nFileSizeLow;
            const ULONGLONG time =
                (ULONGLONG(a.ftLastWriteTime.dwHighDateTime) << 32) | a.ftLastWriteTime.dwLowDateTime;
            total += size;
            if (file.path() != keep)
                entries.push_back({file.path(), time, size});
        }
    }
    std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) { return a.time < b.time; });
    for (const auto& e : entries)
    {
        if (!all && (e.time > now || now - e.time < 600ull * 10000000 ||
                     (now - e.time < 7 * day && total <= 512ull * 1024 * 1024)))
            continue;
        const fs::path parent = e.path.parent_path();
        if (directory(parent) && fingerprint(e.path) == parent.filename().wstring() &&
            DeleteFileW(e.path.c_str()))
        {
            total -= e.size;
            RemoveDirectoryW(parent.c_str()); // only succeeds if already empty
        }
    }
}
// Resolve Photos' registered file class each time, including after Store updates.
// Select this app for this launch only. Do not change the user's JPEG default.
HRESULT activate(const fs::path& file)
{
    const bool jpeg = !_wcsicmp(file.extension().c_str(), L".jpg");
    HKEY list = nullptr;
    LSTATUS err = RegOpenKeyExW(HKEY_CLASSES_ROOT, jpeg ? L".jpg\\OpenWithProgids" : L".arw\\OpenWithProgids",
                                0, KEY_QUERY_VALUE, &list);
    if (err != ERROR_SUCCESS)
        return HRESULT_FROM_WIN32(err);
    wchar_t prog[256]{};
    bool found = false;
    for (DWORD i = 0; i < 512; ++i)
    {
        DWORD length = ARRAYSIZE(prog);
        LSTATUS status = RegEnumValueW(list, i, prog, &length, nullptr, nullptr, nullptr, nullptr);
        if (status == ERROR_NO_MORE_ITEMS)
            break;
        if (status != ERROR_SUCCESS || _wcsnicmp(prog, L"AppX", 4))
            continue;
        wchar_t subkey[300]{}, id[256]{};
        swprintf_s(subkey, L"%s\\shell\\open", prog);
        DWORD bytes = sizeof id;
        if (RegGetValueW(HKEY_CLASSES_ROOT, subkey, L"AppUserModelID", RRF_RT_REG_SZ, nullptr, id, &bytes) ==
                ERROR_SUCCESS &&
            !_wcsicmp(id, photos))
        {
            found = true;
            break;
        }
    }
    RegCloseKey(list);
    if (!found)
        return HRESULT_FROM_WIN32(ERROR_NO_ASSOCIATION);
    SHELLEXECUTEINFOW info{sizeof(SHELLEXECUTEINFOW)};
    info.fMask = SEE_MASK_CLASSNAME | SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
    info.lpClass = prog;
    info.lpVerb = L"open";
    info.lpFile = file.c_str();
    info.nShow = SW_SHOWNORMAL;
    return ShellExecuteExW(&info) ? S_OK : lastError();
}
HRESULT process(const fs::path& file, bool prepareOnly)
{
    if (_wcsicmp(file.extension().c_str(), L".arw"))
        return E_INVALIDARG;
    File input(CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
    if (input.handle == INVALID_HANDLE_VALUE)
        return lastError();
    auto cache = cacheDir();
    if (cache.empty())
        return E_ACCESSDENIED;
    GUID id{};
    if (FAILED(CoCreateGuid(&id)))
        return E_FAIL;
    wchar_t token[40]{};
    StringFromGUID2(id, token, 40);
    Temp temp{cache / (std::wstring(token) + L".tmp")};
    File out(CreateFileW(temp.path.c_str(), GENERIC_WRITE | GENERIC_READ, 0, nullptr, CREATE_NEW,
                         FILE_ATTRIBUTE_NORMAL, nullptr));
    if (out.handle == INVALID_HANDLE_VALUE)
        return lastError();
    UINT w = 0, h = 0;
    HRESULT extract = ExtractArw(input.handle, out.handle, &w, &h);
    input.close();
    out.close();
    if (FAILED(extract))
    {
        if (!prepareOnly && (extract == WINCODEC_ERR_UNKNOWNIMAGEFORMAT || extract == WINCODEC_ERR_BADIMAGE ||
                             extract == HRESULT_FROM_WIN32(ERROR_BAD_FORMAT) ||
                             extract == HRESULT_FROM_WIN32(ERROR_INVALID_DATA)))
            return activate(file);
        return extract;
    }
    const auto key = fingerprint(temp.path);
    if (key.empty())
        return E_FAIL;
    const fs::path dir = cache / key;
    if (!directory(dir, true))
        return E_ACCESSDENIED;
    std::wstring name = file.stem().wstring();
    if (name.size() > 90)
        name = L"Preview";
    auto target = dir / (name + suffix);
    if (ordinary(target) && fingerprint(target) == key)
    {
        // Reuse the captured preview. Never overwrite a copy edited in Photos.
        File touch(CreateFileW(target.c_str(), FILE_WRITE_ATTRIBUTES,
                               FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                               FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
        if (touch.handle != INVALID_HANDLE_VALUE)
        {
            FILETIME now{};
            GetSystemTimeAsFileTime(&now);
            SetFileTime(touch.handle, nullptr, nullptr, &now);
        }
    }
    else
    {
        if (GetFileAttributesW(target.c_str()) != INVALID_FILE_ATTRIBUTES)
            target = dir / (name + L"_" + std::wstring(token) + suffix);
        if (!MoveFileExW(temp.path.c_str(), target.c_str(), MOVEFILE_WRITE_THROUGH))
        {
            HRESULT moveError = lastError();
            if (fingerprint(target) != key)
                return moveError;
        }
        else
            temp.path.clear();
    }
    const HRESULT hr = prepareOnly ? extract : activate(target);
    if (!prepareOnly)
    {
        try
        {
            trim(cache, target, false);
        }
        catch (...)
        {
        }
    }
    return hr;
}
#include "Gallery.inl"
HRESULT run()
{
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv)
        return lastError();
    std::unique_ptr<LPWSTR, decltype(&LocalFree)> args(argv, &LocalFree);
    if (argc == 2 && !wcscmp(argv[1], L"--clear-cache"))
    {
        auto cache = cacheDir();
        if (cache.empty())
            return E_ACCESSDENIED;
        trim(cache, {}, true);
        cleanAlbums(cache.parent_path() / L"Sessions", true);
        return S_OK;
    }
    if (argc == 3 && !wcscmp(argv[1], L"--prepare"))
        return process(argv[2], true);
    if (argc != 2)
        return E_INVALIDARG;
    return gallery(argv[1]);
}
} // namespace
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (SUCCEEDED(hr))
    {
        try
        {
            hr = run();
        }
        catch (...)
        {
            hr = E_FAIL;
        }
        CoUninitialize();
    }
    if (FAILED(hr))
    {
        if (!wcsstr(GetCommandLineW(), L"--prepare") && !wcsstr(GetCommandLineW(), L"--clear-cache"))
        {
            wchar_t msg[360];
            if (PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_JAPANESE)
                swprintf_s(msg,
                           L"ARW "
                           L"のプレビューを開けませんでした（0x%"
                           L"08lX）。\n元の写真は変更していません。\n\nカードの接続と Microsoft "
                           L"フォトを確認してください。\n別の方法で開くには、ARW "
                           L"を右クリックして「プログラムから開く」を選びます。",
                           hr);
            else
                swprintf_s(msg,
                           L"Could not open this ARW preview (0x%08lX).\nCheck the card and Microsoft "
                           L"Photos, or use Open with to choose another app.",
                           hr);
            MessageBoxW(nullptr, msg, title, MB_OK | MB_ICONWARNING);
        }
        return static_cast<int>(hr);
    }
    return 0;
}
