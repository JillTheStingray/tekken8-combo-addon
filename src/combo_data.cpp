#include "combo_data.h"
#include <json.hpp>
#include <windows.h>
#include <shlobj.h>
#include <winhttp.h>
#include <fstream>
#include <sstream>
#include <thread>
#include <filesystem>
#include <regex>
#include <algorithm>

// ── Character slug map ────────────────────────────────────────────────────
const std::unordered_map<std::string, std::string> CHARACTER_SLUGS = {
    {"Alisa",        "alisa"},
    {"Anna",         "anna"},
    {"Armor King",   "armor-king"},
    {"Asuka",        "asuka"},
    {"Azucena",      "azucena"},
    {"Bryan",        "bryan"},
    {"Claudio",      "claudio"},
    {"Clive",        "clive"},
    {"Devil Jin",    "devil-jin"},
    {"Dragunov",     "dragunov"},
    {"Eddy",         "eddy"},
    {"Fahkumram",    "fahkumram"},
    {"Feng",         "feng"},
    {"Heihachi",     "heihachi"},
    {"Hwoarang",     "hwoarang"},
    {"Jack-8",       "jack8"},
    {"Jin",          "jin"},
    {"Jun",          "jun"},
    {"Kazuya",       "kazuya"},
    {"King",         "king"},
    {"Kuma",         "kuma"},
    {"Lars",         "lars"},
    {"Law",          "law"},
    {"Lee",          "lee"},
    {"Leo",          "leo"},
    {"Leroy",        "leroy"},
    {"Lidia",        "lidia"},
    {"Lili",         "lili"},
    {"Miary-Zo",     "miary-zo"},
    {"Nina",         "nina"},
    {"Panda",        "panda"},
    {"Paul",         "paul"},
    {"Raven",        "raven"},
    {"Reina",        "reina"},
    {"Shaheen",      "shaheen"},
    {"Steve",        "steve"},
    {"Victor",       "victor"},
    {"Xiaoyu",       "xiaoyu"},
    {"Yoshimitsu",   "yoshimitsu"},
    {"Zafina",       "zafina"},
};

const std::vector<std::string> CHARACTER_NAMES = [] {
    std::vector<std::string> v;
    v.reserve(CHARACTER_SLUGS.size());
    for (auto& [name, _] : CHARACTER_SLUGS) v.push_back(name);
    std::sort(v.begin(), v.end());
    return v;
}();

// ── Globals ───────────────────────────────────────────────────────────────
namespace ComboData {

std::unordered_map<std::string, CharacterCache> g_cache;
std::atomic<bool> g_scraping{ false };
std::string       g_scrape_status;

static const std::vector<Combo> s_empty;

// ── Helpers ───────────────────────────────────────────────────────────────
static std::filesystem::path get_cache_path() {
    PWSTR raw = nullptr;
    SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &raw);
    std::filesystem::path p{ raw };
    CoTaskMemFree(raw);
    return p / "Tekken 8 Combo Overlay" / "combo-cache.json";
}

static std::string wstr_to_str(const std::wstring& ws) {
    if (ws.empty()) return {};
    int sz = WideCharToMultiByte(CP_UTF8, 0, ws.data(), (int)ws.size(), nullptr, 0, nullptr, nullptr);
    std::string s(sz, 0);
    WideCharToMultiByte(CP_UTF8, 0, ws.data(), (int)ws.size(), s.data(), sz, nullptr, nullptr);
    return s;
}

static std::wstring str_to_wstr(const std::string& s) {
    if (s.empty()) return {};
    int sz = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring ws(sz, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), ws.data(), sz);
    return ws;
}

// ── JSON deserialisation ──────────────────────────────────────────────────
static void parse_json_cache(const nlohmann::json& j) {
    if (!j.contains("combos")) return;
    for (auto& [slug, entry] : j["combos"].items()) {
        CharacterCache cc;
        cc.fetchedAt    = entry.value("fetchedAt", 0LL);
        cc.schemaVersion = entry.value("schemaVersion", 1);
        if (!entry.contains("data")) continue;
        for (auto& c : entry["data"]) {
            Combo combo;
            combo.id        = c.value("id", "");
            combo.notation  = c.value("notation", "");
            combo.damage    = c.value("damage", 0);
            combo.hits      = c.value("hits", 0);
            combo.version   = c.value("version", "");
            combo.creator   = c.value("creator", "");
            combo.notes     = c.value("notes", "");
            combo.character = c.value("character", slug);
            if (c.contains("tags"))
                for (auto& t : c["tags"]) combo.tags.push_back(t.get<std::string>());
            cc.data.push_back(std::move(combo));
        }
        g_cache[slug] = std::move(cc);
    }
}

