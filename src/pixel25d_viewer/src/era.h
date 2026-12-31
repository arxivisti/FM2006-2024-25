// =============================================================================
// era.h - in which year the match is played, and who wears the armband in it.
//
// The telemetry carries a month but no year, and its layout is not ours to change. So
// the year is looked up elsewhere: when a highlight begins, never while it runs.
//   1. What somebody asked for: --year, or PIXEL25D_YEAR for a rehearsal.
//   2. The date of the game itself: four bytes of its memory, which are only read. Their
//      month has to agree with that of the telemetry, or it is not taken for a date.
//   3. The line in which the mod notes the season it has started, in crash_newgame.log.
//   4. The season in the settings of the mod, fm2006_speedup.ini.
// When nobody knows, it is a match of today, and a key (Y) goes round the three styles.
//
// Up to 2004 the late nineties are not over: black boots, a ball with coloured panels, deep
// nets, boards of wood, a square little scoreboard and a picture with a warm cast. From 2005
// to 2014 the boots are leather still, the television is glossy, and from 2010 on the first
// boards are of light. From 2015 on it is today. The men look as they did in the season whose
// pictures lie nearest before the match. Only in a career that began in earlier years somebody
// whom no later table knows keeps the face he had: he would become another man on New Year's Eve.
// CC0-1.0.
// =============================================================================
#pragma once

#include <windows.h>

#include "appearance.h"

