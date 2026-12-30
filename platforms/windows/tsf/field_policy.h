#pragma once
#include "windows_support.h"
#include <inputscope.h>
#include <oleauto.h>

namespace neptype::tsf {
// Every field takes Nepali except these: secrets, addresses, numbers and formats a program reads.
inline bool prose_scope(InputScope scope) {
    switch (scope) {
    case IS_PASSWORD: case IS_NUMERIC_PASSWORD: case IS_NUMERIC_PIN: case IS_ALPHANUMERIC_PIN: case IS_ALPHANUMERIC_PIN_SET:
    case IS_LOGINNAME: case IS_URL: case IS_FILE_FULLFILEPATH:
    case IS_EMAIL_USERNAME: case IS_EMAIL_SMTPEMAILADDRESS: case IS_EMAILNAME_OR_ADDRESS:
    case IS_TELEPHONE_FULLTELEPHONENUMBER: case IS_TELEPHONE_COUNTRYCODE: case IS_TELEPHONE_AREACODE: case IS_TELEPHONE_LOCALNUMBER:
    case IS_DIGITS: case IS_NUMBER: case IS_NUMBER_FULLWIDTH: case IS_ADDRESS_POSTALCODE:
    case IS_CURRENCY_AMOUNTANDSYMBOL: case IS_CURRENCY_AMOUNT: case IS_CURRENCY_CHINESE:
    case IS_DATE_FULLDATE: case IS_DATE_MONTH: case IS_DATE_DAY: case IS_DATE_YEAR:
    case IS_TIME_FULLTIME: case IS_TIME_HOUR: case IS_TIME_MINORSEC:
    case IS_ALPHANUMERIC_HALFWIDTH: case IS_ALPHANUMERIC_FULLWIDTH: case IS_FORMULA: case IS_FORMULA_NUMBER:
    case IS_REGULAREXPRESSION: case IS_SRGS: case IS_XML: case IS_ENUMSTRING: return false;
    default: return true;
    }
}
inline bool disabled_compartment(ITfContext* context, REFGUID id) {
    ComPtr<ITfCompartmentMgr> manager;
    if (FAILED(context->QueryInterface(IID_ITfCompartmentMgr, reinterpret_cast<void**>(manager.put())))) return true;
    ComPtr<ITfCompartment> compartment;
    if (FAILED(manager->GetCompartment(id, compartment.put()))) return true;
    VARIANT value; VariantInit(&value);
    const auto hr = compartment->GetValue(&value);
    const bool disabled = FAILED(hr) || (value.vt == VT_I4 && value.lVal != 0);
    VariantClear(&value); return disabled;
}
// Called only inside the host edit session. No secure text is read or ranked.
// `is_private`: the app asks that nothing typed is kept, as an incognito window does.
inline bool allows_conversion(ITfContext* context, TfEditCookie cookie, bool* is_private = nullptr) {
    if (is_private) *is_private = false;
    TF_STATUS status{};
    if (FAILED(context->GetStatus(&status)) || (status.dwDynamicFlags & TF_SD_READONLY) ||
        disabled_compartment(context, GUID_COMPARTMENT_KEYBOARD_DISABLED) ||
        disabled_compartment(context, GUID_COMPARTMENT_EMPTYCONTEXT)) return false;
    GUITHREADINFO gui{}; gui.cbSize = sizeof(gui);
    if (GetGUIThreadInfo(GetCurrentThreadId(), &gui) && gui.hwndFocus) {
        const auto style = GetWindowLongPtrW(gui.hwndFocus, GWL_STYLE);
        wchar_t name[64]{}; GetClassNameW(gui.hwndFocus, name, 64);
        if ((_wcsicmp(name,L"Edit") == 0 || wcsstr(name,L"RichEdit") || wcsstr(name,L"RICHEDIT")) && (style & ES_PASSWORD)) return false;
        // Console input has no dependable TSF text-store/undo contract.
        if (wcsstr(name,L"Console") || wcsstr(name,L"CASCADIA")) return false;
    }
    TF_SELECTION selected{}; ULONG count = 0;
    if (FAILED(context->GetSelection(cookie, TF_DEFAULT_SELECTION, 1, &selected, &count)) || count != 1 || !selected.range) return false;
    ComPtr<ITfRange> range(selected.range); selected.range->Release();
    // Input scope belongs to the application, not to this text service.
    ComPtr<ITfReadOnlyProperty> property;
    const auto described = context->GetAppProperty(GUID_PROP_INPUTSCOPE, property.put());
    if (described == E_FAIL) {
        // Windows' own text host (TextInputHost) cannot say what its field is: type, but keep nothing.
        if (is_private) *is_private = true;
        return true;
    }
    if (FAILED(described) || !property) return false;
    VARIANT value; VariantInit(&value);
    const auto hr = property->GetValue(cookie, range.get(), &value);
    // Rich Edit (Notepad) answers E_FAIL when it declares no input scope: ordinary text.
    bool allowed = !FAILED(hr) || (hr == E_FAIL && value.vt == VT_EMPTY);
    if (allowed && value.vt == VT_UNKNOWN && value.punkVal) {
        ComPtr<ITfInputScope> scope;
        if (FAILED(value.punkVal->QueryInterface(IID_ITfInputScope, reinterpret_cast<void**>(scope.put())))) allowed = false;
        else {
            InputScope* scopes = nullptr; UINT n = 0;
            if (FAILED(scope->GetInputScopes(&scopes, &n))) allowed = false;
            else for (UINT i = 0; i < n; ++i) {
                if (!prose_scope(scopes[i])) allowed = false;
                if (is_private && scopes[i] == IS_PRIVATE) *is_private = true;
            }
            CoTaskMemFree(scopes);
        }
    } else if (allowed && value.vt != VT_EMPTY) allowed = false;
    VariantClear(&value); return allowed;
}
}
