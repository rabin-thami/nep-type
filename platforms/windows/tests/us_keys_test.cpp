#include "us_keys.h"
#include <cstdio>
#include <string>

using namespace neptype;

static int failures = 0, checks = 0;
static void check(bool ok, const char* name) {
    ++checks;
    if (!ok) { std::printf("FAIL %s\n", name); ++failures; }
}
static std::u16string typed(const std::string& keys, bool shift = false, bool caps = false) {
    std::u16string out;
    for (const char key : keys) out += us_key(static_cast<unsigned char>(key), shift, caps);
    return out;
}

int main() {
    check(typed("NAMASTE") == u"namaste", "letters");
    check(typed("NT", true) == u"NT", "shift_gives_capitals");
    check(typed("NT", false, true) == u"NT", "caps_lock_gives_capitals");
    check(typed("NT", true, true) == u"nt", "shift_undoes_caps_lock");
    check(typed("0123456789") == u"0123456789", "digits");
    check(typed("0123456789", true) == u")!@#$%^&*(", "shifted_digits");
    check(typed("0123456789", false, true) == u"0123456789", "caps_lock_leaves_digits");
    const std::string marks = "\xBA\xBB\xBC\xBD\xBE\xBF\xC0\xDB\xDC\xDD\xDE";
    check(typed(marks) == u";=,-./`[\\]'", "marks");
    check(typed(marks, true) == u":+<_>?~{|}\"", "shifted_marks");
    check(typed(marks, false, true) == typed(marks), "caps_lock_leaves_marks");
    // Space, Enter, Tab, Backspace, Escape, an arrow, F1 and the number pad are not typed text here.
    for (const unsigned key : {0x20u, 0x0Du, 0x09u, 0x08u, 0x1Bu, 0x25u, 0x70u, 0x61u})
        check(us_key(key, false, false) == 0 && us_key(key, true, false) == 0, "other_keys_type_nothing");
    check(devanagari(u'ब') && devanagari(u'।') && devanagari(u'०'), "devanagari");
    check(!devanagari(u'a') && !devanagari(u'é') && !devanagari(0), "not_devanagari");
#ifdef _WIN32
    // The real layouts, without making either one active.
    const HKL us = LoadKeyboardLayoutW(L"00000409", KLF_NOTELLSHELL);
    check(us && !types_devanagari(us), "us_layout_keeps_its_letters");
    HKL loaded[64]{};
    const int count = GetKeyboardLayoutList(64, loaded);
    const HKL nepali = LoadKeyboardLayoutW(L"00000461", KLF_NOTELLSHELL);
    check(nepali && types_devanagari(nepali), "windows_nepali_layout_is_devanagari");
    // Do not leave it behind in Windows+Space.
    bool had_nepali = false;
    for (int i = 0; i < count; ++i) had_nepali = had_nepali || loaded[i] == nepali;
    if (nepali && !had_nepali) check(UnloadKeyboardLayout(nepali) != FALSE, "windows_nepali_layout_is_unloaded_again");
#endif
    std::printf("us_keys: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
