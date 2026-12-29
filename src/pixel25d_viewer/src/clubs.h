// =============================================================================
// clubs.h - what the game's own database says about a club: the year in which it
// was founded, and what its people call it.
//
// The telemetry carries nothing but a club's short name. So the two files with the
// clubs, server_db.dat and the English part of lang_db.dat, are read once before the
// first picture, front to back, and what remains is a table of a megabyte and a half
// that nobody writes to any more. A name that is not in it belongs to a game in
// another language: a thread of its own goes through the other languages while the
// match begins, and the banners get their words a moment later. The thread that
// draws never opens a file.
//
// The files are the player's own. They are opened for reading, nothing in them is
// kept here, and a file that is laid out in another way is simply not used.
// CC0-1.0.
// =============================================================================
#pragma once

#include <atomic>
#include <string>
#include <thread>
#include <vector>

#include "cloth.h"

namespace px {

struct ClubFacts {
    uint32_t uid = 0;        // 0: nobody knows him
    uint32_t nation = 0;
    int      year = 0;       // 0: not known, or nonsense
    Line     name, nick;     // in the letters of a banner
};

// A file from front to back, a block at a time.
class BinFile {
public:
    explicit BinFile(const std::wstring& path) : h_(CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr)) {
        good_ = h_ != INVALID_HANDLE_VALUE;
        if (good_) buf_.resize(kBlock);
    }
    ~BinFile() { if (h_ != INVALID_HANDLE_VALUE) CloseHandle(h_); }
    BinFile(const BinFile&) = delete;
    BinFile& operator=(const BinFile&) = delete;

    bool     good() const { return good_; }
    void     fail() { good_ = false; }
    int64_t  at() const { return base_ + static_cast<int64_t>(p_); }
    void     seek(int64_t to) {
        LARGE_INTEGER l; l.QuadPart = to;
        if (to >= base_ && to <= base_ + static_cast<int64_t>(n_)) { p_ = static_cast<size_t>(to - base_); return; }
        if (!SetFilePointerEx(h_, l, nullptr, FILE_BEGIN)) good_ = false;
        base_ = to; p_ = n_ = 0;
    }
    const uint8_t* take(size_t n) { // the next n bytes, kBlock at the most; nullptr at the end of the file
        if (!good_ || n > kBlock) { good_ = false; return nullptr; }
        if (n_ - p_ < n) {
            std::memmove(buf_.data(), buf_.data() + p_, n_ - p_);
            base_ += static_cast<int64_t>(p_); n_ -= p_; p_ = 0;
            while (n_ < n) {
                DWORD got = 0;
                if (!ReadFile(h_, buf_.data() + n_, static_cast<DWORD>(kBlock - n_), &got, nullptr) || !got) { good_ = false; return nullptr; }
                n_ += got;
            }
        }
        const uint8_t* q = buf_.data() + p_;
        p_ += n;
        return q;
    }
    template <class T> T num() { T v{}; if (const uint8_t* q = take(sizeof(T))) std::memcpy(&v, q, sizeof(T)); return v; }
    void skip(int64_t n) { // of a length the file itself may have named
        if (n < 0 || n > 1 << 26) { good_ = false; return; }
        while (n > 0 && good_) { const size_t k = static_cast<size_t>(std::min<int64_t>(n, static_cast<int64_t>(kBlock))); take(k); n -= static_cast<int64_t>(k); }
    }
    void rows(int count, int size) { if (count > 0) skip(static_cast<int64_t>(count) * size); }
    // Letters, their number before them and a zero behind them.
    const uint8_t* text(int& n) {
        n = num<int32_t>();
        if (n == 0) return nullptr;
        if (n < 0 || n > 400) { good_ = false; n = 0; return nullptr; }
        return take(static_cast<size_t>(n) * 2 + 2);
    }
    void skip_text() { int n; text(n); }

private:
    static constexpr size_t kBlock = 1u << 20;
    HANDLE               h_;
    std::vector<uint8_t> buf_;
    size_t               p_ = 0, n_ = 0;
    int64_t              base_ = 0;
    bool                 good_ = false;
};

