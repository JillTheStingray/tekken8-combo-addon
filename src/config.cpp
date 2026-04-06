#include "config.h"
#include <windows.h>
#include <shlobj.h>
#include <filesystem>
#include <string>

namespace Config {

std::string selected_character;
float       opacity  = 0.88f;
int         window_x = 100;
int         window_y = 100;
int         window_w = 600;
int         window_h = 760;

static std::wstring get_ini_path() {
    PWSTR raw = nullptr;
    SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &raw);
    std::filesystem::path p{ raw };
    CoTaskMemFree(raw);
    p /= "Tekken 8 Combo Overlay";
    std::filesystem::create_directories(p);
    return (p / "addon-config.ini").wstring();
}

static std::wstring str_to_wstr(const std::string& s) {
    if (s.empty()) return {};
    int sz = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring ws(sz, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), ws.data(), sz);
    return ws;
}
static std::string wstr_to_str(const std::wstring& ws) {
    if (ws.empty()) return {};
    int sz = WideCharToMultiByte(CP_UTF8, 0, ws.data(), (int)ws.size(), nullptr, 0, nullptr, nullptr);
    std::string s(sz, 0);
    WideCharToMultiByte(CP_UTF8, 0, ws.data(), (int)ws.size(), s.data(), sz, nullptr, nullptr);
    return s;
}

void load() {
    auto ini = get_ini_path();
    wchar_t buf[256] = {};

    GetPrivateProfileStringW(L"Addon", L"SelectedCharacter", L"", buf, 256, ini.c_str());
    selected_character = wstr_to_str(buf);

    GetPrivateProfileStringW(L"Addon", L"Opacity", L"88", buf, 256, ini.c_str());
    opacity = (float)_wtoi(buf) / 100.0f;
    if (opacity < 0.1f || opacity > 1.0f) opacity = 0.88f;

    GetPrivateProfileStringW(L"Window", L"X", L"100", buf, 256, ini.c_str());
    window_x = _wtoi(buf);
    GetPrivateProfileStringW(L"Window", L"Y", L"100", buf, 256, ini.c_str());
    window_y = _wtoi(buf);
    GetPrivateProfileStringW(L"Window", L"W", L"600", buf, 256, ini.c_str());
    window_w = _wtoi(buf);
    GetPrivateProfileStringW(L"Window", L"H", L"760", buf, 256, ini.c_str());
    window_h = _wtoi(buf);
}

void save() {
    auto ini = get_ini_path();
    WritePrivateProfileStringW(L"Addon", L"SelectedCharacter",
        str_to_wstr(selected_character).c_str(), ini.c_str());

    wchar_t buf[64] = {};
    _snwprintf_s(buf, 64, L"%d", (int)(opacity * 100));
    WritePrivateProfileStringW(L"Addon", L"Opacity", buf, ini.c_str());

    _snwprintf_s(buf, 64, L"%d", window_x);
    WritePrivateProfileStringW(L"Window", L"X", buf, ini.c_str());
    _snwprintf_s(buf, 64, L"%d", window_y);
    WritePrivateProfileStringW(L"Window", L"Y", buf, ini.c_str());
    _snwprintf_s(buf, 64, L"%d", window_w);
    WritePrivateProfileStringW(L"Window", L"W", buf, ini.c_str());
    _snwprintf_s(buf, 64, L"%d", window_h);
    WritePrivateProfileStringW(L"Window", L"H", buf, ini.c_str());
}

} // namespace Config
