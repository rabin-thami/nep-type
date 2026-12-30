#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <msctf.h>
#include <string>
#include <stdexcept>
#include "module_lifetime.h"

// Older MinGW headers omit this Windows SDK interface and the null client ID.
// Declaration matches Microsoft's msctf.h; the official SDK supplies its own.
#ifndef TF_CLIENTID_NULL
#define TF_CLIENTID_NULL ((TfClientId)0)
#endif
#if defined(__MINGW32__) && !defined(__ITfTextInputProcessorEx_INTERFACE_DEFINED__)
#define __ITfTextInputProcessorEx_INTERFACE_DEFINED__
inline constexpr IID IID_ITfTextInputProcessorEx{0x6e4e2102,0xf9cd,0x433d,{0xb4,0x96,0x30,0x3c,0xe0,0x3a,0x65,0x07}};
struct ITfTextInputProcessorEx : ITfTextInputProcessor {
    virtual HRESULT STDMETHODCALLTYPE ActivateEx(ITfThreadMgr*, TfClientId, DWORD) = 0;
};
#endif

namespace neptype::tsf {
inline constexpr GUID service_id{0xb6a68f96,0x5819,0x4b7f,{0x85,0x69,0xa1,0x15,0x90,0xd1,0x20,0x01}};
inline constexpr GUID profile_id{0xb6a68f96,0x5819,0x4b7f,{0x85,0x69,0xa1,0x15,0x90,0xd1,0x20,0x02}};
// What Windows may use NepType for, as its own keyboards declare it.
inline constexpr GUID service_categories[]{
    {0x34745c63,0xb2f0,0x4784,{0x8b,0x67,0x5e,0x12,0xc8,0x70,0x1a,0x31}},  // GUID_TFCAT_TIP_KEYBOARD
    {0x13a016df,0x560b,0x46cd,{0x94,0x7a,0x4c,0x3a,0xf1,0xe0,0xe3,0x5d}},  // GUID_TFCAT_TIPCAP_IMMERSIVESUPPORT: Windows Search, Store apps
    {0x49d2f9cf,0x1f5e,0x11d7,{0xa6,0xd3,0x00,0x06,0x5b,0x84,0x43,0x5c}}}; // GUID_TFCAT_TIPCAP_UIELEMENTENABLED: see candidate_ui.h
inline constexpr LANGID language = MAKELANGID(LANG_NEPALI, SUBLANG_DEFAULT);
inline HMODULE module = nullptr;
template<class T> class ComPtr {
    T* value_ = nullptr;
public:
    ComPtr() = default;
    explicit ComPtr(T* p) : value_(p) { if (p) p->AddRef(); }
    ComPtr(const ComPtr& p) : ComPtr(p.get()) {}
    ComPtr& operator=(const ComPtr& p) { if (this != &p) { reset(); value_ = p.get(); if (value_) value_->AddRef(); } return *this; }
    ~ComPtr() { reset(); }
    void reset() { if (value_) value_->Release(); value_ = nullptr; }
    T* get() const { return value_; }
    T* operator->() const { return value_; }
    explicit operator bool() const { return value_ != nullptr; }
    T** put() { reset(); return &value_; }
};
struct Lifetime {
    Lifetime() { ++live_edit_sessions; }
    ~Lifetime() { --live_edit_sessions; }
};
inline std::wstring module_path() {
    wchar_t path[32768]; const auto n = GetModuleFileNameW(module, path, 32768);
    if (!n || n >= 32768) throw std::runtime_error("Keyboard module path unavailable");
    return {path, n};
}
inline std::string utf8(const std::u16string& value) {
    if (value.empty()) return {};
    const auto n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
        reinterpret_cast<const wchar_t*>(value.data()), static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (n <= 0) throw std::runtime_error("Invalid UTF-16");
    std::string out(n, '\0');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, reinterpret_cast<const wchar_t*>(value.data()),
        static_cast<int>(value.size()), out.data(), n, nullptr, nullptr);
    return out;
}
inline std::u16string utf16(const std::string& value) {
    if (value.empty()) return {};
    const auto n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), nullptr, 0);
    if (n <= 0) throw std::runtime_error("Invalid UTF-8");
    std::u16string out(n, u'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()),
        reinterpret_cast<wchar_t*>(out.data()), n);
    return out;
}
}
