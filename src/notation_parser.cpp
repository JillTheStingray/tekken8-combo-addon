#include "notation_parser.h"
#include <unordered_map>
#include <unordered_set>
#include <sstream>
#include <algorithm>
#include <cctype>

// ── Helpers ───────────────────────────────────────────────────────────────
static std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c){ return std::tolower(c); });
    return s;
}

static std::string trim(std::string s) {
    s.erase(0, s.find_first_not_of(" \t\r\n"));
    auto pos = s.find_last_not_of(" \t\r\n");
    if (pos != std::string::npos) s.erase(pos + 1);
    return s;
}

static NotationToken img_token(const std::string& slug, const std::string& alt) {
    NotationToken t;
    t.type = TokenType::Image;
    t.slug = slug;
    t.alt  = alt;
    return t;
}

static NotationToken badge_token(const std::string& value, BadgeColor color) {
    NotationToken t;
    t.type  = TokenType::Badge;
    t.value = value;
    t.color = color;
    return t;
}

static NotationToken text_token(const std::string& value) {
    NotationToken t;
    t.type  = TokenType::Text;
    t.value = value;
    return t;
}

static NotationToken sep_token() {
    NotationToken t;
    t.type = TokenType::Separator;
    return t;
}

// ── Direction map ─────────────────────────────────────────────────────────
static const std::unordered_map<std::string, std::string> DIRECTION_MAP = {
    {"n","n"}, {"f","f"}, {"b","b"}, {"u","u"}, {"d","d"},
    {"df","df"}, {"db","db"}, {"uf","uf"}, {"ub","ub"},
    {"d/f","df"}, {"d/b","db"}, {"u/f","uf"}, {"u/b","ub"},
    {"D/F","df"}, {"D/B","db"}, {"U/F","uf"}, {"U/B","ub"},
    {"F","fh"}, {"B","bh"}, {"U","uh"}, {"D","dh"},
    {"DF","dfh"}, {"DB","dbh"}, {"UF","ufh"}, {"UB","ubh"},
};

// ── Button map ────────────────────────────────────────────────────────────
static const std::unordered_map<std::string, std::string> BUTTON_MAP = {
    {"1","1"}, {"2","2"}, {"3","3"}, {"4","4"},
    {"1+2","12"}, {"1+3","13"}, {"1+4","14"},
    {"2+3","23"}, {"2+4","24"}, {"3+4","34"},
    {"1+2+3","123"}, {"1+2+4","124"}, {"1+3+4","134"}, {"2+3+4","234"},
    {"1+2+3+4","1234"},
};

// ── Special image slugs ───────────────────────────────────────────────────
static const std::unordered_map<std::string, std::string> SPECIAL_IMG_MAP = {
    {"dp","dp"}, {"qcf","dp"}, {"switch","switch"},
};

// ── Badge label sets ──────────────────────────────────────────────────────
static const std::unordered_set<std::string> WALL_LABELS = {
    "w!", "wb!", "wall break", "wall", "wall splat",
    "floor break", "floor", "floor splat",
};
static const std::unordered_set<std::string> HEAT_LABELS = {
    "during heat", "heat smash", "heat burst", "heat engager",
    "in heat", "heat dash",
};
static const std::unordered_set<std::string> RAGE_LABELS = {
    "rage art", "rage drive", "rage",
};
static const std::unordered_set<std::string> COUNTER_LABELS = {
    "ch", "counter hit", "counter",
};
static const std::unordered_set<std::string> MOVE_LABELS = {
    "ewgf", "iwtf", "hellsweep", "hellsweeps",
    "ff+2", "qcb+1", "qcb+4",
    "snake edge", "orbital heel",
    "stone head", "deathfist",
};

