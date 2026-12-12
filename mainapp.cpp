// Quick Clicker v1.0 - Saf C++17 / Win32 API + GDI+
// Hafif, sıfır harici bağımlılıklı, yüksek hassasiyetli oto-tıklayıcı.
// Derleme:
//   MinGW-w64: g++ -O3 -std=c++17 -municode -mwindows QuickClicker.cpp -o QuickClicker.exe -lgdiplus -ldwmapi -lwinmm -lshell32 -luser32 -lgdi32 -lcomctl32 -lole32 -luuid -static
//   MSVC     : cl /O2 /std:c++17 /EHsc /DUNICODE /D_UNICODE QuickClicker.cpp user32.lib gdi32.lib gdiplus.lib dwmapi.lib winmm.lib shell32.lib ole32.lib advapi32.lib /link /SUBSYSTEM:WINDOWS /OUT:QuickClicker.exe

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>
#include <dwmapi.h>
#include <objidl.h>
#include <gdiplus.h>
#include <mmsystem.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cwctype>
#include <fstream>
#include <map>
#include <mutex>
#include <queue>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(linker, "/SUBSYSTEM:WINDOWS")
#endif

// ---------------------------------------------------------------------------
// SÜRÜM & SABİTLER
// ---------------------------------------------------------------------------
static constexpr const wchar_t* APP_NAME = L"Quick Clicker";
static constexpr const wchar_t* APP_FOLDER_NAME = L"Quick Clicker";
static constexpr const wchar_t* APP_VERSION = L"v1.0";
static constexpr const wchar_t* DONATE_URL = L"https://donate.bynogame.com/scaletta74123";
static constexpr const wchar_t* OFFICIAL_URL = L"https://quick-clicker.turkomen74.workers.dev/";

static constexpr int MAX_CPS = 200;
static constexpr int MIN_CPS = 1;
static constexpr int MAX_ACCEL = 100;
static constexpr int MIN_ACCEL = 1;

static constexpr ULONG_PTR INJECT_MARK = 0x54554B4D; // "TUKM"
static constexpr DWORD QC_CREATE_WAITABLE_TIMER_HIGH_RESOLUTION = 0x00000002;
static constexpr DWORD QC_PROCESS_POWER_THROTTLING = 4;

// Özel pencere mesajları
static constexpr UINT WM_TRAYICON_NOTIFY = WM_APP + 1;
static constexpr UINT WM_UI_SYNC_BIND = WM_APP + 2;
static constexpr UINT WM_TRAY_ACTION = WM_APP + 3;

static constexpr UINT_PTR TIMER_TRAY_SINGLE = 101;
static constexpr UINT_PTR TIMER_RESET_STATUS = 102;

// Tema Renkleri (Python sürümüyle birebir aynı)
static constexpr COLORREF COL_BG = RGB(8, 8, 8);       // #080808
static constexpr COLORREF COL_CARD = RGB(18, 18, 18);    // #121212
static constexpr COLORREF COL_BTN_DARK = RGB(26, 26, 26);    // #1a1a1a
static constexpr COLORREF COL_BTN_HOVER = RGB(37, 37, 37);    // #252525
static constexpr COLORREF COL_CANCEL_BG = RGB(24, 24, 24);    // #181818
static constexpr COLORREF COL_CANCEL_HOV = RGB(34, 34, 34);    // #222222
static constexpr COLORREF COL_TRACK_BG = RGB(74, 77, 80);    // #4A4D50
static constexpr COLORREF COL_BORDER_DARK = RGB(42, 42, 42);    // #2a2a2a
static constexpr COLORREF COL_MENU_BG = RGB(13, 13, 13);    // #0d0d0d
static constexpr COLORREF COL_MENU_HOV = RGB(28, 28, 28);    // #1c1c1c
static constexpr COLORREF COL_MENU_SEP = RGB(36, 36, 36);    // #242424
static constexpr COLORREF COL_SOCIAL_BG = RGB(11, 11, 11);    // #0b0b0b
static constexpr COLORREF COL_SOCIAL_BDR = RGB(30, 30, 30);    // #1e1e1e
static constexpr COLORREF COL_SOCIAL_HOV = RGB(16, 16, 16);    // #101010
static constexpr COLORREF COL_ICON_BOX = RGB(20, 20, 20);    // #141414

static constexpr COLORREF COL_ACCENT = RGB(58, 58, 255);   // #3a3aff
static constexpr COLORREF COL_ACCENT_HOV = RGB(83, 83, 255);   // #5353ff
static constexpr COLORREF COL_ACCENT_SOFT = RGB(100, 100, 255); // #6464ff
static constexpr COLORREF COL_ACCENT_TEXT = RGB(109, 109, 255); // #6d6dff
static constexpr COLORREF COL_DARK_HOVER = RGB(19, 19, 36);    // #131324

static constexpr COLORREF COL_WHITE = RGB(255, 255, 255);
static constexpr COLORREF COL_MUTED = RGB(102, 102, 102); // #666666
static constexpr COLORREF COL_SUBTLE = RGB(138, 138, 138); // #8a8a8a
static constexpr COLORREF COL_INACTIVE = RGB(119, 119, 119); // #777777
static constexpr COLORREF COL_VERSION = RGB(201, 201, 201); // #c9c9c9
static constexpr COLORREF COL_DESC = RGB(154, 154, 154); // #9a9a9a

static inline Gdiplus::Color GpCol(COLORREF c, BYTE a = 255) {
    return Gdiplus::Color(a, GetRValue(c), GetGValue(c), GetBValue(c));
}

// ---------------------------------------------------------------------------
// SÜREÇ OPTİMİZASYONU (Windows)
// ---------------------------------------------------------------------------
static void TuneProcess() {
    HANDLE proc = GetCurrentProcess();
    SetPriorityClass(proc, ABOVE_NORMAL_PRIORITY_CLASS);

    typedef BOOL(WINAPI* PFN_SetProcessInformation)(HANDLE, int, LPVOID, DWORD);
    HMODULE k32 = GetModuleHandleW(L"kernel32.dll");
    if (k32) {
        auto fn = reinterpret_cast<PFN_SetProcessInformation>(
            GetProcAddress(k32, "SetProcessInformation"));
        if (fn) {
            struct {
                ULONG Version;
                ULONG ControlMask;
                ULONG StateMask;
            } state = { 1, 0x1 | 0x4, 0 };
            fn(proc, QC_PROCESS_POWER_THROTTLING, &state, sizeof(state));
        }
    }
}

static void TrimMemory() {
    SetProcessWorkingSetSize(GetCurrentProcess(), static_cast<SIZE_T>(-1), static_cast<SIZE_T>(-1));
}

// ---------------------------------------------------------------------------
// DİL SİSTEMİ (TR / EN)
// ---------------------------------------------------------------------------
enum class Lang { TR = 0, EN = 1 };

static Lang DetectSystemLanguage() {
    LANGID lid = GetUserDefaultUILanguage();
    return ((lid & 0x3FF) == 0x1F) ? Lang::TR : Lang::EN;
}

struct StrPair { const wchar_t* tr; const wchar_t* en; };

static const std::unordered_map<std::string, StrPair>& StringTable() {
    static const std::unordered_map<std::string, StrPair> tbl = {
        { "hold",{ L"BASILI TUT", L"HOLD" } },
        { "toggle",{ L"BAS BIRAK", L"TOGGLE" } },
        { "left_click",{ L"SOL CLICK", L"LEFT CLICK" } },
        { "right_click",{ L"SAG CLICK", L"RIGHT CLICK" } },
        { "left_key_title",{ L"SOL TIK TUSU", L"LEFT CLICK KEY" } },
        { "right_key_title",{ L"SAG TIK TUSU", L"RIGHT CLICK KEY" } },
        { "left_cps",{ L"SOL CPS", L"LEFT CPS" } },
        { "right_cps",{ L"SAG CPS", L"RIGHT CPS" } },
        { "accel",{ L"HIZLANMA", L"ACCELERATION" } },
        { "unset",{ L"ATANMADI", L"NOT SET" } },
        { "press_key",{ L"TUSA BAS...", L"PRESS A KEY..." } },
        { "tray_back",{ L"Aray\u00fcze D\u00f6n", L"Show Window" } },
        { "tray_site",{ L"Resmi Web Siteye Git", L"Visit Official Website" } },
        { "tray_quit",{ L"\u00c7\u0131k", L"Exit" } },
        { "cps_title",{ L"Manuel CPS Giri\u015fi", L"Manual CPS Input" } },
        { "cps_prompt_left",{ L"Sol CPS De\u011feri Girin (1-200)", L"Enter Left CPS Value (1-200)" } },
        { "cps_prompt_right",{ L"Sa\u011f CPS De\u011feri Girin (1-200)", L"Enter Right CPS Value (1-200)" } },
        { "ok",{ L"Tamam", L"OK" } },
        { "cancel",{ L"\u0130ptal", L"Cancel" } },
        { "settings_win",{ L"Ayarlar", L"Settings" } },
        { "settings_title",{ L"AYARLAR", L"SETTINGS" } },
        { "lang_label",{ L"D\u0130L", L"LANGUAGE" } },
        { "file_label",{ L"AYAR DOSYASI", L"SETTINGS FILE" } },
        { "reset_label",{ L"VARSAYILAN AYARLAR", L"DEFAULT SETTINGS" } },
        { "reset_desc",{ L"Bas\u0131l\u0131 Tut \u00b7 Sol F6 \u00b7 Sa\u011f F7 \u00b7 10 CPS", L"Hold \u00b7 Left F6 \u00b7 Right F7 \u00b7 10 CPS" } },
        { "reset_btn",{ L"AYARLARI VARSAYILANA D\u00d6ND\u00dcR", L"RESET SETTINGS TO DEFAULT" } },
        { "reset_done",{ L"Varsay\u0131lan ayarlar uyguland\u0131", L"Default settings applied" } },
        { "social_title",{ L"Sosyal Medyalar", L"Social Media" } },
        { "social_sub",{ L"Sosyal medya hesaplar\u0131m\u0131za ula\u015f.", L"Reach our social media accounts." } },
        { "donate",{ L"\u2665 BA\u011eI\u015e YAP", L"\u2665 DONATE" } },
    };
    return tbl;
}

static std::atomic<int> g_lang{ 0 };

static const wchar_t* T(const char* key) {
    const auto& tbl = StringTable();
    auto it = tbl.find(key);
    if (it == tbl.end()) return L"";
    return (g_lang.load() == static_cast<int>(Lang::EN)) ? it->second.en : it->second.tr;
}

// ---------------------------------------------------------------------------
// YOL & DOSYA YARDIMCILARI
// ---------------------------------------------------------------------------
static std::wstring ExeDirectory() {
    wchar_t buf[MAX_PATH] = {};
    DWORD len = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    std::wstring p(buf, len);
    size_t pos = p.find_last_of(L"\\/");
    return (pos == std::wstring::npos) ? L"." : p.substr(0, pos);
}

static std::wstring LogoPath(const wchar_t* filename) {
    return ExeDirectory() + L"\\Logos\\" + filename;
}

static bool FileExistsW(const std::wstring& path) {
    DWORD attr = GetFileAttributesW(path.c_str());
    return (attr != INVALID_FILE_ATTRIBUTES) && !(attr & FILE_ATTRIBUTE_DIRECTORY);
}

static std::wstring GetAppDataDir() {
    wchar_t base[MAX_PATH] = {};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, base))) {
        std::wstring dir = std::wstring(base) + L"\\" + APP_FOLDER_NAME;
        CreateDirectoryW(dir.c_str(), nullptr);
        return dir;
    }
    return ExeDirectory();
}

static std::string WToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int sz = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string out(sz, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), &out[0], sz, nullptr, nullptr);
    return out;
}

static std::wstring Utf8ToW(const std::string& s) {
    if (s.empty()) return {};
    int sz = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring out(sz, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), &out[0], sz);
    return out;
}

static std::wstring TrimW(const std::wstring& s) {
    size_t a = 0;
    while (a < s.size() && iswspace(s[a])) ++a;
    size_t b = s.size();
    while (b > a && iswspace(s[b - 1])) --b;
    return s.substr(a, b - a);
}

static std::wstring ToLowerW(std::wstring s) {
    for (auto& ch : s) ch = static_cast<wchar_t>(towlower(ch));
    return s;
}

static std::wstring ToUpperW(std::wstring s) {
    for (auto& ch : s) ch = static_cast<wchar_t>(towupper(ch));
    return s;
}

static void OpenUrlAsync(const wchar_t* url) {
    std::wstring u(url);
    std::thread([u]() {
        ShellExecuteW(nullptr, L"open", u.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        }).detach();
}

// ---------------------------------------------------------------------------
// AYARLAR (ayarlar.ini) - Python sürümüyle %100 uyumlu
// ---------------------------------------------------------------------------
struct AppSettings {
    Lang lang = Lang::TR;
    bool hold_mode = true; // true = HOLD, false = TOGGLE
    bool left_enabled = true;
    bool right_enabled = true;
    std::wstring left_key = L"f6";
    std::wstring right_key = L"f7";
    int left_cps = 10;
    int right_cps = 10;
    int left_accel = 100;
    int right_accel = 100;
    bool has_pos = false;
    int win_x = 0;
    int win_y = 0;
};

static void MigrateOldConfig(const std::wstring& config_file) {
    if (FileExistsW(config_file)) return;
    wchar_t base[MAX_PATH] = {};
    std::vector<std::wstring> candidates;
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, base))) {
        candidates.push_back(std::wstring(base) + L"\\turkomen auto clicker\\ayarlar.ini");
    }
    candidates.push_back(ExeDirectory() + L"\\ayarlar.ini");
    for (const auto& c : candidates) {
        if (FileExistsW(c)) {
            CopyFileW(c.c_str(), config_file.c_str(), TRUE);
            return;
        }
    }
}

