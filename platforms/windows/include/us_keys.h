#pragma once
#ifdef _WIN32
#include <windows.h>
#endif

namespace neptype {
// Roman typing needs Latin letters from the keys. Windows can run NepType on its built-in
// Nepali layout, where the A key gives ब; the keys are then read as on a US keyboard.

// The character a key types on a US keyboard, by virtual key; 0 for keys that type none.
// The number pad is left out: it does not depend on the layout.
inline char16_t us_key(unsigned key, bool shift, bool caps) {
    if (key >= 'A' && key <= 'Z') return static_cast<char16_t>(shift != caps ? key : key + ('a' - 'A'));
    if (key >= '0' && key <= '9') return shift ? u")!@#$%^&*("[key - '0'] : static_cast<char16_t>(key);
    switch (key) {
    case 0xBA: return shift ? u':' : u';';   // VK_OEM_1
    case 0xBB: return shift ? u'+' : u'=';   // VK_OEM_PLUS
    case 0xBC: return shift ? u'<' : u',';   // VK_OEM_COMMA
    case 0xBD: return shift ? u'_' : u'-';   // VK_OEM_MINUS
    case 0xBE: return shift ? u'>' : u'.';   // VK_OEM_PERIOD
    case 0xBF: return shift ? u'?' : u'/';   // VK_OEM_2
    case 0xC0: return shift ? u'~' : u'`';   // VK_OEM_3
    case 0xDB: return shift ? u'{' : u'[';   // VK_OEM_4
    case 0xDC: return shift ? u'|' : u'\\';  // VK_OEM_5
    case 0xDD: return shift ? u'}' : u']';   // VK_OEM_6
    case 0xDE: return shift ? u'"' : u'\'';  // VK_OEM_7
    default: return 0;
    }
}
inline bool devanagari(char16_t c) { return c >= 0x0900 && c <= 0x097F; }
#ifdef _WIN32
// Whether the layout's letters are Devanagari, judged by its A key. Layouts with Latin
// letters (US, French, German) keep their own characters.
inline bool types_devanagari(HKL layout) {
    const BYTE state[256]{};
    wchar_t out[8]{};
    // Flag 4 leaves the dead-key state untouched (Windows 10 1607+).
    const int n = ToUnicodeEx('A', MapVirtualKeyExW('A', MAPVK_VK_TO_VSC, layout), state, out, 8, 4, layout);
    return n >= 1 && devanagari(static_cast<char16_t>(out[0]));
}
#endif
}