// Multi-word labels that need greedy merging (4-word, 3-word, 2-word)
// Each entry: lowercase merged form → display value
static const std::unordered_map<std::string, std::string> MULTI_WORD_4 = {
    {"rage art input","Rage Art"},
    {"rage drive input","Rage Drive"},
    {"during heat smash","During Heat Smash"},
};
static const std::unordered_map<std::string, std::string> MULTI_WORD_3 = {
    {"during heat","During Heat"},
    {"heat smash","Heat Smash"},
    {"heat burst","Heat Burst"},
    {"heat engager","Heat Engager"},
    {"heat dash","Heat Dash"},
    {"wall break","Wall Break"},
    {"wall splat","Wall Splat"},
    {"floor break","Floor Break"},
    {"floor splat","Floor Splat"},
    {"rage art","Rage Art"},
    {"rage drive","Rage Drive"},
    {"counter hit","Counter Hit"},
    {"snake edge","Snake Edge"},
    {"orbital heel","Orbital Heel"},
    {"stone head","Stone Head"},
    {"no wall","No Wall"},
    {"in heat","In Heat"},
    {"hellsweep left","Hellsweep L"},
    {"hellsweep right","Hellsweep R"},
    {"while standing","While Standing"},
    {"while running","While Running"},
    {"low parry","Low Parry"},
    {"demon breath","Demon Breath"},
    {"demon scissors","Demon Scissors"},
    {"electric wind","EWGF"},
    {"wind god","Wind God Fist"},
    {"dark uppercut","Dark Uppercut"},
    {"death fist","Deathfist"},
};
static const std::unordered_map<std::string, std::string> MULTI_WORD_2 = {
    {"ws","WS"},
    {"w!","W!"},
    {"wb!","WB!"},
    {"fc","FC"},
    {"bt","BT"},
    {"ch","CH"},
    {"rage","Rage"},
    {"heat","Heat"},
    {"wall","Wall"},
    {"floor","Floor"},
    {"dash","Dash"},
    {"ewgf","EWGF"},
    {"iwtf","IWTF"},
    {"hellsweep","Hellsweep"},
    {"deathfist","Deathfist"},
    {"orbital","Orbital"},
    {"switch","Switch"},
};

// ── Badge colour categorisation ───────────────────────────────────────────
static BadgeColor categorise_badge(const std::string& raw) {
    std::string lo = to_lower(raw);
    if (WALL_LABELS.count(lo))    return BadgeColor::Wall;
    if (HEAT_LABELS.count(lo))    return BadgeColor::Heat;
    if (RAGE_LABELS.count(lo))    return BadgeColor::Rage;
    if (COUNTER_LABELS.count(lo)) return BadgeColor::Counter;
    if (MOVE_LABELS.count(lo))    return BadgeColor::Move;
    return BadgeColor::Char;
}

// ── Split string on a delimiter ───────────────────────────────────────────
static std::vector<std::string> split(const std::string& s, const std::string& delim) {
    std::vector<std::string> parts;
    size_t pos = 0, found;
    while ((found = s.find(delim, pos)) != std::string::npos) {
        parts.push_back(s.substr(pos, found - pos));
        pos = found + delim.size();
    }
    parts.push_back(s.substr(pos));
    return parts;
}

