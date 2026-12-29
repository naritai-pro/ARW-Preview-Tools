// SPDX-License-Identifier: 0BSD
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>
#include <cwchar>
#include <cstdio>

namespace
{
using Path = std::filesystem::path;
using Text = std::wstring;
using Bytes = std::vector<BYTE>;
constexpr wchar_t product[] = L"ARW Preview Tools";
constexpr wchar_t viewer[] = L"ARW High Resolution Preview";
constexpr wchar_t version[] = L"1.0.0";
constexpr wchar_t prog[] = L"ArwPhotoBridge.File.1";
constexpr wchar_t settings[] = L"ms-settings:defaultapps?registeredAppUser=ARW%20High%20Resolution%20Preview";
constexpr wchar_t uninstallKey[] =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\ARWPreviewTools";
constexpr wchar_t setupName[] = L"ARW-Preview-Setup-x64.exe";
constexpr wchar_t bridgeName[] = L"ArwPhotoBridge.exe";
constexpr wchar_t shellName[] = L"ArwShell.dll";

const wchar_t* tr(const wchar_t* en, const wchar_t* ja)
{
    return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_JAPANESE ? ja : en;
}
struct Error
{
    Text message;
    DWORD code;
};
[[noreturn]] void fail(const Text& what, DWORD code = 0)
{
    throw Error{what, code};
}
void check(LSTATUS status, const Text& what)
{
    if (status != ERROR_SUCCESS)
        fail(what, status);
}
bool missing(DWORD code)
{
    return code == ERROR_FILE_NOT_FOUND || code == ERROR_PATH_NOT_FOUND;
}

struct Handle
{
    HANDLE h;
    explicit Handle(HANDLE handle) : h(handle) {}
    Handle(const Handle&) = delete;
    ~Handle()
    {
        if (h && h != INVALID_HANDLE_VALUE)
            CloseHandle(h);
    }
};
struct Key
{
    HKEY k = nullptr;
    Key() = default;
    Key(const Key&) = delete;
    ~Key()
    {
        if (k)
            RegCloseKey(k);
    }
};
Text uniqueName()
{
    GUID id{};
    wchar_t buf[40]{};
    if (FAILED(CoCreateGuid(&id)) || !StringFromGUID2(id, buf, 40))
        fail(L"CoCreateGuid");
    return buf;
}
Path executable()
{
    wchar_t path[32768]{};
    const DWORD n = GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
    if (!n || n >= ARRAYSIZE(path))
        fail(L"GetModuleFileName", GetLastError());
    return path;
}
Path localDir()
{
    PWSTR local = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local)))
        fail(L"LocalAppData");
    Path p(local);
    CoTaskMemFree(local);
    return p;
}
Path tempDir()
{
    wchar_t path[MAX_PATH + 1]{};
    const DWORD n = GetTempPathW(ARRAYSIZE(path), path);
    if (!n || n >= ARRAYSIZE(path))
        fail(L"GetTempPath", GetLastError());
    return path;
}
bool elevated()
{
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token))
        fail(L"OpenProcessToken", GetLastError());
    Handle close(token);
    TOKEN_ELEVATION value{};
    DWORD n = 0;
    if (!GetTokenInformation(token, TokenElevation, &value, sizeof value, &n))
        fail(L"GetTokenInformation", GetLastError());
    return value.TokenIsElevated != 0;
}
void notifyShell()
{
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST | SHCNF_FLUSHNOWAIT, nullptr, nullptr);
}
struct Blob
{
    const BYTE* data;
    DWORD size;
};
Blob payload(WORD id)
{
    const HRSRC rs = FindResourceW(nullptr, MAKEINTRESOURCEW(id), RT_RCDATA);
    const DWORD n = rs ? SizeofResource(nullptr, rs) : 0;
    const HGLOBAL loaded = rs ? LoadResource(nullptr, rs) : nullptr;
    auto p = loaded ? static_cast<const BYTE*>(LockResource(loaded)) : nullptr;
    if (n < 512 || !p || p[0] != 'M' || p[1] != 'Z')
        fail(L"Setup resources");
    return {p, n};
}
void validateFolder(const Path& dir, bool create)
{
    if (create && !CreateDirectoryW(dir.c_str(), nullptr))
    {
        const DWORD code = GetLastError();
        if (code != ERROR_ALREADY_EXISTS)
            fail(dir.wstring(), code);
    }
    const DWORD attrs = GetFileAttributesW(dir.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES && !create && missing(GetLastError()))
        return;
    if ((attrs & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != FILE_ATTRIBUTE_DIRECTORY)
        fail(dir.wstring(), ERROR_DIRECTORY);
}

Bytes readFile(const Path& path)
{
    Handle input(CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                             FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
    if (input.h == INVALID_HANDLE_VALUE)
        fail(path.wstring(), GetLastError());
    BY_HANDLE_FILE_INFORMATION info{};
    if (!GetFileInformationByHandle(input.h, &info) || info.nFileSizeHigh ||
        info.nFileSizeLow > 64 * 1024 * 1024 || info.nFileSizeLow == 0 ||
        (info.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)))
        fail(path.wstring(), ERROR_INVALID_DATA);
    Bytes bytes(info.nFileSizeLow);
    DWORD got = 0;
    if (!ReadFile(input.h, bytes.data(), info.nFileSizeLow, &got, nullptr) || got != info.nFileSizeLow)
        fail(path.wstring(), ERROR_READ_FAULT);
    return bytes;
}
struct File
{
    Path path;
    Blob contents;

    // Never replace or delete an unrecognized file, even under our install directory.
    bool present() const
    {
        if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES && missing(GetLastError()))
            return false;
        const auto local = readFile(path);
        if (contents.size != local.size() || memcmp(local.data(), contents.data, contents.size) != 0)
            fail(Text(tr(L"An existing file is different. Remove its version first.\n",
                         L"既存のファイルが異なります。先に以前のバージョンを削除してください。\n")) +
                 path.wstring());
        return true;
    }
    void write() const
    {
        Handle output(
            CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr));
        if (output.h == INVALID_HANDLE_VALUE)
            fail(path.wstring(), GetLastError());
        DWORD n = 0;
        if (!WriteFile(output.h, contents.data, contents.size, &n, nullptr) || n != contents.size ||
            !FlushFileBuffers(output.h))
        {
            CloseHandle(output.h);
            output.h = INVALID_HANDLE_VALUE;
            DeleteFileW(path.c_str());
            fail(path.wstring(), ERROR_WRITE_FAULT);
        }
    }
};

