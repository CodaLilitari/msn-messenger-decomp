// Placeholder for transp.dll of Windows Live Messenger 2009 (14.0.8117). It has the original's export
// table, so programs find the entry points they expect. The class factory creates nothing.
// Retail ImageBase: 0x5F300000 (8 exact exports)
//   @1 CreateObjectStoreService @ 0x5F32E785
//   @2 CreateTransportComObject @ 0x5F32BC1A
//   @3 CreateTransportService   @ 0x5F32A9F1
//   @4 InitTransportExeLogging  @ 0x5F32AA41
//   @5 DllCanUnloadNow          @ 0x5F32AEEC
//   @6 DllGetClassObject        @ 0x5F32DD36
//   @7 DllRegisterServer        @ 0x5F32E72B
//   @8 DllUnregisterServer      @ 0x5F32E748
//
// Not rebuilt: the original carries the MSNP18 connection and stores pictures from other people.

#include <windows.h>

namespace {
LONG g_locks = 0;

class CTranspFactory final : public IClassFactory {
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

CTranspFactory g_factory;
} // namespace

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(hinst);
    return TRUE;
}

extern "C" {

HRESULT WINAPI CreateObjectStoreService(void **ppOut) { if (ppOut) *ppOut = NULL; return E_NOTIMPL; }
HRESULT WINAPI CreateTransportComObject(REFCLSID, REFIID, void **ppOut) { if (ppOut) *ppOut = NULL; return E_NOTIMPL; }
HRESULT WINAPI CreateTransportService(void **ppOut) { if (ppOut) *ppOut = NULL; return E_NOTIMPL; }
HRESULT WINAPI InitTransportExeLogging(void) { return S_OK; }
HRESULT WINAPI DllCanUnloadNow(void) { return (g_locks == 0) ? S_OK : S_FALSE; }
HRESULT WINAPI DllGetClassObject(REFCLSID, REFIID riid, LPVOID *ppv) { return g_factory.QueryInterface(riid, ppv); }
HRESULT WINAPI DllRegisterServer(void) { return S_OK; }
HRESULT WINAPI DllUnregisterServer(void) { return S_OK; }

} // extern "C"
