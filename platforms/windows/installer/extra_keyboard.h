#pragma once
#include <cwchar>
#include <map>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

namespace neptype::setup {
// Adding NepType makes Windows add a plain Nepali keyboard too ("Nepali - US" in
// Windows+Space), which nobody asked for. Setup takes that one away again. A Nepali
// keyboard the person already had stays.

// An account's saved keyboards (HKCU\Keyboard Layout\Preload): "1" -> "00000409".
using SavedKeyboards = std::map<std::wstring, std::wstring>;

// The low word of a layout ID is its language; 0461 is Nepali.
inline bool nepali_keyboard(const std::wstring& id) {
    return id.size() == 8 && (std::wcstoul(id.c_str(), nullptr, 16) & 0xffff) == 0x0461;
}
inline bool has_nepali_keyboard(const SavedKeyboards& saved) {
    for (const auto& item : saved) if (nepali_keyboard(item.second)) return true;
    return false;
}
// The saved entries to delete after NepType was added. None when the person had a Nepali
// keyboard before, or when the older entries changed: then the list is not ours to edit.
inline std::vector<std::wstring> extra_keyboards(const SavedKeyboards& before, const SavedKeyboards& after) {
    if (has_nepali_keyboard(before)) return {};
    for (const auto& item : before) {
        const auto found = after.find(item.first);
        if (found == after.end() || found->second != item.second) return {};
    }
    std::vector<std::wstring> extra;
    for (const auto& item : after) if (!before.count(item.first) && nepali_keyboard(item.second)) extra.push_back(item.first);
    return extra;
}
#ifdef _WIN32
inline constexpr wchar_t saved_keyboards_key[] = L"Keyboard Layout\\Preload";
// False when the list could not be read in full.
inline bool read_saved_keyboards(SavedKeyboards& saved) {
    saved.clear();
    HKEY key = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, saved_keyboards_key, 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS) return false;
    LSTATUS result = ERROR_SUCCESS;
    for (DWORD index = 0; result == ERROR_SUCCESS; ++index) {
        wchar_t name[256]{}, value[64]{};
        DWORD name_size = 256, type = 0, bytes = sizeof(value) - sizeof(wchar_t);
        result = RegEnumValueW(key, index, name, &name_size, nullptr, &type, reinterpret_cast<BYTE*>(value), &bytes);
        if (result == ERROR_SUCCESS && type == REG_SZ) saved[name] = value;
    }
    RegCloseKey(key);
    return result == ERROR_NO_MORE_ITEMS;
}
// Call with the list read before NepType was added. Nothing here can fail setup: at worst
// the extra keyboard stays in Windows+Space, as before.
inline void remove_extra_keyboards(const SavedKeyboards& before) {
    if (has_nepali_keyboard(before)) return;
    // Windows may load the keyboard shortly after the call that added it returns.
    for (int attempt = 0; attempt < 20; ++attempt) {
        SavedKeyboards after;
        if (read_saved_keyboards(after))
            for (const auto& name : extra_keyboards(before, after)) RegDeleteKeyValueW(HKEY_CURRENT_USER, saved_keyboards_key, name.c_str());
        // Unload it from this sign-in as well, so it leaves Windows+Space right away.
        std::vector<HKL> loaded(static_cast<std::size_t>(GetKeyboardLayoutList(0, nullptr)));
        loaded.resize(static_cast<std::size_t>(GetKeyboardLayoutList(static_cast<int>(loaded.size()), loaded.data())));
        for (const HKL layout : loaded) if (LOWORD(reinterpret_cast<ULONG_PTR>(layout)) == 0x0461) UnloadKeyboardLayout(layout);
        Sleep(50);
    }
}
#endif
}