struct Value
{
    Text path;
    Text name;
    Text data;
    DWORD type = REG_SZ;
    DWORD number = 0;

    DWORD size() const
    {
        return type == REG_DWORD ? sizeof(DWORD) : DWORD((data.size() + 1) * sizeof(wchar_t));
    }
    const BYTE* bytes() const
    {
        return type == REG_DWORD ? reinterpret_cast<const BYTE*>(&number)
                                 : reinterpret_cast<const BYTE*>(data.c_str());
    }
};
enum class Match
{
    absent,
    identical,
    different
};
Match compare(HKEY root, const Value& v)
{
    Key key;
    LSTATUS s = RegOpenKeyExW(root, v.path.c_str(), 0, KEY_QUERY_VALUE, &key.k);
    if (missing(s))
        return Match::absent;
    check(s, v.path);
    DWORD size = v.size(), type = 0;
    Bytes buf(size);
    s = RegQueryValueExW(key.k, v.name.c_str(), nullptr, &type, buf.data(), &size);
    if (missing(s))
        return Match::absent;
    if (s == ERROR_MORE_DATA)
        return Match::different;
    check(s, v.path);
    return type == v.type && size == v.size() && !memcmp(buf.data(), v.bytes(), size) ? Match::identical
                                                                                      : Match::different;
}
void conflict(const Value& v)
{
    fail(Text(tr(L"Another registration exists. Remove the previous ARW tools or provider first. Your "
                 L"settings were preserved.\n\n",
                 L"既存の登録があります。以前の ARW "
                 L"ツールまたは拡張機能を先に削除してください。設定は変更されていません。\n\n")) +
         v.path);
}
void eraseValue(HKEY root, const Value& v)
{
    if (compare(root, v) != Match::identical)
        return;
    Key k;
    check(RegOpenKeyExW(root, v.path.c_str(), 0, KEY_SET_VALUE, &k.k), v.path);
    const LSTATUS s = RegDeleteValueW(k.k, v.name.c_str());
    if (!missing(s))
        check(s, v.path);
}
void prune(HKEY root, const Text& path)
{
    DWORD nkeys = 0, nvalues = 0;
    {
        Key k;
        if (RegOpenKeyExW(root, path.c_str(), 0, KEY_READ, &k.k) != ERROR_SUCCESS)
            return;
        if (RegQueryInfoKeyW(k.k, nullptr, nullptr, nullptr, &nkeys, nullptr, nullptr, &nvalues, nullptr,
                             nullptr, nullptr, nullptr) != ERROR_SUCCESS)
            return;
    }
    if (!nkeys && !nvalues)
        RegDeleteKeyW(root, path.c_str());
}
constexpr wchar_t cls[] = L"Software\\Classes\\CLSID\\";
constexpr wchar_t thumbId[] = L"{ED4E752D-C9F9-4BBA-BACF-BE9493F0B126}";
constexpr wchar_t previewId[] = L"{5E7286E7-331F-439E-98D5-CB32FAC831D2}";
constexpr wchar_t thumbPath[] = L"Software\\Classes\\.arw\\ShellEx\\{E357FCCD-A995-4576-B01F-234630154E96}";
constexpr wchar_t previewPath[] = L"Software\\Classes\\.arw\\ShellEx\\{8895B1C6-B41F-4C1C-A562-0D564250836F}";
constexpr wchar_t progPath[] = L"Software\\Classes\\ArwPhotoBridge.File.1";
constexpr wchar_t exePath[] = L"Software\\Classes\\Applications\\ArwPhotoBridge.exe";
constexpr wchar_t capPath[] = L"Software\\ArwPhotoBridge\\Capabilities";
std::vector<Value> registration(const Path& dest)
{
    const Text shell = (dest / shellName).wstring();
    const Text app = L"\"" + (dest / bridgeName).wstring() + L"\"";
    const Text setup = L"\"" + (dest / setupName).wstring() + L"\"";
    const Text thumb = Text(cls) + thumbId, preview = Text(cls) + previewId;
    const Text id = progPath, exe = exePath;
    return {{thumb, L"", L"ARW Preview Tools - Thumbnail"},
            {thumb + L"\\InprocServer32", L"", shell},
            {thumb + L"\\InprocServer32", L"ThreadingModel", L"Apartment"},
            {preview, L"", L"ARW Preview Tools - Preview"},
            {preview, L"DisplayName", L"ARW Preview Tools"},
            {preview, L"AppID", L"{6D2B5079-2F0B-48DD-AB7F-97CEC514D30B}"},
            {preview + L"\\InprocServer32", L"", shell},
            {preview + L"\\InprocServer32", L"ThreadingModel", L"Apartment"},
            {L"Software\\Microsoft\\Windows\\CurrentVersion\\PreviewHandlers", previewId, product},
            {id, L"", L"Sony ARW image"},
            {id + L"\\DefaultIcon", L"", app + L",0"},
            {id + L"\\Application", L"ApplicationName", viewer},
            {id + L"\\Application", L"ApplicationIcon", app + L",0"},
            {id + L"\\shell\\open\\command", L"", app + L" \"%1\""},
            {exe, L"FriendlyAppName", viewer},
            {exe + L"\\SupportedTypes", L".arw", L""},
            {exe + L"\\shell\\open\\command", L"", app + L" \"%1\""},
            {capPath, L"ApplicationName", viewer},
            {capPath, L"ApplicationDescription", L"View embedded Sony ARW previews in Microsoft Photos."},
            {capPath, L"ApplicationIcon", app + L",0"},
            {Text(capPath) + L"\\FileAssociations", L".arw", prog},
            {L"Software\\Classes\\.arw\\OpenWithProgids", prog, L""},
            {L"Software\\RegisteredApplications", viewer, capPath},
            {thumbPath, L"", thumbId},
            {previewPath, L"", previewId},
            {uninstallKey, L"DisplayName", product},
            {uninstallKey, L"DisplayVersion", version},
            {uninstallKey, L"DisplayIcon", setup + L",0"},
            {uninstallKey, L"InstallLocation", dest.wstring()},
            {uninstallKey, L"NoModify", L"", REG_DWORD, 1},
            {uninstallKey, L"NoRepair", L"", REG_DWORD, 1},
            {uninstallKey, L"UninstallString", setup + L" --uninstall"}};
}
void pruneKeys(HKEY root, const std::vector<Value>& values)
{
    for (auto i = values.rbegin(); i != values.rend(); ++i)
    {
        if (i->path != L"Software\\Microsoft\\Windows\\CurrentVersion\\PreviewHandlers" &&
            i->path != L"Software\\RegisteredApplications" &&
            i->path != L"Software\\Classes\\.arw\\OpenWithProgids")
            prune(root, i->path);
    }
    for (const auto* parent : {exePath, progPath})
    {
        prune(root, Text(parent) + L"\\shell\\open");
        prune(root, Text(parent) + L"\\shell");
        prune(root, parent);
    }
    prune(root, L"Software\\ArwPhotoBridge");
    prune(root, L"Software\\Classes\\.arw\\ShellEx");
}

