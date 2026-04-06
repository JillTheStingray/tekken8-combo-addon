// Standalone test binary for the notation parser
// Build target: notation-test
// Usage: notation-test.exe
#include "notation_parser.h"
#include <iostream>
#include <vector>

static const char* token_type_name(TokenType t) {
    switch (t) {
        case TokenType::Image:     return "Image";
        case TokenType::Badge:     return "Badge";
        case TokenType::Text:      return "Text";
        case TokenType::Separator: return "Sep";
        default:                   return "?";
    }
}
static const char* badge_color_name(BadgeColor c) {
    switch (c) {
        case BadgeColor::Wall:    return "wall";
        case BadgeColor::Heat:    return "heat";
        case BadgeColor::Move:    return "move";
        case BadgeColor::Counter: return "counter";
        case BadgeColor::Char:    return "char";
        case BadgeColor::Rage:    return "rage";
        default:                  return "?";
    }
}

static void test(const std::string& label, const std::string& notation) {
    std::cout << "\n=== " << label << " ===\n";
    std::cout << "    " << notation << "\n";
    auto tokens = NotationParser::parse(notation);
    for (auto& t : tokens) {
        switch (t.type) {
        case TokenType::Image:
            std::cout << "  [Image] slug=" << t.slug << " alt=" << t.alt << "\n";
            break;
        case TokenType::Badge:
            std::cout << "  [Badge] value=" << t.value
                      << " color=" << badge_color_name(t.color) << "\n";
            break;
        case TokenType::Text:
            std::cout << "  [Text]  " << t.value << "\n";
            break;
        case TokenType::Separator:
            std::cout << "  [Sep]\n";
            break;
        }
    }
}

int main() {
    // Basic directions and buttons
    test("Jin launch", "d/f,2 \xe2\x96\xba 1 \xe2\x96\xba 2 \xe2\x96\xba 1+2");

    // Just-frame mid-token
    test("EWGF just frame", "d/f:2");

    // Heat dash (fe)
    test("Kazuya Heat Dash", "Dash, 1+2, F");
    test("Double F Heat Dash", "f, F, 2, F, F");

    // Multi-word labels
    test("During Heat combo", "d/f,2, During, Heat, 1, 2");

    // Hold
    test("Hold forward", "b, 3, F");

    // Slide and delay
    test("Slide", "1~2");
    test("Delay", "1<2");

    // Wall break
    test("Wall break", "W!, d/f,2");

    // Brackets
    test("Brackets", "(Switch), 1, 2");

    std::cout << "\nAll tests complete.\n";
    return 0;
}
