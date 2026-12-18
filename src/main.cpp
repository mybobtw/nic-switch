#define NOMINMAX
#define UNICODE
#define _UNICODE
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <map>
#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#ifndef APP_VER
#define APP_VER L"dev"
#endif
using std::wstring; using std::vector;

enum { ID_TAB = 100, ID_LIST, ID_APPLYSEL, ID_BTN_APPLY, ID_BTN_ENABLE, ID_BTN_DISABLE, ID_BTN_REFRESH,
       ID_P_SEL, ID_P_NAME, ID_P_DHCP, ID_P_IP, ID_P_MASK, ID_P_GW, ID_P_DNS1, ID_P_DNS2, ID_P_SAVE,
       ID_S_EN, ID_S_NIC, ID_S_PROF, ID_S_MODE, ID_S_DAY, ID_S_HH, ID_S_MM, ID_S_SAVE,
       ID_O_AUTO, ID_STATUS, ID_TM_POLL = 900, ID_TM_SCHED, ID_TRAY_SHOW = 950, ID_TRAY_EXIT };
const UINT WM_TRAY = WM_APP + 1;

struct Prof { wstring name, ip, mask, gw, dns1, dns2; bool dhcp = true; };
struct Sched { bool en = false; wstring nic; int prof = 0, mode = 0, day = 1, hh = 8, mm = 0; };
struct Nic { wstring name, desc, type, ip; bool up; };

static Prof g_prof[3];
static Sched g_s;
static vector<Nic> g_nics;
static wstring g_sig, g_ini;
static HWND g_wnd, g_tab, g_list, g_status;
static HFONT g_font;
static vector<std::pair<HWND, int>> g_ctl;
static std::map<int, COLORREF> g_btnClr;
static const COLORREF g_tabClr[4] = { RGB(0,120,215), RGB(16,137,62), RGB(202,80,16), RGB(136,23,152) };
static NOTIFYICONDATAW g_nid;
static int g_lastFire = -1;

// ---------- helpers ----------
static HWND H(int id) { return GetDlgItem(g_wnd, id); }
static wstring Txt(int id) { wchar_t b[256]; GetWindowTextW(H(id), b, 256); return b; }
static void SetStatus(const wstring& s) { SetWindowTextW(g_status, s.c_str()); }
static wstring IniGet(const wchar_t* sec, const wchar_t* key, const wchar_t* def = L"") {
    wchar_t b[256]; GetPrivateProfileStringW(sec, key, def, b, 256, g_ini.c_str()); return b; }
static void IniSet(const wchar_t* sec, const wchar_t* key, const wstring& v) {
    WritePrivateProfileStringW(sec, key, v.c_str(), g_ini.c_str()); }
static int IniInt(const wchar_t* sec, const wchar_t* key, int d) {
    return GetPrivateProfileIntW(sec, key, d, g_ini.c_str()); }
static bool ValidIp(const wstring& s) { in_addr a; return InetPtonW(AF_INET, s.c_str(), &a) == 1; }

static int RunCmd(const wstring& args) {
    wchar_t sys[MAX_PATH]; GetSystemDirectoryW(sys, MAX_PATH);
    wstring cmd = L"\"" + wstring(sys) + L"\\netsh.exe\" " + args;
    STARTUPINFOW si{ sizeof si }; PROCESS_INFORMATION pi{};
    if (!CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) return -1;
    WaitForSingleObject(pi.hProcess, 60000);
    DWORD ec = 1; GetExitCodeProcess(pi.hProcess, &ec);
    CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    return (int)ec;
}

