// Placeholder for msgrapp.dll of MSN Messenger 7.5 (7.5.0324). It has the original's export
// table, so programs find the entry points they expect. The class factory creates nothing.
// Retail ImageBase: 0x00400000 (26 RTTI types, 4 COM exports)
//   @1 DllCanUnloadNow     @ 0x00403DBE
//   @2 DllGetClassObject   @ 0x00405B34
//   @3 DllRegisterServer   @ 0x0040679B
//   @4 DllUnregisterServer @ 0x004067AA
//
// Not rebuilt: the original hosts activities and games.

#include <windows.h>

namespace {
LONG g_locks = 0;

class CMsgrAppFactory final : public IClassFactory {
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

CMsgrAppFactory g_factory;
} // namespace

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(hinst);
    return TRUE;
}

extern "C" {

HRESULT WINAPI DllCanUnloadNow(void) { return (g_locks == 0) ? S_OK : S_FALSE; }
HRESULT WINAPI DllGetClassObject(REFCLSID, REFIID riid, LPVOID *ppv) { return g_factory.QueryInterface(riid, ppv); }
HRESULT WINAPI DllRegisterServer(void) { return S_OK; }
HRESULT WINAPI DllUnregisterServer(void) { return S_OK; }

} // extern "C"