// ── Parse a single atom (no commas, no ►) into 1+ tokens ─────────────────
static std::vector<NotationToken> parse_atom(const std::string& raw_in) {
    std::string raw = trim(raw_in);
    if (raw.empty()) return {};

    // Just-frame prefix: ":2" → jf + parse("2")
    if (raw[0] == ':') {
        auto rest = parse_atom(raw.substr(1));
        std::vector<NotationToken> result = { img_token("jf", "just frame") };
        result.insert(result.end(), rest.begin(), rest.end());
        return result;
    }

    // Just-frame embedded mid-token: "d/f:2", "b:3"
    auto colon_pos = raw.find(':');
    if (colon_pos != std::string::npos && colon_pos != 0) {
        auto parts_str = split(raw, ":");
        std::vector<NotationToken> result;
        for (size_t i = 0; i < parts_str.size(); ++i) {
            if (i > 0) result.push_back(img_token("jf", ":"));
            auto sub = parse_atom(parts_str[i]);
            result.insert(result.end(), sub.begin(), sub.end());
        }
        return result;
    }

    // *(max) suffix
    {
        std::string lo = to_lower(raw);
        auto star_max = lo.find("*(max)");
        if (star_max == std::string::npos) {
            // Check "* (max)" with space
            star_max = lo.find("* (max)");
        }
        if (star_max != std::string::npos) {
            auto base = parse_atom(raw.substr(0, star_max));
            base.push_back(img_token("holdmax", "*(max)"));
            return base;
        }
    }

    // * hold suffix
    if (!raw.empty() && raw.back() == '*') {
        auto base = parse_atom(raw.substr(0, raw.size() - 1));
        base.push_back(img_token("hold", "*"));
        return base;
    }

    // ~ slide modifier
    if (raw.find('~') != std::string::npos) {
        auto parts_str = split(raw, "~");
        std::vector<NotationToken> result;
        for (size_t i = 0; i < parts_str.size(); ++i) {
            if (i > 0) result.push_back(img_token("tilde", "~"));
            auto sub = parse_atom(parts_str[i]);
            result.insert(result.end(), sub.begin(), sub.end());
        }
        return result;
    }

    // < delay modifier
    if (raw.find('<') != std::string::npos) {
        auto parts_str = split(raw, "<");
        std::vector<NotationToken> result;
        for (size_t i = 0; i < parts_str.size(); ++i) {
            if (i > 0) result.push_back(img_token("delay", "<"));
            auto sub = parse_atom(parts_str[i]);
            result.insert(result.end(), sub.begin(), sub.end());
        }
        return result;
    }

    // (Switch)
    if (to_lower(raw) == "(switch)") return { img_token("switch", "Switch") };

    // Lone brackets
    if (raw == "(") return { img_token("bracket_op", "(") };
    if (raw == ")") return { img_token("bracket_cl", ")") };

    // Balanced (...) wrapper — strip brackets and parse inside
    if (raw.size() >= 2 && raw.front() == '(' && raw.back() == ')') {
        auto inner = parse_atom(raw.substr(1, raw.size() - 2));
        std::vector<NotationToken> result = { img_token("bracket_op", "(") };
        result.insert(result.end(), inner.begin(), inner.end());
        result.push_back(img_token("bracket_cl", ")"));
        return result;
    }

    // Direction map
    {
        auto it = DIRECTION_MAP.find(raw);
        if (it != DIRECTION_MAP.end())
            return { img_token(it->second, raw) };
    }

    // Button map
    {
        auto it = BUTTON_MAP.find(raw);
        if (it != BUTTON_MAP.end())
            return { img_token(it->second, raw) };
    }

    // Special image map
    {
        auto it = SPECIAL_IMG_MAP.find(to_lower(raw));
        if (it != SPECIAL_IMG_MAP.end())
            return { img_token(it->second, raw) };
    }

    // n (neutral)
    if (raw == "n" || raw == "N") return { img_token("n", "N") };

    // Unknown — emit as text (will be styled as badge by overlay if it matches labels)
    return { text_token(raw) };
}

