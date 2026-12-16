// Decompiled from MSN Messenger 5.0.0540 msgsc.dll
// Original PDB path: e:\messenger\clientv5.0\client\msmsgsc\msnmsgr\obj\i386\msgsc.pdb
// Reference ImageBase: 0x69000000 (.text = 157,242 bytes, 2 exports, 69 RTTI types)
//   @1 DllCanUnloadNow   @ 0x6901239E
//   @2 DllGetClassObject @ 0x69012482
//
// CLSID dispatch tables verified @ 0x69001570 (special ATL), 0x69001540 (6 primary),
// and 0x69001530 (2 secondary: CLSID_Messenger, CLSID_MessengerApp).

#include <windows.h>
#include <objbase.h>

#include "msn_guids.h"

namespace {

LONG g_cLocks = 0;

bool IsKnownMsnClsid(REFCLSID rclsid) {
    return IsEqualCLSID(rclsid, CLSID_MsnSpecialAtl) ||
           IsEqualCLSID(rclsid, CLSID_MsnMessengerObj0) ||
           IsEqualCLSID(rclsid, CLSID_MsnMessengerObj1) ||
           IsEqualCLSID(rclsid, CLSID_MsnMessengerObj2) ||
           IsEqualCLSID(rclsid, CLSID_MsnMessengerObj3) ||
           IsEqualCLSID(rclsid, CLSID_MsnMessengerObj4) ||
           IsEqualCLSID(rclsid, CLSID_MsnMessengerObj5) ||
           IsEqualCLSID(rclsid, CLSID_Messenger) ||
           IsEqualCLSID(rclsid, CLSID_MessengerApp);
}

class CCLClassFactory final : public IClassFactory {
public:
    explicit CCLClassFactory(REFCLSID clsid) : clsid_(clsid) {
        InterlockedIncrement(&g_cLocks);
    }
    ~CCLClassFactory() {
        InterlockedDecrement(&g_cLocks);
    }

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

    ULONG STDMETHODCALLTYPE AddRef() override {
        return static_cast<ULONG>(InterlockedIncrement(&refCount_));
    }

    ULONG STDMETHODCALLTYPE Release() override {
        ULONG r = static_cast<ULONG>(InterlockedDecrement(&refCount_));
        if (r == 0) delete this;
        return r;
    }

    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown *pUnkOuter, REFIID riid, void **ppv) override {
        if (!ppv) return E_POINTER;
        *ppv = NULL;
        if (pUnkOuter != NULL) return CLASS_E_NOAGGREGATION;
        // Forward in-proc automation wrapper activation to msnmsgr.exe LocalServer32
        return CoCreateInstance(clsid_, NULL, CLSCTX_LOCAL_SERVER, riid, ppv);
    }

    HRESULT STDMETHODCALLTYPE LockServer(BOOL fLock) override {
        if (fLock) InterlockedIncrement(&g_cLocks);
        else       InterlockedDecrement(&g_cLocks);
        return S_OK;
    }

private:
    CLSID clsid_;
    LONG refCount_ = 1;
};

} // namespace

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID /*lpvReserved*/) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hinstDLL);
    }
    return TRUE;
}

extern "C" {

// Ordinal 1 @ 0x6901239E
STDAPI DllCanUnloadNow(void) {
    return (g_cLocks == 0) ? S_OK : S_FALSE;
}

// Ordinal 2 @ 0x69012482
STDAPI DllGetClassObject(REFCLSID rclsid, REFIID riid, LPVOID *ppv) {
    if (!ppv) {
        return E_POINTER;
    }
    *ppv = NULL;

    if (!IsEqualIID(riid, IID_IClassFactory) && !IsEqualIID(riid, IID_IUnknown)) {
        return E_NOINTERFACE;
    }
    if (!IsKnownMsnClsid(rclsid)) {
        return CLASS_E_CLASSNOTAVAILABLE;
    }

    auto *factory = new CCLClassFactory(rclsid);
    HRESULT hr = factory->QueryInterface(riid, ppv);
    factory->Release();
    return hr;
}

} // extern "C"
