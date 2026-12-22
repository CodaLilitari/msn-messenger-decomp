// Drives MSN Messenger 5.0 desktops that are signed in to a private Escargot server. Run it with
// tools/check_desktop.sh, never against a public server.
#include <winsock2.h>
#include <windows.h>
#include <commctrl.h>
#include <wincrypt.h>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iterator>
#include <string>
#include <vector>

#include "../src/net/live_client.h"

namespace {

int failures = 0;
std::string server, passport, password;
std::string names[3];

// Control numbers of the client
constexpr int PanelText = 1003, PanelButton = 1004, Tree = 1002;
constexpr int Name = 3001, Password = 3002, Server = 3003, Ok = 3004, Expand = 3012, Passport = 3018, Hint = 3021;
constexpr int Log = 201, Input = 202, Send = 203, Smile = 205, Block = 208, Invite = 209, Note = 210;
constexpr const char *Frame = "MSBLWindowClass", *Form = "MSNSignOnDlgClass", *Chat = "IMWindowClass",
                     *Alert = "MSNPopupMsgClass", *Dialog = "#32770";

#define CHECK(condition)                                              \
    do {                                                              \
        if (!(condition)) {                                           \
            std::printf("FAIL line %d: %s\n", __LINE__, #condition);  \
            ++failures;                                               \
        }                                                             \
    } while (0)
// For steps that the rest of the check depends on.
#define NEED(condition)                                               \
    do {                                                              \
        if (!(condition)) {                                           \
            std::printf("STOP line %d: %s\n", __LINE__, #condition);  \
            ++failures;                                               \
            return;                                                   \
        }                                                             \
    } while (0)

bool Await(const std::function<bool()> &ready, int ms = 8000) {
    for (auto began = GetTickCount(); GetTickCount() - began < static_cast<DWORD>(ms); Sleep(20))
        if (ready()) return true;
    return ready();
}

std::wstring Wide(const std::string &utf8) {
    std::wstring out(utf8.size(), L'\0');
    out.resize(static_cast<size_t>(MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), out.data(),
                                                       static_cast<int>(out.size()))));
    return out;
}
std::string Narrow(const std::wstring &text) {
    std::string out(text.size() * 3, '\0');
    out.resize(static_cast<size_t>(WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), out.data(),
                                                       static_cast<int>(out.size()), nullptr, nullptr)));
    return out;
}
std::string Text(HWND window) {
    std::wstring text(20000, L'\0');
    text.resize(static_cast<size_t>(SendMessageW(window, WM_GETTEXT, text.size(), reinterpret_cast<LPARAM>(text.data()))));
    return Narrow(text);
}
std::string Text(HWND window, int id) { return Text(GetDlgItem(window, id)); }
bool Has(HWND window, const std::string &part) { return Text(window).find(part) != std::string::npos; }
bool Has(HWND window, int id, const std::string &part) { return Has(GetDlgItem(window, id), part); }
bool Gets(HWND window, int id, const std::string &part, int ms = 8000) {
    if (Await([&] { return Has(window, id, part); }, ms)) return true;
    std::printf("  it says \"%s\"\n", Text(window, id).c_str());
    return false;
}
void Enter(HWND window, int id, const std::string &text) {
    SendDlgItemMessageW(window, id, WM_SETTEXT, 0, reinterpret_cast<LPARAM>(Wide(text).c_str()));
}
void Choose(HWND window, UINT command) { PostMessageA(window, WM_COMMAND, command, 0); }
bool Shown(HWND window, int id) { return IsWindowVisible(GetDlgItem(window, id)) != FALSE; }

// One running msnmsgr.exe and the person using it.
struct Desk {
    std::string name;
    PROCESS_INFORMATION process{};
    explicit Desk(std::string who) : name(std::move(who)) {}
    ~Desk() {
        if (!process.hProcess) return;
        TerminateProcess(process.hProcess, 1);
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }

    bool start(const std::string &options) {
        char desktop[256]{};
        DWORD bytes = 0;
        GetUserObjectInformationA(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME, desktop, sizeof(desktop), &bytes);
        STARTUPINFOA info{};
        info.cb = sizeof(info);
        info.lpDesktop = desktop;
        std::string command = "msnmsgr.exe --built-in " + options;
        return CreateProcessA(".\\msnmsgr.exe", command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &info, &process);
    }
    std::vector<HWND> all(const char *cls, const std::string &title = "") const {
        std::vector<HWND> out;
        for (HWND w = nullptr; (w = FindWindowExA(nullptr, w, cls, nullptr));) {
            DWORD owner = 0;
            GetWindowThreadProcessId(w, &owner);
            if (owner == process.dwProcessId && IsWindowVisible(w) && (title.empty() || Has(w, title))) out.push_back(w);
        }
        return out;
    }
    HWND now(const char *cls, const std::string &title = "") const {
        const auto found = all(cls, title);
        return found.empty() ? nullptr : found[0];
    }
    HWND find(const char *cls, const std::string &title = "", int ms = 8000) const {
        HWND found = nullptr;
        Await([&] { return (found = now(cls, title)) != nullptr; }, ms);
        return found;
    }
    HWND frame() const { return find(Frame); }
    HWND chat(const std::string &with) const { return find(Chat, with + " - Conversation"); }

    // Close a message after checking what it says. 1055 is the client's own notice, 0xFFFF a system message box.
    bool notice(const std::string &text, WORD answer = IDOK) const {
        HWND w = nullptr;
        const bool right = Await([&] {
            for (HWND d : all(Dialog)) {
                w = d;
                if (Has(d, 1055, text) || Has(d, 0xFFFF, text)) return true;
            }
            return false;
        });
        if (!right && w) std::printf("  it says \"%s\"\n", (Text(w, 1055) + Text(w, 0xFFFF)).c_str());
        // Windows numbers the only button of its own notices like Cancel, Wine like OK.
        if (w) SendMessageA(w, WM_COMMAND, GetDlgItem(w, answer) ? answer : IDCANCEL, 0);
        return right && Await([&] { return !IsWindow(w); });
    }