// ── Load cache from disk ──────────────────────────────────────────────────
void load_cache() {
    auto path = get_cache_path();
    if (std::filesystem::exists(path)) {
        try {
            std::ifstream f(path);
            auto j = nlohmann::json::parse(f);
            parse_json_cache(j);
            return;
        } catch (...) {
            // Fall through to WinHTTP scrape if parse fails
        }
    }

    // No cache — scrape in background
    g_scraping.store(true);
    std::thread([] {
        // Simple HTML scrape using WinHTTP for each character
        HINTERNET hSession = WinHttpOpen(
            L"Tekken8ComboAddon/1.0",
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);

        if (!hSession) { g_scraping.store(false); return; }

        HINTERNET hConnect = WinHttpConnect(hSession,
            L"tekken8combo.kagewebsite.com",
            INTERNET_DEFAULT_HTTPS_PORT, 0);

        if (!hConnect) { WinHttpCloseHandle(hSession); g_scraping.store(false); return; }

        for (auto& [name, slug] : CHARACTER_SLUGS) {
            g_scrape_status = "Fetching " + name + "...";

            std::wstring path_w = L"/combos-" + str_to_wstr(slug) + L"/";
            HINTERNET hReq = WinHttpOpenRequest(hConnect, L"GET", path_w.c_str(),
                nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                WINHTTP_FLAG_SECURE);
            if (!hReq) continue;

            // Ignore SSL errors for simplicity (same as curl -k)
            DWORD opts = SECURITY_FLAG_IGNORE_UNKNOWN_CA |
                         SECURITY_FLAG_IGNORE_CERT_WRONG_USAGE |
                         SECURITY_FLAG_IGNORE_CERT_CN_INVALID |
                         SECURITY_FLAG_IGNORE_CERT_DATE_INVALID;
            WinHttpSetOption(hReq, WINHTTP_OPTION_SECURITY_FLAGS, &opts, sizeof(opts));

            if (!WinHttpSendRequest(hReq, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                    WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
                !WinHttpReceiveResponse(hReq, nullptr)) {
                WinHttpCloseHandle(hReq);
                continue;
            }

            std::string body;
            DWORD avail = 0;
            do {
                WinHttpQueryDataAvailable(hReq, &avail);
                if (avail == 0) break;
                std::vector<char> buf(avail + 1, 0);
                DWORD read = 0;
                WinHttpReadData(hReq, buf.data(), avail, &read);
                body.append(buf.data(), read);
            } while (avail > 0);
            WinHttpCloseHandle(hReq);

            // Extract combo notation text from .comboTxt spans
            CharacterCache cc;
            cc.fetchedAt = (int64_t)std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::system_clock::now().time_since_epoch()).count();

            std::regex notation_re(
                R"(class="comboTxt[^"]*"[^>]*>([\s\S]*?)</p>)",
                std::regex::icase);
            std::regex tag_re(R"(<[^>]+>)");
            std::regex damage_re(R"((\d+)\s*damage)", std::regex::icase);
            std::regex hits_re(R"((\d+)\s*hits?)", std::regex::icase);

            int combo_idx = 0;
            auto begin = std::sregex_iterator(body.begin(), body.end(), notation_re);
            auto end   = std::sregex_iterator();
            for (auto it = begin; it != end; ++it, ++combo_idx) {
                Combo c;
                c.id        = slug + "_" + std::to_string(combo_idx);
                c.character = name;
                // Strip inner HTML tags from notation
                std::string raw = (*it)[1].str();
                c.notation = std::regex_replace(raw, tag_re, "");
                // Trim whitespace
                auto trim = [](std::string s) {
                    s.erase(0, s.find_first_not_of(" \t\r\n"));
                    s.erase(s.find_last_not_of(" \t\r\n") + 1);
                    return s;
                };
                c.notation = trim(c.notation);
                if (c.notation.empty()) continue;
                cc.data.push_back(std::move(c));
            }

            if (!cc.data.empty())
                g_cache[slug] = std::move(cc);
        }

        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);

        // Persist to disk so it can be shared with the Electron app
        save_cache();
        g_scraping.store(false);
        g_scrape_status = "Done";
    }).detach();
}

const std::vector<Combo>& get_combos(const std::string& slug) {
    auto it = g_cache.find(slug);
    return (it != g_cache.end()) ? it->second.data : s_empty;
}

void save_cache() {
    auto path = get_cache_path();
    std::filesystem::create_directories(path.parent_path());
    nlohmann::json j;
    j["combos"] = nlohmann::json::object();
    for (auto& [slug, cc] : g_cache) {
        nlohmann::json entry;
        entry["fetchedAt"]    = cc.fetchedAt;
        entry["schemaVersion"] = cc.schemaVersion;
        entry["data"]         = nlohmann::json::array();
        for (auto& c : cc.data) {
            nlohmann::json combo;
            combo["id"]        = c.id;
            combo["notation"]  = c.notation;
            combo["damage"]    = c.damage;
            combo["hits"]      = c.hits;
            combo["version"]   = c.version;
            combo["creator"]   = c.creator;
            combo["notes"]     = c.notes;
            combo["character"] = c.character;
            combo["tags"]      = c.tags;
            entry["data"].push_back(std::move(combo));
        }
        j["combos"][slug] = std::move(entry);
    }
    std::ofstream f(path);
    f << j.dump(2);
}

} // namespace ComboData