static bool ReadIniFile(const std::wstring& path, std::unordered_map<std::wstring, std::wstring>& kv) {
    std::ifstream f(WToUtf8(path).c_str(), std::ios::binary);
    if (!f.is_open()) return false;
    std::ostringstream ss;
    ss << f.rdbuf();
    std::string raw = ss.str();
    if (raw.size() >= 3 && (unsigned char)raw[0] == 0xEF && (unsigned char)raw[1] == 0xBB && (unsigned char)raw[2] == 0xBF) {
        raw.erase(0, 3);
    }
    std::wstring content = Utf8ToW(raw);
    std::wstringstream ws(content);
    std::wstring line;
    std::wstring section;
    while (std::getline(ws, line)) {
        line = TrimW(line);
        if (line.empty() || line[0] == L';' || line[0] == L'#') continue;
        if (line.front() == L'[' && line.back() == L']') {
            section = ToLowerW(TrimW(line.substr(1, line.size() - 2)));
            continue;
        }
        if (section != L"ayarlar" && section != L"settings") continue;
        size_t eq = line.find(L'=');
        if (eq == std::wstring::npos) continue;
        std::wstring k = ToLowerW(TrimW(line.substr(0, eq)));
        std::wstring v = TrimW(line.substr(eq + 1));
        kv[k] = v;
    }
    return true;
}

static bool WriteIniAtomic(const std::wstring& path, const AppSettings& s) {
    std::wstringstream ws;
    ws << L"[Ayarlar]\n";
    ws << L"surum = " << APP_VERSION << L"\n";
    ws << L"dil = " << (s.lang == Lang::EN ? L"ingilizce" : L"turkce") << L"\n";
    ws << L"mod = " << (s.hold_mode ? L"basili_tut" : L"bas_birak") << L"\n";
    ws << L"sol_aktif = " << (s.left_enabled ? L"aktif" : L"devre_disi") << L"\n";
    ws << L"sag_aktif = " << (s.right_enabled ? L"aktif" : L"devre_disi") << L"\n";
    ws << L"sol_tus = " << s.left_key << L"\n";
    ws << L"sag_tus = " << s.right_key << L"\n";
    ws << L"sol_cps = " << s.left_cps << L"\n";
    ws << L"sag_cps = " << s.right_cps << L"\n";
    ws << L"sol_hizlanma = " << s.left_accel << L"\n";
    ws << L"sag_hizlanma = " << s.right_accel << L"\n";
    ws << L"pencere_x = " << (s.has_pos ? std::to_wstring(s.win_x) : L"") << L"\n";
    ws << L"pencere_y = " << (s.has_pos ? std::to_wstring(s.win_y) : L"") << L"\n";

    std::string utf8 = WToUtf8(ws.str());
    std::wstring tmp = path + L".tmp";
    {
        std::ofstream out(WToUtf8(tmp).c_str(), std::ios::binary | std::ios::trunc);
        if (!out.is_open()) return false;
        out.write(utf8.data(), static_cast<std::streamsize>(utf8.size()));
        out.flush();
        if (!out.good()) return false;
    }
    if (!MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tmp.c_str());
        std::ofstream out(WToUtf8(path).c_str(), std::ios::binary | std::ios::trunc);
        if (!out.is_open()) return false;
        out.write(utf8.data(), static_cast<std::streamsize>(utf8.size()));
    }
    return true;
}

static int ClampInt(int v, int lo, int hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

static int ParseIntSafe(const std::wstring& s, int def) {
    if (s.empty()) return def;
    try {
        size_t idx = 0;
        int v = std::stoi(s, &idx);
        return (idx > 0) ? v : def;
    }
    catch (...) {
        return def;
    }
}

static AppSettings LoadAppSettings(const std::wstring& config_file) {
    MigrateOldConfig(config_file);
    AppSettings s;
    std::unordered_map<std::wstring, std::wstring> kv;
    if (!ReadIniFile(config_file, kv)) {
        s.lang = DetectSystemLanguage();
        WriteIniAtomic(config_file, s);
        return s;
    }
    auto get = [&](const wchar_t* k, const wchar_t* def) -> std::wstring {
        auto it = kv.find(k);
        return (it != kv.end()) ? it->second : def;
        };
    std::wstring dl = ToLowerW(get(L"dil", L""));
    if (dl == L"en" || dl == L"english" || dl == L"ingilizce") s.lang = Lang::EN;
    else if (dl == L"tr" || dl == L"turkce" || dl == L"t\u00fcrk\u00e7e" || dl == L"turkish") s.lang = Lang::TR;
    else s.lang = DetectSystemLanguage();

    std::wstring md = ToLowerW(get(L"mod", L"basili_tut"));
    s.hold_mode = (md == L"basili_tut" || md == L"hold");

    std::wstring la = ToLowerW(get(L"sol_aktif", L"aktif"));
    s.left_enabled = (la == L"aktif" || la == L"true");

    std::wstring ra = ToLowerW(get(L"sag_aktif", L"aktif"));
    s.right_enabled = (ra == L"aktif" || ra == L"true");

    s.left_key = ToLowerW(TrimW(get(L"sol_tus", L"f6")));
    if (s.left_key.empty()) s.left_key = L"f6";
    s.right_key = ToLowerW(TrimW(get(L"sag_tus", L"f7")));
    if (s.right_key.empty()) s.right_key = L"f7";

    s.left_cps = ClampInt(ParseIntSafe(get(L"sol_cps", L"10"), 10), MIN_CPS, MAX_CPS);
    s.right_cps = ClampInt(ParseIntSafe(get(L"sag_cps", L"10"), 10), MIN_CPS, MAX_CPS);
    s.left_accel = ClampInt(ParseIntSafe(get(L"sol_hizlanma", L"100"), 100), MIN_ACCEL, MAX_ACCEL);
    s.right_accel = ClampInt(ParseIntSafe(get(L"sag_hizlanma", L"100"), 100), MIN_ACCEL, MAX_ACCEL);

    std::wstring px = TrimW(get(L"pencere_x", L""));
    std::wstring py = TrimW(get(L"pencere_y", L""));
    if (!px.empty() && !py.empty()) {
        int x = ParseIntSafe(px, INT_MIN);
        int y = ParseIntSafe(py, INT_MIN);
        if (x != INT_MIN && y != INT_MIN) {
            s.has_pos = true;
            s.win_x = x;
            s.win_y = y;
        }
    }
    if (get(L"surum", L"") != APP_VERSION) {
        WriteIniAtomic(config_file, s);
    }
    return s;
}

// ---------------------------------------------------------------------------
// SANAL TUŞ ADI DÖNÜŞÜMLERİ (klavye + fare)
// ---------------------------------------------------------------------------
static std::wstring VkToKeyName(UINT vk) {
    if (vk >= VK_F1 && vk <= VK_F24) {
        return L"f" + std::to_wstring(vk - VK_F1 + 1);
    }
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) {
        wchar_t c = static_cast<wchar_t>(towlower(static_cast<wint_t>(vk)));
        return std::wstring(1, c);
    }
    switch (vk) {
    case VK_ESCAPE:   return L"esc";
    case VK_SPACE:    return L"space";
    case VK_RETURN:   return L"enter";
    case VK_TAB:      return L"tab";
    case VK_BACK:     return L"backspace";
    case VK_CAPITAL:  return L"caps_lock";
    case VK_LSHIFT:   return L"shift";
    case VK_RSHIFT:   return L"shift_r";
    case VK_SHIFT:    return L"shift";
    case VK_LCONTROL: return L"ctrl_l";
    case VK_RCONTROL: return L"ctrl_r";
    case VK_CONTROL:  return L"ctrl";
    case VK_LMENU:    return L"alt_l";
    case VK_RMENU:    return L"alt_r";
    case VK_MENU:     return L"alt";
    case VK_INSERT:   return L"insert";
    case VK_DELETE:   return L"delete";
    case VK_HOME:     return L"home";
    case VK_END:      return L"end";
    case VK_PRIOR:    return L"page_up";
    case VK_NEXT:     return L"page_down";
    case VK_UP:       return L"up";
    case VK_DOWN:     return L"down";
    case VK_LEFT:     return L"left";
    case VK_RIGHT:    return L"right";
    case VK_NUMPAD0:  return L"num0";
    case VK_NUMPAD1:  return L"num1";
    case VK_NUMPAD2:  return L"num2";
    case VK_NUMPAD3:  return L"num3";
    case VK_NUMPAD4:  return L"num4";
    case VK_NUMPAD5:  return L"num5";
    case VK_NUMPAD6:  return L"num6";
    case VK_NUMPAD7:  return L"num7";
    case VK_NUMPAD8:  return L"num8";
    case VK_NUMPAD9:  return L"num9";
    case VK_MULTIPLY: return L"num*";
    case VK_ADD:      return L"num+";
    case VK_SUBTRACT: return L"num-";
    case VK_DECIMAL:  return L"num.";
    case VK_DIVIDE:   return L"num/";
    case VK_OEM_3:    return L"`";
    case VK_OEM_MINUS:return L"-";
    case VK_OEM_PLUS: return L"=";
    case VK_OEM_4:    return L"[";
    case VK_OEM_6:    return L"]";
    case VK_OEM_5:    return L"\\";
    case VK_OEM_1:    return L";";
    case VK_OEM_7:    return L"'";
    case VK_OEM_COMMA:return L",";
    case VK_OEM_PERIOD:return L".";
    case VK_OEM_2:    return L"/";
    default: break;
    }
    UINT ch = MapVirtualKeyW(vk, MAPVK_VK_TO_CHAR) & 0xFFFF;
    if (ch >= 33 && ch <= 126) {
        return std::wstring(1, static_cast<wchar_t>(towlower(static_cast<wint_t>(ch))));
    }
    return L"vk_" + std::to_wstring(vk);
}

static bool IsMouseKeyName(const std::wstring& k) {
    return (k == L"left" || k == L"right" || k == L"middle" || k == L"x1" || k == L"x2");
}

static bool IsKeyPhysicallyDown(UINT vk) {
    if (vk == 0) return true;
    return (GetAsyncKeyState(static_cast<int>(vk)) & 0x8000) != 0;
}

// ---------------------------------------------------------------------------
// YÜKSEK ÇÖZÜNÜRLÜKLÜ BEKLEYİCİ & TIKLAMA MOTORU
// ---------------------------------------------------------------------------
class PreciseWaiter {
public:
    PreciseWaiter() {
        typedef HANDLE(WINAPI* PFN_CreateWaitableTimerExW)(LPSECURITY_ATTRIBUTES, LPCWSTR, DWORD, DWORD);
        HMODULE k32 = GetModuleHandleW(L"kernel32.dll");
        if (k32) {
            auto fn = reinterpret_cast<PFN_CreateWaitableTimerExW>(
                GetProcAddress(k32, "CreateWaitableTimerExW"));
            if (fn) {
                timer_ = fn(nullptr, nullptr, QC_CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
            }
        }
        if (!timer_) {
            timeBeginPeriod(1);
            used_time_period_ = true;
        }
    }

    ~PreciseWaiter() {
        if (timer_) CloseHandle(timer_);
        if (used_time_period_) timeEndPeriod(1);
    }

    void WaitSeconds(double seconds) {
        if (seconds <= 0.0) return;
        if (timer_) {
            long long ticks = static_cast<long long>(seconds * 10000000.0);
            if (ticks < 1) return;
            LARGE_INTEGER due;
            due.QuadPart = -ticks;
            SetWaitableTimer(timer_, &due, 0, nullptr, nullptr, FALSE);
            DWORD timeout_ms = static_cast<DWORD>(seconds * 1000.0) + 2;
            WaitForSingleObject(timer_, timeout_ms > 1 ? timeout_ms : 1);
        }
        else {
            DWORD ms = static_cast<DWORD>(seconds * 1000.0);
            Sleep(ms > 0 ? ms : 1);
        }
    }

private:
    HANDLE timer_ = nullptr;
    bool used_time_period_ = false;
};

class ClickEngine {
public:
    ClickEngine(bool is_right, std::atomic<int>& cps_ref, std::atomic<int>& accel_ref)
        : is_right_(is_right), cps_(cps_ref), accel_(accel_ref) {
        ZeroMemory(inputs_, sizeof(inputs_));
        inputs_[0].type = INPUT_MOUSE;
        inputs_[0].mi.dwFlags = is_right ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_LEFTDOWN;
        inputs_[0].mi.dwExtraInfo = INJECT_MARK;
        inputs_[1].type = INPUT_MOUSE;
        inputs_[1].mi.dwFlags = is_right ? MOUSEEVENTF_RIGHTUP : MOUSEEVENTF_LEFTUP;
        inputs_[1].mi.dwExtraInfo = INJECT_MARK;
        thread_ = std::thread(&ClickEngine::Run, this);
    }

    ~ClickEngine() {
        Stop();
    }

    void SetActive(bool on) {
        {
            std::lock_guard<std::mutex> lk(mtx_);
            if (on) {
                ramp_reset_ = true;
                active_ = true;
            }
            else {
                active_ = false;
            }
            wake_flag_ = true;
        }
        cv_.notify_one();
    }

    void Stop() {
        {
            std::lock_guard<std::mutex> lk(mtx_);
            stopped_ = true;
            active_ = false;
            wake_flag_ = true;
        }
        cv_.notify_one();
        if (thread_.joinable()) thread_.join();
    }

private:
    double RampSeconds() const {
        int a = ClampInt(accel_.load(std::memory_order_relaxed), MIN_ACCEL, MAX_ACCEL);
        if (a >= 100) return 0.0;
        return (100 - a) / 99.0 * 5.0; // RAMP_MAX_SECONDS = 5.0
    }

    static double CurrentCps(double target, double elapsed, double ramp_sec) {
        if (ramp_sec <= 0.0 || elapsed >= ramp_sec) return target;
        if (target <= 1.0) return target;
        return 1.0 + (target - 1.0) * (elapsed / ramp_sec);
    }

    void SendClick() {
        if (SendInput(2, inputs_, sizeof(INPUT)) == 0) {
            SendInput(2, inputs_, sizeof(INPUT));
        }
    }