    // Tree rows live in the other process, so read them through its memory.
    std::string row(HWND tree, HTREEITEM item) const {
        wchar_t text[200]{};
        auto remote = static_cast<char *>(VirtualAllocEx(process.hProcess, nullptr, 1024, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        if (!remote) return "";
        TVITEMW wanted{};
        wanted.mask = TVIF_TEXT;
        wanted.hItem = item;
        wanted.pszText = reinterpret_cast<wchar_t *>(remote + sizeof(wanted));
        wanted.cchTextMax = 200;
        WriteProcessMemory(process.hProcess, remote, &wanted, sizeof(wanted), nullptr);
        SendMessageW(tree, TVM_GETITEMW, 0, reinterpret_cast<LPARAM>(remote));
        ReadProcessMemory(process.hProcess, remote + sizeof(wanted), text, sizeof(text) - sizeof(wchar_t), nullptr);
        VirtualFreeEx(process.hProcess, remote, 0, MEM_RELEASE);
        return Narrow(text);
    }
    // Every row, headings flush left and people after a space. For example "Online (1), Ann,Not Online (0),"
    std::string rows() const {
        std::string out;
        HWND tree = GetDlgItem(now(Frame), Tree);
        for (auto heading = TreeView_GetRoot(tree); heading; heading = TreeView_GetNextSibling(tree, heading)) {
            out += row(tree, heading) + ",";
            for (auto one = TreeView_GetChild(tree, heading); one; one = TreeView_GetNextSibling(tree, one)) out += " " + row(tree, one) + ",";
        }
        return out;
    }
    bool shows(const std::string &part, int ms = 8000) const {
        std::string last;
        if (Await([&] { return (last = rows()).find(part) != std::string::npos; }, ms)) return true;
        std::printf("  %s's list is \"%s\"\n", name.c_str(), last.c_str());
        return false;
    }
    bool select(const std::string &title) const {
        HWND tree = GetDlgItem(frame(), Tree);
        for (auto heading = TreeView_GetRoot(tree); heading; heading = TreeView_GetNextSibling(tree, heading)) {
            if (!row(tree, heading).compare(0, title.size(), title)) return TreeView_SelectItem(tree, heading) != FALSE;
            for (auto one = TreeView_GetChild(tree, heading); one; one = TreeView_GetNextSibling(tree, one))
                if (!row(tree, one).compare(0, title.size(), title)) return TreeView_SelectItem(tree, one) != FALSE;
        }
        return false;
    }
    std::string selected() const {
        HWND tree = GetDlgItem(frame(), Tree);
        auto item = TreeView_GetSelection(tree);
        return item ? row(tree, item) : "";
    }

    std::string live() const { return "--server " + server + " --passport " + passport + " --account " + name; }
    bool sign_in(const std::string &secret) const {
        HWND form = find(Form);
        if (!form) return false;
        Enter(form, Password, secret);
        Choose(form, Ok);
        return Await([&] { return !IsWindow(form); });
    }
    bool ready() const {
        return Await([&] { HWND w = now(Frame); return w && Shown(w, Tree) && !Shown(w, PanelButton); });
    }
    // Answer the client's one-line questions.
    bool answer(const std::string &title, int box, const std::string &text) const {
        HWND w = find(Dialog, title);
        if (!w) return false;
        Enter(w, box, text);
        SendMessageA(w, WM_COMMAND, IDOK, 0);
        return Await([&] { return !IsWindow(w); });
    }
    HWND open(const std::string &with) const {
        if (!select(with)) return nullptr;
        Choose(frame(), 40040);
        return chat(with);
    }
    static void say(HWND conversation, const std::string &text) {
        Enter(conversation, Input, text);
        SendMessageA(conversation, WM_COMMAND, Send, 0);
    }
};

// Put back the settings of whoever runs this.
struct Settings {
    static constexpr wchar_t key[] = L"Software\\CodaLilitari\\ClassicClients\\MSN-5.0.0540";
    static constexpr const wchar_t *ids[] = {L"Server", L"Passport", L"SignInName"};
    wchar_t values[3][600]{};
    bool had[3]{};
    static std::string read(int i) {
        wchar_t value[600]{};
        DWORD bytes = sizeof(value);
        return RegGetValueW(HKEY_CURRENT_USER, key, ids[i], RRF_RT_REG_SZ, nullptr, value, &bytes) == ERROR_SUCCESS ? Narrow(value) : "";
    }
    Settings() {
        for (int i = 0; i < 3; ++i) {
            DWORD bytes = sizeof(values[i]);
            had[i] = RegGetValueW(HKEY_CURRENT_USER, key, ids[i], RRF_RT_REG_SZ, nullptr, values[i], &bytes) == ERROR_SUCCESS;
            RegDeleteKeyValueW(HKEY_CURRENT_USER, key, ids[i]);
        }
    }
    ~Settings() {
        for (int i = 0; i < 3; ++i) {
            if (had[i])
                RegSetKeyValueW(HKEY_CURRENT_USER, key, ids[i], REG_SZ, values[i],
                                static_cast<DWORD>((lstrlenW(values[i]) + 1) * sizeof(wchar_t)));
            else
                RegDeleteKeyValueW(HKEY_CURRENT_USER, key, ids[i]);
        }
    }
};

void Everything() {
    Desk ann(names[0]), ben(names[1]), cat(names[2]);

    // Choose the server in the dialog, as a new user would.
    NEED(ann.start("--signon"));
    HWND form = ann.find(Form);
    NEED(form && ann.frame());
    CHECK(Shown(ann.frame(), PanelButton) && !Shown(ann.frame(), Tree));
    CHECK(GetWindowLongA(GetDlgItem(form, Name), GWL_STYLE) & ES_READONLY);
    Choose(form, Expand);
    CHECK(Await([&] { return Shown(form, Server) && Shown(form, Passport); }));
    Enter(form, Server, "messenger.example.com");
    CHECK(Gets(form, Hint, "https://messenger.example.com/rdr/pprdr.asp"));
    CHECK(!(GetWindowLongA(GetDlgItem(form, Name), GWL_STYLE) & ES_READONLY));
    CHECK(SendDlgItemMessageA(form, Password, EM_GETPASSWORDCHAR, 0, 0) != 0);
    Enter(form, Passport, passport);
    CHECK(Gets(form, Hint, "without encryption"));
    Enter(form, Server, "not a server");
    Choose(form, Ok);
    CHECK(ann.notice("Type a server name"));
    Enter(form, Server, server);
    Choose(form, Ok);
    CHECK(ann.notice("complete e-mail address"));
    Enter(form, Name, names[0]);
    Choose(form, Ok);
    CHECK(ann.notice("Type your password"));
    CHECK(Settings::read(0) == server && Settings::read(1) == passport && Settings::read(2).empty());
    NEED(ann.sign_in("not the password"));
    CHECK(ann.notice("was not accepted"));
    form = ann.find(Form);
    NEED(form);
    CHECK(Text(form, Name) == names[0] && Text(form, Password).empty());
    NEED(ann.sign_in(password) && ann.ready());
    CHECK(Settings::read(2) == names[0]);
    CHECK(ann.shows("Online (0),Not Online (0),"));
    std::puts("choosing a server, a wrong password and signing in");

    // Ann adds Ben. He is asked, says yes and adds her.
    NEED(ben.start(ben.live() + " --signon") && ben.sign_in(password) && ben.ready());
    Choose(ann.frame(), 40282);
    CHECK(ann.answer("Add a Contact", 1024, "nobody@example.com"));
    CHECK(ann.notice("No account has that address"));
    Choose(ann.frame(), 40282);
    CHECK(ann.answer("Add a Contact", 1024, names[1]));
    HWND asked = ben.find(Dialog, "MSN Messenger");
    NEED(asked);
    CHECK(Gets(asked, 1032, names[0] + " has added you to his/her contact list."));
    SendMessageA(asked, WM_COMMAND, IDOK, 0);
    CHECK(ann.shows("Online (1), " + names[1] + ",Not Online (0),"));
    CHECK(ben.shows("Online (1), " + names[0] + ","));
    std::puts("contacts on both sides");

    // A conversation. It opens minimized for the person who did not start it, with an alert.
    HWND toBen = ann.open(names[1]);
    NEED(toBen);
    CHECK(!IsWindowEnabled(GetDlgItem(toBen, Send)));
    const std::string hello = "Hello \xD0\x9F\xD1\x80\xD0\xB8\xD0\xB2\xD0\xB5\xD1\x82 caf\xC3\xA9 100% <b>";
    Desk::say(toBen, hello);
    CHECK(Gets(toBen, Log, names[0] + " says:") && Has(toBen, Log, hello) && Text(toBen, Input).empty());
    HWND toAnn = ben.chat(names[0]);
    NEED(toAnn);
    CHECK(Gets(toAnn, Log, hello) && IsIconic(toAnn));
    CHECK(Gets(toAnn, Note, "Last message received on"));
    CHECK(ben.find(Alert));
    Choose(ben.frame(), 42133); // Click the alert
    CHECK(Await([&] { return !IsIconic(toAnn); }));
    SendDlgItemMessageW(toAnn, Input, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(L"typing this slowly"));
    CHECK(Gets(toBen, Note, names[1] + " is typing a message."));
    CHECK(IsWindowEnabled(GetDlgItem(toAnn, Send)));
    SendMessageA(toAnn, WM_COMMAND, Send, 0);
    CHECK(Gets(toBen, Log, "typing this slowly") && Gets(toBen, Note, "Last message received on"));
    CHECK(ben.all(Chat).size() == 1 && ann.all(Chat).size() == 1);
    Desk::say(toBen, "   ");
    CHECK(!Has(toAnn, Log, "\r\n   \r\n"));
    std::puts("messages, typing notices and alerts");

    // A long conversation follows the newest line, except for somebody who scrolled up to read.
    auto firstLine = [](HWND w) { return SendDlgItemMessageW(w, Log, EM_GETFIRSTVISIBLELINE, 0, 0); };
    for (int i = 1; i <= 5; ++i) Desk::say(toBen, "Part " + std::to_string(i) + "\r\nof a message\r\nthat is\r\nseveral lines\r\ntall");
    CHECK(Gets(toAnn, Log, "Part 5"));
    CHECK(Await([&] { return firstLine(toBen) > 5 && firstLine(toAnn) > 5; }));
    SendDlgItemMessageW(toAnn, Log, WM_VSCROLL, SB_TOP, 0);
    CHECK(firstLine(toAnn) == 0);
    Desk::say(toBen, "Still reading?");
    CHECK(Gets(toAnn, Log, "Still reading?") && firstLine(toAnn) == 0 && firstLine(toBen) > 5);
    std::puts("following a long conversation");

    // Status and name
    Choose(ben.frame(), 40168);
    CHECK(ann.shows("Online (1), " + names[1] + " (Busy),"));
    Choose(ben.frame(), 40171);
    CHECK(ann.shows(names[1] + " (On The Phone),"));
    Choose(ben.frame(), 40026);
    const std::string fancy = "Ben \xC3\xA9 \xD0\xB6 & Co";
    CHECK(ben.answer("Personal Settings", 1138, fancy));
    CHECK(ann.shows("Online (1), " + fancy + " (On The Phone),"));
    CHECK(Await([&] { return Has(toBen, fancy + " - Conversation"); }));
    Choose(ben.frame(), 40166);
    CHECK(ann.shows("Online (1), " + fancy + ","));
    std::puts("status and display name");

    // News that arrives just as a dialog closes. The dialog can swallow the message that announces it.
    for (int i = 0; i < 24; ++i) {
        Choose(ann.frame(), 40026);
        HWND dialog = ann.find(Dialog, "Personal Settings");
        NEED(dialog);
        Choose(ben.frame(), i % 2 ? 40166 : 40168);
        Sleep(static_cast<DWORD>(i % 8) * 3);
        SendMessageA(dialog, WM_COMMAND, IDCANCEL, 0);
        CHECK(Await([&] { return !IsWindow(dialog); }));
    }
    Choose(ben.frame(), 40168);
    CHECK(ann.shows("Online (1), " + fancy + " (Busy),"));
    Choose(ben.frame(), 40166);
    CHECK(ann.shows("Online (1), " + fancy + ","));
    std::puts("news while a dialog closes");

    // Three people
    NEED(cat.start(cat.live() + " --signon") && cat.sign_in(password) && cat.ready());
    PostMessageA(toBen, WM_COMMAND, Invite, 0);
    CHECK(ann.answer("Invite Someone", 1024, names[2]));
    CHECK(Gets(toBen, Log, names[2] + " has been added to the conversation."));
    CHECK(Gets(toAnn, Log, names[2] + " has been added to the conversation."));
    Desk::say(toBen, "Hello, both");
    CHECK(Gets(toAnn, Log, "Hello, both"));
    HWND atCat = cat.find(Chat);
    NEED(atCat);
    CHECK(Gets(atCat, Log, "Hello, both") && Await([&] { return Has(atCat, ", "); }));
    ShowWindow(atCat, SW_RESTORE);
    Desk::say(atCat, "Hello from Cat");
    CHECK(Gets(toAnn, Log, "Hello from Cat") && Gets(toBen, Log, "Hello from Cat"));
    PostMessageA(atCat, WM_CLOSE, 0, 0);
    CHECK(Gets(toBen, Log, names[2] + " has left the conversation."));
    std::puts("three people in one conversation");

    // Groups
    Choose(ann.frame(), 40285);
    CHECK(ann.shows("Other Contacts (1), " + fancy + ","));
    Choose(ann.frame(), 40271);
    CHECK(ann.answer("Add a Group", 1138, "Work & Play"));
    CHECK(ann.shows("Work & Play (0),"));
    CHECK(ann.select(fancy));
    Choose(ann.frame(), 45101); // Move to the second group
    CHECK(ann.shows("Work & Play (1), " + fancy + ","));
    CHECK(ann.selected() == fancy); // The selection follows
    CHECK(ann.select("Work & Play"));
    Choose(ann.frame(), 40056);
    CHECK(ann.notice("Only an empty group can be deleted"));
    CHECK(ann.select("Work & Play"));
    Choose(ann.frame(), 40055);
    CHECK(ann.answer("Rename Group", 1138, "Office"));
    CHECK(ann.shows("Office (1), " + fancy + ","));
    CHECK(ann.select(fancy));
    Choose(ann.frame(), 40281); // Remove from the group
    CHECK(ann.shows("Other Contacts (1), " + fancy + ",Office (0),"));
    CHECK(ann.select("Office"));
    Choose(ann.frame(), 40056);
    CHECK(ann.notice("Delete the group Office?"));
    CHECK(Await([&] { return ann.rows().find("Office") == std::string::npos; }));
    Choose(ann.frame(), 40286);
    CHECK(ann.shows("Online (1), " + fancy + ",Not Online (0),"));
    std::puts("groups");

    // Blocking from the conversation
    PostMessageA(toBen, WM_COMMAND, Block, 0);
    CHECK(ann.notice("If you block " + fancy));
    CHECK(ann.shows(fancy + " (Blocked),") && Gets(toBen, Block, "Unblock"));
    CHECK(ben.shows("Not Online (1), " + names[0] + ","));
    PostMessageA(toBen, WM_COMMAND, Block, 0);
    CHECK(ben.shows("Online (1), " + names[0] + ",") && Gets(toBen, Block, "Block"));
    std::puts("blocking");

    // The same account signs in elsewhere. The conversation waits, then goes on after signing in again.
    Enter(toBen, Input, "A draft");
    Sleep(500); // Escargot can drop notices about somebody who signs out within a moment of another change
    {
        msn::net::LiveClient other;
        msn::msnp8::Endpoint where{};
        msn::msnp8::parse_endpoint(server, where);
        other.start({where, passport, names[0], password}, [](msn::net::LiveEvent) {});
        CHECK(ann.notice("somewhere else"));
        CHECK(Await([&] { return Shown(ann.frame(), PanelButton) && !Shown(ann.frame(), Tree); }));
        CHECK(!IsWindowEnabled(GetDlgItem(toBen, Input)) && !IsWindowEnabled(GetDlgItem(toBen, Send)));
        CHECK(Gets(toBen, Note, "not signed in"));
        other.stop();
    }
    Choose(ann.frame(), PanelButton);
    NEED(ann.sign_in(password) && ann.ready());
    CHECK(Await([&] { return IsWindowEnabled(GetDlgItem(toBen, Input)) && IsWindowEnabled(GetDlgItem(toBen, Send)); }));
    CHECK(Text(toBen, Input) == "A draft");
    CHECK(ann.shows("Online (1), " + fancy + ","));
    SendMessageA(toBen, WM_COMMAND, Send, 0);
    CHECK(Gets(toAnn, Log, "A draft") && ben.all(Chat).size() == 1);
    std::puts("signing in elsewhere, and carrying on");

    // Somebody who is offline
    Sleep(500);
    Choose(cat.frame(), 40003);
    CHECK(WaitForSingleObject(cat.process.hProcess, 8000) == WAIT_OBJECT_0);
    DWORD code = 1;
    CHECK(GetExitCodeProcess(cat.process.hProcess, &code) && code == 0);
    Choose(ann.frame(), 40282);
    CHECK(ann.answer("Add a Contact", 1024, names[2]));
    CHECK(ann.shows("Not Online (1), " + names[2] + ","));
    HWND toCat = ann.open(names[2]);
    NEED(toCat);
    Desk::say(toCat, "Are you there?");
    CHECK(Gets(toCat, Log, "This message was not sent. " + names[2] + " appears to be offline."));
    CHECK(ann.select(names[2]));
    Choose(ann.frame(), 40043);
    CHECK(ann.notice("Delete " + names[2]));
    CHECK(ann.shows("Not Online (0),"));
    std::puts("someone who is offline, and removing a contact");

    // Signing out and leaving
    Sleep(500);
    Choose(ann.frame(), 40002);
    CHECK(Await([&] { return Shown(ann.frame(), PanelButton); }));
    CHECK(ben.shows("Not Online (1), " + names[0] + ","));
    for (auto *desk : {&ann, &ben}) {
        PostMessageA(desk->frame(), WM_CLOSE, 0, 0);
        CHECK(WaitForSingleObject(desk->process.hProcess, 8000) == WAIT_OBJECT_0);
        code = 1;
        CHECK(GetExitCodeProcess(desk->process.hProcess, &code) && code == 0);
    }
    std::puts("signing out and closing");
}

// Lets the clients trust the certificate made for this test, until the end of it. Only a private Wine profile or one of
// GitHub's build machines does that. Nobody else's list of trusted certificates is touched.
struct Trust {
    const bool wine = GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version") != nullptr;
    const bool allowed = wine || std::getenv("GITHUB_ACTIONS");
    HCERTSTORE store = nullptr;
    PCCERT_CONTEXT certificate = nullptr;

    explicit Trust(const char *file) {
        if (!file || !allowed) return;
        std::ifstream in(file, std::ios::binary);
        const std::string der(std::istreambuf_iterator<char>(in), {});
        // For a new entry in the list of one user, Windows shows a question. The list of the machine takes it at once.
        const DWORD list = wine ? CERT_SYSTEM_STORE_CURRENT_USER : CERT_SYSTEM_STORE_LOCAL_MACHINE;
        store = CertOpenStore(CERT_STORE_PROV_SYSTEM_W, 0, 0, list, L"ROOT");
        if (!store) return;
        CertAddEncodedCertificateToStore(store, X509_ASN_ENCODING, reinterpret_cast<const BYTE *>(der.data()),
                                         static_cast<DWORD>(der.size()), CERT_STORE_ADD_REPLACE_EXISTING, &certificate);
        CertControlStore(store, 0, CERT_STORE_CTRL_COMMIT, nullptr); // Wine writes it down only now.
    }
    ~Trust() {
        if (certificate) CertDeleteCertificateFromStore(certificate);
        if (store) CertCloseStore(store, 0);
    }
    Trust(const Trust &) = delete;
    Trust &operator=(const Trust &) = delete;
};

// A password page with https. At first nobody vouches for it, so the password must stay here.
void Encrypted() {
    {
        Desk ann(names[0]);
        NEED(ann.start(ann.live() + " --signon"));
        HWND form = ann.find(Form);
        NEED(form);
        Choose(form, Expand);
        CHECK(Await([&] { return Shown(form, Hint); }) && !Has(form, Hint, "without encryption"));
        NEED(ann.sign_in(password));
        CHECK(ann.notice("so nothing was sent"));
        CHECK(Await([&] { return Shown(ann.frame(), PanelButton); }));
    }
    std::puts("a password page with an unknown certificate is refused");
    const Trust trust(std::getenv("MSN_TRUST"));
    if (!trust.allowed) {
        std::puts("SKIP signing in over https: this computer keeps its list of trusted certificates");
        return;
    }
    NEED(trust.certificate);
    Desk ann(names[0]); // Wine reads the list of trusted certificates once in each program.
    NEED(ann.start(ann.live() + " --signon") && ann.sign_in(password) && ann.ready());
    std::puts("signing in over https");
}

} // namespace

int main(int argc, char **argv) {
    if (argc > 1 && std::string(argv[1]) == "--hold") { // An invisible window, for tools/check_desktop.sh
        MSG msg;
        const HWND window = CreateWindowA("STATIC", "", 0, 0, 0, 0, 0, nullptr, nullptr, nullptr, nullptr);
        while (window && GetMessageA(&msg, nullptr, 0, 0) > 0) DispatchMessageA(&msg);
        return 0;
    }
    auto setting = [](const char *name) {
        const char *value = std::getenv(name);
        return std::string(value ? value : "");
    };
    server = setting("MSN_SERVER");
    passport = setting("MSN_PASSPORT");
    password = setting("MSN_PASSWORD");
    std::string list = setting("MSN_NAMES") + ",";
    for (auto &name : names) {
        name = list.substr(0, list.find(','));
        list.erase(0, name.size() + 1);
    }
    if (server.empty() || passport.empty() || password.empty() || names[2].empty()) {
        std::puts("Run this through tools/check_desktop.sh.");
        return 2;
    }
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    WSADATA wsa{};
    WSAStartup(MAKEWORD(2, 2), &wsa);
    {
        Settings keep;
        if (argc > 1 && std::string(argv[1]) == "--https") Encrypted();
        else Everything();
    }
    std::printf(failures ? "%d checks failed\n" : "PASS MSN Messenger 5.0 desktops work on this server\n", failures);
    return failures != 0;
}
