#pragma once
#include "windows_support.h"
#include <oleauto.h>
#include <vector>

namespace neptype::tsf {
// The suggestions on screen, for Windows Search, full-screen games and other apps that draw the
// list themselves (TSF "UILess" mode). It holds only the visible rows, so row N is Ctrl+N here too.
class CandidateUi final : public ITfCandidateListUIElement, private Lifetime {
public:
    void update(ITfContext* context, std::vector<std::wstring> rows, std::size_t selected) {
        document_.reset(); context->GetDocumentMgr(document_.put());
        rows_ = std::move(rows); selected_ = static_cast<UINT>(selected);
    }
    bool shown() const { return shown_; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** out) override {
        if (!out) return E_POINTER; *out = nullptr;
        if (iid != IID_IUnknown && iid != IID_ITfUIElement && iid != IID_ITfCandidateListUIElement) return E_NOINTERFACE;
        *out = static_cast<ITfCandidateListUIElement*>(this); AddRef(); return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs_; }
    ULONG STDMETHODCALLTYPE Release() override { const auto n = --refs_; if (!n) delete this; return n; }
    HRESULT STDMETHODCALLTYPE GetDescription(BSTR* out) override { return text(L"NepType suggestions", out); }
    HRESULT STDMETHODCALLTYPE GetGUID(GUID* out) override {
        if (!out) return E_POINTER;
        *out = {0xb6a68f96,0x5819,0x4b7f,{0x85,0x69,0xa1,0x15,0x90,0xd1,0x20,0x04}}; return S_OK;
    }
    HRESULT STDMETHODCALLTYPE Show(BOOL show) override { shown_ = show != FALSE; return S_OK; }
    HRESULT STDMETHODCALLTYPE IsShown(BOOL* out) override { if (!out) return E_POINTER; *out = shown_; return S_OK; }
    HRESULT STDMETHODCALLTYPE GetUpdatedFlags(DWORD* out) override {
        if (!out) return E_POINTER;
        *out = TF_CLUIE_DOCUMENTMGR | TF_CLUIE_COUNT | TF_CLUIE_SELECTION | TF_CLUIE_STRING | TF_CLUIE_PAGEINDEX | TF_CLUIE_CURRENTPAGE;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetDocumentMgr(ITfDocumentMgr** out) override {
        if (!out) return E_POINTER; *out = document_.get();
        if (!*out) return E_FAIL;
        (*out)->AddRef(); return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetCount(UINT* out) override { if (!out) return E_POINTER; *out = static_cast<UINT>(rows_.size()); return S_OK; }
    HRESULT STDMETHODCALLTYPE GetSelection(UINT* out) override { if (!out) return E_POINTER; *out = selected_; return S_OK; }
    HRESULT STDMETHODCALLTYPE GetString(UINT index, BSTR* out) override {
        if (!out) return E_POINTER; *out = nullptr;
        return index < rows_.size() ? text(rows_[index], out) : E_INVALIDARG;
    }
    HRESULT STDMETHODCALLTYPE GetPageIndex(UINT* starts, UINT size, UINT* pages) override {
        if (!pages) return E_POINTER; *pages = 1;
        if (starts && size) *starts = 0;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE SetPageIndex(UINT*, UINT) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetCurrentPage(UINT* out) override { if (!out) return E_POINTER; *out = 0; return S_OK; }
private:
    static HRESULT text(const std::wstring& value, BSTR* out) {
        if (!out) return E_POINTER;
        *out = SysAllocStringLen(value.data(), static_cast<UINT>(value.size())); return *out ? S_OK : E_OUTOFMEMORY;
    }
    ULONG refs_ = 0;
    std::vector<std::wstring> rows_;
    UINT selected_ = 0;
    bool shown_ = true;
    ComPtr<ITfDocumentMgr> document_;
};
}