    void Run() {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
        PreciseWaiter waiter;
        using clock = std::chrono::steady_clock;

        constexpr double COARSE_WAIT = 0.05;
        double last_interval = 0.0;
        clock::time_point next_due{};
        clock::time_point ramp_start{};
        bool ramping = false;

        while (true) {
            {
                std::unique_lock<std::mutex> lk(mtx_);
                while (!active_ && !stopped_) {
                    ramping = false;
                    last_interval = 0.0;
                    cv_.wait(lk);
                }
                if (stopped_) break;
                if (ramp_reset_) {
                    ramp_reset_ = false;
                    ramping = false;
                    last_interval = 0.0;
                }
                wake_flag_ = false;
            }

            if (!active_) continue;

            double target = static_cast<double>(ClampInt(cps_.load(std::memory_order_relaxed), MIN_CPS, MAX_CPS));
            auto now = clock::now();
            if (!ramping) {
                ramping = true;
                ramp_start = now;
                last_interval = 0.0;
            }
            double elapsed = std::chrono::duration<double>(now - ramp_start).count();
            double cur_cps = CurrentCps(target, elapsed, RampSeconds());
            double interval = 1.0 / cur_cps;

            if (interval != last_interval) {
                if (last_interval == 0.0) {
                    next_due = now;
                }
                else {
                    double rem_cur = std::chrono::duration<double>(next_due - now).count();
                    if (rem_cur > interval) {
                        next_due = now + std::chrono::duration_cast<clock::duration>(
                            std::chrono::duration<double>(interval));
                    }
                }
                last_interval = interval;
            }

            double remaining = std::chrono::duration<double>(next_due - clock::now()).count();
            if (remaining > 0.0) {
                if (remaining > COARSE_WAIT) {
                    waiter.WaitSeconds(COARSE_WAIT);
                }
                else {
                    waiter.WaitSeconds(remaining);
                }
                continue;
            }

            SendClick();
            next_due += std::chrono::duration_cast<clock::duration>(
                std::chrono::duration<double>(interval));

            now = clock::now();
            if (std::chrono::duration<double>(now - next_due).count() > interval) {
                next_due = now;
            }
        }
    }

    bool is_right_;
    std::atomic<int>& cps_;
    std::atomic<int>& accel_;
    INPUT inputs_[2]{};