bool isOurDefault()
{
    IApplicationAssociationRegistration* query = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ApplicationAssociationRegistration, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&query))))
    {
        fail(L"Cannot check the current .arw application.");
    }
    LPWSTR current = nullptr;
    const HRESULT hr = query->QueryCurrentDefault(L".arw", AT_FILEEXTENSION, AL_EFFECTIVE, &current);
    query->Release();
    const bool ours = SUCCEEDED(hr) && current &&
                      (!_wcsicmp(current, prog) || !_wcsicmp(current, L"Applications\\ArwPhotoBridge.exe"));
    CoTaskMemFree(current);
    return ours;
}
void checkMachineProvider(const wchar_t* path, const wchar_t* stock)
{
    wchar_t clsid[64]{};
    DWORD n = sizeof clsid;
    LSTATUS s = RegGetValueW(HKEY_LOCAL_MACHINE, path, nullptr, RRF_RT_REG_SZ, nullptr, clsid, &n);
    if (missing(s))
        return;
    if (s != ERROR_SUCCESS || (*clsid && _wcsicmp(clsid, stock)))
        conflict({path, L"", L""});
}
void cleanupCache(const Path& app)
{
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION p{};
    Text command = L"\"" + app.wstring() + L"\" --clear-cache";
    if (!CreateProcessW(app.c_str(), command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr,
                        app.parent_path().c_str(), &si, &p))
        fail(app.wstring(), GetLastError());
    Handle thread(p.hThread), process(p.hProcess);
    DWORD code = 0;
    if (WaitForSingleObject(process.h, 60000) != WAIT_OBJECT_0 || !GetExitCodeProcess(process.h, &code) ||
        code)
        fail(tr(L"Close ARW previews and retry removal.",
                L"ARW のプレビューを閉じてから、もう一度削除をお試しください。"));
}
void busy()
{
    fail(tr(L"Close ARW previews and the Explorer preview pane (Alt+P), then retry. If a file is still in "
            L"use, sign out and back in.",
            L"ARW を開いたフォトとエクスプローラーのプレビュー "
            L"ウィンドウ（Alt+"
            L"P）を閉じてから、再度お試しください。使用中のままの場合はサインアウトし、サインインし直してくだ"
            L"さい。"));
}
struct Package
{
    HKEY root;
    const bool isolated;
    const Path base, dest;
    const Bytes self;
    const std::vector<File> files;
    const std::vector<Value> values;
    Package(HKEY key, bool test, const Path& dir)
        : root(key), isolated(test), base(dir), dest(dir / version),
          self(readFile(executable())), files{{dest / shellName, payload(101)},
                                              {dest / bridgeName, payload(102)},
                                              {dest / setupName, {self.data(), DWORD(self.size())}}},
          values(registration(dest))
    {
    }

