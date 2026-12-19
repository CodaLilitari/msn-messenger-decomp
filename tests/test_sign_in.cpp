// Run from an isolated desktop. Only the rebuilt clients beside this fixture
// receive messages. No physical input, screen capture, account or credentials.
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <string>
#include <utility>

namespace {
#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr, "Sign-in check failed at line %d: %s\n", __LINE__, #expr); \
    return false; \
} } while (false)

template<class Test>
bool waitFor(Test ready) {
    for (int i=0; i<200; ++i) {
        if (ready()) return true;
        Sleep(40);
    }
    return false;
}

HWND window(DWORD pid, const char *cls) {
    HWND result=nullptr;
    waitFor([&] {
        HWND w=nullptr;
        while ((w=FindWindowExA(nullptr,w,cls,nullptr))) {
            DWORD owner=0;
            GetWindowThreadProcessId(w,&owner);
            if (pid==owner && IsWindowVisible(w)) {
                result=w;
                return true;
            }
        }
        return false;
    });
    return result;
}

bool shown(HWND w, int id, bool expected=true) {
    return waitFor([&] {
        HWND child=GetDlgItem(w,id);
        return child && !!IsWindowVisible(child)==expected;
    });
}

bool checkSignIn(DWORD pid, int era, HWND& frame) {
    frame=window(pid,era==50 ? "MSBLWindowClass" : "MsnEraMainWnd");
    CHECK(frame);
    if (era==50 || era==62) {
        HWND form=window(pid,era==50 ? "MSNSignOnDlgClass" : "#32770");
        CHECK(form && shown(form,3002));
        char cls[32]{};
        HWND password=GetDlgItem(form,3002);
        GetClassNameA(password,cls,sizeof(cls));
        CHECK(!lstrcmpiA(cls,"STATIC") && !IsWindowEnabled(password));
        CHECK(GetWindowLongA(GetDlgItem(form,3001),GWL_STYLE) & ES_READONLY);
        if (era==50) {
            CHECK(shown(form,3003,false));
            CHECK(PostMessageA(form,WM_COMMAND,3012,0));
            CHECK(shown(form,3003));
            CHECK(PostMessageA(form,WM_COMMAND,3005,0));
            return waitFor([&] { return !IsWindowVisible(form); });
        }
        CHECK(PostMessageA(form,WM_COMMAND,IDCANCEL,0));
        CHECK(waitFor([&] { return !IsWindow(form) && IsWindowEnabled(frame); }));
        CHECK(shown(frame,733) && shown(frame,101,false));
        CHECK(PostMessageA(frame,WM_COMMAND,733,0));
        form=window(pid,"#32770");
        CHECK(form && shown(form,3002));
        CHECK(PostMessageA(form,WM_COMMAND,IDOK,0));
    } else {
        CHECK(shown(frame,733) && shown(frame,734) && shown(frame,45002));
        CHECK(SendDlgItemMessageA(frame,45002,CB_GETCOUNT,0,0)==(era==2009 ? 4 : 7));
        CHECK(SendDlgItemMessageA(frame,45002,CB_SETCURSEL,1,0)==1);
        CHECK(SetWindowPos(frame,nullptr,0,0,342,620,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE));
        RECT button{},parent{};
        CHECK(GetWindowRect(GetDlgItem(frame,733),&button) && GetWindowRect(frame,&parent));
        CHECK(button.left>=parent.left && button.right<=parent.right &&
              button.top>=parent.top && button.bottom<=parent.bottom);
        CHECK(PostMessageA(GetDlgItem(frame,733),WM_KEYDOWN,VK_RETURN,0));
    }
    CHECK(shown(frame,101) && shown(frame,733,false));
    if (era!=62) {
        auto bar=GetMenu(frame);
        CHECK(bar);
        // Some Wine versions expose the HWND's menu handle but cannot read
        // another process's menu. Still require the status choice to survive.
        CHECK(SendDlgItemMessageA(frame,45002,CB_GETCURSEL,0,0)==1);
        if (GetMenuItemCount(bar)<0) {
            std::puts("SKIP Busy check mark: cross-process menu unavailable");
        } else {
            HMENU status=GetSubMenu(GetSubMenu(bar,0),3);
            CHECK(status && waitFor([&] {
                auto flags=GetMenuState(status,40168,MF_BYCOMMAND);
                return flags!=UINT(-1) && (flags & MF_CHECKED);
            }));
            std::puts("Busy menu check mark verified");
        }
    }
    CHECK(PostMessageA(frame,WM_COMMAND,735,0));
    CHECK(shown(frame,733) && shown(frame,101,false));
    if (era!=62) CHECK(waitFor([&] {
        return SendDlgItemMessageA(frame,45002,CB_GETCURSEL,0,0)==0;
    }));
    return true;
}

bool run(const wchar_t *name, int era) {
    wchar_t self[MAX_PATH]{},desktop[256]{};
    DWORD count=GetModuleFileNameW(nullptr,self,MAX_PATH),bytes=0;
    CHECK(count && count<MAX_PATH);
    std::wstring dir(self);
    dir.resize(dir.find_last_of(L'\\')+1);
    auto program=dir+name;
    auto args=L"\""+program+L"\" --built-in --signon";
    STARTUPINFOW startup{};
    startup.cb=sizeof(startup);
    CHECK(GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()),UOI_NAME,
                                    desktop,sizeof(desktop),&bytes));
    startup.lpDesktop=desktop;
    PROCESS_INFORMATION child{};
    CHECK(CreateProcessW(program.c_str(),args.data(),nullptr,nullptr,FALSE,0,nullptr,
                         dir.c_str(),&startup,&child));
    HWND frame=nullptr;
    bool ok=checkSignIn(child.dwProcessId,era,frame);
    if (frame) PostMessageA(frame,WM_CLOSE,0,0);
    if (WaitForSingleObject(child.hProcess,5000)!=WAIT_OBJECT_0) {
        TerminateProcess(child.hProcess,1);
        ok=false;
    }
    DWORD code=1;
    GetExitCodeProcess(child.hProcess,&code);
    CloseHandle(child.hThread);
    CloseHandle(child.hProcess);
    CHECK(ok && !code);
    return true;
}
} // namespace

int main() {
    for (auto client : {std::make_pair(L"msnmsgr.exe",50),{L"msn62.exe",62},
                        {L"msn75.exe",75},{L"wlm85.exe",85},{L"wlm2009.exe",2009}}) {
        std::printf("Checking %ls\n",client.first);
        if (!run(client.first,client.second)) return 1;
    }
    std::puts("All five offline sign-in checks passed.");
}