    std::mutex mtx_;
    std::condition_variable cv_;
    bool active_ = false;
    bool stopped_ = false;
    bool ramp_reset_ = false;
    bool wake_flag_ = false;
    std::thread thread_;
};

// ---------------------------------------------------------------------------
// GDI+ GÖRSEL HAZIRLAMA (Şeffaf kenar kırpma + orantılı boyutlandırma + ikonlar)
// ---------------------------------------------------------------------------
static Gdiplus::Bitmap* CropTransparentEdges(Gdiplus::Bitmap* src) {
    if (!src || src->GetLastStatus() != Gdiplus::Ok) return nullptr;
    UINT w = src->GetWidth();
    UINT h = src->GetHeight();
    if (w == 0 || h == 0) return nullptr;

    Gdiplus::BitmapData bd{};
    Gdiplus::Rect full(0, 0, static_cast<INT>(w), static_cast<INT>(h));
    if (src->LockBits(&full, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &bd) != Gdiplus::Ok) {
        return src->Clone(0, 0, static_cast<INT>(w), static_cast<INT>(h), PixelFormat32bppARGB);
    }

    int minX = static_cast<int>(w), minY = static_cast<int>(h), maxX = -1, maxY = -1;
    const BYTE* base = static_cast<const BYTE*>(bd.Scan0);
    if (!base) {
        src->UnlockBits(&bd);
        return src->Clone(0, 0, static_cast<INT>(w), static_cast<INT>(h), PixelFormat32bppARGB);
    }
    for (UINT y = 0; y < h; ++y) {
        const DWORD* row = reinterpret_cast<const DWORD*>(base + y * bd.Stride);
        for (UINT x = 0; x < w; ++x) {
            BYTE alpha = static_cast<BYTE>((row[x] >> 24) & 0xFF);
            if (alpha > 6) {
                if (static_cast<int>(x) < minX) minX = static_cast<int>(x);
                if (static_cast<int>(x) > maxX) maxX = static_cast<int>(x);
                if (static_cast<int>(y) < minY) minY = static_cast<int>(y);
                if (static_cast<int>(y) > maxY) maxY = static_cast<int>(y);
            }
        }
    }
    src->UnlockBits(&bd);

    if (maxX < minX || maxY < minY) {
        return src->Clone(0, 0, static_cast<INT>(w), static_cast<INT>(h), PixelFormat32bppARGB);
    }

    int pad = std::max(2, static_cast<int>(std::round(std::max(w, h) * 0.01)));
    minX = std::max(0, minX - pad);
    minY = std::max(0, minY - pad);
    maxX = std::min(static_cast<int>(w) - 1, maxX + pad);
    maxY = std::min(static_cast<int>(h) - 1, maxY + pad);

    return src->Clone(minX, minY, maxX - minX + 1, maxY - minY + 1, PixelFormat32bppARGB);
}

static void AddRoundedRectPath(Gdiplus::GraphicsPath& path, Gdiplus::RectF r, float radius) {
    float d = radius * 2.0f;
    if (d > r.Width) d = r.Width;
    if (d > r.Height) d = r.Height;
    if (d <= 0.0f) {
        path.AddRectangle(r);
        return;
    }
    path.AddArc(r.X, r.Y, d, d, 180.0f, 90.0f);
    path.AddArc(r.X + r.Width - d, r.Y, d, d, 270.0f, 90.0f);
    path.AddArc(r.X + r.Width - d, r.Y + r.Height - d, d, d, 0.0f, 90.0f);
    path.AddArc(r.X, r.Y + r.Height - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
}

static void FillRoundRect(Gdiplus::Graphics& g, Gdiplus::RectF r, float radius, COLORREF fill) {
    Gdiplus::GraphicsPath p;
    AddRoundedRectPath(p, r, radius);
    Gdiplus::SolidBrush br(GpCol(fill));
    g.FillPath(&br, &p);
}

static void StrokeRoundRect(Gdiplus::Graphics& g, Gdiplus::RectF r, float radius, COLORREF stroke, float width = 1.0f) {
    Gdiplus::GraphicsPath p;
    AddRoundedRectPath(p, r, radius);
    Gdiplus::Pen pen(GpCol(stroke), width);
    g.DrawPath(&pen, &p);
}

static void DrawTextGp(Gdiplus::Graphics& g, const wchar_t* text, Gdiplus::RectF rect,
    const wchar_t* fontName, float ptSize, int style,
    COLORREF color, Gdiplus::StringAlignment hAlign, Gdiplus::StringAlignment vAlign) {
    Gdiplus::FontFamily ff(fontName);
    Gdiplus::Font font(&ff, ptSize, style, Gdiplus::UnitPoint);
    Gdiplus::SolidBrush br(GpCol(color));
    Gdiplus::StringFormat fmt;
    fmt.SetAlignment(hAlign);
    fmt.SetLineAlignment(vAlign);
    fmt.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    g.DrawString(text, -1, &font, rect, &fmt, &br);
}

// ---------------------------------------------------------------------------
// UYGULAMA DURUMU & GLOBAL İŞARETÇİ
// ---------------------------------------------------------------------------
class QuickClickerApp;
static QuickClickerApp* g_app = nullptr;

// ---------------------------------------------------------------------------
// ÖZEL DİALOGLAR (Manuel CPS & Ayarlar & Tepsi Menüsü)
// ---------------------------------------------------------------------------
class CpsDialog {
public:
    static bool Show(HWND parent, const wchar_t* prompt, int currentVal, int& outVal, HICON hIcon) {
        CpsDialog dlg(prompt, currentVal, hIcon);
        return dlg.Run(parent, outVal);
    }

private:
    CpsDialog(const wchar_t* prompt, int cur, HICON ico)
        : prompt_(prompt), cur_val_(cur), icon_(ico) {
    }

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        CpsDialog* self = reinterpret_cast<CpsDialog*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (msg == WM_NCCREATE) {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
            self = static_cast<CpsDialog*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        }
        return self ? self->HandleMessage(hwnd, msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
    }

    int S(int px) const { return MulDiv(px, dpi_, 96); }

    LRESULT HandleMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        switch (msg) {
        case WM_CREATE: {
            dpi_ = GetDpiForWindow(hwnd);
            BOOL dark = TRUE;
            DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));
            COLORREF cap = COL_BG;
            DwmSetWindowAttribute(hwnd, 35, &cap, sizeof(cap));

            hEdit_ = CreateWindowExW(
                0, L"EDIT", std::to_wstring(cur_val_).c_str(),
                WS_CHILD | WS_VISIBLE | ES_CENTER | ES_NUMBER | ES_AUTOHSCROLL,
                S(68), S(74), S(204), S(26), hwnd, reinterpret_cast<HMENU>(1001),
                GetModuleHandleW(nullptr), nullptr);
            hFontEdit_ = CreateFontW(-S(19), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
            SendMessageW(hEdit_, WM_SETFONT, reinterpret_cast<WPARAM>(hFontEdit_), TRUE);
            SendMessageW(hEdit_, EM_SETLIMITTEXT, 4, 0);
            SendMessageW(hEdit_, EM_SETSEL, 0, -1);

            hBrEdit_ = CreateSolidBrush(COL_CARD);
            SetFocus(hEdit_);
            return 0;
        }
        case WM_CTLCOLOREDIT: {
            HDC hdc = reinterpret_cast<HDC>(wp);
            SetTextColor(hdc, COL_WHITE);
            SetBkColor(hdc, COL_CARD);
            return reinterpret_cast<LRESULT>(hBrEdit_);
        }
        case WM_COMMAND: {
            if (HIWORD(wp) == EN_CHANGE) InvalidateRect(hwnd, nullptr, FALSE);
            break;
        }
        case WM_KEYDOWN: {
            if (wp == VK_RETURN) { Accept(hwnd); return 0; }
            if (wp == VK_ESCAPE) { Cancel(hwnd); return 0; }
            break;
        }
        case WM_MOUSEMOVE: {
            POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            int hov = HitButton(pt);
            if (hov != hover_btn_) {
                hover_btn_ = hov;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
            return 0;
        }
        case WM_MOUSELEAVE:
            if (hover_btn_ != 0) { hover_btn_ = 0; InvalidateRect(hwnd, nullptr, FALSE); }
            return 0;
        case WM_SETCURSOR: {
            if (LOWORD(lp) == HTCLIENT) {
                POINT pt; GetCursorPos(&pt); ScreenToClient(hwnd, &pt);
                if (HitButton(pt) != 0) {
                    SetCursor(LoadCursorW(nullptr, IDC_HAND));
                    return TRUE;
                }
            }
            break;
        }
        case WM_LBUTTONDOWN: {
            POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            int b = HitButton(pt);
            if (b == 1) Accept(hwnd);
            else if (b == 2) Cancel(hwnd);
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc; GetClientRect(hwnd, &rc);
            Gdiplus::Bitmap buf(rc.right, rc.bottom, PixelFormat32bppPARGB);
            Gdiplus::Graphics g(&buf);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
            g.Clear(GpCol(COL_BG));

            DrawTextGp(g, prompt_.c_str(),
                Gdiplus::RectF(static_cast<float>(S(16)), static_cast<float>(S(20)),
                    static_cast<float>(S(308)), static_cast<float>(S(30))),
                L"Segoe UI", 11.5f, Gdiplus::FontStyleBold, COL_WHITE,
                Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter);

            Gdiplus::RectF er(static_cast<float>(S(60)), static_cast<float>(S(66)),
                static_cast<float>(S(220)), static_cast<float>(S(40)));
            FillRoundRect(g, er, static_cast<float>(S(6)), COL_CARD);
            StrokeRoundRect(g, er, static_cast<float>(S(6)), COL_ACCENT, 1.5f);

            Gdiplus::RectF b1 = RectOk();
            FillRoundRect(g, b1, static_cast<float>(S(6)), hover_btn_ == 1 ? COL_ACCENT_SOFT : COL_ACCENT);
            DrawTextGp(g, T("ok"), b1, L"Segoe UI", 10.5f, Gdiplus::FontStyleBold, COL_WHITE,
                Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter);

            Gdiplus::RectF b2 = RectCancel();
            FillRoundRect(g, b2, static_cast<float>(S(6)), hover_btn_ == 2 ? COL_CANCEL_HOV : COL_CANCEL_BG);
            DrawTextGp(g, T("cancel"), b2, L"Segoe UI", 10.5f, Gdiplus::FontStyleBold, RGB(170, 170, 170),
                Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter);

            Gdiplus::Graphics screen(hdc);
            screen.DrawImage(&buf, 0, 0);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_CLOSE:
            Cancel(hwnd);
            return 0;
        case WM_DESTROY:
            if (hFontEdit_) DeleteObject(hFontEdit_);
            if (hBrEdit_) DeleteObject(hBrEdit_);
            done_ = true;
            return 0;
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    Gdiplus::RectF RectOk() const {
        return Gdiplus::RectF(static_cast<float>(S(62)), static_cast<float>(S(126)),
            static_cast<float>(S(100)), static_cast<float>(S(35)));
    }
    Gdiplus::RectF RectCancel() const {
        return Gdiplus::RectF(static_cast<float>(S(178)), static_cast<float>(S(126)),
            static_cast<float>(S(100)), static_cast<float>(S(35)));
    }
    int HitButton(POINT pt) const {
        Gdiplus::PointF p(static_cast<float>(pt.x), static_cast<float>(pt.y));
        if (RectOk().Contains(p)) return 1;
        if (RectCancel().Contains(p)) return 2;
        return 0;
    }

    void Accept(HWND hwnd) {
        wchar_t buf[32] = {};
        GetWindowTextW(hEdit_, buf, 31);
        int v = ParseIntSafe(buf, -1);
        if (v >= MIN_CPS && v <= MAX_CPS) {
            result_ = v;
            accepted_ = true;
        }
        else if (v > MAX_CPS) {
            result_ = MAX_CPS;
            accepted_ = true;
        }
        else if (v >= 0 && v < MIN_CPS) {
            result_ = MIN_CPS;
            accepted_ = true;
        }
        DestroyWindow(hwnd);
    }

    void Cancel(HWND hwnd) {
        accepted_ = false;
        DestroyWindow(hwnd);
    }

    bool Run(HWND parent, int& outVal) {
        HINSTANCE hi = GetModuleHandleW(nullptr);
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = WndProc;
        wc.hInstance = hi;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hIcon = icon_;
        wc.hIconSm = icon_;
        wc.lpszClassName = L"QuickClickerCpsDlg";
        RegisterClassExW(&wc);

        UINT pdpi = GetDpiForWindow(parent);
        int w = MulDiv(340, pdpi, 96);
        int h = MulDiv(200, pdpi, 96);
        RECT adj{ 0, 0, w, h };
        DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;
        AdjustWindowRectExForDpi(&adj, style, FALSE, 0, pdpi);
        int fw = adj.right - adj.left;
        int fh = adj.bottom - adj.top;

        RECT pr{}; GetWindowRect(parent, &pr);
        int x = pr.left + ((pr.right - pr.left) - fw) / 2;
        int y = pr.top + ((pr.bottom - pr.top) - fh) / 2;

        EnableWindow(parent, FALSE);
        HWND hwnd = CreateWindowExW(
            WS_EX_DLGMODALFRAME, wc.lpszClassName, T("cps_title"),
            style | WS_VISIBLE, x, y, fw, fh, parent, nullptr, hi, this);

        MSG msg;
        while (!done_ && GetMessageW(&msg, nullptr, 0, 0) > 0) {
            if (msg.message == WM_KEYDOWN && msg.hwnd == hEdit_) {
                if (msg.wParam == VK_RETURN) { Accept(hwnd); continue; }
                if (msg.wParam == VK_ESCAPE) { Cancel(hwnd); continue; }
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        EnableWindow(parent, TRUE);
        SetForegroundWindow(parent);
        outVal = result_;
        return accepted_;
    }

    std::wstring prompt_;
    int cur_val_ = 10;
    int result_ = 10;
    bool accepted_ = false;
    bool done_ = false;
    int dpi_ = 96;
    int hover_btn_ = 0;
    HICON icon_ = nullptr;
    HWND hEdit_ = nullptr;
    HFONT hFontEdit_ = nullptr;
    HBRUSH hBrEdit_ = nullptr;
};

// ---------------------------------------------------------------------------
// AYARLAR PENCERESİ (SettingsPanel)
// ---------------------------------------------------------------------------
struct SocialItem {
    const wchar_t* kind;
    const wchar_t* name;
    const wchar_t* handle;
    const wchar_t* url;
};

static const SocialItem SOCIAL_LINKS[4] = {
    { L"tiktok",    L"TikTok",    L"@scalettatr74",   L"https://www.tiktok.com/@scalettatr74" },
    { L"instagram", L"Instagram", L"@scalettatr",     L"https://www.instagram.com/scalettatr/" },
    { L"youtube",   L"YouTube",   L"@scalettatr74",   L"https://www.youtube.com/@scalettatr74" },
    { L"diagram",   L"Diagram",   L"vitoscalettatr",  L"https://diagramm.lovable.app/u/vitoscalettatr" },
};

class SettingsDialog {
public:
    static void Show(HWND parent, QuickClickerApp* app, HICON icon, const std::wstring& cfgPath);

private:
    SettingsDialog(QuickClickerApp* app, HICON ico, const std::wstring& cfg)
        : app_(app), icon_(ico), cfg_path_(cfg) {
    }

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        SettingsDialog* self = reinterpret_cast<SettingsDialog*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (msg == WM_NCCREATE) {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
            self = static_cast<SettingsDialog*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        }
        return self ? self->HandleMessage(hwnd, msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
    }

    int S(int px) const { return MulDiv(px, dpi_, 96); }

    // Hit IDs: 1=TR, 2=EN, 3=Reset, 10..13=Social
    Gdiplus::RectF RLangTr() const { return { (float)S(39), (float)S(120), (float)S(198), (float)S(34) }; }
    Gdiplus::RectF RLangEn() const { return { (float)S(243), (float)S(120), (float)S(198), (float)S(34) }; }
    Gdiplus::RectF RReset()  const { return { (float)S(36), (float)S(304), (float)S(408), (float)S(40) }; }
    Gdiplus::RectF RSocial(int idx) const {
        int row = idx / 2, col = idx % 2;
        float x = static_cast<float>(S(22 + col * 223));
        float y = static_cast<float>(S(458 + row * 72));
        return { x, y, static_cast<float>(S(213)), static_cast<float>(S(62)) };
    }

    int HitTest(POINT pt) const {
        Gdiplus::PointF p((float)pt.x, (float)pt.y);
        if (RLangTr().Contains(p)) return 1;
        if (RLangEn().Contains(p)) return 2;
        if (RReset().Contains(p))  return 3;
        for (int i = 0; i < 4; ++i) if (RSocial(i).Contains(p)) return 10 + i;
        return 0;
    }

    static void DrawSocialIcon(Gdiplus::Graphics& g, int idx, Gdiplus::RectF box) {
        float cx = box.X + box.Width * 0.5f;
        float cy = box.Y + box.Height * 0.5f;
        float sc = box.Width / 38.0f;
        Gdiplus::Pen pen(GpCol(RGB(244, 244, 244)), 2.2f * sc);
        pen.SetLineJoin(Gdiplus::LineJoinRound);
        pen.SetStartCap(Gdiplus::LineCapRound);
        pen.SetEndCap(Gdiplus::LineCapRound);
        Gdiplus::SolidBrush br(GpCol(RGB(244, 244, 244)));

        if (idx == 0) { // TikTok
            g.FillEllipse(&br, cx - 7.5f * sc, cy + 2.0f * sc, 7.5f * sc, 7.0f * sc);
            g.FillRectangle(&br, cx - 1.5f * sc, cy - 9.0f * sc, 2.5f * sc, 13.0f * sc);
            Gdiplus::PointF pts[] = {
                { cx, cy - 8.5f * sc },{ cx + 4.0f * sc, cy - 7.0f * sc },{ cx + 7.0f * sc, cy - 3.5f * sc }
            };
            g.DrawCurve(&pen, pts, 3);
        }
        else if (idx == 1) { // Instagram
            StrokeRoundRect(g, { cx - 9 * sc, cy - 9 * sc, 18 * sc, 18 * sc }, 5 * sc, RGB(244, 244, 244), 2.0f * sc);
            g.DrawEllipse(&pen, cx - 4 * sc, cy - 4 * sc, 8 * sc, 8 * sc);
            g.FillEllipse(&br, cx + 3.5f * sc, cy - 6.5f * sc, 2.6f * sc, 2.6f * sc);
        }
        else if (idx == 2) { // YouTube
            StrokeRoundRect(g, { cx - 10 * sc, cy - 7 * sc, 20 * sc, 14 * sc }, 4 * sc, RGB(244, 244, 244), 2.0f * sc);
            Gdiplus::PointF tri[] = {
                { cx - 2.5f * sc, cy - 3.8f * sc },
                { cx - 2.5f * sc, cy + 3.8f * sc },
                { cx + 4.5f * sc, cy }
            };
            g.FillPolygon(&br, tri, 3);
        }
        else { // Diagram
            StrokeRoundRect(g, { cx - 9 * sc, cy - 9 * sc, 7.5f * sc, 7.5f * sc }, 2 * sc, RGB(244, 244, 244), 1.9f * sc);
            StrokeRoundRect(g, { cx + 1.5f * sc, cy + 1.5f * sc, 7.5f * sc, 7.5f * sc }, 2 * sc, RGB(244, 244, 244), 1.9f * sc);
            Gdiplus::PointF ln[] = {
                { cx - 5.2f * sc, cy - 1.5f * sc },
                { cx - 5.2f * sc, cy + 5.2f * sc },
                { cx + 1.5f * sc, cy + 5.2f * sc }
            };
            g.DrawLines(&pen, ln, 3);
        }
    }

    LRESULT HandleMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

    QuickClickerApp* app_;
    HICON icon_;
    std::wstring cfg_path_;
    int dpi_ = 96;
    int hover_ = 0;
    bool reset_done_ = false;
    bool done_ = false;
    ULONGLONG last_link_tick_ = 0;
};

// ---------------------------------------------------------------------------
// SİSTEM TEPSİSİ KOYU MENÜSÜ
// ---------------------------------------------------------------------------
class TrayMenuPopup {
public:
    static int Show(HWND parent, POINT cursorPt) {
        TrayMenuPopup m;
        return m.Run(parent, cursorPt);
    }

private:
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        TrayMenuPopup* self = reinterpret_cast<TrayMenuPopup*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (msg == WM_NCCREATE) {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
            self = static_cast<TrayMenuPopup*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        }
        return self ? self->HandleMessage(hwnd, msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
    }

    int S(int px) const { return MulDiv(px, dpi_, 96); }

    int HitItem(POINT pt) const {
        if (pt.x < S(1) || pt.x >= width_ - S(1)) return 0;
        if (pt.y >= S(4) && pt.y < S(40)) return 1;
        if (pt.y >= S(40) && pt.y < S(76)) return 2;
        if (pt.y >= S(85) && pt.y < S(121)) return 3;
        return 0;
    }

    LRESULT HandleMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        switch (msg) {
        case WM_MOUSEMOVE: {
            POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            int h = HitItem(pt);
            if (h != hover_) { hover_ = h; InvalidateRect(hwnd, nullptr, FALSE); }
            TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
            return 0;
        }
        case WM_MOUSELEAVE:
            if (hover_ != 0) { hover_ = 0; InvalidateRect(hwnd, nullptr, FALSE); }
            return 0;
        case WM_LBUTTONUP: {
            POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            int h = HitItem(pt);
            if (h != 0) choice_ = h;
            DestroyWindow(hwnd);
            return 0;
        }
        case WM_KEYDOWN:
            if (wp == VK_ESCAPE) { DestroyWindow(hwnd); return 0; }
            break;
        case WM_ACTIVATE:
            if (LOWORD(wp) == WA_INACTIVE) { DestroyWindow(hwnd); return 0; }
            break;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc; GetClientRect(hwnd, &rc);
            Gdiplus::Bitmap buf(rc.right, rc.bottom, PixelFormat32bppPARGB);
            Gdiplus::Graphics g(&buf);
            g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
            g.Clear(GpCol(COL_BORDER_DARK));

            Gdiplus::SolidBrush bg(GpCol(COL_MENU_BG));
            g.FillRectangle(&bg, S(1), S(1), rc.right - S(2), rc.bottom - S(2));

            auto drawRow = [&](int id, int y, const wchar_t* text, bool danger) {
                if (hover_ == id) {
                    Gdiplus::SolidBrush hbr(GpCol(danger ? COL_DARK_HOVER : COL_MENU_HOV));
                    g.FillRectangle(&hbr, S(1), y, rc.right - S(2), S(36));
                }
                DrawTextGp(g, text,
                    Gdiplus::RectF((float)S(16), (float)y, (float)(rc.right - S(32)), (float)S(36)),
                    L"Segoe UI", 10.0f, Gdiplus::FontStyleRegular,
                    danger ? COL_ACCENT_TEXT : RGB(232, 232, 232),
                    Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentCenter);
                };

            drawRow(1, S(4), T("tray_back"), false);
            drawRow(2, S(40), T("tray_site"), false);

            Gdiplus::SolidBrush sep(GpCol(COL_MENU_SEP));
            g.FillRectangle(&sep, S(10), S(80), rc.right - S(20), S(1));

            drawRow(3, S(85), T("tray_quit"), true);

            Gdiplus::Graphics scr(hdc);
            scr.DrawImage(&buf, 0, 0);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DESTROY:
            done_ = true;
            return 0;
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    int Run(HWND parent, POINT cursorPt) {
        dpi_ = GetDpiForWindow(parent);
        width_ = S(215);
        int height = S(126);

        HINSTANCE hi = GetModuleHandleW(nullptr);
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = WndProc;
        wc.hInstance = hi;
        wc.hCursor = LoadCursorW(nullptr, IDC_HAND);
        wc.lpszClassName = L"QuickClickerTrayMenu";
        RegisterClassExW(&wc);

        int sw = GetSystemMetrics(SM_CXSCREEN);
        int sh = GetSystemMetrics(SM_CYSCREEN);
        int x = std::max(0, std::min<int>(cursorPt.x - width_, sw - width_));
        int y = std::max(0, std::min<int>(cursorPt.y - height - S(10), sh - height));

        HWND hwnd = CreateWindowExW(
            WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
            wc.lpszClassName, L"",
            WS_POPUP | WS_VISIBLE,
            x, y, width_, height, parent, nullptr, hi, this);
        SetForegroundWindow(hwnd);

        MSG msg;
        while (!done_ && GetMessageW(&msg, nullptr, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        return choice_;
    }

    int dpi_ = 96;
    int width_ = 215;
    int hover_ = 0;
    int choice_ = 0;
    bool done_ = false;
};

// ---------------------------------------------------------------------------
// ANA UYGULAMA SINIFI (QuickClickerApp)
// ---------------------------------------------------------------------------
class QuickClickerApp {
public:
    static constexpr int BASE_W = 480;
    static constexpr int BASE_H = 738;

    bool Init(HINSTANCE hInst) {
        hInst_ = hInst;
        config_dir_ = GetAppDataDir();
        config_file_ = config_dir_ + L"\\ayarlar.ini";
        settings_ = LoadAppSettings(config_file_);
        g_lang.store(static_cast<int>(settings_.lang));

        left_cps_.store(settings_.left_cps);
        right_cps_.store(settings_.right_cps);
        left_accel_.store(settings_.left_accel);
        right_accel_.store(settings_.right_accel);

        LoadAssets();

        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = StaticWndProc;
        wc.hInstance = hInst_;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hIcon = hIconLarge_;
        wc.hIconSm = hIconSmall_;
        wc.lpszClassName = L"QuickClickerMainWnd";
        RegisterClassExW(&wc);

        UINT sysDpi = GetDpiForSystem();
        dpi_ = static_cast<int>(sysDpi);
        ComputeLayoutAndMouseSize();

        int clientW = S(BASE_W);
        int clientH = S(content_h_logical_);
        RECT adj{ 0, 0, clientW, clientH };
        DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
        AdjustWindowRectExForDpi(&adj, style, FALSE, 0, dpi_);
        int fullW = adj.right - adj.left;
        int fullH = adj.bottom - adj.top;

        int posX = 0, posY = 0;
        ComputeInitialPosition(fullW, fullH, posX, posY);

        hwnd_ = CreateWindowExW(
            0, wc.lpszClassName, APP_NAME, style,
            posX, posY, fullW, fullH, nullptr, nullptr, hInst_, this);
        if (!hwnd_) return false;

        BOOL dark = TRUE;
        DwmSetWindowAttribute(hwnd_, 20, &dark, sizeof(dark));
        COLORREF cap = COL_BG;
        DwmSetWindowAttribute(hwnd_, 35, &cap, sizeof(cap));

        ShowWindow(hwnd_, SW_SHOW);
        UpdateWindow(hwnd_);

        StartBackend();
        std::thread([]() { Sleep(2000); TrimMemory(); }).detach();
        return true;
    }

    int MessageLoop() {
        MSG msg;
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        return static_cast<int>(msg.wParam);
    }

    // Ayarlar penceresinden çağrılan arayüzler
    Lang GetLanguage() const { return settings_.lang; }

    void SetLanguage(Lang l) {
        if (settings_.lang == l) return;
        settings_.lang = l;
        g_lang.store(static_cast<int>(l));
        InvalidateRect(hwnd_, nullptr, FALSE);
        ScheduleSaveSettings();
    }

    void ResetToDefaults() {
        listening_left_.store(false);
        listening_right_.store(false);
        {
            std::lock_guard<std::mutex> lk(state_mtx_);
            settings_.left_key = L"f6";
            settings_.right_key = L"f7";
            settings_.hold_mode = true;
            settings_.left_cps = 10;
            settings_.right_cps = 10;
            settings_.left_accel = 100;
            settings_.right_accel = 100;
        }
        left_cps_.store(10);
        right_cps_.store(10);
        left_accel_.store(100);
        right_accel_.store(100);
        SetLeftClicking(false);
        SetRightClicking(false);
        InvalidateRect(hwnd_, nullptr, FALSE);
        FlushSettingsNow();
    }

    ~QuickClickerApp() {
        Shutdown();
    }

private:
    enum HitId {
        HIT_NONE = 0,
        HIT_DONATE,
        HIT_SETTINGS,
        HIT_HOLD,
        HIT_TOGGLE,
        HIT_SW_LEFT,
        HIT_SW_RIGHT,
        HIT_KEY_LEFT,
        HIT_KEY_RIGHT,
        HIT_CPS_VAL_LEFT,
        HIT_CPS_VAL_RIGHT,
        HIT_SLIDER_CPS_LEFT,
        HIT_SLIDER_CPS_RIGHT,
        HIT_SLIDER_ACCEL_LEFT,
        HIT_SLIDER_ACCEL_RIGHT,
    };

    int S(int px) const { return MulDiv(px, dpi_, 96); }

    void LoadAssets() {
        std::wstring ico = LogoPath(L"mouse.ico");
        if (FileExistsW(ico)) {
            hIconLarge_ = static_cast<HICON>(LoadImageW(nullptr, ico.c_str(), IMAGE_ICON, 32, 32, LR_LOADFROMFILE));
            hIconSmall_ = static_cast<HICON>(LoadImageW(nullptr, ico.c_str(), IMAGE_ICON, 16, 16, LR_LOADFROMFILE));
        }
        if (!hIconSmall_) {
            // Fallback: 16x16 vurgu renkli ikon oluştur
            HBITMAP hb = CreateBitmap(16, 16, 1, 32, nullptr);
            HDC hdc = CreateCompatibleDC(nullptr);
            HGDIOBJ old = SelectObject(hdc, hb);
            RECT r{ 0, 0, 16, 16 };
            HBRUSH br = CreateSolidBrush(COL_ACCENT);
            FillRect(hdc, &r, br);
            DeleteObject(br);
            SelectObject(hdc, old);
            DeleteDC(hdc);
            ICONINFO ii{ TRUE, 0, 0, hb, hb };
            hIconSmall_ = CreateIconIndirect(&ii);
            DeleteObject(hb);
        }

        std::wstring png = LogoPath(L"mouse.png");
        if (FileExistsW(png)) {
            Gdiplus::Bitmap raw(png.c_str());
            if (raw.GetLastStatus() == Gdiplus::Ok) {
                mouse_bmp_ = CropTransparentEdges(&raw);
            }
        }
    }

    void ComputeLayoutAndMouseSize() {
        // Fare görseli max 300x220, küçük ekranda min yükseklik 150
        int maxH = 220;
        int screenH = GetSystemMetrics(SM_CYSCREEN);
        int baseOtherH = 510; // fare hariç diğer öğelerin toplam mantıksal yüksekliği
        int availLogical = static_cast<int>((screenH - MulDiv(84, dpi_, 96)) * 96.0 / dpi_);
        if (availLogical > 0 && baseOtherH + maxH > availLogical) {
            maxH = std::max(150, availLogical - baseOtherH);
        }

        if (mouse_bmp_) {
            double fw = 300.0 / mouse_bmp_->GetWidth();
            double fh = static_cast<double>(maxH) / mouse_bmp_->GetHeight();
            double f = std::min(fw, fh);
            mouse_disp_w_ = std::max(1, static_cast<int>(std::round(mouse_bmp_->GetWidth() * f)));
            mouse_disp_h_ = std::max(1, static_cast<int>(std::round(mouse_bmp_->GetHeight() * f)));
        }
        else {
            mouse_disp_w_ = static_cast<int>(std::round(maxH * 0.58));
            mouse_disp_h_ = maxH;
        }

        mouse_y_ = 228;
        keys_y_ = mouse_y_ + mouse_disp_h_ + 20;
        cps_y_ = keys_y_ + 104;
        content_h_logical_ = cps_y_ + 178 + 20;
    }

    void ComputeInitialPosition(int fullW, int fullH, int& outX, int& outY) {
        int vx = GetSystemMetrics(SM_XVIRTUALSCREEN);
        int vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
        int vw = GetSystemMetrics(SM_CXVIRTUALSCREEN);
        int vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
        if (vw <= 0 || vh <= 0) {
            vx = 0; vy = 0;
            vw = GetSystemMetrics(SM_CXSCREEN);
            vh = GetSystemMetrics(SM_CYSCREEN);
        }
        if (settings_.has_pos) {
            int x = settings_.win_x, y = settings_.win_y;
            if (x + fullW > vx + 40 && x < vx + vw - 40 && y + 30 >= vy && y < vy + vh - 30) {
                outX = x; outY = y;
                return;
            }
        }
        outX = vx + std::max(0, (vw - fullW) / 2);
        outY = vy + std::max(0, (vh - fullH) / 2);
    }

    // Yerleşim Dikdörtgenleri (GDI+ koordinatları)
    Gdiplus::RectF RDonate() const { return { (float)S(337), (float)S(27), (float)S(76), (float)S(34) }; }
    Gdiplus::RectF RSettings() const { return { (float)S(419), (float)S(27), (float)S(34), (float)S(34) }; }
    Gdiplus::RectF RHold() const { return { (float)S(33),  (float)S(102), (float)S(205), (float)S(42) }; }
    Gdiplus::RectF RToggle() const { return { (float)S(242), (float)S(102), (float)S(205), (float)S(42) }; }
    Gdiplus::RectF RSwLeft() const { return { (float)S(45),  (float)S(168), (float)S(136), (float)S(26) }; }
    Gdiplus::RectF RSwRight() const { return { (float)S(299), (float)S(168), (float)S(136), (float)S(26) }; }
    Gdiplus::RectF RKeyLeft() const { return { (float)S(48),  (float)S(keys_y_ + 36), (float)S(180), (float)S(40) }; }
    Gdiplus::RectF RKeyRight() const { return { (float)S(252), (float)S(keys_y_ + 36), (float)S(180), (float)S(40) }; }
    Gdiplus::RectF RCpsValL() const { return { (float)S(75),  (float)S(cps_y_ + 28), (float)S(126), (float)S(36) }; }
    Gdiplus::RectF RCpsValR() const { return { (float)S(279), (float)S(cps_y_ + 28), (float)S(126), (float)S(36) }; }
    Gdiplus::RectF RSldCpsL() const { return { (float)S(50),  (float)S(cps_y_ + 70), (float)S(176), (float)S(22) }; }
    Gdiplus::RectF RSldCpsR() const { return { (float)S(254), (float)S(cps_y_ + 70), (float)S(176), (float)S(22) }; }
    Gdiplus::RectF RSldAccL() const { return { (float)S(50),  (float)S(cps_y_ + 124), (float)S(176), (float)S(22) }; }
    Gdiplus::RectF RSldAccR() const { return { (float)S(254), (float)S(cps_y_ + 124), (float)S(176), (float)S(22) }; }

    HitId HitTest(POINT pt) const {
        Gdiplus::PointF p((float)pt.x, (float)pt.y);
        if (RDonate().Contains(p))   return HIT_DONATE;
        if (RSettings().Contains(p)) return HIT_SETTINGS;
        if (RHold().Contains(p))     return HIT_HOLD;
        if (RToggle().Contains(p))   return HIT_TOGGLE;
        if (RSwLeft().Contains(p))   return HIT_SW_LEFT;
        if (RSwRight().Contains(p))  return HIT_SW_RIGHT;
        if (RKeyLeft().Contains(p))  return HIT_KEY_LEFT;
        if (RKeyRight().Contains(p)) return HIT_KEY_RIGHT;
        if (RCpsValL().Contains(p))  return HIT_CPS_VAL_LEFT;
        if (RCpsValR().Contains(p))  return HIT_CPS_VAL_RIGHT;
        if (RSldCpsL().Contains(p))  return HIT_SLIDER_CPS_LEFT;
        if (RSldCpsR().Contains(p))  return HIT_SLIDER_CPS_RIGHT;
        if (RSldAccL().Contains(p))  return HIT_SLIDER_ACCEL_LEFT;
        if (RSldAccR().Contains(p))  return HIT_SLIDER_ACCEL_RIGHT;
        return HIT_NONE;
    }

    static int SnapSliderValue(const Gdiplus::RectF& r, int x, int minV, int maxV) {
        float pad = r.Height * 0.35f;
        float trackX = r.X + pad;
        float trackW = std::max(1.0f, r.Width - 2.0f * pad);
        double ratio = (x - trackX) / trackW;
        if (ratio <= 0.0) ratio = 0.0;
        if (ratio >= 1.0) ratio = 1.0;
        return ClampInt(static_cast<int>(std::round(minV + ratio * (maxV - minV))), minV, maxV);
    }

    void ApplySliderDrag(HitId id, int x) {
        if (id == HIT_SLIDER_CPS_LEFT) {
            int v = SnapSliderValue(RSldCpsL(), x, MIN_CPS, MAX_CPS);
            if (v != left_cps_.load()) {
                left_cps_.store(v);
                { std::lock_guard<std::mutex> lk(state_mtx_); settings_.left_cps = v; }
                InvalidateRect(hwnd_, nullptr, FALSE);
                ScheduleSaveSettings();
            }
        }
        else if (id == HIT_SLIDER_CPS_RIGHT) {
            int v = SnapSliderValue(RSldCpsR(), x, MIN_CPS, MAX_CPS);
            if (v != right_cps_.load()) {
                right_cps_.store(v);
                { std::lock_guard<std::mutex> lk(state_mtx_); settings_.right_cps = v; }
                InvalidateRect(hwnd_, nullptr, FALSE);
                ScheduleSaveSettings();
            }
        }
        else if (id == HIT_SLIDER_ACCEL_LEFT) {
            int v = SnapSliderValue(RSldAccL(), x, MIN_ACCEL, MAX_ACCEL);
            if (v != left_accel_.load()) {
                left_accel_.store(v);
                { std::lock_guard<std::mutex> lk(state_mtx_); settings_.left_accel = v; }
                InvalidateRect(hwnd_, nullptr, FALSE);
                ScheduleSaveSettings();
            }
        }
        else if (id == HIT_SLIDER_ACCEL_RIGHT) {
            int v = SnapSliderValue(RSldAccR(), x, MIN_ACCEL, MAX_ACCEL);
            if (v != right_accel_.load()) {
                right_accel_.store(v);
                { std::lock_guard<std::mutex> lk(state_mtx_); settings_.right_accel = v; }
                InvalidateRect(hwnd_, nullptr, FALSE);
                ScheduleSaveSettings();
            }
        }
    }

    void DrawSlider(Gdiplus::Graphics& g, const Gdiplus::RectF& r, int val, int minV, int maxV, bool hovered) {
        float pad = r.Height * 0.35f;
        float trackX = r.X + pad;
        float trackW = std::max(1.0f, r.Width - 2.0f * pad);
        float cy = r.Y + r.Height * 0.5f;
        float th = static_cast<float>(S(6));
        float ratio = static_cast<float>(val - minV) / static_cast<float>(maxV - minV);
        float knobX = trackX + ratio * trackW;

        FillRoundRect(g, { trackX, cy - th * 0.5f, trackW, th }, th * 0.5f, COL_TRACK_BG);
        if (knobX > trackX) {
            FillRoundRect(g, { trackX, cy - th * 0.5f, knobX - trackX, th }, th * 0.5f, COL_ACCENT);
        }
        float kr = static_cast<float>(S(8));
        Gdiplus::SolidBrush kb(GpCol(hovered ? COL_ACCENT_SOFT : COL_ACCENT));
        g.FillEllipse(&kb, knobX - kr, cy - kr, kr * 2.0f, kr * 2.0f);
    }

    void DrawSwitch(Gdiplus::Graphics& g, const Gdiplus::RectF& r, bool on, const wchar_t* label, bool hovered) {
        float swW = static_cast<float>(S(36));
        float swH = static_cast<float>(S(18));
        float swY = r.Y + (r.Height - swH) * 0.5f;
        FillRoundRect(g, { r.X, swY, swW, swH }, swH * 0.5f, on ? COL_ACCENT : COL_TRACK_BG);

        float pad = static_cast<float>(S(3));
        float kr = (swH - pad * 2.0f);
        float kx = on ? (r.X + swW - pad - kr) : (r.X + pad);
        Gdiplus::SolidBrush kb(GpCol(hovered ? RGB(221, 221, 221) : COL_WHITE));
        g.FillEllipse(&kb, kx, swY + pad, kr, kr);

        DrawTextGp(g, label,
            { r.X + swW + static_cast<float>(S(8)), r.Y, r.Width - swW - static_cast<float>(S(8)), r.Height },
            L"Segoe UI", 9.5f, Gdiplus::FontStyleBold, COL_WHITE,
            Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentCenter);
    }

    void Paint(HDC hdc) {
        RECT rc; GetClientRect(hwnd_, &rc);
        Gdiplus::Bitmap buf(rc.right, rc.bottom, PixelFormat32bppPARGB);
        Gdiplus::Graphics g(&buf);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        g.Clear(GpCol(COL_BG));

        AppSettings snap;
        {
            std::lock_guard<std::mutex> lk(state_mtx_);
            snap = settings_;
        }

        // Başlık: "QUICK CLICKER" tam ortalı
        {
            Gdiplus::FontFamily ff(L"Segoe UI");
            Gdiplus::Font fTitle(&ff, 16.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
            Gdiplus::RectF bQuick, bClicker;
            Gdiplus::StringFormat fmt;
            g.MeasureString(L"QUICK ", -1, &fTitle, Gdiplus::PointF(0, 0), &fmt, &bQuick);
            g.MeasureString(L"CLICKER", -1, &fTitle, Gdiplus::PointF(0, 0), &fmt, &bClicker);
            float totalW = bQuick.Width + bClicker.Width;
            float startX = (static_cast<float>(rc.right) - totalW) * 0.5f;
            float y = static_cast<float>(S(25));
            Gdiplus::SolidBrush brAcc(GpCol(COL_ACCENT));
            Gdiplus::SolidBrush brWht(GpCol(COL_WHITE));
            g.DrawString(L"QUICK ", -1, &fTitle, Gdiplus::PointF(startX, y), &brAcc);
            g.DrawString(L"CLICKER", -1, &fTitle, Gdiplus::PointF(startX + bQuick.Width - static_cast<float>(S(4)), y), &brWht);
        }

        // Bağış butonu + Ayarlar dişlisi
        {
            Gdiplus::RectF rd = RDonate();
            FillRoundRect(g, rd, static_cast<float>(S(8)), hover_ == HIT_DONATE ? COL_ACCENT_HOV : COL_ACCENT);
            DrawTextGp(g, T("donate"), rd, L"Segoe UI", 8.0f, Gdiplus::FontStyleBold, COL_WHITE,
                Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter);

            Gdiplus::RectF rs = RSettings();
            FillRoundRect(g, rs, static_cast<float>(S(8)), hover_ == HIT_SETTINGS ? RGB(31, 31, 31) : COL_CARD);
            StrokeRoundRect(g, rs, static_cast<float>(S(8)), COL_BORDER_DARK, 1.0f);
            DrawTextGp(g, L"\u2699", rs, L"Segoe UI Symbol", 13.0f, Gdiplus::FontStyleRegular, COL_ACCENT,
                Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter);
        }

        // Sürüm
        DrawTextGp(g, APP_VERSION,
            { 0.0f, static_cast<float>(S(62)), static_cast<float>(rc.right), static_cast<float>(S(24)) },
            L"Segoe UI", 10.0f, Gdiplus::FontStyleBold, COL_VERSION,
            Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter);

        // Mod Seçimi
        FillRoundRect(g, { (float)S(30), (float)S(99), (float)S(420), (float)S(48) }, (float)S(8), COL_CARD);
        {
            Gdiplus::RectF rh = RHold();
            if (snap.hold_mode) {
                FillRoundRect(g, rh, (float)S(6), hover_ == HIT_HOLD ? COL_ACCENT_HOV : COL_ACCENT);
            }
            else if (hover_ == HIT_HOLD) {
                FillRoundRect(g, rh, (float)S(6), COL_BTN_DARK);
            }
            DrawTextGp(g, T("hold"), rh, L"Segoe UI", 9.5f, Gdiplus::FontStyleBold,
                snap.hold_mode ? COL_WHITE : COL_INACTIVE,
                Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter);

            Gdiplus::RectF rt = RToggle();
            if (!snap.hold_mode) {
                FillRoundRect(g, rt, (float)S(6), hover_ == HIT_TOGGLE ? COL_ACCENT_HOV : COL_ACCENT);
            }
            else if (hover_ == HIT_TOGGLE) {
                FillRoundRect(g, rt, (float)S(6), COL_BTN_DARK);
            }
            DrawTextGp(g, T("toggle"), rt, L"Segoe UI", 9.5f, Gdiplus::FontStyleBold,
                !snap.hold_mode ? COL_WHITE : COL_INACTIVE,
                Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter);
        }

        // Switch'ler
        DrawSwitch(g, RSwLeft(), snap.left_enabled, T("left_click"), hover_ == HIT_SW_LEFT);
        DrawSwitch(g, RSwRight(), snap.right_enabled, T("right_click"), hover_ == HIT_SW_RIGHT);

        // Ortadaki Fare Görseli
        if (mouse_bmp_) {
            int dw = S(mouse_disp_w_);
            int dh = S(mouse_disp_h_);
            int dx = (rc.right - dw) / 2;
            int dy = S(mouse_y_);
            g.DrawImage(mouse_bmp_, dx, dy, dw, dh);
        }

        // Tuş Atama Kartları
        FillRoundRect(g, { (float)S(36), (float)S(keys_y_), (float)S(204), (float)S(86) }, (float)S(8), COL_CARD);
        FillRoundRect(g, { (float)S(240), (float)S(keys_y_), (float)S(204), (float)S(86) }, (float)S(8), COL_CARD);

        DrawTextGp(g, T("left_key_title"),
            { (float)S(36), (float)S(keys_y_ + 8), (float)S(204), (float)S(22) },
            L"Segoe UI", 8.5f, Gdiplus::FontStyleBold, COL_MUTED,
            Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter);
        DrawTextGp(g, T("right_key_title"),
            { (float)S(240), (float)S(keys_y_ + 8), (float)S(204), (float)S(22) },
            L"Segoe UI", 8.5f, Gdiplus::FontStyleBold, COL_MUTED,
            Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter);

        {
            bool lListen = listening_left_.load();
            std::wstring lTxt = lListen ? T("press_key") : (snap.left_key.empty() ? T("unset") : ToUpperW(snap.left_key));
            FillRoundRect(g, RKeyLeft(), (float)S(6), lListen ? COL_ACCENT : (hover_ == HIT_KEY_LEFT ? COL_BTN_HOVER : COL_BTN_DARK));
            DrawTextGp(g, lTxt.c_str(), RKeyLeft(), L"Segoe UI", 10.0f, Gdiplus::FontStyleBold, COL_WHITE,
                Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter);

            bool rListen = listening_right_.load();
            std::wstring rTxt = rListen ? T("press_key") : (snap.right_key.empty() ? T("unset") : ToUpperW(snap.right_key));
            FillRoundRect(g, RKeyRight(), (float)S(6), rListen ? COL_ACCENT : (hover_ == HIT_KEY_RIGHT ? COL_BTN_HOVER : COL_BTN_DARK));
            DrawTextGp(g, rTxt.c_str(), RKeyRight(), L"Segoe UI", 10.0f, Gdiplus::FontStyleBold, COL_WHITE,
                Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter);
        }

        // CPS & Hızlanma Kartları
        FillRoundRect(g, { (float)S(36), (float)S(cps_y_), (float)S(204), (float)S(158) }, (float)S(8), COL_CARD);
        FillRoundRect(g, { (float)S(240), (float)S(cps_y_), (float)S(204), (float)S(158) }, (float)S(8), COL_CARD);

        DrawTextGp(g, T("left_cps"), { (float)S(36), (float)S(cps_y_ + 8), (float)S(204), (float)S(20) },
            L"Segoe UI", 8.5f, Gdiplus::FontStyleBold, COL_MUTED,
            Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter);
        DrawTextGp(g, T("right_cps"), { (float)S(240), (float)S(cps_y_ + 8), (float)S(204), (float)S(20) },
            L"Segoe UI", 8.5f, Gdiplus::FontStyleBold, COL_MUTED,
            Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter);

        DrawTextGp(g, std::to_wstring(snap.left_cps).c_str(), RCpsValL(),
            L"Segoe UI", 17.5f, Gdiplus::FontStyleBold, COL_ACCENT,
            Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter);
        DrawTextGp(g, std::to_wstring(snap.right_cps).c_str(), RCpsValR(),
            L"Segoe UI", 17.5f, Gdiplus::FontStyleBold, COL_ACCENT,
            Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter);

        DrawSlider(g, RSldCpsL(), snap.left_cps, MIN_CPS, MAX_CPS, hover_ == HIT_SLIDER_CPS_LEFT || drag_id_ == HIT_SLIDER_CPS_LEFT);
        DrawSlider(g, RSldCpsR(), snap.right_cps, MIN_CPS, MAX_CPS, hover_ == HIT_SLIDER_CPS_RIGHT || drag_id_ == HIT_SLIDER_CPS_RIGHT);

        // Hızlanma Satırları
        DrawTextGp(g, T("accel"), { (float)S(50), (float)S(cps_y_ + 100), (float)S(130), (float)S(20) },
            L"Segoe UI", 7.8f, Gdiplus::FontStyleBold, COL_MUTED,
            Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentCenter);
        DrawTextGp(g, (L"%" + std::to_wstring(snap.left_accel)).c_str(),
            { (float)S(170), (float)S(cps_y_ + 100), (float)S(56), (float)S(20) },
            L"Segoe UI", 7.8f, Gdiplus::FontStyleBold, COL_ACCENT,
            Gdiplus::StringAlignmentFar, Gdiplus::StringAlignmentCenter);

        DrawTextGp(g, T("accel"), { (float)S(254), (float)S(cps_y_ + 100), (float)S(130), (float)S(20) },
            L"Segoe UI", 7.8f, Gdiplus::FontStyleBold, COL_MUTED,
            Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentCenter);
        DrawTextGp(g, (L"%" + std::to_wstring(snap.right_accel)).c_str(),
            { (float)S(374), (float)S(cps_y_ + 100), (float)S(56), (float)S(20) },
            L"Segoe UI", 7.8f, Gdiplus::FontStyleBold, COL_ACCENT,
            Gdiplus::StringAlignmentFar, Gdiplus::StringAlignmentCenter);

        DrawSlider(g, RSldAccL(), snap.left_accel, MIN_ACCEL, MAX_ACCEL, hover_ == HIT_SLIDER_ACCEL_LEFT || drag_id_ == HIT_SLIDER_ACCEL_LEFT);
        DrawSlider(g, RSldAccR(), snap.right_accel, MIN_ACCEL, MAX_ACCEL, hover_ == HIT_SLIDER_ACCEL_RIGHT || drag_id_ == HIT_SLIDER_ACCEL_RIGHT);

        Gdiplus::Graphics scr(hdc);
        scr.DrawImage(&buf, 0, 0);
    }

    static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        QuickClickerApp* self = reinterpret_cast<QuickClickerApp*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (msg == WM_NCCREATE) {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
            self = static_cast<QuickClickerApp*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        }
        return self ? self->WndProc(hwnd, msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
    }

    LRESULT WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            Paint(hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_MOUSEMOVE: {
            POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            if (drag_id_ != HIT_NONE) {
                ApplySliderDrag(drag_id_, pt.x);
                return 0;
            }
            HitId h = HitTest(pt);
            if (h != hover_) {
                hover_ = h;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
            return 0;
        }
        case WM_MOUSELEAVE:
            if (hover_ != HIT_NONE) { hover_ = HIT_NONE; InvalidateRect(hwnd, nullptr, FALSE); }
            return 0;
        case WM_SETCURSOR: {
            if (LOWORD(lp) == HTCLIENT) {
                POINT pt; GetCursorPos(&pt); ScreenToClient(hwnd, &pt);
                if (HitTest(pt) != HIT_NONE) {
                    SetCursor(LoadCursorW(nullptr, IDC_HAND));
                    return TRUE;
                }
            }
            break;
        }
        case WM_LBUTTONDOWN: {
            POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            HitId h = HitTest(pt);
            if (h == HIT_SLIDER_CPS_LEFT || h == HIT_SLIDER_CPS_RIGHT ||
                h == HIT_SLIDER_ACCEL_LEFT || h == HIT_SLIDER_ACCEL_RIGHT) {
                drag_id_ = h;
                SetCapture(hwnd);
                ApplySliderDrag(h, pt.x);
                return 0;
            }
            HandleClick(h);
            return 0;
        }
        case WM_LBUTTONUP: {
            if (drag_id_ != HIT_NONE) {
                drag_id_ = HIT_NONE;
                ReleaseCapture();
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_SIZE: {
            if (wp == SIZE_MINIMIZED) {
                MinimizeToTray();
            }
            return 0;
        }
        case WM_TRAYICON_NOTIFY: {
            if (lp == WM_LBUTTONDBLCLK) {
                KillTimer(hwnd, TIMER_TRAY_SINGLE);
                RestoreFromTray();
            }
            else if (lp == WM_LBUTTONUP) {
                SetTimer(hwnd, TIMER_TRAY_SINGLE, 230, nullptr);
            }
            else if (lp == WM_RBUTTONUP) {
                KillTimer(hwnd, TIMER_TRAY_SINGLE);
                ShowTrayMenu();
            }
            return 0;
        }
        case WM_TIMER: {
            if (wp == TIMER_TRAY_SINGLE) {
                KillTimer(hwnd, TIMER_TRAY_SINGLE);
                ShowTrayMenu();
            }
            return 0;
        }
        case WM_UI_SYNC_BIND: {
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        case WM_CLOSE: {
            RememberPosition();
            FlushSettingsNow();
            DestroyWindow(hwnd);
            return 0;
        }
        case WM_DESTROY: {
            RemoveTrayIcon();
            PostQuitMessage(0);
            return 0;
        }
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    void HandleClick(HitId h) {
        switch (h) {
        case HIT_DONATE:
            OpenUrlAsync(DONATE_URL);
            break;
        case HIT_SETTINGS:
            SettingsDialog::Show(hwnd_, this, hIconSmall_, config_file_);
            break;
        case HIT_HOLD:
        case HIT_TOGGLE: {
            bool hm = (h == HIT_HOLD);
            {
                std::lock_guard<std::mutex> lk(state_mtx_);
                if (settings_.hold_mode == hm) return;
                settings_.hold_mode = hm;
            }
            SetLeftClicking(false);
            SetRightClicking(false);
            InvalidateRect(hwnd_, nullptr, FALSE);
            ScheduleSaveSettings();
            break;
        }
        case HIT_SW_LEFT: {
            bool on = false;
            {
                std::lock_guard<std::mutex> lk(state_mtx_);
                settings_.left_enabled = !settings_.left_enabled;
                on = settings_.left_enabled;
            }
            if (!on) SetLeftClicking(false);
            InvalidateRect(hwnd_, nullptr, FALSE);
            ScheduleSaveSettings();
            break;
        }
        case HIT_SW_RIGHT: {
            bool on = false;
            {
                std::lock_guard<std::mutex> lk(state_mtx_);
                settings_.right_enabled = !settings_.right_enabled;
                on = settings_.right_enabled;
            }
            if (!on) SetRightClicking(false);
            InvalidateRect(hwnd_, nullptr, FALSE);
            ScheduleSaveSettings();
            break;
        }
        case HIT_KEY_LEFT:
            listening_right_.store(false);
            listening_left_.store(true);
            InvalidateRect(hwnd_, nullptr, FALSE);
            break;
        case HIT_KEY_RIGHT:
            listening_left_.store(false);
            listening_right_.store(true);
            InvalidateRect(hwnd_, nullptr, FALSE);
            break;
        case HIT_CPS_VAL_LEFT: {
            int out = 0;
            if (CpsDialog::Show(hwnd_, T("cps_prompt_left"), left_cps_.load(), out, hIconSmall_)) {
                left_cps_.store(out);
                { std::lock_guard<std::mutex> lk(state_mtx_); settings_.left_cps = out; }
                InvalidateRect(hwnd_, nullptr, FALSE);
                ScheduleSaveSettings();
            }
            break;
        }
        case HIT_CPS_VAL_RIGHT: {
            int out = 0;
            if (CpsDialog::Show(hwnd_, T("cps_prompt_right"), right_cps_.load(), out, hIconSmall_)) {
                right_cps_.store(out);
                { std::lock_guard<std::mutex> lk(state_mtx_); settings_.right_cps = out; }
                InvalidateRect(hwnd_, nullptr, FALSE);
                ScheduleSaveSettings();
            }
            break;
        }
        default: break;
        }
    }

    // -- Tepsi İkonu --------------------------------------------------------
    void MinimizeToTray() {
        RememberPosition();
        ScheduleSaveSettings();
        if (!tray_added_) {
            NOTIFYICONDATAW nid{};
            nid.cbSize = sizeof(nid);
            nid.hWnd = hwnd_;
            nid.uID = 1;
            nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
            nid.uCallbackMessage = WM_TRAYICON_NOTIFY;
            nid.hIcon = hIconSmall_;
            swprintf_s(nid.szTip, L"Quick Clicker %s", APP_VERSION);
            if (Shell_NotifyIconW(NIM_ADD, &nid)) {
                tray_added_ = true;
            }
        }
        if (tray_added_) {
            ShowWindow(hwnd_, SW_HIDE);
            std::thread([]() { Sleep(400); TrimMemory(); }).detach();
        }
    }

    void RemoveTrayIcon() {
        if (!tray_added_) return;
        NOTIFYICONDATAW nid{};
        nid.cbSize = sizeof(nid);
        nid.hWnd = hwnd_;
        nid.uID = 1;
        Shell_NotifyIconW(NIM_DELETE, &nid);
        tray_added_ = false;
    }

    void RestoreFromTray() {
        RemoveTrayIcon();
        ShowWindow(hwnd_, SW_RESTORE);
        SetForegroundWindow(hwnd_);
    }

    void ShowTrayMenu() {
        POINT pt{};
        GetCursorPos(&pt);
        SetForegroundWindow(hwnd_);
        int ch = TrayMenuPopup::Show(hwnd_, pt);
        if (ch == 1) RestoreFromTray();
        else if (ch == 2) OpenUrlAsync(OFFICIAL_URL);
        else if (ch == 3) {
            RemoveTrayIcon();
            FlushSettingsNow();
            DestroyWindow(hwnd_);
        }
    }

    // -- Konum & Ayar Kaydetme ----------------------------------------------
    void RememberPosition() {
        if (!hwnd_ || IsIconic(hwnd_) || !IsWindowVisible(hwnd_)) return;
        RECT r{};
        if (GetWindowRect(hwnd_, &r)) {
            std::lock_guard<std::mutex> lk(state_mtx_);
            settings_.has_pos = true;
            settings_.win_x = r.left;
            settings_.win_y = r.top;
        }
    }

    void ScheduleSaveSettings() {
        {
            std::lock_guard<std::mutex> lk(save_mtx_);
            save_dirty_ = true;
        }
        save_cv_.notify_one();
    }

    void FlushSettingsNow() {
        AppSettings snap;
        {
            std::lock_guard<std::mutex> lk(state_mtx_);
            snap = settings_;
        }
        {
            std::lock_guard<std::mutex> lk(save_mtx_);
            save_dirty_ = false;
        }
        WriteIniAtomic(config_file_, snap);
    }

    void SaveThreadProc() {
        while (true) {
            std::unique_lock<std::mutex> lk(save_mtx_);
            save_cv_.wait(lk, [&]() { return save_dirty_ || save_stop_; });
            if (save_stop_) break;
            save_dirty_ = false;
            lk.unlock();
            Sleep(150);
            AppSettings snap;
            {
                std::lock_guard<std::mutex> slk(state_mtx_);
                snap = settings_;
            }
            WriteIniAtomic(config_file_, snap);
        }
    }

    // -- Tıklama Durumu & Kancalar ------------------------------------------
    void SetLeftClicking(bool v) {
        bool en = false;
        {
            std::lock_guard<std::mutex> lk(state_mtx_);
            en = settings_.left_enabled;
        }
        bool target = v && en;
        bool prev = left_clicking_.exchange(target);
        if (prev == target) return;
        if (left_engine_) left_engine_->SetActive(target);
        if (target) guard_cv_.notify_one();
    }

    void SetRightClicking(bool v) {
        bool en = false;
        {
            std::lock_guard<std::mutex> lk(state_mtx_);
            en = settings_.right_enabled;
        }
        bool target = v && en;
        bool prev = right_clicking_.exchange(target);
        if (prev == target) return;
        if (right_engine_) right_engine_->SetActive(target);
        if (target) guard_cv_.notify_one();
    }

    void StartBackend() {
        left_engine_ = new ClickEngine(false, left_cps_, left_accel_);
        right_engine_ = new ClickEngine(true, right_cps_, right_accel_);

        save_thread_ = std::thread(&QuickClickerApp::SaveThreadProc, this);
        guard_thread_ = std::thread(&QuickClickerApp::HoldGuardProc, this);
        hook_thread_ = std::thread(&QuickClickerApp::HookThreadProc, this);
    }

    void Shutdown() {
        if (shut_down_) return;
        shut_down_ = true;

        if (hook_tid_) PostThreadMessageW(hook_tid_, WM_QUIT, 0, 0);
        if (hook_thread_.joinable()) hook_thread_.join();

        {
            std::lock_guard<std::mutex> lk(guard_mtx_);
            guard_stop_ = true;
        }
        guard_cv_.notify_one();
        if (guard_thread_.joinable()) guard_thread_.join();

        delete left_engine_;  left_engine_ = nullptr;
        delete right_engine_; right_engine_ = nullptr;

        {
            std::lock_guard<std::mutex> lk(save_mtx_);
            save_stop_ = true;
        }
        save_cv_.notify_one();
        if (save_thread_.joinable()) save_thread_.join();

        if (mouse_bmp_) { delete mouse_bmp_; mouse_bmp_ = nullptr; }
        if (hIconLarge_) { DestroyIcon(hIconLarge_); hIconLarge_ = nullptr; }
        if (hIconSmall_) { DestroyIcon(hIconSmall_); hIconSmall_ = nullptr; }
    }

    void HoldGuardProc() {
        while (true) {
            {
                std::unique_lock<std::mutex> lk(guard_mtx_);
                guard_cv_.wait(lk, [&]() {
                    return guard_stop_ || left_clicking_.load() || right_clicking_.load();
                    });
                if (guard_stop_) break;
            }
            Sleep(80);
            bool hold = false;
            {
                std::lock_guard<std::mutex> lk(state_mtx_);
                hold = settings_.hold_mode;
            }
            if (!hold) continue;
            UINT lvk = left_vk_.load();
            if (left_clicking_.load() && lvk != 0 && !IsKeyPhysicallyDown(lvk)) {
                SetLeftClicking(false);
            }
            UINT rvk = right_vk_.load();
            if (right_clicking_.load() && rvk != 0 && !IsKeyPhysicallyDown(rvk)) {
                SetRightClicking(false);
            }
        }
    }

    static LRESULT CALLBACK LowLevelMouseProc(int nCode, WPARAM wp, LPARAM lp) {
        if (nCode >= 0 && g_app) {
            const auto* info = reinterpret_cast<const MSLLHOOKSTRUCT*>(lp);
            if (!(info->flags & LLMHF_INJECTED) && info->dwExtraInfo != INJECT_MARK) {
                std::wstring btn;
                bool pressed = false;
                bool isBtn = true;
                switch (wp) {
                case WM_LBUTTONDOWN: btn = L"left";   pressed = true;  break;
                case WM_LBUTTONUP:   btn = L"left";   pressed = false; break;
                case WM_RBUTTONDOWN: btn = L"right";  pressed = true;  break;
                case WM_RBUTTONUP:   btn = L"right";  pressed = false; break;
                case WM_MBUTTONDOWN: btn = L"middle"; pressed = true;  break;
                case WM_MBUTTONUP:   btn = L"middle"; pressed = false; break;
                case WM_XBUTTONDOWN:
                    btn = (HIWORD(info->mouseData) == 2) ? L"x2" : L"x1";
                    pressed = true;
                    break;
                case WM_XBUTTONUP:
                    btn = (HIWORD(info->mouseData) == 2) ? L"x2" : L"x1";
                    pressed = false;
                    break;
                default: isBtn = false; break;
                }
                if (isBtn) g_app->OnMouseHookEvent(btn, pressed);
            }
        }
        return CallNextHookEx(nullptr, nCode, wp, lp);
    }

    static LRESULT CALLBACK LowLevelKeyProc(int nCode, WPARAM wp, LPARAM lp) {
        if (nCode >= 0 && g_app) {
            const auto* kb = reinterpret_cast<const KBDLLHOOKSTRUCT*>(lp);
            bool pressed = (wp == WM_KEYDOWN || wp == WM_SYSKEYDOWN);
            bool released = (wp == WM_KEYUP || wp == WM_SYSKEYUP);
            if (pressed || released) {
                g_app->OnKeyHookEvent(kb->vkCode, pressed);
            }
        }
        return CallNextHookEx(nullptr, nCode, wp, lp);
    }

    void OnMouseHookEvent(const std::wstring& btn, bool pressed) {
        if (listening_left_.load() || listening_right_.load()) {
            if (!pressed) return;
            bool isLeft = listening_left_.exchange(false);
            listening_right_.store(false);
            {
                std::lock_guard<std::mutex> lk(state_mtx_);
                if (isLeft) settings_.left_key = btn;
                else settings_.right_key = btn;
            }
            if (isLeft) { left_vk_.store(0); SetLeftClicking(false); }
            else { right_vk_.store(0); SetRightClicking(false); }
            ScheduleSaveSettings();
            PostMessageW(hwnd_, WM_UI_SYNC_BIND, 0, 0);
            return;
        }

        bool hold = true, lEn = false, rEn = false;
        std::wstring lkStr, rkStr;
        {
            std::lock_guard<std::mutex> lk(state_mtx_);
            hold = settings_.hold_mode;
            lEn = settings_.left_enabled;
            rEn = settings_.right_enabled;
            lkStr = settings_.left_key;
            rkStr = settings_.right_key;
        }
        if (hold) {
            if (btn == lkStr && lEn) { left_vk_.store(0); SetLeftClicking(pressed); }
            if (btn == rkStr && rEn) { right_vk_.store(0); SetRightClicking(pressed); }
        }
        else if (pressed) {
            if (btn == lkStr && lEn) { left_vk_.store(0); SetLeftClicking(!left_clicking_.load()); }
            if (btn == rkStr && rEn) { right_vk_.store(0); SetRightClicking(!right_clicking_.load()); }
        }
    }

    void OnKeyHookEvent(UINT vk, bool pressed) {
        std::wstring kName = VkToKeyName(vk);

        if (listening_left_.load() || listening_right_.load()) {
            if (!pressed) return;
            bool isLeft = listening_left_.exchange(false);
            listening_right_.store(false);
            std::wstring newBind = (kName == L"esc") ? L"" : kName;
            {
                std::lock_guard<std::mutex> lk(state_mtx_);
                if (isLeft) settings_.left_key = newBind;
                else settings_.right_key = newBind;
            }
            if (isLeft) { left_vk_.store(0); SetLeftClicking(false); }
            else { right_vk_.store(0); SetRightClicking(false); }
            ScheduleSaveSettings();
            PostMessageW(hwnd_, WM_UI_SYNC_BIND, 0, 0);
            return;
        }

        if (!pressed) {
            {
                std::lock_guard<std::mutex> lk(rep_mtx_);
                key_repeat_.erase(kName);
            }
            bool hold = false;
            std::wstring lkStr, rkStr;
            {
                std::lock_guard<std::mutex> lk(state_mtx_);
                hold = settings_.hold_mode;
                lkStr = settings_.left_key;
                rkStr = settings_.right_key;
            }
            if (hold) {
                if (!kName.empty() && kName == lkStr) SetLeftClicking(false);
                if (!kName.empty() && kName == rkStr) SetRightClicking(false);
            }
            return;
        }

        // Auto-repeat filtresi (300 ms)
        {
            ULONGLONG now = GetTickCount64();
            std::lock_guard<std::mutex> lk(rep_mtx_);
            auto it = key_repeat_.find(kName);
            if (it != key_repeat_.end() && (now - it->second) < 300) {
                it->second = now;
                return;
            }
            key_repeat_[kName] = now;
        }

        bool hold = true, lEn = false, rEn = false;
        std::wstring lkStr, rkStr;
        {
            std::lock_guard<std::mutex> lk(state_mtx_);
            hold = settings_.hold_mode;
            lEn = settings_.left_enabled;
            rEn = settings_.right_enabled;
            lkStr = settings_.left_key;
            rkStr = settings_.right_key;
        }

        if (kName == lkStr && lEn) {
            left_vk_.store(IsMouseKeyName(kName) ? 0 : vk);
            if (hold) SetLeftClicking(true);
            else SetLeftClicking(!left_clicking_.load());
        }
        if (kName == rkStr && rEn) {
            right_vk_.store(IsMouseKeyName(kName) ? 0 : vk);
            if (hold) SetRightClicking(true);
            else SetRightClicking(!right_clicking_.load());
        }
    }

    void HookThreadProc() {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
        hook_tid_ = GetCurrentThreadId();
        HHOOK mh = SetWindowsHookExW(WH_MOUSE_LL, LowLevelMouseProc, nullptr, 0);
        HHOOK kh = SetWindowsHookExW(WH_KEYBOARD_LL, LowLevelKeyProc, nullptr, 0);
        MSG msg;
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (mh) UnhookWindowsHookEx(mh);
        if (kh) UnhookWindowsHookEx(kh);
    }

    HINSTANCE hInst_ = nullptr;
    HWND hwnd_ = nullptr;
    int dpi_ = 96;
    int content_h_logical_ = BASE_H;
    int mouse_disp_w_ = 160;
    int mouse_disp_h_ = 220;
    int mouse_y_ = 228;
    int keys_y_ = 468;
    int cps_y_ = 572;

    std::wstring config_dir_;
    std::wstring config_file_;
    AppSettings settings_;
    std::mutex state_mtx_;

    std::atomic<int> left_cps_{ 10 };
    std::atomic<int> right_cps_{ 10 };
    std::atomic<int> left_accel_{ 100 };
    std::atomic<int> right_accel_{ 100 };
    std::atomic<bool> left_clicking_{ false };
    std::atomic<bool> right_clicking_{ false };
    std::atomic<bool> listening_left_{ false };
    std::atomic<bool> listening_right_{ false };
    std::atomic<UINT> left_vk_{ 0 };
    std::atomic<UINT> right_vk_{ 0 };

    HitId hover_ = HIT_NONE;
    HitId drag_id_ = HIT_NONE;
    bool tray_added_ = false;
    bool shut_down_ = false;

    HICON hIconLarge_ = nullptr;
    HICON hIconSmall_ = nullptr;
    Gdiplus::Bitmap* mouse_bmp_ = nullptr;

    ClickEngine* left_engine_ = nullptr;
    ClickEngine* right_engine_ = nullptr;

    std::mutex save_mtx_;
    std::condition_variable save_cv_;
    bool save_dirty_ = false;
    bool save_stop_ = false;
    std::thread save_thread_;

    std::mutex guard_mtx_;
    std::condition_variable guard_cv_;
    bool guard_stop_ = false;
    std::thread guard_thread_;

    DWORD hook_tid_ = 0;
    std::thread hook_thread_;

    std::mutex rep_mtx_;
    std::unordered_map<std::wstring, ULONGLONG> key_repeat_;
};

// ---------------------------------------------------------------------------
// SettingsDialog Uygulaması
// ---------------------------------------------------------------------------
LRESULT SettingsDialog::HandleMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        dpi_ = GetDpiForWindow(hwnd);
        BOOL dark = TRUE;
        DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));
        COLORREF cap = COL_BG;
        DwmSetWindowAttribute(hwnd, 35, &cap, sizeof(cap));
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_MOUSEMOVE: {
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        int h = HitTest(pt);
        if (h != hover_) { hover_ = h; InvalidateRect(hwnd, nullptr, FALSE); }
        TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
        TrackMouseEvent(&tme);
        return 0;
    }
    case WM_MOUSELEAVE:
        if (hover_ != 0) { hover_ = 0; InvalidateRect(hwnd, nullptr, FALSE); }
        return 0;
    case WM_SETCURSOR: {
        if (LOWORD(lp) == HTCLIENT) {
            POINT pt; GetCursorPos(&pt); ScreenToClient(hwnd, &pt);
            if (HitTest(pt) != 0) {
                SetCursor(LoadCursorW(nullptr, IDC_HAND));
                return TRUE;
            }
        }
        break;
    }
    case WM_LBUTTONDOWN: {
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        int h = HitTest(pt);
        if (h == 1) {
            app_->SetLanguage(Lang::TR);
            SetWindowTextW(hwnd, T("settings_win"));
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        else if (h == 2) {
            app_->SetLanguage(Lang::EN);
            SetWindowTextW(hwnd, T("settings_win"));
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        else if (h == 3) {
            app_->ResetToDefaults();
            reset_done_ = true;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        else if (h >= 10 && h < 14) {
            ULONGLONG now = GetTickCount64();
            if (now - last_link_tick_ >= 800) {
                last_link_tick_ = now;
                OpenUrlAsync(SOCIAL_LINKS[h - 10].url);
            }
        }
        return 0;
    }
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) { DestroyWindow(hwnd); return 0; }
        break;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc; GetClientRect(hwnd, &rc);
        Gdiplus::Bitmap buf(rc.right, rc.bottom, PixelFormat32bppPARGB);
        Gdiplus::Graphics g(&buf);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
        g.Clear(GpCol(COL_BG));

        DrawTextGp(g, T("settings_title"),
            { (float)S(22), (float)S(20), (float)S(300), (float)S(26) },
            L"Segoe UI", 13.5f, Gdiplus::FontStyleBold, COL_WHITE,
            Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentCenter);

        // "Quick Clicker v1.0"
        {
            Gdiplus::FontFamily ff(L"Segoe UI");
            Gdiplus::Font f1(&ff, 8.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
            Gdiplus::Font f2(&ff, 9.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
            Gdiplus::RectF b1, b2; Gdiplus::StringFormat sf;
            g.MeasureString(L"Quick Clicker ", -1, &f1, Gdiplus::PointF(0, 0), &sf, &b1);
            g.MeasureString(APP_VERSION, -1, &f2, Gdiplus::PointF(0, 0), &sf, &b2);
            float sx = (rc.right - (b1.Width + b2.Width)) * 0.5f;
            Gdiplus::SolidBrush br1(GpCol(COL_SUBTLE)), br2(GpCol(COL_ACCENT_TEXT));
            g.DrawString(L"Quick Clicker ", -1, &f1, Gdiplus::PointF(sx, (float)S(50)), &br1);
            g.DrawString(APP_VERSION, -1, &f2, Gdiplus::PointF(sx + b1.Width, (float)S(48)), &br2);
        }

        // Dil Kutusu
        FillRoundRect(g, { (float)S(22), (float)S(84), (float)S(436), (float)S(84) }, (float)S(8), COL_CARD);
        DrawTextGp(g, T("lang_label"), { (float)S(36), (float)S(92), (float)S(200), (float)S(20) },
            L"Segoe UI", 8.0f, Gdiplus::FontStyleBold, COL_MUTED,
            Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentCenter);
        FillRoundRect(g, { (float)S(36), (float)S(117), (float)S(408), (float)S(40) }, (float)S(8), COL_MENU_BG);

        bool isTr = (app_->GetLanguage() == Lang::TR);
        {
            Gdiplus::RectF r1 = RLangTr();
            if (isTr) FillRoundRect(g, r1, (float)S(6), hover_ == 1 ? COL_ACCENT_HOV : COL_ACCENT);
            else if (hover_ == 1) FillRoundRect(g, r1, (float)S(6), COL_BTN_DARK);
            DrawTextGp(g, L"T\u00fcrk\u00e7e", r1, L"Segoe UI", 9.5f, Gdiplus::FontStyleBold,
                isTr ? COL_WHITE : COL_INACTIVE,
                Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter);

            Gdiplus::RectF r2 = RLangEn();
            if (!isTr) FillRoundRect(g, r2, (float)S(6), hover_ == 2 ? COL_ACCENT_HOV : COL_ACCENT);
            else if (hover_ == 2) FillRoundRect(g, r2, (float)S(6), COL_BTN_DARK);
            DrawTextGp(g, L"English", r2, L"Segoe UI", 9.5f, Gdiplus::FontStyleBold,
                !isTr ? COL_WHITE : COL_INACTIVE,
                Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter);
        }

        // Ayar Dosyası Kutusu
        FillRoundRect(g, { (float)S(22), (float)S(182), (float)S(436), (float)S(66) }, (float)S(8), COL_CARD);
        DrawTextGp(g, T("file_label"), { (float)S(36), (float)S(190), (float)S(260), (float)S(18) },
            L"Segoe UI", 8.0f, Gdiplus::FontStyleBold, COL_MUTED,
            Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentCenter);
        DrawTextGp(g, cfg_path_.c_str(), { (float)S(36), (float)S(210), (float)S(408), (float)S(30) },
            L"Segoe UI", 8.0f, Gdiplus::FontStyleRegular, COL_SUBTLE,
            Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentNear);

        // Sıfırlama Kutusu
        FillRoundRect(g, { (float)S(22), (float)S(262), (float)S(436), (float)S(120) }, (float)S(8), COL_CARD);
        DrawTextGp(g, T("reset_label"), { (float)S(36), (float)S(268), (float)S(300), (float)S(18) },
            L"Segoe UI", 8.0f, Gdiplus::FontStyleBold, COL_MUTED,
            Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentCenter);
        DrawTextGp(g, T("reset_desc"), { (float)S(36), (float)S(284), (float)S(400), (float)S(18) },
            L"Segoe UI", 8.5f, Gdiplus::FontStyleRegular, COL_DESC,
            Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentCenter);

        {
            Gdiplus::RectF rr = RReset();
            FillRoundRect(g, rr, (float)S(6), hover_ == 3 ? COL_DARK_HOVER : COL_ICON_BOX);
            StrokeRoundRect(g, rr, (float)S(6), COL_ACCENT, 1.0f);
            DrawTextGp(g, T("reset_btn"), rr, L"Segoe UI", 9.0f, Gdiplus::FontStyleBold, COL_ACCENT_TEXT,
                Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter);
        }
        if (reset_done_) {
            DrawTextGp(g, T("reset_done"), { (float)S(36), (float)S(350), (float)S(408), (float)S(22) },
                L"Segoe UI", 8.5f, Gdiplus::FontStyleBold, COL_WHITE,
                Gdiplus::StringAlignmentCenter, Gdiplus::StringAlignmentCenter);
        }

        // Sosyal Medya
        DrawTextGp(g, T("social_title"), { (float)S(22), (float)S(400), (float)S(300), (float)S(24) },
            L"Segoe UI", 13.0f, Gdiplus::FontStyleBold, COL_WHITE,
            Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentCenter);
        DrawTextGp(g, T("social_sub"), { (float)S(22), (float)S(426), (float)S(400), (float)S(20) },
            L"Segoe UI", 8.5f, Gdiplus::FontStyleRegular, COL_SUBTLE,
            Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentCenter);

        for (int i = 0; i < 4; ++i) {
            Gdiplus::RectF cr = RSocial(i);
            bool on = (hover_ == 10 + i);
            FillRoundRect(g, cr, (float)S(14), on ? COL_SOCIAL_HOV : COL_SOCIAL_BG);
            StrokeRoundRect(g, cr, (float)S(14), on ? COL_ACCENT : COL_SOCIAL_BDR, 1.0f);

            Gdiplus::RectF ib(cr.X + (float)S(12), cr.Y + (float)S(12), (float)S(38), (float)S(38));
            FillRoundRect(g, ib, (float)S(10), COL_ICON_BOX);
            DrawSocialIcon(g, i, ib);

            DrawTextGp(g, SOCIAL_LINKS[i].name,
                { cr.X + (float)S(60), cr.Y + (float)S(11), cr.Width - (float)S(68), (float)S(20) },
                L"Segoe UI", 9.5f, Gdiplus::FontStyleBold, COL_WHITE,
                Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentCenter);
            DrawTextGp(g, SOCIAL_LINKS[i].handle,
                { cr.X + (float)S(60), cr.Y + (float)S(31), cr.Width - (float)S(68), (float)S(18) },
                L"Segoe UI", 8.0f, Gdiplus::FontStyleRegular, RGB(122, 122, 122),
                Gdiplus::StringAlignmentNear, Gdiplus::StringAlignmentCenter);
        }

        Gdiplus::Graphics scr(hdc);
        scr.DrawImage(&buf, 0, 0);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        done_ = true;
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void SettingsDialog::Show(HWND parent, QuickClickerApp* app, HICON icon, const std::wstring& cfgPath) {
    SettingsDialog dlg(app, icon, cfgPath);
    HINSTANCE hi = GetModuleHandleW(nullptr);
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = icon;
    wc.hIconSm = icon;
    wc.lpszClassName = L"QuickClickerSettingsDlg";
    RegisterClassExW(&wc);

    UINT pdpi = GetDpiForWindow(parent);
    int w = MulDiv(480, pdpi, 96);
    int h = MulDiv(616, pdpi, 96);
    RECT adj{ 0, 0, w, h };
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;
    AdjustWindowRectExForDpi(&adj, style, FALSE, 0, pdpi);
    int fw = adj.right - adj.left;
    int fh = adj.bottom - adj.top;

    RECT pr{}; GetWindowRect(parent, &pr);
    int x = pr.left + ((pr.right - pr.left) - fw) / 2;
    int y = pr.top + ((pr.bottom - pr.top) - fh) / 2;
    x = std::max(0, std::min<int>(x, GetSystemMetrics(SM_CXSCREEN) - fw));
    y = std::max(0, std::min<int>(y, GetSystemMetrics(SM_CYSCREEN) - fh - 40));

    EnableWindow(parent, FALSE);
    CreateWindowExW(WS_EX_DLGMODALFRAME, wc.lpszClassName, T("settings_win"),
        style | WS_VISIBLE, x, y, fw, fh, parent, nullptr, hi, &dlg);

    MSG msg;
    while (!dlg.done_ && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    EnableWindow(parent, TRUE);
    SetForegroundWindow(parent);
}

// ---------------------------------------------------------------------------
// GİRİŞ NOKTASI (wWinMain)
// ---------------------------------------------------------------------------
#ifdef _MSC_VER
int WINAPI wWinMain(_In_ HINSTANCE hInst, _In_opt_ HINSTANCE, _In_ PWSTR, _In_ int) {
#else
int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int) {
#endif
    // Per-Monitor V2 DPI farkındalığı (yüksek çözünürlükte keskin yazı ve görseller)
    typedef BOOL(WINAPI* PFN_SetDpiCtx)(DPI_AWARENESS_CONTEXT);
    HMODULE u32 = GetModuleHandleW(L"user32.dll");
    if (u32) {
        auto fn = reinterpret_cast<PFN_SetDpiCtx>(GetProcAddress(u32, "SetProcessDpiAwarenessContext"));
        if (fn) fn(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    }

    TuneProcess();

    ULONG_PTR gdiplusToken = 0;
    Gdiplus::GdiplusStartupInput gdiplusInput;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusInput, nullptr);

    int exitCode = 0;
    {
        QuickClickerApp app;
        g_app = &app;
        if (app.Init(hInst)) {
            exitCode = app.MessageLoop();
        }
        g_app = nullptr;
    }

    Gdiplus::GdiplusShutdown(gdiplusToken);
    return exitCode;
}