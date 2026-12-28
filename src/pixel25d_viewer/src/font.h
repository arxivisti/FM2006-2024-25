// =============================================================================
// font.h - a 5x7 pixel font, a 3x5 set of digits for shirts, and the big
// letters of the goal banner. Drawn for this project, CC0-1.0.
// =============================================================================
#pragma once

#include "common.h"

namespace px {

struct Glyph { char ch; const char* rows[7]; };

// clang-format off
inline constexpr Glyph kFont[] = {
 {'A',{".###.","#...#","#...#","#####","#...#","#...#","#...#"}}, {'B',{"####.","#...#","#...#","####.","#...#","#...#","####."}},
 {'C',{".###.","#...#","#....","#....","#....","#...#",".###."}}, {'D',{"####.","#...#","#...#","#...#","#...#","#...#","####."}},
 {'E',{"#####","#....","#....","####.","#....","#....","#####"}}, {'F',{"#####","#....","#....","####.","#....","#....","#...."}},
 {'G',{".###.","#...#","#....","#.###","#...#","#...#",".###."}}, {'H',{"#...#","#...#","#...#","#####","#...#","#...#","#...#"}},
 {'I',{"###","" ".#.",".#.",".#.",".#.",".#.","###"}},          {'J',{"..###","...#.","...#.","...#.","...#.","#..#.",".##.."}},
 {'K',{"#...#","#..#.","#.#..","##...","#.#..","#..#.","#...#"}}, {'L',{"#....","#....","#....","#....","#....","#....","#####"}},
 {'M',{"#...#","##.##","#.#.#","#.#.#","#...#","#...#","#...#"}}, {'N',{"#...#","##..#","##..#","#.#.#","#..##","#..##","#...#"}},
 {'O',{".###.","#...#","#...#","#...#","#...#","#...#",".###."}}, {'P',{"####.","#...#","#...#","####.","#....","#....","#...."}},
 {'Q',{".###.","#...#","#...#","#...#","#.#.#","#..#.",".##.#"}}, {'R',{"####.","#...#","#...#","####.","#.#..","#..#.","#...#"}},
 {'S',{".####","#....","#....",".###.","....#","....#","####."}}, {'T',{"#####","..#..","..#..","..#..","..#..","..#..","..#.."}},
 {'U',{"#...#","#...#","#...#","#...#","#...#","#...#",".###."}}, {'V',{"#...#","#...#","#...#","#...#","#...#",".#.#.","..#.."}},
 {'W',{"#...#","#...#","#...#","#.#.#","#.#.#","##.##","#...#"}}, {'X',{"#...#","#...#",".#.#.","..#..",".#.#.","#...#","#...#"}},
 {'Y',{"#...#","#...#",".#.#.","..#..","..#..","..#..","..#.."}}, {'Z',{"#####","....#","...#.","..#..",".#...","#....","#####"}},
 {'0',{".###.","#...#","#..##","#.#.#","##..#","#...#",".###."}}, {'1',{".#.","##.",".#.",".#.",".#.",".#.","###"}},
 {'2',{".###.","#...#","....#","..##.",".#...","#....","#####"}}, {'3',{"####.","....#","....#",".###.","....#","....#","####."}},
 {'4',{"...#.","..##.",".#.#.","#..#.","#####","...#.","...#."}}, {'5',{"#####","#....","####.","....#","....#","#...#",".###."}},
 {'6',{".###.","#....","#....","####.","#...#","#...#",".###."}}, {'7',{"#####","....#","...#.","...#.","..#..","..#..","..#.."}},
 {'8',{".###.","#...#","#...#",".###.","#...#","#...#",".###."}}, {'9',{".###.","#...#","#...#",".####","....#","....#",".###."}},
 {'.',{".",".",".",".",".",".","#"}},      {',',{"..","..","..","..","..",".#","#."}},
 {':',{".",".","#",".","#",".","."}},      {'-',{"...","...","...","###","...","...","..."}},
 {'!',{"#","#","#","#","#",".","#"}},      {'?',{".###.","#...#","....#","..##.","..#..",".....","..#.."}},
 {'\'',{"#","#",".",".",".",".","."}},     {'/',{"....#","...#.","...#.","..#..",".#...",".#...","#...."}},
 {'+',{".....","..#..","..#..","#####","..#..","..#..","....."}}, {'&',{".##..","#..#.","#..#.",".##..","#..##","#..#.",".##.#"}},
 {'(',{".#","#.","#.","#.","#.","#.",".#"}}, {')',{"#.",".#",".#",".#",".#",".#","#."}},
 {'%',{"##..#","##.#.","...#.","..#..",".#...",".#.##","#..##"}}, {'_',{".....",".....",".....",".....",".....",".....","#####"}},
 {'*',{".....","#.#.#",".###.","#####",".###.","#.#.#","....."}}, {'=',{".....",".....","#####",".....","#####",".....","....."}},
 // Cyrillic and Ukrainian, stored under their Windows-1251 codes. Letters that look
 // like Latin ones are drawn with those.
 {'\xC1',{"#####","#....","#....","####.","#...#","#...#","####."}}, {'\xC3',{"#####","#....","#....","#....","#....","#....","#...."}},
 {'\xC4',{"..##.",".#.#.",".#.#.",".#.#.","#..#.","#####","#...#"}}, {'\xC6',{"#.#.#","#.#.#",".###.","..#..",".###.","#.#.#","#.#.#"}},
 {'\xC7',{".###.","#...#","....#","..##.","....#","#...#",".###."}}, {'\xC8',{"#...#","#...#","#..##","#.#.#","##..#","#...#","#...#"}},
 {'\xC9',{".#.#.","..#..","#...#","#..##","#.#.#","##..#","#...#"}}, {'\xCB',{"..###",".#..#",".#..#",".#..#",".#..#",".#..#","#...#"}},
 {'\xCF',{"#####","#...#","#...#","#...#","#...#","#...#","#...#"}}, {'\xD3',{"#...#","#...#","#...#",".####","....#","#...#",".###."}},
 {'\xD4',{"..#..",".###.","#.#.#","#.#.#","#.#.#",".###.","..#.."}}, {'\xD6',{"#..#.","#..#.","#..#.","#..#.","#..#.","#####","....#"}},
 {'\xD7',{"#...#","#...#","#...#",".####","....#","....#","....#"}}, {'\xD8',{"#.#.#","#.#.#","#.#.#","#.#.#","#.#.#","#.#.#","#####"}},
 {'\xD9',{"#.#.#.","#.#.#.","#.#.#.","#.#.#.","#.#.#.","######",".....#"}}, {'\xDA',{"##...",".#...",".#...",".###.",".#..#",".#..#",".###."}},
 {'\xDB',{"#...#","#...#","#...#","##..#","#.#.#","#.#.#","##..#"}}, {'\xDC',{"#....","#....","#....","####.","#...#","#...#","####."}},
 {'\xDD',{".###.","#...#","....#","..###","....#","#...#",".###."}}, {'\xDE',{"#..#.","#.#.#","#.#.#","###.#","#.#.#","#.#.#","#..#."}},
 {'\xDF',{".####","#...#","#...#",".####","..#.#",".#..#","#...#"}}, {'\xA8',{".#.#.","#####","#....","####.","#....","#....","#####"}},
 {'\xAA',{".###.","#...#","#....","###..","#....","#...#",".###."}}, {'\xAF',{"#.#","...","###",".#.",".#.",".#.","###"}},
 {'\xA5',{"....#","#####","#....","#....","#....","#....","#...."}},
};

inline constexpr const char* kDigit3x5[10][5] = {
 {"###","#.#","#.#","#.#","###"},{".#.","##.",".#.",".#.","###"},{"###","..#","###","#..","###"},{"###","..#","###","..#","###"},
 {"#.#","#.#","###","..#","..#"},{"###","#..","###","..#","###"},{"###","#..","###","#.#","###"},{"###","..#",".#.",".#.",".#."},
 {"###","#.#","###","#.#","###"},{"###","#.#","###","..#","###"},
};
// clang-format on

inline const Glyph* find_glyph(char c) {
    if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    for (const Glyph& g : kFont) if (g.ch == c) return &g;
    return nullptr;
}
inline int glyph_width(char c) {
    if (c == ' ') return 3;
    const Glyph* g = find_glyph(c);
    return g ? static_cast<int>(std::strlen(g->rows[0])) : 3;
}
inline int text_width(const char* s) {
    int w = 0;
    for (; *s; ++s) w += glyph_width(*s) + 1;
    return w > 0 ? w - 1 : 0;
}

// One UTF-16 character to the letter we can draw, or 0. Accents fall off, small
// letters become capitals, look-alikes share a drawing.
inline char pixel_letter(uint32_t c) {
    static const char latin1[65] = "AAAAAAACEEEEIIIIDNOOOOO?OUUUUYTSAAAAAAACEEEEIIIIDNOOOOO?OUUUUYTY"; // U+00C0..U+00FF
    static const char latina[129] =                                                                    // U+0100..U+017F
        "AAAAAACCCCCCCCDDDDEEEEEEEEEEGGGGGGGGHHHHIIIIIIIIIIIIJJKKKLLLLLLLLLLNNNNNNNNNOOOOOOOO"
        "RRRRRRSSSSSSSSTTTTTTUUUUUUUUUUUUWWYYYZZZZZZS";
    if (c >= 'a' && c <= 'z') return static_cast<char>(c - 32);
    if (c == 0x5C) return '/'; // a path in a message of the mod
    if (c >= 32 && c < 127) return static_cast<char>(c);
    if (c >= 0x00C0 && c <= 0x00FF) return latin1[c - 0x00C0];
    if (c >= 0x0100 && c <= 0x017F) return latina[c - 0x0100];
    if (c >= 0x0218 && c <= 0x021B) return c < 0x021A ? 'S' : 'T';
    if (c >= 0x0430 && c <= 0x044F) c -= 0x20;
    if (c >= 0x0410 && c <= 0x042F) {
        static const char same[33] = "A?B??E????K?MHO?PCT??X??????????";
        const char        l = same[c - 0x0410];
        return l != '?' ? l : static_cast<char>(0xC0 + (c - 0x0410));
    }
    switch (c) {
        case 0x0401: case 0x0451: return '\xA8';
        case 0x0404: case 0x0454: return '\xAA';
        case 0x0406: case 0x0456: return 'I';
        case 0x0407: case 0x0457: return '\xAF';
        case 0x0490: case 0x0491: return '\xA5';
        case 0x2010: case 0x2011: case 0x2012: case 0x2013: case 0x2014: return '-';
        case 0x2018: case 0x2019: case 0x02BC: return '\'';
        case 0x00A0: return ' ';
        default: return '?';
    }
}
// A line of lettering, kept in place: drawing sixty times a second must never ask for memory.
class Line {
public:
    static constexpr size_t kMost = 119;
    Line() = default;
    Line(const char* s) { *this += s; }
    Line(const std::string& s) { *this += s.c_str(); }
    Line(size_t n, char c) { while (n--) *this += c; }
    const char* c_str() const { return c_; }
    size_t size() const { return n_; }
    bool   empty() const { return n_ == 0; }
    char   back() const { return c_[n_ - 1]; }
    void   pop_back() { c_[--n_] = '\0'; }
    Line&  operator+=(char c) { if (n_ < kMost) { c_[n_++] = c; c_[n_] = '\0'; } return *this; }
    Line&  operator+=(const char* s) { while (*s) *this += *s++; return *this; }
    Line&  operator+=(const Line& o) { return *this += o.c_; }
    friend Line operator+(Line a, const Line& b) { return a += b; }
    friend bool operator==(const Line& a, const Line& b) { return std::strcmp(a.c_, b.c_) == 0; }
    std::string str() const { return std::string(c_, n_); } // to keep it, not to draw it
private:
    char   c_[kMost + 1] = {};
    size_t n_ = 0;
};
inline Line decimal(int v) { char s[16]; std::snprintf(s, sizeof(s), "%d", v); return s; }

inline Line pixel_text(const uint16_t* s, size_t most = 64) {
    Line out;
    for (; *s && out.size() < most; ++s) out += pixel_letter(*s);
    return out;
}
inline Line pixel_text(const char* utf8, size_t most = 96) {
    Line           out;
    const uint8_t* p = reinterpret_cast<const uint8_t*>(utf8);
    while (*p && out.size() < most) {
        uint32_t c = *p++;
        if (c >= 0xE0u && p[0] && p[1]) { c = ((c & 0x0Fu) << 12) | ((p[0] & 0x3Fu) << 6) | (p[1] & 0x3Fu); p += 2; }
        else if (c >= 0xC0u && p[0]) { c = ((c & 0x1Fu) << 6) | (p[0] & 0x3Fu); ++p; }
        out += pixel_letter(c);
    }
    return out;
}
// The most of a text that fits into `room` pixels.
inline Line fitting(Line s, int room) {
    while (!s.empty() && text_width(s.c_str()) > room) s.pop_back();
    while (!s.empty() && s.back() == ' ') s.pop_back();
    return s;
}

// Writes text straight into an indexed image (advert boards, signs).
inline void stamp_text(Image8& img, const char* s, int x, int y, uint8_t ix) {
    for (; *s; ++s) {
        if (const Glyph* g = find_glyph(*s))
            for (int r = 0; r < 7; ++r)
                for (int c = 0; g->rows[r][c]; ++c)
                    if (g->rows[r][c] == '#') img.set(x + c, y + r, ix);
        x += glyph_width(*s) + 1;
    }
}

// The banner letters are built from strokes, so they stay on the pixel grid
// instead of being a small font blown up.
//   slot 1 contour, 2 upper face, 3 lower face, 4 gloss, 5 drop shadow
inline Image8 make_banner_letter(char c) {
    constexpr int W = 26, H = 30, T = 7; // stroke thickness
    Image8        body(W, H);
    auto          bar = [&](int x, int y, int w, int h) { body.fill_rect(x, y, w, h, 2); };
    auto          cut = [&](int x, int y) { body.set(x, y, 0); };
    auto          round_corners = [&](int x0, int y0, int x1, int y1) {
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3 - i; ++j) { cut(x0 + i, y0 + j); cut(x1 - i, y0 + j); cut(x0 + i, y1 - j); cut(x1 - i, y1 - j); }
    };
    const int l = 2, t = 2, r = 21, b = 25; // letter box, inclusive
    int       width = W;
    switch (c) {
        case 'G':
            bar(l, t, r - l + 1, b - t + 1);
            body.fill_rect(l + T, t + T, r - l + 1 - T, b - t + 1 - 2 * T, 0);
            bar(r - T + 1, t + 12, T, b - t - 11);
            bar(l + T + 4, t + 11, r - l - T - 3, 5);
            round_corners(l, t, r, b);
            break;
        case 'O':
            bar(l, t, r - l + 1, b - t + 1);
            body.fill_rect(l + T, t + T, r - l + 1 - 2 * T, b - t + 1 - 2 * T, 0);
            round_corners(l, t, r, b);
            break;
        case 'A':
            bar(l, t, r - l + 1, b - t + 1);
            body.fill_rect(l + T, t + T, r - l + 1 - 2 * T, 4, 0);
            body.fill_rect(l + T, t + T + 9, r - l + 1 - 2 * T, b - t - T - 8, 0);
            for (int i = 0; i < 4; ++i) for (int j = 0; j < 4 - i; ++j) { cut(l + i, t + j); cut(r - i, t + j); }
            break;
        case 'L':
            bar(l, t, T, b - t + 1);
            bar(l, b - T + 1, r - l - 1, T);
            width = 24;
            break;
        case '\xC3': // the Russian banner has four letters
            bar(l, t, T, b - t + 1);
            bar(l, t, r - l - 1, T);
            width = 24;
            break;
        case '\xCB':
            bar(l + 2, t + 4, T, b - t - 3);
            bar(r - T + 1, t, T, b - t + 1);
            bar(l + 4, t, r - l - 3, T);
            for (int i = 0; i < 4; ++i) for (int j = 0; j < 4 - i; ++j) cut(l + 4 + i, t + j);
            bar(l, b - 5, T, 6);
            break;
        case '!':
            bar(l, t, T, 15);
            bar(l, b - 5, T, 6);
            width = 13;
            break;
        default: break;
    }
    Image8 out(width, H);
    auto   solid = [&](int x, int y) { return body.get(x, y) != 0; };
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < width; ++x) {
            if (solid(x, y)) {
                uint8_t v = y < t + 13 ? 2 : 3;
                if (!solid(x, y - 1) || !solid(x - 1, y)) v = 4;
                out.set(x, y, v);
                continue;
            }
            bool edge = false, shade = false;
            for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) edge = edge || solid(x + i, y + j);
            for (int k = 1; k <= 3; ++k) shade = shade || solid(x - 1, y - k) || solid(x, y - k) || solid(x + 1, y - k);
            out.set(x, y, edge ? uint8_t{ 1 } : (shade ? uint8_t{ 5 } : uint8_t{ 0 }));
        }
    return out;
}

} // namespace px