// ---------- config ----------
static void LoadCfg() {
    for (int i = 0; i < 3; i++) {
        wchar_t sec[16]; wsprintfW(sec, L"Profile%d", i + 1);
        Prof& p = g_prof[i];
        wchar_t dn[16]; wsprintfW(dn, L"方案%d", i + 1);
        p.name = IniGet(sec, L"Name", dn); p.dhcp = IniInt(sec, L"Dhcp", 1) != 0;
        p.ip = IniGet(sec, L"Ip"); p.mask = IniGet(sec, L"Mask", L"255.255.255.0"); p.gw = IniGet(sec, L"Gw");
        p.dns1 = IniGet(sec, L"Dns1"); p.dns2 = IniGet(sec, L"Dns2");
    }
    g_s.en = IniInt(L"Schedule", L"Enabled", 0) != 0; g_s.nic = IniGet(L"Schedule", L"Nic");
    g_s.prof = IniInt(L"Schedule", L"Profile", 0); g_s.mode = IniInt(L"Schedule", L"Mode", 0);
    g_s.day = IniInt(L"Schedule", L"Day", 1); g_s.hh = IniInt(L"Schedule", L"Hour", 8); g_s.mm = IniInt(L"Schedule", L"Min", 0);
}
static void SaveProf(int i) {
    wchar_t sec[16]; wsprintfW(sec, L"Profile%d", i + 1); Prof& p = g_prof[i];
    IniSet(sec, L"Name", p.name); IniSet(sec, L"Dhcp", p.dhcp ? L"1" : L"0"); IniSet(sec, L"Ip", p.ip);
    IniSet(sec, L"Mask", p.mask); IniSet(sec, L"Gw", p.gw); IniSet(sec, L"Dns1", p.dns1); IniSet(sec, L"Dns2", p.dns2);
}
static void SaveSched() {
    IniSet(L"Schedule", L"Enabled", g_s.en ? L"1" : L"0"); IniSet(L"Schedule", L"Nic", g_s.nic);
    IniSet(L"Schedule", L"Profile", std::to_wstring(g_s.prof)); IniSet(L"Schedule", L"Mode", std::to_wstring(g_s.mode));
    IniSet(L"Schedule", L"Day", std::to_wstring(g_s.day)); IniSet(L"Schedule", L"Hour", std::to_wstring(g_s.hh));
    IniSet(L"Schedule", L"Min", std::to_wstring(g_s.mm));
}

