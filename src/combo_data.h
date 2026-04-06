#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <atomic>

// ── Combo data model (mirrors the Electron app's Combo interface) ─────────
struct Combo {
    std::string id;
    std::string notation;
    int         damage     = 0;
    int         hits       = 0;
    std::string version;
    std::string creator;
    std::string notes;
    std::vector<std::string> tags;
    std::string character;
};

struct CharacterCache {
    std::vector<Combo> data;
    int64_t            fetchedAt    = 0;
    int                schemaVersion = 1;
};

// ── Character slug map (40 characters) ───────────────────────────────────
extern const std::unordered_map<std::string, std::string> CHARACTER_SLUGS; // name → slug
extern const std::vector<std::string>                      CHARACTER_NAMES;

namespace ComboData {

// Global combo cache keyed by character slug
extern std::unordered_map<std::string, CharacterCache> g_cache;
// True while a background WinHTTP scrape is running
extern std::atomic<bool> g_scraping;
// Progress message shown during scrape
extern std::string g_scrape_status;

// Load combo-cache.json written by the Electron app.
// Falls back to WinHTTP scrape on a background thread if the file doesn't exist.
void load_cache();

// Get combos for a specific character slug (empty vector if not loaded yet)
const std::vector<Combo>& get_combos(const std::string& slug);

// Write current g_cache to combo-cache.json (called after WinHTTP scrape)
void save_cache();

} // namespace ComboData
