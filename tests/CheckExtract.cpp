#include "Bridge.h"
#include <cstdio>

// Test-only entry point. Never overwrite an existing file.
int wmain(int argc, wchar_t** argv)
{
    if (argc != 3)
        return 2;
    auto in = CreateFileW(argv[1], GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                          FILE_ATTRIBUTE_NORMAL, nullptr);
    if (in == INVALID_HANDLE_VALUE)
        return 3;
    auto out = CreateFileW(argv[2], GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (out == INVALID_HANDLE_VALUE)
    {
        CloseHandle(in);
        return 4;
    }
    UINT w = 0, h = 0;
    HRESULT result = ExtractArw(in, out, &w, &h);
    CloseHandle(in);
    CloseHandle(out);
    if (FAILED(result))
    {
        printf("Rejected %08lX\n", result);
        return 5;
    }
    printf("%u x %u, %s\n", w, h, result == S_OK ? "large" : "fallback");
    return 0;
}