// ---------- adapters ----------
static vector<Nic> EnumNics() {
    vector<Nic> out; ULONG len = 32768; vector<BYTE> buf;
    ULONG fl = GAA_FLAG_INCLUDE_ALL_INTERFACES | GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER;
    ULONG r;
    do { buf.resize(len); r = GetAdaptersAddresses(AF_INET, fl, nullptr, (PIP_ADAPTER_ADDRESSES)buf.data(), &len); } while (r == ERROR_BUFFER_OVERFLOW);
    if (r != NO_ERROR) return out;
    for (auto a = (PIP_ADAPTER_ADDRESSES)buf.data(); a; a = a->Next) {
        if (a->IfType != IF_TYPE_ETHERNET_CSMACD && a->IfType != IF_TYPE_IEEE80211) continue;
        Nic n; n.name = a->FriendlyName; n.desc = a->Description;
        n.type = a->IfType == IF_TYPE_IEEE80211 ? L"無線" : L"有線";
        n.up = a->OperStatus == IfOperStatusUp;
        for (auto u = a->FirstUnicastAddress; u; u = u->Next) {
            wchar_t ip[64];
            if (InetNtopW(AF_INET, &((sockaddr_in*)u->Address.lpSockaddr)->sin_addr, ip, 64)) { n.ip = ip; break; }
        }
        out.push_back(n);
    }
    return out;
}
static void RefreshNics(bool force) {
    auto v = EnumNics(); wstring sig;
    for (auto& n : v) sig += n.name + (n.up ? L"|1|" : L"|0|") + n.ip + L";";
    if (!force && sig == g_sig) return;
    g_sig = sig; g_nics = v;
    int sel = ListView_GetNextItem(g_list, -1, LVNI_SELECTED);
    ListView_DeleteAllItems(g_list);
    HWND cb = H(ID_S_NIC); wstring cur = Txt(ID_S_NIC); if (cur.empty()) cur = g_s.nic;
    SendMessageW(cb, CB_RESETCONTENT, 0, 0);
    for (int i = 0; i < (int)g_nics.size(); i++) {
        Nic& n = g_nics[i];
        LVITEMW it{}; it.mask = LVIF_TEXT; it.iItem = i; it.pszText = (LPWSTR)n.name.c_str();
        ListView_InsertItem(g_list, &it);
        ListView_SetItemText(g_list, i, 1, (LPWSTR)n.type.c_str());
        ListView_SetItemText(g_list, i, 2, (LPWSTR)(n.up ? L"已連線" : L"未連線/已停用"));
        ListView_SetItemText(g_list, i, 3, (LPWSTR)n.ip.c_str());
        ListView_SetItemText(g_list, i, 4, (LPWSTR)n.desc.c_str());
        SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)n.name.c_str());
    }
    int idx = (int)SendMessageW(cb, CB_FINDSTRINGEXACT, -1, (LPARAM)cur.c_str());
    SendMessageW(cb, CB_SETCURSEL, idx >= 0 ? idx : (g_nics.empty() ? -1 : 0), 0);
    if (sel >= 0 && sel < (int)g_nics.size()) ListView_SetItemState(g_list, sel, LVIS_SELECTED, LVIS_SELECTED);
}
static wstring ApplyProfile(const wstring& nic, const Prof& p) {
    if (nic.find(L'"') != wstring::npos) return L"網卡名稱含不支援字元";
    wstring q = L"name=\"" + nic + L"\"";
    int e = 0;
    if (p.dhcp) {
        e |= RunCmd(L"interface ip set address " + q + L" source=dhcp");
        e |= RunCmd(L"interface ip set dnsservers " + q + L" source=dhcp");
    } else {
        if (!ValidIp(p.ip) || !ValidIp(p.mask) || (!p.gw.empty() && !ValidIp(p.gw)) ||
            (!p.dns1.empty() && !ValidIp(p.dns1)) || (!p.dns2.empty() && !ValidIp(p.dns2))) return L"IP 格式錯誤";
        e |= RunCmd(L"interface ip set address " + q + L" static " + p.ip + L" " + p.mask + (p.gw.empty() ? L"" : L" " + p.gw));
        if (p.dns1.empty()) e |= RunCmd(L"interface ip set dnsservers " + q + L" source=dhcp");
        else {
            e |= RunCmd(L"interface ip set dnsservers " + q + L" static " + p.dns1 + L" primary validate=no");
            if (!p.dns2.empty()) e |= RunCmd(L"interface ip add dnsservers " + q + L" " + p.dns2 + L" index=2 validate=no");
        }
    }
    return e ? L"套用失敗（netsh 回傳錯誤）" : L"已套用「" + p.name + L"」至 " + nic;
}

