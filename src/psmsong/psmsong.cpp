// Placeholder for psmsong.dll of MSN Messenger 7.5 (7.5.0324). It has the original's export
// table, so programs find the entry points they expect. The class factory creates nothing.
// Retail ImageBase: 0x00400000 (22 RTTI types, 4 COM exports)
//   @1 DllCanUnloadNow     @ 0x00404B05
//   @2 DllGetClassObject   @ 0x00406769
//   @3 DllRegisterServer   @ 0x00406DE2
//   @4 DllUnregisterServer @ 0x00406DFC
//
// Not rebuilt: the original hands the song playing in Windows Media Player to
// msnmsgr.exe via WM_COPYDATA (class "MsnMsgrUIManager", dwData = 0x547).

#include <windows.h>
#include <string>

#include "msnp_modern.h"

namespace {
LONG g_locks = 0;

class CEmptyFactory final : public IClassFactory {
public:
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppv) override {
        if (!ppv) return E_POINTER;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IClassFactory)) {
            *ppv = static_cast<IClassFactory *>(this);
            AddRef();
            return S_OK;
        }
        *ppv = NULL;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return static_cast<ULONG>(InterlockedIncrement(&g_locks)); }
    ULONG STDMETHODCALLTYPE Release() override { return static_cast<ULONG>(InterlockedDecrement(&g_locks)); }
    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown *, REFIID, void **ppv) override {
        if (ppv) *ppv = NULL;
        return CLASS_E_CLASSNOTAVAILABLE;
    }
    HRESULT STDMETHODCALLTYPE LockServer(BOOL fLock) override {
        if (fLock) InterlockedIncrement(&g_locks); else InterlockedDecrement(&g_locks);
        return S_OK;
    }
};

CEmptyFactory g_factory;
} // namespace

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(hinst);
    return TRUE;
}

extern "C" {

HRESULT WINAPI DllCanUnloadNow(void) { return (g_locks == 0) ? S_OK : S_FALSE; }

HRESULT WINAPI DllGetClassObject(REFCLSID /*rclsid*/, REFIID riid, LPVOID *ppv) {
    return g_factory.QueryInterface(riid, ppv);
}

HRESULT WINAPI DllRegisterServer(void) { return S_OK; }

HRESULT WINAPI DllUnregisterServer(void) { return S_OK; }

} // extern "C"
