// Placeholder for presim.dll of Windows Live Messenger 2012 (16.4.3528). It has the original's export
// table, so programs find the entry points they expect. The class factory creates nothing.
// Retail ImageBase: 0x10000000 (10 exact exports; speaks MSNP17..MSNP21)
//   @1  CreateIdentity             @ 0x1002906F
//   @2  GetAutoSigninIdentity      @ 0x100730DC
//   @3  InitializeIdentity         @ 0x10029C03
//   @4  UninitializeIdentity       @ 0x10024707
//   @5  CreatePlatformService      @ 0x100835C7
//   @6  CreatePlatformUserServices @ 0x1003CA83
//   @7  DllCanUnloadNow            @ 0x10024422
//   @8  DllGetClassObject          @ 0x10013114
//   @9  DllRegisterServer          @ 0x100835D2
//   @10 DllUnregisterServer        @ 0x100835F2
//
// Retail CHL credentials (unobfuscated @ 0x10032EC0):
//   PROD0120PW!CCV9@ / C1BX{V4W}Q3*10SM (64-bit CHL hash @ 0x10032440).

#include <windows.h>

namespace {
LONG g_locks = 0;

class CPresimFactory final : public IClassFactory {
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

CPresimFactory g_factory;
} // namespace

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(hinst);
    return TRUE;
}

extern "C" {

HRESULT WINAPI CreateIdentity(void **ppOut) { if (ppOut) *ppOut = NULL; return E_NOTIMPL; }
HRESULT WINAPI GetAutoSigninIdentity(void **ppOut) { if (ppOut) *ppOut = NULL; return S_FALSE; }
HRESULT WINAPI InitializeIdentity(void) { return S_OK; }
HRESULT WINAPI UninitializeIdentity(void) { return S_OK; }
HRESULT WINAPI CreatePlatformService(void **ppOut) { if (ppOut) *ppOut = NULL; return E_NOTIMPL; }
HRESULT WINAPI CreatePlatformUserServices(void **ppOut) { if (ppOut) *ppOut = NULL; return E_NOTIMPL; }
HRESULT WINAPI DllCanUnloadNow(void) { return (g_locks == 0) ? S_OK : S_FALSE; }
HRESULT WINAPI DllGetClassObject(REFCLSID, REFIID riid, LPVOID *ppv) { return g_factory.QueryInterface(riid, ppv); }
HRESULT WINAPI DllRegisterServer(void) { return S_OK; }
HRESULT WINAPI DllUnregisterServer(void) { return S_OK; }

} // extern "C"
