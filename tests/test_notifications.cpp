// Launch only adjacent rebuilt clients on the current isolated desktop.
// This fixture sends messages to its own child windows. No desktop input,
// registry setup, original programs, live accounts or capture is required.
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <string>
#include <utility>

namespace {
#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr,"Notification test failed at line %d: %s\n",__LINE__,#expr); \
    return false; \
} } while (false)

template<class Test> bool waitFor(Test ready) {
    for (int i=0;i<150;++i) {
        if (ready()) return true;
        Sleep(40);
    }
    return false;
}

struct Client {
    PROCESS_INFORMATION child{};
    HWND main=nullptr;
    const char *alertClass,*chatClass;
    explicit Client(int era) {
        alertClass=era==50 ? "MSNPopupMsgClass" : "MsnEraToastWnd";
        chatClass=era==50 ? "IMWindowClass" : "MsnEraConvWnd";
    }
    ~Client() {
        if (!child.hProcess) return;
        if (main) PostMessage(main,WM_CLOSE,0,0);
        if (WaitForSingleObject(child.hProcess,3000)!=WAIT_OBJECT_0) {
            TerminateProcess(child.hProcess,1);
            WaitForSingleObject(child.hProcess,2000);
        }
        CloseHandle(child.hThread);
        CloseHandle(child.hProcess);
    }