class ClubBook {
public:
    static constexpr int kName = 23; // as much of a name as the telemetry has room for

    ~ClubBook() { rest(); }

    // Before the first picture: a tenth of a second, or as long as the disk needs for sixteen megabytes.
    bool open(const std::wstring& folder) {
        rest();
        stop_.store(false, std::memory_order_relaxed);
        folder_ = folder;
        rows_.clear(); text_.assign(1, 0);
        std::vector<Raw> found;
        if (!read_clubs(folder + L"server_db.dat", true, found) && !read_clubs(folder + L"client_db.dat", false, found)) return false;
        std::sort(found.begin(), found.end(), [](const Raw& a, const Raw& b) { return a.uid < b.uid; });
        BinFile f(folder + L"lang_db.dat");
        const int64_t start = language(f, kEnglish);
        rows_.reserve(found.size());
        read_names(f, start, [&](uint32_t uid, const Name& name) {
            const auto r = std::lower_bound(found.begin(), found.end(), uid, [](const Raw& a, uint32_t u) { return a.uid < u; });
            if (r == found.end() || r->uid != uid || !name.n[SHORT]) return;
            Row row;
            row.hash = hash_of(name.s[SHORT], name.n[SHORT]); row.uid = uid; row.nation = r->nation;
            row.year = r->year >= kOldest && r->year <= kNewest ? r->year : uint16_t{ 0 };
            row.name = keep(name.s[SHORT], name.n[SHORT]);
            const int k = name.n[NICK1] ? NICK1 : NICK2;
            row.nick = name.n[k] ? keep(name.s[k], name.n[k]) : r->nick; // the words of the language come before those of the database
            row.nick2 = k == NICK1 && name.n[NICK2] ? keep(name.s[NICK2], name.n[NICK2]) : 0u;
            rows_.push_back(row);
        });
        if (!f.good()) rows_.clear();
        std::sort(rows_.begin(), rows_.end(), [this](const Row& a, const Row& b) { // equal names side by side
            if (a.hash != b.hash) return a.hash < b.hash;
            for (uint32_t i = 0; i < kName; ++i) { const uint16_t p = text_[a.name + i], q = text_[b.name + i]; if (p != q) return p < q; if (!p) break; }
            return a.uid < b.uid;
        });
        rows_.shrink_to_fit(); text_.shrink_to_fit();
        return !rows_.empty();
    }

    size_t size() const { return rows_.size(); }
    size_t bytes() const { return rows_.capacity() * sizeof(Row) + text_.capacity() * sizeof(uint16_t); }

    // The two clubs of a match. Where two clubs share a name, the opponent's country decides;
    // if that does not help either, nobody is claimed to be the one or the other. Nothing is
    // read, nothing is allocated. False when a name is not known at all: see ask().
    bool find(const uint16_t* home, const uint16_t* away, ClubFacts out[2]) const {
        const uint16_t* names[2] = { home, away };
        const Row *     one[2] = {}, *first[2] = {};
        int             many[2] = {};
        for (int s = 0; s < 2; ++s) { many[s] = matches(names[s], first[s]); if (many[s] == 1) one[s] = first[s]; }
        if (many[0] > 1 || many[1] > 1) {
            const Row* pair[2] = {};
            int        pairs = 0;
            for (int i = 0; i < std::max(many[0], 1); ++i) for (int j = 0; j < std::max(many[1], 1); ++j)
                if (many[0] && many[1] && first[0][i].nation == first[1][j].nation) { pair[0] = &first[0][i]; pair[1] = &first[1][j]; ++pairs; }
            if (pairs == 1) { one[0] = pair[0]; one[1] = pair[1]; }
        }
        for (int s = 0; s < 2; ++s) {
            out[s] = {};
            int  odd = 0, len = 0;
            out[s].name = cloth_text(names[s], &odd);
            while (len < kName && names[s][len]) ++len;
            const bool cut = len == kName; // there was no room for all of it: take the whole name, or at least no half word
            if (one[s]) tell(*one[s], odd > 0 || cut, out[s]);
            else if (many[s] && odd) out[s].name = cloth_text(&text_[first[s]->name]);
            else if (cut) if (const char* gap = std::strrchr(out[s].name.c_str(), ' '); gap && gap - out[s].name.c_str() >= 4) while (out[s].name.c_str() + out[s].name.size() > gap) out[s].name.pop_back();
        }
        return many[0] && many[1];
    }