// ---------- UI ----------
static void ShowPage(int pg) { for (auto& c : g_ctl) ShowWindow(c.first, c.second == pg ? SW_SHOW : SW_HIDE); }
static HWND Mk(int pg, const wchar_t* cls, const wchar_t* txt, DWORD st, int x, int y, int w, int h, int id, COLORREF clr = 0) {
    HWND c = CreateWindowExW(0, cls, txt, WS_CHILD | st, x, y, w, h, g_wnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
    g_ctl.push_back({ c, pg }); if (clr) g_btnClr[id] = clr; return c;
}
static void Lbl(int pg, const wchar_t* t, int x, int y, int w = 120) { Mk(pg, L"STATIC", t, SS_LEFT, x, y + 4, w, 24, 0); }
static HWND Btn(int pg, const wchar_t* t, int x, int y, int w, int id, COLORREF c) { return Mk(pg, L"BUTTON", t, BS_OWNERDRAW | WS_TABSTOP, x, y, w, 32, id, c); }
static HWND Edt(int pg, int x, int y, int w, int id) { return Mk(pg, L"EDIT", L"", WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP, x, y, w, 26, id); }
static HWND Cmb(int pg, int x, int y, int w, int id) { return Mk(pg, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, x, y, w, 220, id); }
static void AddItems(int id, std::initializer_list<const wchar_t*> l) { for (auto s : l) SendMessageW(H(id), CB_ADDSTRING, 0, (LPARAM)s); }
static void RefreshProfCombos() {
    for (int id : { ID_APPLYSEL, ID_P_SEL, ID_S_PROF }) {
        int c = (int)SendMessageW(H(id), CB_GETCURSEL, 0, 0); if (c < 0) c = 0;
        SendMessageW(H(id), CB_RESETCONTENT, 0, 0);
        for (auto& p : g_prof) SendMessageW(H(id), CB_ADDSTRING, 0, (LPARAM)p.name.c_str());
        SendMessageW(H(id), CB_SETCURSEL, c, 0);
    }
}
static void LoadProfUi() {
    int i = (int)SendMessageW(H(ID_P_SEL), CB_GETCURSEL, 0, 0); if (i < 0) return; Prof& p = g_prof[i];
    SetWindowTextW(H(ID_P_NAME), p.name.c_str()); SendMessageW(H(ID_P_DHCP), BM_SETCHECK, p.dhcp, 0);
    SetWindowTextW(H(ID_P_IP), p.ip.c_str()); SetWindowTextW(H(ID_P_MASK), p.mask.c_str());
    SetWindowTextW(H(ID_P_GW), p.gw.c_str()); SetWindowTextW(H(ID_P_DNS1), p.dns1.c_str()); SetWindowTextW(H(ID_P_DNS2), p.dns2.c_str());
    for (int id = ID_P_IP; id <= ID_P_DNS2; id++) EnableWindow(H(id), !p.dhcp);
}
static const wchar_t* RUNKEY = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static bool AutoGet() { return RegGetValueW(HKEY_CURRENT_USER, RUNKEY, L"NicSwitch", RRF_RT_REG_SZ, nullptr, nullptr, nullptr) == ERROR_SUCCESS; }
static void AutoSet(bool on) {
    if (on) { wchar_t p[MAX_PATH]; GetModuleFileNameW(nullptr, p, MAX_PATH); wstring v = L"\"" + wstring(p) + L"\" --tray";
        RegSetKeyValueW(HKEY_CURRENT_USER, RUNKEY, L"NicSwitch", REG_SZ, v.c_str(), (DWORD)((v.size() + 1) * 2)); }
    else RegDeleteKeyValueW(HKEY_CURRENT_USER, RUNKEY, L"NicSwitch");
}
static void ToTray() { ShowWindow(g_wnd, SW_HIDE); }
static void FromTray() { ShowWindow(g_wnd, SW_SHOW); ShowWindow(g_wnd, SW_RESTORE); SetForegroundWindow(g_wnd); }
static int SelNic() { return ListView_GetNextItem(g_list, -1, LVNI_SELECTED); }

static void CheckEnv() {
    wstring msg;
    wchar_t sys[MAX_PATH]; GetSystemDirectoryW(sys, MAX_PATH);
    if (GetFileAttributesW((wstring(sys) + L"\\netsh.exe").c_str()) == INVALID_FILE_ATTRIBUTES)
        msg += L"缺少 netsh.exe。請以系統管理員執行 PowerShell：\r\nsfc /scannow\r\n\r\n";
    HANDLE t; TOKEN_ELEVATION te{}; DWORD n;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &t)) { GetTokenInformation(t, TokenElevation, &te, sizeof te, &n); CloseHandle(t); }
    if (!te.TokenIsElevated) {
        wchar_t p[MAX_PATH]; GetModuleFileNameW(nullptr, p, MAX_PATH);
        msg += L"未以系統管理員身分執行，無法變更網卡。請執行：\r\nStart-Process \"" + wstring(p) + L"\" -Verb RunAs\r\n\r\n";
    }
    if (!LoadLibraryW(L"iphlpapi.dll")) msg += L"缺少 iphlpapi.dll。請執行：\r\nsfc /scannow\r\n";
    if (!msg.empty()) MessageBoxW(nullptr, msg.c_str(), L"環境檢查", MB_ICONWARNING);
}

static LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CREATE: {
        g_wnd = h;
        g_tab = CreateWindowExW(0, WC_TABCONTROLW, L"", WS_CHILD | WS_VISIBLE | TCS_OWNERDRAWFIXED, 10, 10, 740, 440, h, (HMENU)ID_TAB, nullptr, nullptr);
        const wchar_t* tn[] = { L"網卡管理", L"網路方案", L"排程", L"選項" };
        for (int i = 0; i < 4; i++) { TCITEMW ti{}; ti.mask = TCIF_TEXT; ti.pszText = (LPWSTR)tn[i]; TabCtrl_InsertItem(g_tab, i, &ti); }
        // page 0
        g_list = Mk(0, WC_LISTVIEWW, L"", LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_BORDER | WS_TABSTOP, 20, 50, 720, 260, ID_LIST);
        ListView_SetExtendedListViewStyle(g_list, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
        const wchar_t* cn[] = { L"名稱", L"類型", L"狀態", L"IPv4", L"說明" }; int cw[] = { 130, 60, 120, 120, 280 };
        for (int i = 0; i < 5; i++) { LVCOLUMNW c{}; c.mask = LVCF_TEXT | LVCF_WIDTH; c.pszText = (LPWSTR)cn[i]; c.cx = cw[i]; ListView_InsertColumn(g_list, i, &c); }
        Lbl(0, L"套用方案：", 20, 326, 90); Cmb(0, 115, 326, 200, ID_APPLYSEL);
        Btn(0, L"套用到選取網卡", 325, 324, 150, ID_BTN_APPLY, RGB(0,120,215));
        Btn(0, L"啟用網卡", 485, 324, 110, ID_BTN_ENABLE, RGB(16,137,62));
        Btn(0, L"停用網卡", 605, 324, 110, ID_BTN_DISABLE, RGB(196,43,28));
        Btn(0, L"重新整理", 20, 370, 110, ID_BTN_REFRESH, RGB(96,96,96));
        // page 1
        Lbl(1, L"選擇方案：", 40, 60); Cmb(1, 170, 60, 220, ID_P_SEL);
        Lbl(1, L"方案名稱：", 40, 96); Edt(1, 170, 96, 220, ID_P_NAME);
        Mk(1, L"BUTTON", L"使用 DHCP（自動取得）", BS_AUTOCHECKBOX | WS_TABSTOP, 170, 132, 260, 26, ID_P_DHCP);
        Lbl(1, L"IP 位址：", 40, 168); Edt(1, 170, 168, 220, ID_P_IP);
        Lbl(1, L"子網路遮罩：", 40, 204); Edt(1, 170, 204, 220, ID_P_MASK);
        Lbl(1, L"預設閘道：", 40, 240); Edt(1, 170, 240, 220, ID_P_GW);
        Lbl(1, L"慣用 DNS：", 40, 276); Edt(1, 170, 276, 220, ID_P_DNS1);
        Lbl(1, L"其他 DNS：", 40, 312); Edt(1, 170, 312, 220, ID_P_DNS2);
        Btn(1, L"儲存方案", 170, 360, 120, ID_P_SAVE, RGB(16,137,62));
        // page 2
        Mk(2, L"BUTTON", L"啟用排程（關閉視窗時縮小至系統匣）", BS_AUTOCHECKBOX | WS_TABSTOP, 40, 60, 400, 26, ID_S_EN);
        Lbl(2, L"網卡：", 40, 100); Cmb(2, 170, 100, 300, ID_S_NIC);
        Lbl(2, L"套用方案：", 40, 140); Cmb(2, 170, 140, 220, ID_S_PROF);
        Lbl(2, L"週期：", 40, 180); Cmb(2, 170, 180, 120, ID_S_MODE);
        Lbl(2, L"星期：", 40, 220); Cmb(2, 170, 220, 120, ID_S_DAY);
        Lbl(2, L"時間（時:分）：", 40, 260, 130); Edt(2, 170, 260, 50, ID_S_HH); Lbl(2, L":", 226, 260, 10); Edt(2, 240, 260, 50, ID_S_MM);
        Btn(2, L"儲存排程", 170, 310, 120, ID_S_SAVE, RGB(202,80,16));
        // page 3
        Mk(3, L"BUTTON", L"隨 Windows 開機自動啟動（啟動後隱藏至系統匣）", BS_AUTOCHECKBOX | WS_TABSTOP, 40, 60, 500, 26, ID_O_AUTO);
        Lbl(3, (L"版本：" + wstring(APP_VER)).c_str(), 40, 110, 400);
        { HWND lg = Mk(3, L"STATIC", L"", SS_ICON, 40, 150, 128, 128, 0);
          SendMessageW(lg, STM_SETICON, (WPARAM)(HICON)LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1), IMAGE_ICON, 128, 128, 0), 0); }
        g_status = Mk(-1, L"STATIC", L"就緒", SS_LEFT | WS_VISIBLE, 10, 460, 740, 24, ID_STATUS);
        AddItems(ID_S_MODE, { L"每日", L"每週" });
        AddItems(ID_S_DAY, { L"週日", L"週一", L"週二", L"週三", L"週四", L"週五", L"週六" });
        RefreshProfCombos();
        SendMessageW(H(ID_P_SEL), CB_SETCURSEL, 0, 0); LoadProfUi();
        SendMessageW(H(ID_S_PROF), CB_SETCURSEL, g_s.prof, 0); SendMessageW(H(ID_S_MODE), CB_SETCURSEL, g_s.mode, 0);
        SendMessageW(H(ID_S_DAY), CB_SETCURSEL, g_s.day, 0); SendMessageW(H(ID_S_EN), BM_SETCHECK, g_s.en, 0);
        SetWindowTextW(H(ID_S_HH), std::to_wstring(g_s.hh).c_str()); SetWindowTextW(H(ID_S_MM), std::to_wstring(g_s.mm).c_str());
        SendMessageW(H(ID_O_AUTO), BM_SETCHECK, AutoGet(), 0);
        EnableWindow(H(ID_S_DAY), g_s.mode == 1);
        EnumChildWindows(h, [](HWND c, LPARAM) -> BOOL { SendMessageW(c, WM_SETFONT, (WPARAM)g_font, TRUE); return TRUE; }, 0);
        RefreshNics(true); ShowPage(0);
        g_nid = { sizeof g_nid }; g_nid.hWnd = h; g_nid.uID = 1; g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
        g_nid.uCallbackMessage = WM_TRAY; g_nid.hIcon = LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1)); wcscpy_s(g_nid.szTip, L"Nic Switch");
        Shell_NotifyIconW(NIM_ADD, &g_nid);
        SetTimer(h, ID_TM_POLL, 3000, nullptr); SetTimer(h, ID_TM_SCHED, 10000, nullptr);
        return 0; }
    case WM_NOTIFY: {
        NMHDR* nh = (NMHDR*)l;
        if (nh->idFrom == ID_TAB && nh->code == TCN_SELCHANGE) ShowPage(TabCtrl_GetCurSel(g_tab));
        return 0; }
    case WM_DRAWITEM: {
        auto d = (DRAWITEMSTRUCT*)l;
        if (d->CtlType == ODT_TAB) {
            wchar_t t[32]; TCITEMW ti{}; ti.mask = TCIF_TEXT; ti.pszText = t; ti.cchTextMax = 32; TabCtrl_GetItem(g_tab, d->itemID, &ti);
            COLORREF c = g_tabClr[d->itemID % 4]; bool sel = (d->itemState & ODS_SELECTED) != 0;
            if (!sel) c = RGB((GetRValue(c) + 255 * 2) / 3, (GetGValue(c) + 255 * 2) / 3, (GetBValue(c) + 255 * 2) / 3);
            HBRUSH b = CreateSolidBrush(c); FillRect(d->hDC, &d->rcItem, b); DeleteObject(b);
            SetBkMode(d->hDC, TRANSPARENT); SetTextColor(d->hDC, sel ? RGB(255,255,255) : RGB(30,30,30));
            DrawTextW(d->hDC, t, -1, &d->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            return TRUE;
        }
        if (d->CtlType == ODT_BUTTON) {
            COLORREF c = g_btnClr[d->CtlID]; if (d->itemState & ODS_SELECTED) c = RGB(GetRValue(c) / 2, GetGValue(c) / 2, GetBValue(c) / 2);
            if (d->itemState & ODS_DISABLED) c = RGB(170,170,170);
            HBRUSH b = CreateSolidBrush(c); FillRect(d->hDC, &d->rcItem, b); DeleteObject(b);
            wchar_t t[64]; GetWindowTextW(d->hwndItem, t, 64);
            SetBkMode(d->hDC, TRANSPARENT); SetTextColor(d->hDC, RGB(255,255,255));
            DrawTextW(d->hDC, t, -1, &d->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            return TRUE;
        }
        break; }
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)w; SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, (HWND)l == g_status ? RGB(180,60,0) : RGB(20,60,140));
        return (LRESULT)GetSysColorBrush(COLOR_BTNFACE); }
    case WM_COMMAND: {
        int id = LOWORD(w), ev = HIWORD(w);
        switch (id) {
        case ID_BTN_REFRESH: RefreshNics(true); SetStatus(L"已重新整理"); break;
        case ID_BTN_APPLY: case ID_BTN_ENABLE: case ID_BTN_DISABLE: {
            int s = SelNic(); if (s < 0 || s >= (int)g_nics.size()) { SetStatus(L"請先選取網卡"); break; }
            const wstring nm = g_nics[s].name; wstring r;
            SetCursor(LoadCursorW(nullptr, IDC_WAIT));
            if (id == ID_BTN_APPLY) r = ApplyProfile(nm, g_prof[std::max(0, (int)SendMessageW(H(ID_APPLYSEL), CB_GETCURSEL, 0, 0))]);
            else { bool en = id == ID_BTN_ENABLE;
                r = RunCmd(L"interface set interface name=\"" + nm + L"\" admin=" + (en ? L"enabled" : L"disabled")) ? L"操作失敗" : (en ? L"已啟用 " : L"已停用 ") + nm; }
            Sleep(800); RefreshNics(true); SetStatus(r); break; }
        case ID_P_SEL: if (ev == CBN_SELCHANGE) LoadProfUi(); break;
        case ID_P_DHCP: if (ev == BN_CLICKED) { bool d = SendMessageW(H(ID_P_DHCP), BM_GETCHECK, 0, 0) == BST_CHECKED;
            for (int i = ID_P_IP; i <= ID_P_DNS2; i++) EnableWindow(H(i), !d); } break;
        case ID_P_SAVE: {
            int i = (int)SendMessageW(H(ID_P_SEL), CB_GETCURSEL, 0, 0); if (i < 0) break; Prof& p = g_prof[i];
            Prof q = p; q.name = Txt(ID_P_NAME); q.dhcp = SendMessageW(H(ID_P_DHCP), BM_GETCHECK, 0, 0) == BST_CHECKED;
            q.ip = Txt(ID_P_IP); q.mask = Txt(ID_P_MASK); q.gw = Txt(ID_P_GW); q.dns1 = Txt(ID_P_DNS1); q.dns2 = Txt(ID_P_DNS2);
            if (q.name.empty()) q.name = p.name;
            if (!q.dhcp && (!ValidIp(q.ip) || !ValidIp(q.mask) || (!q.gw.empty() && !ValidIp(q.gw)) ||
                (!q.dns1.empty() && !ValidIp(q.dns1)) || (!q.dns2.empty() && !ValidIp(q.dns2)))) { SetStatus(L"IP 格式錯誤，未儲存"); break; }
            p = q; SaveProf(i); RefreshProfCombos(); SetStatus(L"方案已儲存"); break; }
        case ID_S_MODE: if (ev == CBN_SELCHANGE) EnableWindow(H(ID_S_DAY), SendMessageW(H(ID_S_MODE), CB_GETCURSEL, 0, 0) == 1); break;
        case ID_S_SAVE: {
            int hh = _wtoi(Txt(ID_S_HH).c_str()), mm = _wtoi(Txt(ID_S_MM).c_str());
            if (hh < 0 || hh > 23 || mm < 0 || mm > 59) { SetStatus(L"時間格式錯誤"); break; }
            g_s.en = SendMessageW(H(ID_S_EN), BM_GETCHECK, 0, 0) == BST_CHECKED; g_s.nic = Txt(ID_S_NIC);
            g_s.prof = std::max(0, (int)SendMessageW(H(ID_S_PROF), CB_GETCURSEL, 0, 0));
            g_s.mode = std::max(0, (int)SendMessageW(H(ID_S_MODE), CB_GETCURSEL, 0, 0));
            g_s.day = std::max(0, (int)SendMessageW(H(ID_S_DAY), CB_GETCURSEL, 0, 0)); g_s.hh = hh; g_s.mm = mm;
            SaveSched(); SetStatus(g_s.en ? L"排程已啟用" : L"排程已儲存（未啟用）"); break; }
        case ID_O_AUTO: if (ev == BN_CLICKED) AutoSet(SendMessageW(H(ID_O_AUTO), BM_GETCHECK, 0, 0) == BST_CHECKED); break;
        case ID_TRAY_SHOW: FromTray(); break;
        case ID_TRAY_EXIT: DestroyWindow(h); break;
        }
        return 0; }
    case WM_TIMER:
        if (w == ID_TM_POLL) RefreshNics(false);
        else if (w == ID_TM_SCHED && g_s.en) {
            SYSTEMTIME t; GetLocalTime(&t);
            bool hit = t.wHour == g_s.hh && t.wMinute == g_s.mm && (g_s.mode == 0 || t.wDayOfWeek == g_s.day);
            int key = t.wDay * 1440 + t.wHour * 60 + t.wMinute;
            if (hit && key != g_lastFire) { g_lastFire = key;
                SetStatus(L"[排程] " + ApplyProfile(g_s.nic, g_prof[g_s.prof])); RefreshNics(true); }
        }
        return 0;
    case WM_TRAY:
        if (l == WM_LBUTTONDBLCLK) FromTray();
        else if (l == WM_RBUTTONUP) {
            HMENU mn = CreatePopupMenu(); AppendMenuW(mn, MF_STRING, ID_TRAY_SHOW, L"顯示"); AppendMenuW(mn, MF_STRING, ID_TRAY_EXIT, L"結束");
            POINT p; GetCursorPos(&p); SetForegroundWindow(h); TrackPopupMenu(mn, TPM_RIGHTBUTTON, p.x, p.y, 0, h, nullptr); DestroyMenu(mn);
        }
        return 0;
    case WM_CLOSE:
        if (g_s.en) { ToTray(); return 0; }
        break;
    case WM_DESTROY: Shell_NotifyIconW(NIM_DELETE, &g_nid); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, PWSTR cmd, int) {
    CheckEnv();
    INITCOMMONCONTROLSEX ic{ sizeof ic, ICC_TAB_CLASSES | ICC_LISTVIEW_CLASSES }; InitCommonControlsEx(&ic);
    wchar_t p[MAX_PATH]; GetModuleFileNameW(nullptr, p, MAX_PATH); g_ini = p; g_ini = g_ini.substr(0, g_ini.find_last_of(L'\\')) + L"\\nic-switch.ini";
    LoadCfg();
    g_font = CreateFontW(-14, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Microsoft JhengHei UI");
    WNDCLASSW wc{}; wc.lpfnWndProc = Proc; wc.hInstance = hi; wc.lpszClassName = L"NicSwitch";
    wc.hbrBackground = GetSysColorBrush(COLOR_BTNFACE); wc.hCursor = LoadCursorW(nullptr, IDC_ARROW); wc.hIcon = LoadIconW(hi, MAKEINTRESOURCEW(1));
    RegisterClassW(&wc);
    RECT r{ 0, 0, 760, 495 }; AdjustWindowRect(&r, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);
    HWND w = CreateWindowW(L"NicSwitch", (L"網卡切換工具 " + wstring(APP_VER)).c_str(), WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, nullptr, nullptr, hi, nullptr);
    if (!w) return 1;
    if (!wcsstr(cmd, L"--tray")) ShowWindow(w, SW_SHOW);
    MSG m; while (GetMessageW(&m, nullptr, 0, 0) > 0) { if (!IsDialogMessageW(w, &m)) { TranslateMessage(&m); DispatchMessageW(&m); } }
    return 0;
}