    bool installed() const { return compare(root, values.back()) == Match::identical; }
    void install() const
    {
        if (!isolated)
        {
            checkMachineProvider(thumbPath, L"{C7657C4A-9F68-40FA-A4DF-96BC08EB3551}");
            checkMachineProvider(previewPath, L"");
        }
        const bool repair = installed();
        for (const Value& v : values)
        {
            const Match match = compare(root, v);
            if (match == Match::different || (!repair && match == Match::identical))
                conflict(v);
        }
        validateFolder(base, false);
        validateFolder(dest, false);
        for (const auto& f : files)
            f.present();
        std::vector<const File*> created;
        std::vector<const Value*> written;
        created.reserve(files.size());
        written.reserve(values.size());
        try
        {
            validateFolder(base, true);
            validateFolder(dest, true);
            for (const auto& f : files)
            {
                if (!f.present())
                {
                    f.write();
                    created.push_back(&f);
                    if (!f.present())
                        fail(f.path.wstring());
                }
            }
            for (const auto& v : values)
            {
                const Match match = compare(root, v);
                if (match == Match::different)
                    conflict(v);
                if (match == Match::identical)
                    continue;
                Key k;
                check(RegCreateKeyExW(root, v.path.c_str(), 0, nullptr,
                                      isolated ? REG_OPTION_VOLATILE : REG_OPTION_NON_VOLATILE, KEY_SET_VALUE,
                                      nullptr, &k.k, nullptr),
                      v.path);
                check(RegSetValueExW(k.k, v.name.c_str(), 0, v.type, v.bytes(), v.size()), v.path);
                written.push_back(&v);
            }
        }
        catch (...)
        {
            for (auto i = written.rbegin(); i != written.rend(); ++i)
            {
                try
                {
                    eraseValue(root, **i);
                }
                catch (...)
                {
                }
            }
            pruneKeys(root, values);
            for (const File* f : created)
                DeleteFileW(f->path.c_str());
            RemoveDirectoryW(dest.c_str());
            RemoveDirectoryW(base.c_str());
            throw;
        }
        if (!isolated)
            notifyShell();
    }
    void remove() const
    {
        if (!installed())
            fail(tr(L"No matching installation was found for this account.",
                    L"このアカウントのインストールが見つかりません。"));
        validateFolder(base, false);
        validateFolder(dest, false);
        for (size_t i = 0; i < files.size(); ++i)
        {
            if (!files[i].present() || i == 2)
                continue;
            // Refuse to touch registrations until we can also remove the payload.
            Handle probe(CreateFileW(files[i].path.c_str(), GENERIC_WRITE | DELETE, 0, nullptr, OPEN_EXISTING,
                                     FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
            if (probe.h == INVALID_HANDLE_VALUE)
                busy();
        }
        if (!isolated && files[1].present())
            cleanupCache(files[1].path);
        for (size_t i = 0; i < 2; ++i)
            if (files[i].present() && !DeleteFileW(files[i].path.c_str()))
                busy();
        // The Apps & features entry is removed last, so a locked file can be retried.
        if (files[2].present())
        {
            const auto& path = files[2].path;
            if (!DeleteFileW(path.c_str()))
            {
                // Windows holds the currently executing image. Move only this
                // byte-verified installer into the user's temporary directory.
                if (isolated || _wcsicmp(executable().c_str(), path.c_str()))
                    busy();
                const auto name = L"ARW-Preview-Setup-" + uniqueName() + L".exe";
                Path tmp = tempDir() / name;
                if (!MoveFileExW(path.c_str(), tmp.c_str(), 0))
                {
                    // A redirected TEMP directory can live on another volume.
                    const Path fallback = base.parent_path() / L"Temp";
                    validateFolder(fallback, true);
                    tmp = fallback / name;
                    if (!MoveFileExW(path.c_str(), tmp.c_str(), 0))
                        busy();
                }
                DeleteFileW(tmp.c_str()); // Otherwise Windows temp cleanup can reclaim it.
            }
        }
        for (const auto& v : values)
            eraseValue(root, v);
        pruneKeys(root, values);
        RemoveDirectoryW(dest.c_str());
        RemoveDirectoryW(base.c_str());
        if (!isolated)
            notifyShell();
    }
};
void selfTest()
{
    // Both the file and registry roots are fresh and disposable. The test never
    // notifies Explorer, launches payloads, or reads the user's default app.
    const Text keyName = L"Software\\ARWPreviewTest-" + uniqueName();
    const Path dir = tempDir() / (L"ARWPreviewTest-" + uniqueName());
    if (!CreateDirectoryW(dir.c_str(), nullptr))
        fail(L"Create test folder", GetLastError());
    Key base;
    DWORD action = 0;
    check(RegCreateKeyExW(HKEY_CURRENT_USER, keyName.c_str(), 0, nullptr, REG_OPTION_VOLATILE, KEY_ALL_ACCESS,
                          nullptr, &base.k, &action),
          L"Create test key");
    if (action != REG_CREATED_NEW_KEY)
        fail(L"Test key collision");
    const auto finish = [&]() {
        RegCloseKey(base.k);
        base.k = nullptr;
        const LSTATUS result = RegDeleteTreeW(HKEY_CURRENT_USER, keyName.c_str());
        if (result != ERROR_SUCCESS)
            return false;
        return RemoveDirectoryW(dir.c_str()) || missing(GetLastError());
    };
    try
    {
        const Package test(base.k, true, dir / L"User directory");
        test.install();
        test.install();
        for (const auto& v : test.values)
            if (compare(base.k, v) != Match::identical)
                fail(L"Verification of registration failed");
        for (const auto& f : test.files)
            if (!f.present())
                fail(L"Verification of payload failed");
        // A file in use must not leave a partially removed installation.
        {
            Handle lock(CreateFileW(test.files[0].path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                    OPEN_EXISTING, 0, nullptr));
            if (lock.h == INVALID_HANDLE_VALUE)
                fail(L"Test file locking");
            bool refused = false;
            try
            {
                test.remove();
            }
            catch (const Error&)
            {
                refused = true;
            }
            if (!refused || !test.installed() || !test.files[1].present())
                fail(L"File-lock test failed");
        }
        // Keep a different provider that took over after installation.
        const Value foreign{thumbPath, L"", L"Other handler"};
        Key k;
        check(RegOpenKeyExW(base.k, foreign.path.c_str(), 0, KEY_SET_VALUE, &k.k), L"Test open");
        check(RegSetValueExW(k.k, L"", 0, REG_SZ, foreign.bytes(), foreign.size()), L"Test set");
        RegCloseKey(k.k);
        k.k = nullptr;
        test.remove();
        if (test.installed() || compare(base.k, foreign) != Match::identical ||
            GetFileAttributesW(test.dest.c_str()) != INVALID_FILE_ATTRIBUTES)
            fail(L"Uninstall verification failed");
        bool refused = false;
        try
        {
            test.install();
        }
        catch (const Error&)
        {
            refused = true;
        }
        if (!refused || test.installed() || compare(base.k, foreign) != Match::identical)
            fail(L"Conflict verification failed");
        eraseValue(base.k, foreign);
        test.install();
        test.remove();
        for (const auto& v : test.values)
            if (compare(base.k, v) != Match::absent)
                fail(L"Uninstall left a value behind");
    }
    catch (...)
    {
        finish();
        throw;
    }
    if (!finish())
        fail(L"Test cleanup failed");
}

enum Action : int
{
    Install = 100,
    Uninstall,
    Settings,
    Finish,
    Repair
};
int dialog(const wchar_t* heading, const wchar_t* body, std::initializer_list<TASKDIALOG_BUTTON> buttons,
           int preferred, bool cancel = true)
{
    TASKDIALOGCONFIG c{};
    c.cbSize = sizeof c;
    c.hInstance = GetModuleHandleW(nullptr);
    c.pszWindowTitle = product;
    c.pszMainIcon = MAKEINTRESOURCEW(1);
    c.pszMainInstruction = heading;
    c.pszContent = body;
    c.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION;
    c.dwCommonButtons = cancel ? TDCBF_CANCEL_BUTTON : static_cast<TASKDIALOG_COMMON_BUTTON_FLAGS>(0);
    c.cButtons = static_cast<UINT>(buttons.size());
    c.pButtons = buttons.begin();
    c.nDefaultButton = preferred;
    c.cxWidth = 275;
    int selected = IDCANCEL;
    if (FAILED(TaskDialogIndirect(&c, &selected, nullptr, nullptr)))
        fail(L"TaskDialogIndirect");
    return selected;
}
void openSettings()
{
    if (reinterpret_cast<INT_PTR>(
            ShellExecuteW(nullptr, L"open", settings, nullptr, nullptr, SW_SHOWNORMAL)) <= 32)
        fail(tr(L"Open Settings > Apps > Default apps and search for .arw.",
                L"「設定」→「アプリ」→「既定のアプリ」で .arw を検索してください。"));
}
int interactive(bool removing)
{
    if (elevated())
        fail(tr(
            L"Run Setup normally from File Explorer. This installer is for the current Windows account only.",
            L"「管理者として実行」は使わず、エクスプローラーから通常どおり起動してください。現在のアカウント"
            L"専用です。"));
    const Package pkg(HKEY_CURRENT_USER, false, localDir() / L"ARWPreviewTools");
    const bool present = pkg.installed();
    const TASKDIALOG_BUTTON choose{Settings, tr(L"Open Default apps", L"既定のアプリを開く")};
    const TASKDIALOG_BUTTON finish{Finish, tr(L"Done", L"完了")};
    const TASKDIALOG_BUTTON uninstall{Uninstall, tr(L"Uninstall", L"アンインストール")};
    int action = IDCANCEL;
    if (removing)
    {
        if (!present)
            fail(tr(L"ARW Preview Tools is not installed for this user.",
                    L"このユーザーにはインストールされていません。"));
        action =
            dialog(tr(L"Remove ARW Preview Tools?", L"ARW Preview Tools を削除しますか？"),
                   tr(L"Close ARW photo windows and the Explorer preview pane. Setup will remove both tools "
                      L"and clear unmodified temporary previews. Your original photos are unaffected.",
                      L"ARW から開いたフォトと、エクスプローラーのプレビュー "
                      L"ウィンドウを閉じてください。両方の機能と未編集の一時画像を削除します。元の写真はその"
                      L"まま残ります。"),
                   {uninstall}, IDCANCEL);
    }
    else if (present)
    {
        action = dialog(tr(L"ARW Preview Tools is installed", L"ARW Preview Tools はインストール済みです"),
                        tr(L"To open .arw files in Microsoft Photos, choose ARW High Resolution Preview as "
                           L"your default for .arw.",
                           L"Microsoft フォトで開くには、.arw の既定のアプリを「ARW High Resolution "
                           L"Preview」にしてください。"),
                        {choose, {Repair, tr(L"Repair", L"修復")}, uninstall}, Settings);
    }
    else
    {
        action = dialog(tr(L"Preview Sony ARW photos", L"ソニーの ARW 写真をプレビュー"),
                        tr(L"Add thumbnails and an Alt+P preview in File Explorer. Open the largest embedded "
                           L"JPEG in Microsoft Photos and browse with the arrow keys.\n\n"
                           L"Setup installs both tools for this Windows account. You choose the default app. "
                           L"Your original files stay on the card or disk.",
                           L"エクスプローラーでサムネイルとプレビュー（Alt+P）を表示できます。Microsoft "
                           L"フォトで最大サイズの内蔵 JPEG を開き、左右キーで写真を送れます。\n\n"
                           L"現在のユーザーに両方の機能をインストールします。既定のアプリはご自身で選べます。"
                           L"元の写真は変更しません。"),
                        {{Install, tr(L"Install", L"インストール")}}, Install);
    }
    if (action == Install || action == Repair)
    {
        pkg.install();
        action = dialog(tr(L"Ready in File Explorer", L"インストールが完了しました"),
                        tr(L"Refresh the folder with F5. Press Alt+P to toggle the preview pane.\n\n"
                           L"For double-click viewing, open Default apps, select .arw and choose ARW High "
                           L"Resolution Preview. Microsoft Photos must be installed.",
                           L"F5 でフォルダーを更新し、Alt+P でプレビューを表示できます。\n\n"
                           L"ダブルクリックで高解像度表示するには「既定のアプリ」で .arw を選び、「ARW High "
                           L"Resolution Preview」を指定してください。Microsoft フォトが必要です。"),
                        {choose, finish}, Settings, false);
    }
    else if (action == Uninstall)
    {
        if (isOurDefault())
        {
            action = dialog(
                tr(L"Choose a different .arw app first", L"先に .arw の既定のアプリを変更してください"),
                tr(L"Select Microsoft Photos or another viewer for .arw, then run Uninstall again.",
                   L".arw "
                   L"の既定を「フォト」などに変更してから、もう一度アンインストールを実行してください。"),
                {choose}, Settings);
        }
        else
        {
            pkg.remove();
            dialog(tr(L"ARW Preview Tools removed", L"ARW Preview Tools を削除しました"),
                   tr(L"Refresh any open Explorer windows with F5.",
                      L"開いているフォルダーを F5 で更新してください。"),
                   {finish}, Finish, false);
        }
    }
    if (action == Settings)
        openSettings();
    return 0;
}
} // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
    int count = 0;
    LPWSTR* args = CommandLineToArgvW(GetCommandLineW(), &count);
    if (!args)
        return 1;
    const bool test = count == 2 && !wcscmp(args[1], L"--self-test");
    const bool removing = count == 2 && !wcscmp(args[1], L"--uninstall");
    LocalFree(args);
    if (count != 1 && !test && !removing)
        return 2;
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)))
        return 1;
    int result = 1;
    Text error;
    try
    {
        if (test)
        {
            selfTest();
            result = 0;
        }
        else
            result = interactive(removing);
    }
    catch (const Error& e)
    {
        error = e.message;
        if (e.code)
            error += L"\n\nWindows error " + std::to_wstring(e.code);
    }
    catch (...)
    {
        error = tr(L"Setup could not complete.", L"セットアップを完了できませんでした。");
    }
    CoUninitialize();
    if (test)
    {
        if (AttachConsole(ATTACH_PARENT_PROCESS))
        {
            Text line =
                result ? L"Setup self-test failed: " + error + L"\r\n" : L"Setup self-test passed.\r\n";
            DWORD written = 0;
            WriteConsoleW(GetStdHandle(STD_OUTPUT_HANDLE), line.data(), DWORD(line.size()), &written,
                          nullptr);
        }
    }
    else if (!error.empty())
        MessageBoxW(nullptr, error.c_str(), product, MB_OK | MB_ICONWARNING);
    return result;
}
