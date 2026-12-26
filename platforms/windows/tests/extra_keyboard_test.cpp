#include "extra_keyboard.h"
#include <cstdio>

using namespace neptype::setup;

static int failures = 0, checks = 0;
static void check(bool ok, const char* name) {
    ++checks;
    if (!ok) { std::printf("FAIL %s\n", name); ++failures; }
}

int main() {
    using Names = std::vector<std::wstring>;
    const SavedKeyboards us{{L"1", L"00000409"}};
    check(extra_keyboards(us, {{L"1", L"00000409"}, {L"2", L"00000461"}}) == Names{L"2"}, "removes_the_one_windows_added");
    check(extra_keyboards(us, {{L"1", L"00000409"}, {L"2", L"d0010461"}}) == Names{L"2"}, "removes_a_nepali_variant");
    check(extra_keyboards({}, {{L"1", L"00000461"}}) == Names{L"1"}, "removes_from_an_empty_list");
    check(extra_keyboards(us, us).empty(), "nothing_added");
    // The person's own Nepali keyboard stays, and so does anything Windows adds beside it.
    const SavedKeyboards own{{L"1", L"00000409"}, {L"2", L"00000461"}};
    check(extra_keyboards(own, own).empty(), "keeps_own_nepali_keyboard");
    check(extra_keyboards(own, {{L"1", L"00000409"}, {L"2", L"00000461"}, {L"3", L"d0010461"}}).empty(), "leaves_a_list_with_own_nepali_alone");
    // Other languages are never touched.
    check(extra_keyboards(us, {{L"1", L"00000409"}, {L"2", L"0000040c"}}).empty(), "keeps_other_languages");
    // A list Windows reordered is left alone.
    check(extra_keyboards(us, {{L"1", L"00000461"}, {L"2", L"00000409"}}).empty(), "leaves_a_reordered_list_alone");
    check(!nepali_keyboard(L"") && !nepali_keyboard(L"0461") && !nepali_keyboard(L"04610409"), "not_nepali");
    std::printf("extra keyboard: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
