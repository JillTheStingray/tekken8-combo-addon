#pragma once
#include <string>
#include <vector>

enum class TokenType  { Image, Badge, Text, Separator };
enum class BadgeColor { Wall, Heat, Move, Counter, Char, Rage };

struct NotationToken {
    TokenType   type  = TokenType::Text;
    // Image fields
    std::string slug; // key into TextureManager (e.g. "df", "jf", "fe")
    std::string alt;
    // Badge / Text fields
    std::string value;
    BadgeColor  color = BadgeColor::Char;
};

namespace NotationParser {

// Parse a full notation string (may contain ► separators) into a flat token list.
// Results are NOT cached here — caller should cache by combo ID.
std::vector<NotationToken> parse(const std::string& notation);

} // namespace NotationParser