namespace px {

inline constexpr int kNinetiesUntil = 2004, kRetroUntil = 2014, kLightsFrom = 2010;
enum class Style : uint8_t { Nineties, Thousands, Today };

struct Season {
    enum Source : uint8_t { Nobody, Asked, Game, Log, Settings, Chosen };
    int    year = 0;
    Source from = Nobody;
    int    begun = 0; // when the career began, 0 when nobody says so
    bool   retro() const { return year > 0 && year <= kRetroUntil; }
    bool   nineties() const { return year > 0 && year <= kNinetiesUntil; }
    Style  style() const { return nineties() ? Style::Nineties : (retro() ? Style::Thousands : Style::Today); }
    bool   lights() const { return year <= 0 || year >= kLightsFrom; } // advertising that moves
    int    ball() const { return !retro() ? 0 : (!nineties() ? 1 : (year <= 2001 ? 2 : 3)); } // see make_ball
    bool   grown() const { return !retro() && begun > 0 && begun <= kRetroUntil; } // a career out of those years into ours
    const char* source() const { static constexpr const char* const n[6] = { "nobody", "asked", "game", "log", "settings", "chosen" }; return n[from]; }
};

// The way the game keeps its date: the day of the year, then the year, sixteen bits each.
struct GameDate {
    uint16_t day = 0, year = 0;
    int month() const {
        static constexpr int kDays[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
        const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
        int        d = day, m = 0;
        while (m < 11 && d >= kDays[m] + (m == 1 && leap)) { d -= kDays[m] + (m == 1 && leap); ++m; }
        return m + 1;
    }
    bool sane(int told_month) const { // the month the telemetry speaks of, 0 when it says nothing
        if (year < 1990 || year > 2150 || day > 366) return false;
        if (told_month < 1 || told_month > 12) return true;
        const int apart = std::abs(month() - told_month);
        return apart <= 1 || apart == 11; // the last evening of a month may be counted to either
    }
};

inline constexpr uintptr_t kGameDateAt = 0x014EAB38u; // of FM 2006, which is always loaded at the same place

inline bool read_game_date(uint32_t pid, GameDate& out, uintptr_t at = kGameDateAt) {
    if (!pid) return false;
    HANDLE game = OpenProcess(PROCESS_VM_READ, FALSE, pid);
    if (!game) return false;
    SIZE_T     got = 0;
    const bool ok  = ReadProcessMemory(game, reinterpret_cast<const void*>(at), &out, sizeof(out), &got) && got == sizeof(out);
    CloseHandle(game);
    return ok;
}

// The season a game was started with, as the mod notes it: 2008 and "2008_09".
struct Start { int year = 0; wchar_t id[12] = {}; };

// The last line of a text that says so.
inline Start start_of(const char* text, size_t n) {
    static constexpr char kWhat[] = "ERA_PROFILE_ACTIVE", kYear[] = "start_year=", kId[] = " id=";
    Start out;
    auto  at = [&](size_t i, const char* word, size_t len) { return i + len <= n && std::memcmp(text + i, word, len) == 0; };
    for (size_t i = 0; i < n; ++i) {
        if (text[i] != 'E' || !at(i, kWhat, sizeof(kWhat) - 1)) continue;
        Start s;
        for (size_t k = i; k < n && text[k] != '\n'; ++k) {
            if (!s.id[0] && at(k, kId, sizeof(kId) - 1)) for (size_t d = k + sizeof(kId) - 1, c = 0; d < n && c < 11 && ((text[d] >= '0' && text[d] <= '9') || text[d] == '_'); ++d, ++c) s.id[c] = static_cast<wchar_t>(text[d]);
            if (!s.year && at(k, kYear, sizeof(kYear) - 1)) for (size_t d = k + sizeof(kYear) - 1; d < n && text[d] >= '0' && text[d] <= '9' && s.year < 100000; ++d) s.year = s.year * 10 + (text[d] - '0');
        }
        if (s.year >= 1990 && s.year <= 2150) out = s;
    }
    return out;
}
inline Start start_in_log(const std::wstring& path) { // the last eight megabytes will do
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return {};
    Start         start;
    LARGE_INTEGER size{};
    if (GetFileSizeEx(f, &size) && size.QuadPart > 0) {
        const int64_t     n = std::min<int64_t>(size.QuadPart, 8 << 20);
        std::vector<char> text(static_cast<size_t>(n));
        LARGE_INTEGER     from{};
        from.QuadPart = size.QuadPart - n;
        DWORD got = 0;
        if (SetFilePointerEx(f, from, nullptr, FILE_BEGIN) && ReadFile(f, text.data(), static_cast<DWORD>(n), &got, nullptr)) start = start_of(text.data(), got);
    }
    CloseHandle(f);
    return start;
}
inline Start start_in_settings(const std::wstring& path) { // Profile=2005_06
    Start s;
    GetPrivateProfileStringW(L"Era", L"Profile", L"", s.id, 12, path.c_str());
    s.year = _wtoi(s.id);
    return s.year >= 1990 && s.year <= 2150 ? s : Start{};
}

class Calendar {
public:
    // Before the first picture. folder: where the game lies, with a backslash at the end.
    void open(int asked, const std::wstring& folder) {
        asked_ = asked; folder_ = folder; start_ = start_in_log(folder + L"crash_newgame.log"); from_ = Season::Log;
        if (!start_.year) { start_ = start_in_settings(folder + L"fm2006_speedup.ini"); from_ = Season::Settings; }
        if (!start_.year) from_ = Season::Nobody;
    }
    // When a highlight begins. Four bytes are read, and no file.
    Season look(uint32_t pid, int month) const {
        if (asked_ > 0) return { asked_, Season::Asked, start_.year };
        if (GameDate d; read_game_date(pid, d) && d.sane(month)) return { d.year, Season::Game, start_.year };
        return { start_.year, from_, start_.year };
    }
    // The databases of the season that was started, else those every game has.
    std::wstring databases() const {
        const std::wstring own = folder_ + L"data\\db_profiles\\" + start_.id;
        return start_.id[0] && GetFileAttributesW((own + L"\\server_db.dat").c_str()) != INVALID_FILE_ATTRIBUTES ? own : folder_ + L"data\\db";
    }
private:
    int            asked_ = 0;
    std::wstring   folder_;
    Start          start_;
    Season::Source from_ = Season::Nobody;
};

// -----------------------------------------------------------------------------
// pixel25d_leaders.bin, made by tools/build_leaders.py: how much the others listen to a
// man, 1 to 255, for the seasons the databases begin with. Whoever was captain of his
// club in the database of 2005 stands above all others. No name is in it.
// -----------------------------------------------------------------------------
class Leaders {
public:
    bool parse(const uint8_t* data, size_t size) {
        parts_.clear(); ids_.clear(); lead_.clear();
        uint32_t h[4];
        if (size < sizeof(h)) return false;
        std::memcpy(h, data, sizeof(h));
        if (std::memcmp(h, "P25L", 4) != 0 || h[1] != 1u || h[2] == 0u || h[2] > 16u || TraitTable::checksum(data + sizeof(h), size - sizeof(h)) != h[3]) return false;
        size_t at = sizeof(h) + h[2] * 8u;
        if (size < at) return false;
        bool good = true;
        for (uint32_t i = 0; i < h[2] && good; ++i) {
            uint32_t part[2]; // the year, and how many there are
            std::memcpy(part, data + sizeof(h) + i * 8u, sizeof(part));
            const size_t n = part[1], bytes = n * 4u + (n + 3u) / 4u * 4u, from = ids_.size();
            good = n < 2000000u && size - at >= bytes && (parts_.empty() || parts_.back().year < static_cast<int>(part[0]));
            if (!good) break;
            parts_.push_back({ static_cast<int>(part[0]), from, n });
            ids_.resize(from + n); lead_.resize(from + n);
            if (n) { std::memcpy(&ids_[from], data + at, n * 4u); std::memcpy(&lead_[from], data + at + n * 4u, n); }
            for (size_t k = from + 1; k < from + n; ++k) good = good && ids_[k - 1] < ids_[k];
            at += bytes;
        }
        good = good && at == size;
        if (!good) { parts_.clear(); ids_.clear(); lead_.clear(); }
        return good;
    }
    bool load(const std::wstring& path) { const std::vector<uint8_t> b = TraitTable::read_whole(path); return parse(b.data(), b.size()); }
    size_t size() const { return ids_.size(); }
    size_t parts() const { return parts_.size(); }
    // 0 when nobody knows him. Up to 2014 the database that began last before that year counts, later the newest.
    int of(uint32_t uid, const Season& s) const {
        if (parts_.empty() || !uid) return 0;
        const Part* p = &parts_.back();
        if (s.retro()) { p = &parts_.front(); for (const Part& q : parts_) if (q.year <= s.year) p = &q; }
        const auto a = ids_.begin() + static_cast<std::ptrdiff_t>(p->from), b = a + static_cast<std::ptrdiff_t>(p->count), it = std::lower_bound(a, b, uid);
        return it != b && *it == uid ? lead_[static_cast<size_t>(it - ids_.begin())] : 0;
    }
private:
    struct Part { int year; size_t from, count; };
    std::vector<Part>     parts_;
    std::vector<uint32_t> ids_;
    std::vector<uint8_t>  lead_;
};

} // namespace px