    HWND find(const char *cls,HWND after=nullptr) const {
        HWND candidate=after;
        while ((candidate=FindWindowExA(nullptr,candidate,cls,nullptr))) {
            DWORD pid=0;
            GetWindowThreadProcessId(candidate,&pid);
            if (pid==child.dwProcessId && IsWindowVisible(candidate)) return candidate;
        }
        return nullptr;
    }
    HWND window(const char *cls) const {
        HWND result=nullptr;
        waitFor([&] {return (result=find(cls))!=nullptr;});
        return result;
    }
    bool launch(const wchar_t *name,int era) {
        wchar_t path[MAX_PATH]{},desktop[256]{};
        DWORD len=GetModuleFileNameW(nullptr,path,MAX_PATH),bytes=0;
        CHECK(len && len<MAX_PATH);
        std::wstring dir(path);
        dir.resize(dir.find_last_of(L'\\')+1);
        auto program=dir+name;
        auto args=L"\""+program+L"\" --preview --built-in";
        STARTUPINFOW startup{};
        startup.cb=sizeof(startup);
        CHECK(GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()),UOI_NAME,
                                        desktop,sizeof(desktop),&bytes));
        startup.lpDesktop=desktop;
        CHECK(CreateProcessW(program.c_str(),args.data(),nullptr,nullptr,FALSE,0,nullptr,
                             dir.c_str(),&startup,&child));
        main=window(era==50 ? "MSBLWindowClass" : "MsnEraMainWnd");
        CHECK(main);
        return true;
    }
    bool click(HWND alert,int x,int y) const {
        return PostMessage(alert,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,y)) &&
               PostMessage(alert,WM_LBUTTONUP,0,MAKELPARAM(x,y)) &&
               waitFor([&] {return !IsWindow(alert);});
    }
    bool key(UINT vk) const { return PostMessage(main,WM_KEYDOWN,vk,0)!=FALSE; }
    bool command(UINT id) const { return PostMessage(main,WM_COMMAND,id,0)!=FALSE; }

    bool exercise(int era) {
        HWND chat=window(chatClass),alert=window(alertClass);
        CHECK(chat && alert);
        CHECK(GetWindowLong(alert,GWL_EXSTYLE)&WS_EX_NOACTIVATE);
        RECT r{}; CHECK(GetWindowRect(alert,&r));
        MONITORINFO info{}; info.cbSize=sizeof(info);
        CHECK(GetMonitorInfo(MonitorFromWindow(main,MONITOR_DEFAULTTONEAREST),&info));
        CHECK(r.right==info.rcWork.right-4 && r.bottom==info.rcWork.bottom-4);
        CHECK(r.left>=info.rcWork.left && r.top>=info.rcWork.top);
        int width=r.right-r.left,height=r.bottom-r.top;
        CHECK(width==(era<75 ? 226 : era==75 ? 252 : era==85 ? 262 : 270));
        CHECK(height==(era==50 ? 86 : era==62 ? 94 : era==75 ? 108 : 106));
        CHECK(click(alert,width-12,10));
        CHECK(!find("#32770") && IsWindowVisible(chat));

        // F6 selects an inactive alert. Tab selects its options link.
        CHECK(command(42130) && (alert=window(alertClass)));
        CHECK(key(VK_F6) && key(VK_TAB) && key(VK_RETURN));
        auto dialog=window("#32770");
        CHECK(dialog && waitFor([&] {return GetDlgItem(dialog,1006)!=nullptr;}));
        CHECK(IsDlgButtonChecked(dialog,1006)==BST_CHECKED);
        CHECK(IsWindowEnabled(GetDlgItem(dialog,1222)));
        CHECK(!IsWindowEnabled(GetDlgItem(dialog,1223)));
        CHECK(!!GetDlgItem(dialog,1505)==(era==2009));
        CHECK(!!GetDlgItem(dialog,1503)==(era==85));
        CHECK(PostMessage(GetDlgItem(dialog,1006),BM_CLICK,0,0));
        CHECK(PostMessage(dialog,WM_COMMAND,IDOK,0));
        CHECK(waitFor([&] {return !IsWindow(dialog);}));
        CHECK(command(42130));
        Sleep(300);
        CHECK(!find(alertClass));

        // A message focuses this existing draft without opening a second chat.
        HWND editor=GetDlgItem(chat,202);
        CHECK(editor && SendMessageA(editor,WM_SETTEXT,0,reinterpret_cast<LPARAM>("draft")));
        CHECK(command(42131) && (alert=window(alertClass)));
        CHECK(click(alert,width/2,height/2));
        Sleep(200);
        CHECK(find(chatClass)==chat && !find(chatClass,chat));
        CHECK(SendMessage(editor,WM_GETTEXTLENGTH,0,0)==5);
        CHECK(PostMessage(chat,WM_CLOSE,0,0) && waitFor([&] {return !IsWindow(chat);}));
        CHECK(command(42131) && (alert=window(alertClass)));
        CHECK(click(alert,width/2,height/2));
        CHECK(window(chatClass));

        if (era==2009) {
            CHECK(command(42132) && (alert=window(alertClass)));
            CHECK(click(alert,width/2,height/2));
            dialog=window("#32770");
            CHECK(dialog && waitFor([&] {return GetDlgItem(dialog,769)!=nullptr;}));
            CHECK(PostMessage(GetDlgItem(dialog,769),BM_CLICK,0,0));
            CHECK(PostMessage(dialog,WM_COMMAND,IDOK,0));
            CHECK(waitFor([&] {return !IsWindow(dialog);}));
            CHECK(command(42132));
            Sleep(300);
            CHECK(!find(alertClass));
        }

        CHECK(command(42131) && (alert=window(alertClass)));
        CHECK(key(VK_F6) && key(VK_ESCAPE));
        CHECK(waitFor([&] {return !IsWindow(alert);}));
        CHECK(PostMessage(main,WM_CLOSE,0,0));
        CHECK(WaitForSingleObject(child.hProcess,4000)==WAIT_OBJECT_0);
        main=nullptr;
        DWORD code=1;
        CHECK(GetExitCodeProcess(child.hProcess,&code) && code==0);
        return true;
    }
};
} // namespace

int main() {
    for (auto client : {std::make_pair(L"msnmsgr.exe",50),{L"msn62.exe",62},
                        {L"msn75.exe",75},{L"wlm85.exe",85},{L"wlm2009.exe",2009}}) {
        std::printf("Checking %ls\n",client.first);
        Client instance(client.second);
        if (!instance.launch(client.first,client.second) || !instance.exercise(client.second)) return 1;
    }
    std::puts("All five offline notification checks passed.");
}
