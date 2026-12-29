#pragma once
#include <windows.h>
#include <objidl.h>
extern HINSTANCE g_module;
extern volatile LONG g_objects;
HRESULT DecodeArw(IStream* stream, UINT maxWidth, UINT maxHeight, bool highQuality, HBITMAP* result) noexcept;
HRESULT CreatePreview(REFIID riid, void** out) noexcept;

// Unique COM class IDs for this local extension.
inline constexpr CLSID CLSID_ArwThumb = {
    0xed4e752d, 0xc9f9, 0x4bba, {0xba, 0xcf, 0xbe, 0x94, 0x93, 0xf0, 0xb1, 0x26}};
inline constexpr CLSID CLSID_ArwPreview = {
    0x5e7286e7, 0x331f, 0x439e, {0x98, 0xd5, 0xcb, 0x32, 0xfa, 0xc8, 0x31, 0xd2}};
