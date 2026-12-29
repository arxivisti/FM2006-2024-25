// =============================================================================
// cloth.h - lettering for banners: the pixel font with the accents left on.
//
// A banner is nine pixels high and a capital letter seven, so for an accent the
// letter gives up one of its two equal rows. A text is kept as the bytes of
// font.h, and an accent as a small number behind the letter it belongs to.
// CC0-1.0.
// =============================================================================
#pragma once

#include <array>

#include "font.h"

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace px {

enum Accent : char { AC_NONE, AC_ACUTE, AC_GRAVE, AC_HAT, AC_CARON, AC_DOTS, AC_TILDE, AC_RING, AC_DOT, AC_BAR, AC_ACUTE2, AC_TAIL, AC_HOOK, AC_STROKE, AC_COUNT };

inline bool is_accent(char c) { return c > 0 && c < AC_COUNT; }

// Letters with a stroke through them are drawings of their own.
inline const char* const* stroked(char base) {
    static constexpr const char* l[7] = { ".#...", ".#.#.", ".##..", "##...", ".#...", ".#...", ".####" };
    static constexpr const char* o[7] = { ".####", "#..##", "#.#.#", "#.#.#", "#.#.#", "##..#", "####." };
    static constexpr const char* d[7] = { ".###.", ".#..#", ".#..#", "###.#", ".#..#", ".#..#", ".###." };
    return base == 'L' ? l : (base == 'O' ? o : (base == 'D' ? d : nullptr));
}

// Any text of the game in the letters of a banner. What the font has no drawing for is left out; `odd` says how much that was.
inline Line cloth_text(const uint16_t* s, int* odd = nullptr) {
    Line out;
    for (; *s && out.size() + 2 < Line::kMost; ++s) {
        uint32_t c = *s;
        const char* two = c == 0xC6 || c == 0xE6 ? "AE" : (c == 0x152 || c == 0x153 ? "OE" : (c == 0xDF ? "SS" : (c == 0xDE || c == 0xFE ? "TH" : nullptr)));
        if (two) { out += two; continue; }
        if (c == 0x142 || c == 0x141) { out += 'L'; out += AC_STROKE; continue; }
        if (c == 0xD8 || c == 0xF8) { out += 'O'; out += AC_STROKE; continue; }
        if (c == 0x110 || c == 0x111 || c == 0xD0 || c == 0xF0) { out += 'D'; out += AC_STROKE; continue; }
        if (c == 0xB4 || c == 0x60 || c == 0x2BB) c = '\'';
        if (c == 0x131) c = 'I'; // Turkish, without its dot
        if (c == 0xBA || c == 0xB0) c = 'O'; else if (c == 0xAA) c = 'A';
        if (c == 0x395) c = 'E'; else if (c == 0x3A7) c = 'X'; else if (c == 0x3A4) c = 'T'; // Greek letters that somebody has typed by mistake
        Accent mark = AC_NONE;
        if ((c >= 0xC0 && c <= 0x24F) || (c >= 0x1E00 && c <= 0x1EFF)) { // Windows takes the letter apart
            const wchar_t one = static_cast<wchar_t>(c);
            wchar_t       part[8] = {};
            const int     n = FoldStringW(MAP_COMPOSITE, &one, 1, part, 8);
            for (int k = 1; k < n && mark == AC_NONE; ++k)
                switch (part[k]) {
                    case 0x301: mark = AC_ACUTE; break;  case 0x300: mark = AC_GRAVE; break;  case 0x302: mark = AC_HAT; break;
                    case 0x30C: case 0x306: mark = AC_CARON; break;  case 0x308: mark = AC_DOTS; break;  case 0x303: mark = AC_TILDE; break;
                    case 0x30A: mark = AC_RING; break;   case 0x307: mark = AC_DOT; break;    case 0x304: mark = AC_BAR; break;
                    case 0x30B: mark = AC_ACUTE2; break; case 0x327: case 0x326: mark = AC_TAIL; break; case 0x328: mark = AC_HOOK; break;
                    default: break;
                }
            if (n > 1) c = part[0];
        }
        const char l = pixel_letter(c);
        if (l == '?' && c != '?') { if (odd) ++*odd; continue; }
        if (l == ' ' && (out.empty() || out.back() == ' ')) continue;
        out += l;
        if (mark != AC_NONE && l >= 'A' && l <= 'Z') out += static_cast<char>(mark);
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

inline int cloth_step(const char* s) { return s[1] == AC_STROKE && stroked(*s) ? 6 : (*s ? glyph_width(*s) + 1 : 0); } // how far the letter at s takes us
inline int cloth_width(const char* s) {
    int w = 0;
    for (; *s; ++s) if (!is_accent(*s)) w += cloth_step(s);
    return w > 0 ? w - 1 : 0;
}

// The most of a text that fits: whole words if there are several, otherwise as many letters as there is room for.
inline Line cloth_fit(const Line& text, int room) {
    Line t = text;
    while (cloth_width(t.c_str()) > room) {
        const char* gap = std::strrchr(t.c_str(), ' ');
        if (gap && gap - t.c_str() >= 4) { while (t.c_str() + t.size() > gap) t.pop_back(); }
        else t.pop_back(); // an accent goes before its letter: none is ever left without one
        while (!t.empty() && (t.back() == ' ' || t.back() == '-' || t.back() == '&' || t.back() == '(')) t.pop_back();
    }
    return t;
}

template <size_t N> inline std::array<char, N> kept(const Line& t) { // for good, without what does not fit into the box
    std::array<char, N> a{};
    std::copy_n(t.c_str(), std::min(t.size(), N - 1), a.begin());
    return a;
}

// Letters seven rows high with their feet on row y + 6; accents reach one row higher, tails one row lower.
template <class Put> void draw_cloth(const char* s, int x, int y, Put put) {
    for (; *s; ++s) {
        if (is_accent(*s)) continue;
        const char   mark = is_accent(s[1]) ? s[1] : '\0';
        const Glyph* g = find_glyph(*s);
        const char* const* rows = mark == AC_STROKE && stroked(*s) ? stroked(*s) : (g ? g->rows : nullptr);
        const bool   above = mark && mark < AC_TAIL;
        if (rows) {
            int gone = -1; // the row an accent takes away: one of two equal ones, near the middle if possible
            if (above) { gone = 5; for (int r : { 4, 2, 3, 1 }) if (std::strcmp(rows[r], rows[r + 1]) == 0) { gone = r; break; } }
            for (int r = 0, at = y + (above ? 1 : 0); r < 7; ++r) {
                if (r == gone) continue;
                for (int c = 0; rows[r][c]; ++c) if (rows[r][c] == '#') put(x + c, at);
                ++at;
            }
            const int w = static_cast<int>(std::strlen(rows[0])), c = x + w / 2, t = y - 1;
            switch (mark) {
                case AC_ACUTE:  put(c + 1, t); put(c, t + 1); break;
                case AC_GRAVE:  put(c - 1, t); put(c, t + 1); break;
                case AC_HAT:    put(c, t); put(c - 1, t + 1); put(c + 1, t + 1); break;
                case AC_CARON:  put(c - 1, t); put(c + 1, t); put(c, t + 1); break;
                case AC_DOTS:   put(c - 1, t); put(c + 1, t); break;
                case AC_TILDE:  put(c - 1, t); put(c + 1, t); put(c - 2, t + 1); put(c, t + 1); break;
                case AC_RING:   put(c, t); put(c - 1, t); put(c + 1, t); break;
                case AC_DOT:    put(c, t); break;
                case AC_BAR:    put(c - 1, t); put(c, t); put(c + 1, t); break;
                case AC_ACUTE2: put(c, t); put(c + 2, t); put(c - 1, t + 1); put(c + 1, t + 1); break;
                case AC_TAIL:   put(c, y + 7); break;
                case AC_HOOK:   put(x + w - 1, y + 7); break;
                default: break;
            }
        }
        x += cloth_step(s);
    }
}

} // namespace px