    // Names nobody knew: perhaps the game speaks another language. The answer comes once, later.
    void ask(const uint16_t* home, const uint16_t* away) {
        if (rows_.empty()) return;
        rest();
        std::copy_n(home, kName + 1, asked_[0]); std::copy_n(away, kName + 1, asked_[1]);
        asked_[0][kName] = asked_[1][kName] = 0;
        ready_.store(false, std::memory_order_relaxed);
        stop_.store(false, std::memory_order_relaxed);
        thread_ = std::thread([this] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); translate(); });
    }
    bool answered(ClubFacts out[2]) { // true once
        if (!ready_.exchange(false, std::memory_order_acquire)) return false;
        out[0] = answer_[0]; out[1] = answer_[1];
        return true;
    }
    void drop() { rest(); ready_.store(false, std::memory_order_relaxed); } // another match has begun: whoever was asked about is of no interest any more
    void rest() { stop_.store(true, std::memory_order_relaxed); if (thread_.joinable()) thread_.join(); }

private:
    static constexpr int      kEnglish = 8, kLanguages = 64;
    static constexpr uint16_t kOldest = 1850, kNewest = 2026;
    enum { LONG_, SHORT, SIX, NICK1, NICK2, WORDS };
    struct Raw { uint32_t uid = 0, nation = 0, nick = 0; uint16_t year = 0; };
    struct Row { uint32_t hash = 0, uid = 0, nation = 0, name = 0, nick = 0, nick2 = 0; uint16_t year = 0; }; // name, nick: where they begin in text_, 0 for none
    struct Name { const uint8_t* s[WORDS]; int n[WORDS]; };

    static uint32_t hash_of(const uint8_t* s, int n) { // of UTF-16 letters, wherever they lie
        uint32_t h = 2166136261u;
        for (int i = 0; i < std::min(n, kName) * 2; ++i) h = (h ^ s[i]) * 16777619u;
        return h;
    }
    uint32_t keep(const uint8_t* s, int n) {
        const uint32_t at = static_cast<uint32_t>(text_.size());
        n = std::min(n, 63);
        text_.resize(text_.size() + static_cast<size_t>(n) + 1);
        std::memcpy(&text_[at], s, static_cast<size_t>(n) * 2);
        return at;
    }
    bool same(const uint16_t* kept_, const uint16_t* asked) const { for (int i = 0; i < kName; ++i) { if (kept_[i] != asked[i]) return false; if (!asked[i]) return true; } return true; }
    int matches(const uint16_t* name, const Row*& first) const {
        int n = 0;
        while (n < kName && name[n]) ++n;
        if (!n) return 0;
        const uint32_t h = hash_of(reinterpret_cast<const uint8_t*>(name), n);
        auto r = std::lower_bound(rows_.begin(), rows_.end(), h, [](const Row& a, uint32_t k) { return a.hash < k; });
        int many = 0;
        for (; r != rows_.end() && r->hash == h; ++r) if (same(&text_[r->name], name)) { if (!many) first = &*r; ++many; }
        return many;
    }
    void tell(const Row& r, bool foreign, ClubFacts& f) const {
        f.uid = r.uid; f.nation = r.nation; f.year = r.year;
        if (foreign) f.name = cloth_text(&text_[r.name]); // letters we cannot draw: then the English name
        for (uint32_t at : { r.nick, r.nick2 }) {
            if (!at) continue;
            int odd = 0;
            const Line t = cloth_text(&text_[at], &odd);
            if (!odd && t.size() > 1 && cloth_width(t.c_str()) <= kNickRoom) { f.nick = t; break; } // half a nickname is none
        }
    }
    static constexpr int kNickRoom = 132; // pixels

    // ---- the two files -------------------------------------------------------------------
    // server_db.dat: awards, cities, clubs, and more that does not matter here. A record has no
    // length of its own, so everything in it has to be stepped over in the right order.
    bool read_clubs(const std::wstring& path, bool server, std::vector<Raw>& out) {
        BinFile f(path);
        if (!f.good()) return false;
        const size_t before = text_.size();
        out.clear();
        f.skip(9);
        f.skip(4);
        if (server) { f.skip(21); for (int n = f.num<int8_t>(); n > 0 && f.good(); --n) if (f.num<uint8_t>()) f.skip(80); }
        for (int n = count(f); n > 0 && f.good(); --n) if (f.num<uint8_t>() != 1) f.skip(78 + 8);
        for (int n = count(f); n > 0 && f.good(); --n) if (f.num<uint8_t>() != 1) { f.skip(18); f.skip_text(); f.skip(8 + 8); }
        const int clubs = count(f);
        out.reserve(static_cast<size_t>(clubs));
        for (int n = clubs; n > 0 && f.good(); --n) {
            if (f.num<uint8_t>() == 1) continue;
            Raw r;
            r.nation = f.num<uint32_t>();
            for (int k = 0; k < 2; ++k) { // two nicknames, each after its gender
                f.skip(1);
                int len = 0;
                if (const uint8_t* s = f.text(len); s && !r.nick) r.nick = keep(s, len);
            }
            f.skip(2);
            r.year = f.num<uint16_t>();
            f.skip(4);
            if (server) skip_server_part(f);
            skip_team(f, server);
            f.skip(4);
            r.uid = f.num<uint32_t>();
            out.push_back(r);
        }
        int sane = 0;
        for (const Raw& r : out) sane += r.year == 0 || (r.year > 1500 && r.year < 2100);
        const bool ok = f.good() && out.size() > 0 && sane * 100 >= static_cast<int>(out.size()) * 98;
        if (!ok) { out.clear(); text_.resize(before); } // laid out in another way: better nothing than nonsense
        return ok;
    }
    static int count(BinFile& f) { const int n = f.num<int32_t>(); if (n < 0 || n > 400000) { f.fail(); return 0; } return n; }
    static void skip_kit(BinFile& f, int kind) {
        switch (kind) {
            case 0: case 13: case 14: f.skip(5); break;
            case 1: case 8: case 11: f.skip(1); break;
            case 3: if (f.num<uint8_t>()) f.rows(f.num<int8_t>(), 4); f.skip(4); break;
            case 4: f.skip(16); break;
            case 5: f.skip(10); break;
            case 6: f.skip(15); break;
            case 7: case 12: f.skip(12); break;
            case 9: f.skip(12); for (int i = 0; i < 4; ++i) f.skip_text(); break;
            case 10: f.skip(13); break;
            default: f.fail(); break;
        }
    }
    static void skip_server_part(BinFile& f) {
        f.skip(25);
        f.rows(f.num<int8_t>(), 4); f.rows(f.num<int8_t>(), 4);
        const int form = f.num<int8_t>();
        if (form == 0) f.skip(13);
        else if (form == 1) { f.skip(22 * 4 + 2 + 8 * 4 + 4 * 96 + 28 + 4); f.rows(f.num<int8_t>(), 96); f.rows(f.num<int8_t>(), 20); f.skip(4 + 13); }
        if (f.num<int32_t>() != 0) f.skip(13);
        f.rows(f.num<int16_t>(), 4);
        for (int n = f.num<int16_t>(); n > 0 && f.good(); --n) skip_kit(f, f.num<uint8_t>());
        f.rows(f.num<int8_t>(), 6);
        f.skip(18);
        f.rows(f.num<int16_t>(), 4); f.rows(f.num<int8_t>(), 5); f.rows(f.num<int8_t>(), 5);
        if (f.num<uint8_t>()) { f.skip(10); f.rows(f.num<int8_t>(), 4); }
        f.skip(18);
    }
    static void skip_team(BinFile& f, bool server) {
        f.skip(3); f.skip_text(); f.skip_text();
        f.rows(f.num<int8_t>(), 7);
        if (!server) return;
        f.rows(f.num<int8_t>(), 4); f.rows(f.num<int8_t>(), 8); f.rows(f.num<int16_t>(), 12);
        f.skip(17);
        f.rows(f.num<int8_t>(), 11);
    }
    // lang_db.dat: a list of languages and where each begins; there awards, then clubs.
    static int64_t language(BinFile& f, int id) {
        f.seek(9);
        const int n = f.num<uint8_t>();
        for (int i = 0; i < n && f.good(); ++i) { const int32_t which = f.num<int32_t>(), at = f.num<int32_t>(); if (which == id) return at; }
        f.fail();
        return 0;
    }
    template <class Sink> void read_names(BinFile& f, int64_t start, Sink sink) const {
        if (!f.good() || start <= 0) { f.fail(); return; }
        f.seek(start + 9);
        for (int n = count(f); n > 0 && f.good(); --n) { f.skip(4); f.skip_text(); f.skip(1); f.skip_text(); f.skip(1); }
        std::vector<uint8_t> words(WORDS * 802);
        for (int n = count(f); n > 0 && f.good() && !stop_.load(std::memory_order_relaxed); --n) {
            const uint32_t uid = f.num<uint32_t>();
            Name           name{};
            for (int k = 0; k < WORDS; ++k) { // the block may move on between two of them: keep them together
                uint8_t* to = &words[static_cast<size_t>(k) * 802];
                if (const uint8_t* s = f.text(name.n[k])) std::memcpy(to, s, static_cast<size_t>(name.n[k]) * 2);
                name.s[k] = to;
                if (k + 1 < WORDS) f.skip(1);
            }
            if (f.good()) sink(uid, name);
        }
    }

    void translate() {
        BinFile f(folder_ + L"lang_db.dat");
        f.seek(9);
        int32_t   at[kLanguages] = {};
        const int n = std::min<int>(f.num<uint8_t>(), kLanguages);
        for (int i = 0; i < n; ++i) { const int32_t which = f.num<int32_t>(); at[i] = f.num<int32_t>(); if (which == kEnglish) at[i] = 0; }
        uint32_t uid[2] = {};
        int      many[2] = {};
        for (int i = 0; i < n && f.good() && !stop_.load(std::memory_order_relaxed) && !(many[0] && many[1]); ++i) {
            if (!at[i]) continue;
            uint32_t seen[2] = {}; int times[2] = {};
            read_names(f, at[i], [&](uint32_t u, const Name& name) {
                for (int s = 0; s < 2; ++s) {
                    int len = 0;
                    while (len < kName && asked_[s][len]) ++len;
                    if (len && std::min(name.n[SHORT], kName) == len && std::memcmp(name.s[SHORT], asked_[s], static_cast<size_t>(len) * 2) == 0) { seen[s] = u; ++times[s]; }
                }
            });
            for (int s = 0; s < 2; ++s) if (!many[s] && times[s]) { many[s] = times[s]; uid[s] = seen[s]; }
        }
        if (stop_.load(std::memory_order_relaxed)) return;
        ClubFacts was[2];
        find(asked_[0], asked_[1], was); // one of the two may have been known all the time
        for (int s = 0; s < 2; ++s) {
            answer_[s] = was[s];
            if (was[s].uid || many[s] != 1) continue;
            for (const Row& r : rows_) if (r.uid == uid[s]) { int odd = 0; answer_[s].name = cloth_text(asked_[s], &odd); tell(r, odd > 0, answer_[s]); break; }
        }
        ready_.store(true, std::memory_order_release);
    }

    std::wstring          folder_;
    std::vector<Row>      rows_;
    std::vector<uint16_t> text_{ 0 };
    uint16_t              asked_[2][kName + 1] = {};
    ClubFacts             answer_[2];
    std::thread           thread_;
    std::atomic<bool>     ready_{ false }, stop_{ false };
};

} // namespace px