// ── Main parse function ───────────────────────────────────────────────────
namespace NotationParser {

std::vector<NotationToken> parse(const std::string& notation) {
    // ► separator (UTF-8: E2 96 BA)
    static const std::string SEP = "\xe2\x96\xba";

    std::vector<NotationToken> result;

    auto parts = split(notation, SEP);
    for (size_t pi = 0; pi < parts.size(); ++pi) {
        if (pi > 0) result.push_back(sep_token());

        // Split part on comma
        auto raw_tokens_raw = split(parts[pi], ",");
        std::vector<std::string> raw_tokens;
        for (auto& t : raw_tokens_raw) {
            std::string trimmed = trim(t);
            if (!trimmed.empty()) raw_tokens.push_back(trimmed);
        }

        // Context for Heat Dash (fe) detection
        bool last_was_hold_f  = false;
        bool has_dash_in_part = false;
        for (auto& t : raw_tokens)
            if (to_lower(t) == "dash") { has_dash_in_part = true; break; }

        size_t i = 0;
        while (i < raw_tokens.size()) {
            // ── Greedy multi-word label merge (4→3→2 words) ──────────────
            // 4-word
            if (i + 3 < raw_tokens.size()) {
                std::string key4 = to_lower(raw_tokens[i]) + " " + to_lower(raw_tokens[i+1])
                                 + " " + to_lower(raw_tokens[i+2]) + " " + to_lower(raw_tokens[i+3]);
                auto it = MULTI_WORD_4.find(key4);
                if (it != MULTI_WORD_4.end()) {
                    result.push_back(badge_token(it->second, categorise_badge(it->second)));
                    last_was_hold_f = false;
                    i += 4; continue;
                }
            }
            // 3-word
            if (i + 2 < raw_tokens.size()) {
                std::string key3 = to_lower(raw_tokens[i]) + " " + to_lower(raw_tokens[i+1])
                                 + " " + to_lower(raw_tokens[i+2]);
                auto it = MULTI_WORD_3.find(key3);
                if (it != MULTI_WORD_3.end()) {
                    result.push_back(badge_token(it->second, categorise_badge(it->second)));
                    last_was_hold_f = false;
                    i += 3; continue;
                }
            }
            // 2-word
            if (i + 1 < raw_tokens.size()) {
                std::string key2 = to_lower(raw_tokens[i]) + " " + to_lower(raw_tokens[i+1]);
                auto it = MULTI_WORD_3.find(key2); // check 3-word map first (has 2-word entries)
                if (it == MULTI_WORD_3.end()) it = MULTI_WORD_2.find(key2);
                // only merge if it's in the map AND neither word is a standalone button/dir
                if (it != MULTI_WORD_2.end() || it != MULTI_WORD_3.end()) {
                    // re-lookup properly
                    auto it3 = MULTI_WORD_3.find(key2);
                    auto it2 = MULTI_WORD_2.find(key2);
                    if (it3 != MULTI_WORD_3.end()) {
                        result.push_back(badge_token(it3->second, categorise_badge(it3->second)));
                        last_was_hold_f = false;
                        i += 2; continue;
                    }
                    if (it2 != MULTI_WORD_2.end()) {
                        result.push_back(badge_token(it2->second, categorise_badge(it2->second)));
                        last_was_hold_f = false;
                        i += 2; continue;
                    }
                }
            }

            const std::string& t0 = raw_tokens[i];

            // ── Heat Dash F detection ─────────────────────────────────────
            if (t0 == "F") {
                bool is_last   = (i == raw_tokens.size() - 1);
                bool after_f   = last_was_hold_f;
                bool heat_dash = after_f || (has_dash_in_part && is_last);
                if (heat_dash) {
                    result.push_back(img_token("fe", "F (Heat Dash)"));
                    last_was_hold_f = false;
                    i++; continue;
                }
            }

            // ── Single token → atom ───────────────────────────────────────
            auto atoms = parse_atom(t0);

            // Check if we just emitted fh (hold forward) for next iteration
            last_was_hold_f = (atoms.size() == 1
                && atoms[0].type == TokenType::Image
                && atoms[0].slug == "fh");

            // Convert unresolved text tokens to badges if they match label sets
            for (auto& atom : atoms) {
                if (atom.type == TokenType::Text) {
                    std::string lo = to_lower(atom.value);
                    // Check all label sets
                    if (WALL_LABELS.count(lo) || HEAT_LABELS.count(lo) ||
                        RAGE_LABELS.count(lo) || COUNTER_LABELS.count(lo) ||
                        MOVE_LABELS.count(lo)) {
                        atom.type  = TokenType::Badge;
                        atom.color = categorise_badge(atom.value);
                    }
                    // Check single-word multi entries
                    auto it2 = MULTI_WORD_2.find(lo);
                    if (it2 != MULTI_WORD_2.end()) {
                        atom.type  = TokenType::Badge;
                        atom.value = it2->second;
                        atom.color = categorise_badge(it2->second);
                    }
                }
            }

            result.insert(result.end(), atoms.begin(), atoms.end());
            i++;
        }
    }

    return result;
}

} // namespace NotationParser
