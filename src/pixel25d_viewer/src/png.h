// =============================================================================
// png.h - a self-contained PNG writer (RGB, 8 bit) with its own small deflate.
//
// Pixel art scaled by whole numbers repeats itself a lot, so a plain LZ77 with
// fixed Huffman codes is enough: a 1920x1080 shot packs into a few hundred KB.
// The output is deterministic, which lets the tests compare files byte by byte.
// CC0-1.0.
// =============================================================================
#pragma once

#include <cstdio>

#include "common.h"

namespace px {
namespace png_detail {

inline uint32_t crc32(const uint8_t* p, size_t n, uint32_t crc = 0u) {
    static const auto table = [] {
        std::vector<uint32_t> t(256);
        for (uint32_t i = 0; i < 256u; ++i) {
            uint32_t c = i;
            for (int k = 0; k < 8; ++k) c = (c & 1u) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            t[i] = c;
        }
        return t;
    }();
    crc = ~crc;
    for (size_t i = 0; i < n; ++i) crc = table[(crc ^ p[i]) & 0xFFu] ^ (crc >> 8);
    return ~crc;
}

struct BitWriter {
    std::vector<uint8_t>& out;
    uint32_t              acc = 0;
    int                   n   = 0;
    void bits(uint32_t v, int count) { // LSB first
        acc |= v << n;
        n += count;
        while (n >= 8) { out.push_back(static_cast<uint8_t>(acc)); acc >>= 8; n -= 8; }
    }
    void huff(uint32_t code, int count) { // Huffman codes go MSB first
        uint32_t r = 0;
        for (int i = 0; i < count; ++i) r |= ((code >> i) & 1u) << (count - 1 - i);
        bits(r, count);
    }
    void flush() { if (n > 0) { out.push_back(static_cast<uint8_t>(acc)); acc = 0; n = 0; } }
};

inline void put_literal(BitWriter& bw, uint32_t v) {
    if (v < 144u)      bw.huff(0x30u + v, 8);
    else if (v < 256u) bw.huff(0x190u + v - 144u, 9);
    else if (v < 280u) bw.huff(v - 256u, 7);
    else               bw.huff(0xC0u + v - 280u, 8);
}

inline void put_match(BitWriter& bw, int len, int dist) {
    static const int lbase[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
    static const int lext[29]  = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
    static const int dbase[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
    static const int dext[30]  = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
    int lc = 28;
    while (lc > 0 && lbase[lc] > len) --lc;
    put_literal(bw, static_cast<uint32_t>(257 + lc));
    bw.bits(static_cast<uint32_t>(len - lbase[lc]), lext[lc]);
    int dc = 29;
    while (dc > 0 && dbase[dc] > dist) --dc;
    bw.huff(static_cast<uint32_t>(dc), 5);
    bw.bits(static_cast<uint32_t>(dist - dbase[dc]), dext[dc]);
}

inline std::vector<uint8_t> zlib_pack(const std::vector<uint8_t>& in, size_t row) {
    std::vector<uint8_t> out;
    out.reserve(in.size() / 12 + 1024);
    out.push_back(0x78u);
    out.push_back(0x9Cu);
    BitWriter bw{ out };
    bw.bits(1u, 1); // last block
    bw.bits(1u, 2); // fixed Huffman
    const size_t          n = in.size();
    std::vector<uint32_t> head(1u << 15, 0u); // position + 1 of the last string with this hash
    auto match_len = [&](size_t a, size_t b) {
        const size_t cap = std::min<size_t>(258u, n - b);
        size_t       l   = 0;
        while (l < cap && in[a + l] == in[b + l]) ++l;
        return static_cast<int>(l);
    };
    auto hash_at = [&](size_t i) {
        const uint32_t v = static_cast<uint32_t>(in[i]) | (static_cast<uint32_t>(in[i + 1]) << 8) | (static_cast<uint32_t>(in[i + 2]) << 16);
        return (v * 2654435761u) >> 17;
    };
    size_t i = 0;
    while (i < n) {
        int best = 0, dist = 0;
        auto consider = [&](size_t d) {
            if (d == 0 || d > i || d > 32768u || best >= 258) return;
            const int l = match_len(i - d, i);
            if (l > best) { best = l; dist = static_cast<int>(d); }
        };
        consider(3u);  // same colour as the pixel to the left
        consider(row); // same as the row above
        if (i + 3 <= n) {
            const uint32_t h = hash_at(i);
            if (head[h]) consider(i + 1u - head[h]);
            head[h] = static_cast<uint32_t>(i + 1u);
        }
        if (best >= 4) {
            put_match(bw, best, dist);
            i += static_cast<size_t>(best);
        } else {
            put_literal(bw, in[i]);
            ++i;
        }
    }
    put_literal(bw, 256u);
    bw.flush();
    uint32_t a = 1u, b = 0u;
    for (uint8_t v : in) { a = (a + v) % 65521u; b = (b + a) % 65521u; }
    const uint32_t ad = (b << 16) | a;
    for (int s = 24; s >= 0; s -= 8) out.push_back(static_cast<uint8_t>(ad >> s));
    return out;
}

} // namespace png_detail

inline std::vector<uint8_t> encode_png(const ImageRgba& img) {
    using namespace png_detail;
    const size_t         row = static_cast<size_t>(img.w) * 3u + 1u;
    std::vector<uint8_t> raw(row * static_cast<size_t>(img.h));
    for (int y = 0; y < img.h; ++y) {
        uint8_t* d = raw.data() + row * static_cast<size_t>(y);
        *d++       = 0; // filter: none
        for (int x = 0; x < img.w; ++x) {
            const uint32_t c = img.px[img.at(x, y)];
            *d++ = static_cast<uint8_t>(c);
            *d++ = static_cast<uint8_t>(c >> 8);
            *d++ = static_cast<uint8_t>(c >> 16);
        }
    }
    std::vector<uint8_t> out = { 0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A };
    auto be32 = [](std::vector<uint8_t>& v, uint32_t x) { for (int s = 24; s >= 0; s -= 8) v.push_back(static_cast<uint8_t>(x >> s)); };
    auto chunk = [&](const char* type, const std::vector<uint8_t>& body) {
        be32(out, static_cast<uint32_t>(body.size()));
        const size_t start = out.size();
        out.insert(out.end(), type, type + 4);
        out.insert(out.end(), body.begin(), body.end());
        be32(out, crc32(out.data() + start, out.size() - start));
    };
    std::vector<uint8_t> ihdr;
    be32(ihdr, static_cast<uint32_t>(img.w));
    be32(ihdr, static_cast<uint32_t>(img.h));
    ihdr.insert(ihdr.end(), { 8, 2, 0, 0, 0 });
    chunk("IHDR", ihdr);
    chunk("IDAT", zlib_pack(raw, row));
    chunk("IEND", {});
    return out;
}

inline bool write_file(const std::wstring& path, const void* data, size_t size) {
    FILE* f = _wfopen(path.c_str(), L"wb");
    if (!f) return false;
    const bool ok = std::fwrite(data, 1, size, f) == size;
    return (std::fclose(f) == 0) && ok;
}

inline bool write_png(const std::wstring& path, const ImageRgba& img) {
    const std::vector<uint8_t> bytes = encode_png(img);
    return write_file(path, bytes.data(), bytes.size());
}

} // namespace px
