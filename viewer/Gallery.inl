// Included in Bridge.cpp's private namespace. Every Photos window has a separate
// local album. Only previews that still have their original digest are discarded.
bool isKey(const std::wstring& s, size_t n)
{
    return s.size() == n && s.find_first_not_of(L"0123456789abcdef") == std::wstring::npos;
}
std::wstring sessionKey()
{
    GUID id{};
    if (FAILED(CoCreateGuid(&id)))
        return {};
    wchar_t text[40]{};
    StringFromGUID2(id, text, 40);
    std::wstring result;
    for (wchar_t ch : text)
        if (iswxdigit(ch))
            result += static_cast<wchar_t>(towlower(ch));
    return result;
}
fs::path records(const fs::path& dir)
{
    return dir / L"state";
}
fs::path record(const fs::path& jpeg)
{
    return records(jpeg.parent_path()) / (jpeg.filename().wstring() + L".sha256");
}
bool saveRecord(const fs::path& jpeg, const std::wstring& digest)
{
    if (!isKey(digest, 64))
        return false;
    File f(CreateFileW(record(jpeg).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL,
                       nullptr));
    if (f.handle == INVALID_HANDLE_VALUE)
        return false;
    DWORD written = 0;
    return WriteFile(f.handle, digest.c_str(), 128, &written, nullptr) && written == 128;
}
void discard(const fs::path& jpeg)
{
    if (!directory(jpeg.parent_path()) || !directory(records(jpeg.parent_path())))
        return;
    fs::path tag = record(jpeg);
    if (!ordinary(tag))
        return;
    File check(CreateFileW(tag.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                           FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
    wchar_t data[65]{};
    DWORD got = 0;
    if (check.handle == INVALID_HANDLE_VALUE || !ReadFile(check.handle, data, sizeof data, &got, nullptr) ||
        got != 128)
        return;
    check.close();
    const std::wstring digest(data, 64);
    if (!isKey(digest, 64))
        return;
    if (ordinary(jpeg))
    {
        if (fingerprint(jpeg) != digest || !DeleteFileW(jpeg.c_str()))
            return;
    }
    else if (GetFileAttributesW(jpeg.c_str()) != INVALID_FILE_ATTRIBUTES)
        return;
    DeleteFileW(tag.c_str());
}
void clearAlbum(const fs::path& dir)
{
    const auto meta = records(dir);
    const auto id = dir.filename().wstring();
    if (!isKey(id, 32) || !directory(dir) || !directory(meta))
        return;
    // Sharing violation means another viewer is still using this album.
    auto lock = meta / L"session.lock";
    File guard(CreateFileW(lock.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, FILE_FLAG_OPEN_REPARSE_POINT,
                           nullptr));
    if (guard.handle == INVALID_HANDLE_VALUE)
        return;
    const std::wstring ending = L"_ARW_" + id.substr(0, 8) + L".jpg.sha256";
    for (const auto& entry : fs::directory_iterator(meta, fs::directory_options::skip_permission_denied))
    {
        const auto name = entry.path().filename().wstring();
        if (name.size() <= ending.size() ||
            name.compare(name.size() - ending.size(), ending.size(), ending) != 0)
            continue;
        discard(dir / entry.path().stem());
    }
    guard.close();
    DeleteFileW(lock.c_str());
    RemoveDirectoryW(meta.c_str());
    RemoveDirectoryW(dir.c_str());
}
void cleanAlbums(const fs::path& root, bool force)
{
    if (!directory(root))
        return;
    FILETIME stamp{};
    GetSystemTimeAsFileTime(&stamp);
    const ULONGLONG now = ULONGLONG(stamp.dwHighDateTime) << 32 | stamp.dwLowDateTime;
    for (const auto& sub : fs::directory_iterator(root, fs::directory_options::skip_permission_denied))
    {
        if (!isKey(sub.path().filename().wstring(), 32))
            continue;
        WIN32_FILE_ATTRIBUTE_DATA data{};
        if (!GetFileAttributesExW(sub.path().c_str(), GetFileExInfoStandard, &data))
            continue;
        const auto& t = data.ftLastWriteTime;
        ULONGLONG time = ULONGLONG(t.dwHighDateTime) << 32 | t.dwLowDateTime;
        if (force || (time < now && now - time > 24ull * 3600 * 10000000))
            clearAlbum(sub.path());
    }
}
HRESULT openAlbumImage(const fs::path& file)
{
    // The viewer URI asks Photos to discover adjacent files in this directory.
    const std::string utf8 = file.u8string();
    std::wstring uri = L"ms-photos:viewer?fileName=";
    const wchar_t digits[] = L"0123456789ABCDEF";
    for (unsigned char b : utf8)
    {
        if ((b >= 'A' && b <= 'Z') || (b >= 'a' && b <= 'z') || (b >= '0' && b <= '9') || b == '.' ||
            b == '-' || b == '_' || b == '~')
            uri += b;
        else
        {
            uri += L'%';
            uri += digits[b >> 4];
            uri += digits[b & 15];
        }
    }
    SHELLEXECUTEINFOW info{sizeof(SHELLEXECUTEINFOW)};
    info.fMask = SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
    info.lpVerb = L"open";
    info.lpFile = uri.c_str();
    info.nShow = SW_SHOWNORMAL;
    return ShellExecuteExW(&info) ? S_OK : activate(file);
}
struct PhotoEntry
{
    fs::path path;
    fs::path image;
    bool ready = false;
    bool failed = false;
};
HRESULT renderOne(PhotoEntry& entry)
{
    if (entry.ready)
        return S_OK;
    if (entry.failed)
        return S_FALSE;
    entry.failed = true;
    File input(CreateFileW(entry.path.c_str(), GENERIC_READ,
                           FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL, nullptr));
    if (input.handle == INVALID_HANDLE_VALUE)
        return lastError();
    FILETIME modified{};
    const bool hasTime = GetFileTime(input.handle, nullptr, nullptr, &modified) != FALSE;
    Temp stage{records(entry.image.parent_path()) / (entry.image.filename().wstring() + L".part")};
    File out(CreateFileW(stage.path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                         FILE_ATTRIBUTE_NORMAL, nullptr));
    if (out.handle == INVALID_HANDLE_VALUE)
        return lastError();
    UINT w = 0, h = 0;
    HRESULT hr = ExtractArw(input.handle, out.handle, &w, &h);
    input.close();
    if (FAILED(hr))
        return hr;
    if (hasTime)
        SetFileTime(out.handle, &modified, nullptr, &modified);
    out.close();
    auto digest = fingerprint(stage.path);
    if (!saveRecord(entry.image, digest))
        return E_FAIL;
    if (!MoveFileExW(stage.path.c_str(), entry.image.c_str(), MOVEFILE_WRITE_THROUGH))
    {
        HRESULT err = lastError();
        DeleteFileW(record(entry.image).c_str());
        return err;
    }
    stage.path.clear();
    entry.ready = true;
    entry.failed = false;
    return hr;
}
struct PhotosWindow
{
    std::wstring token;
    HWND window = nullptr;
    DWORD pid = 0;
};
BOOL CALLBACK matchViewer(HWND window, LPARAM param)
{
    if (!IsWindowVisible(window))
        return TRUE;
    DWORD pid = 0;
    GetWindowThreadProcessId(window, &pid);
    File handle(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid));
    if (handle.handle == nullptr)
    {
        handle.handle = INVALID_HANDLE_VALUE;
        return TRUE;
    }
    wchar_t name[256]{};
    UINT n = ARRAYSIZE(name);
    if (GetApplicationUserModelId(handle.handle, &n, name) != ERROR_SUCCESS || _wcsicmp(name, photos))
        return TRUE;
    auto& info = *reinterpret_cast<PhotosWindow*>(param);
    wchar_t caption[512]{};
    if (GetWindowTextW(window, caption, ARRAYSIZE(caption)) && wcsstr(caption, info.token.c_str()))
    {
        info.window = window;
        info.pid = pid;
        return FALSE;
    }
    return TRUE;
}
bool attached(const PhotosWindow& found)
{
    DWORD pid = 0;
    return found.window && GetWindowThreadProcessId(found.window, &pid) && pid == found.pid;
}
int currentImage(const PhotosWindow& found, const std::vector<PhotoEntry>& entries, int prior)
{
    wchar_t text[512]{};
    if (!GetWindowTextW(found.window, text, ARRAYSIZE(text)) || !wcsstr(text, found.token.c_str()))
        return prior;
    if (!_wcsicmp(text, entries[prior].image.filename().c_str()))
        return prior;
    for (int i = 0; i < int(entries.size()); ++i)
    {
        if (entries[i].ready && !_wcsicmp(text, entries[i].image.filename().c_str()))
            return i;
    }
    return prior;
}
HRESULT gallery(const fs::path& path)
{
    if (_wcsicmp(path.extension().c_str(), L".arw"))
        return E_INVALIDARG;
    auto cache = cacheDir();
    if (cache.empty())
        return E_ACCESSDENIED;
    auto root = cache.parent_path() / L"Sessions";
    auto id = sessionKey();
    if (!directory(root, true) || !isKey(id, 32))
        return E_FAIL;
    const fs::path dir = root / id;
    auto state = records(dir);
    if (!CreateDirectoryW(dir.c_str(), nullptr) || !CreateDirectoryW(state.c_str(), nullptr))
        return lastError();
    File lock(CreateFileW((state / L"session.lock").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                          FILE_ATTRIBUTE_NORMAL, nullptr));
    if (lock.handle == INVALID_HANDLE_VALUE)
        return lastError();
    const std::wstring ending = L"_ARW_" + id.substr(0, 8) + L".jpg";
    std::vector<PhotoEntry> entries;
    std::error_code ec;
    const fs::path file = fs::absolute(path);
    for (fs::directory_iterator it(file.parent_path(), fs::directory_options::skip_permission_denied, ec),
         end;
         it != end && !ec; it.increment(ec))
    {
        const auto& p = it->path();
        if (_wcsicmp(p.extension().c_str(), L".arw"))
            continue;
        if (!it->is_regular_file(ec) || it->is_symlink(ec))
            continue;
        std::wstring stem = p.stem().wstring();
        if (stem.size() > 95)
            stem = L"IMG_" + std::to_wstring(entries.size());
        entries.push_back({p, dir / (stem + ending)});
    }
    std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) {
        return StrCmpLogicalW(a.path.filename().c_str(), b.path.filename().c_str()) < 0;
    });
    const int count = static_cast<int>(entries.size());
    int center = 0;
    while (center < count && _wcsicmp(file.c_str(), entries[center].path.c_str()))
        ++center;
    if (center == count)
    {
        lock.close();
        clearAlbum(dir);
        return process(file, false);
    }
    HRESULT hr = renderOne(entries[center]);
    if (FAILED(hr))
    {
        lock.close();
        clearAlbum(dir);
        if (hr == HRESULT_FROM_WIN32(ERROR_BAD_FORMAT) || hr == HRESULT_FROM_WIN32(ERROR_INVALID_DATA))
            return activate(file);
        return hr;
    }
    auto fill = [&](int radius) {
        for (int j = 1; j <= radius; ++j)
        {
            if (center - j >= 0)
                renderOne(entries[center - j]);
            if (center + j < count)
                renderOne(entries[center + j]);
        }
    };
    fill(7);
    hr = openAlbumImage(entries[center].image);
    if (FAILED(hr))
    {
        lock.close();
        clearAlbum(dir);
        return hr;
    }
    PhotosWindow found{ending};
    // Preload in both directions, then stay only while our Photos window exists.
    for (int tries = 0; tries < 100; ++tries)
    {
        EnumWindows(matchViewer, reinterpret_cast<LPARAM>(&found));
        if (found.window)
            break;
        if (tries == 1)
            fill(22);
        Sleep(160);
    }
    if (!found.window)
    {
        // Never erase an active album when a future Photos version changes its title.
        fill(22);
        return S_OK;
    }
    try
    {
        cleanAlbums(root, false);
        trim(cache, {}, false);
    }
    catch (...)
    {
    }
    int loaded = -1;
    while (attached(found))
    {
        center = currentImage(found, entries, center);
        // Photos coalesces change notifications. Insert a batch and give it
        // a quiet interval instead of changing the folder on every key press.
        if (loaded < 0 || abs(center - loaded) >= 12)
        {
            loaded = center;
            fill(22);
            for (int i = 0; i < count; ++i)
            {
                auto& e = entries[i];
                if (!e.ready || abs(i - center) <= 32)
                    continue;
                discard(e.image);
                if (!ordinary(e.image))
                    e.ready = false;
            }
        }
        Sleep(240);
    }
    lock.close();
    Sleep(380);
    clearAlbum(dir);
    return S_OK;
}
