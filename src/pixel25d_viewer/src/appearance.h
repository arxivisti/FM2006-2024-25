// =============================================================================
// appearance.h - what a footballer looks like.
//
// pixel25d_player_traits.bin holds a few small numbers for every known player: tone of
// the skin, colour and cut of the hair, beard, height, weight. tools/build_player_traits.py
// makes it once from a facepack and the database; no picture is in it. It is read when the
// viewer starts and never again.
//
// Whoever is not in it (a newgen, a signing of the next update) gets the look of one of
// his countrymen: every nation has a deck of real looks, and his id says which card is
// his, so he is the same man in every match. Without the file the older cache of the mod
// (player_appearance.bin, FMAP v1) and its odds by region still give everybody a face.
//
// For matches up to 2014 there are further files of the same kind, made from pictures and
// databases of that time. Whoever is not in it looks as he does today; see look_of.
// CC0-1.0.
// =============================================================================
#pragma once

#include <cstdio>

#include "palette.h"

namespace px {

class AppearanceCache {
public:
    struct Entry { uint32_t uid; uint8_t skin, hair_color, hair_style, flags; };
    static_assert(sizeof(Entry) == 8, "FMAP record");
    static constexpr uint32_t kMagic = 0x50414D46u, kVersion = 1u; // 'FMAP'

    bool parse(const uint8_t* data, size_t size) {
        entries_.clear();
        uint32_t h[4];
        if (size < sizeof(h)) return false;
        std::memcpy(h, data, sizeof(h));
        if (h[0] != kMagic || h[1] != kVersion || h[2] == 0u || h[2] > 4000000u) return false;
        if (size < sizeof(h) + static_cast<size_t>(h[2]) * sizeof(Entry)) return false;
        entries_.resize(h[2]);
        std::memcpy(entries_.data(), data + sizeof(h), entries_.size() * sizeof(Entry));
        const bool sorted = std::is_sorted(entries_.begin(), entries_.end(), [](const Entry& a, const Entry& b) { return a.uid < b.uid; });
        if (!sorted) entries_.clear();
        return sorted;
    }
    bool load(const std::wstring& path) {
        FILE* f = _wfopen(path.c_str(), L"rb");
        if (!f) return false;
        std::vector<uint8_t> bytes;
        std::fseek(f, 0, SEEK_END);
        const long n = std::ftell(f);
        std::fseek(f, 0, SEEK_SET);
        if (n > 0 && n < 64 * 1024 * 1024) {
            bytes.resize(static_cast<size_t>(n));
            if (std::fread(bytes.data(), 1, bytes.size(), f) != bytes.size()) bytes.clear();
        }
        std::fclose(f);
        return parse(bytes.data(), bytes.size());
    }
    const Entry* find(uint32_t uid) const {
        const auto it = std::lower_bound(entries_.begin(), entries_.end(), uid, [](const Entry& e, uint32_t key) { return e.uid < key; });
        return uid != 0u && it != entries_.end() && it->uid == uid ? &*it : nullptr;
    }
    size_t size() const { return entries_.size(); }

private:
    std::vector<Entry> entries_;
};

// -----------------------------------------------------------------------------
// The traits file: header, records sorted by player id, one deck of looks per nation.
// -----------------------------------------------------------------------------
struct Traits { // 32 bits
    uint32_t v = 0;
    uint8_t skin() const { return v & 7u; }
    uint8_t hair_color() const { return (v >> 3) & 15u; }  // HairColorId
    uint8_t hair_style() const { return (v >> 7) & 15u; }  // HairStyleId
    uint8_t beard() const { return (v >> 11) & 7u; }       // BeardId
    uint8_t beard_color() const { return (v >> 14) & 15u; }
    int     cm() const { const int h = static_cast<int>((v >> 18) & 63u); return h ? 149 + h : 0; } // 0 not known
    int     kg() const { const int w = static_cast<int>((v >> 24) & 63u); return w ? 45 + w : 0; }
    bool    seen() const { return ((v >> 30) & 1u) != 0u; } // the face is known, not only height and weight
    bool    band() const { return (v >> 31) != 0u; }        // he wears a headband
    static constexpr uint32_t pack(uint32_t skin, uint32_t color, uint32_t style, uint32_t beard, uint32_t beard_color, int cm, int kg, bool face, bool band = false) {
        const uint32_t h = cm ? static_cast<uint32_t>(clampv(cm - 149, 1, 63)) : 0u, w = kg ? static_cast<uint32_t>(clampv(kg - 45, 1, 63)) : 0u;
        return skin | color << 3 | style << 7 | beard << 11 | beard_color << 14 | h << 18 | w << 24 | (face ? 1u << 30 : 0u) | (band ? 1u << 31 : 0u);
    }
};

class TraitTable {
public:
    struct Header { char magic[4]; uint32_t version, players, nations, cards, check, spare[2]; };
    struct Player { uint32_t uid; Traits t; };
    static_assert(sizeof(Header) == 32 && sizeof(Player) == 8);
    static constexpr uint32_t kVersion = 1u;

    static uint32_t checksum(const uint8_t* p, size_t n) { uint32_t h = 2166136261u; for (size_t i = 0; i < n; ++i) h = (h ^ p[i]) * 16777619u; return h; }

    bool parse(const uint8_t* data, size_t size) {
        players_.clear(); nations_.clear(); cards_.clear();
        Header h;
        if (size < sizeof(h)) return false;
        std::memcpy(&h, data, sizeof(h));
        if (std::memcmp(h.magic, "P25T", 4) != 0 || h.version != kVersion || h.players > 4000000u || h.nations > 1000u || h.cards == 0u || h.cards > 1024u) return false;
        const size_t a = static_cast<size_t>(h.players) * sizeof(Player), b = static_cast<size_t>(h.nations) * 4u, c = static_cast<size_t>(h.nations) * h.cards * 4u;
        if (size != sizeof(h) + a + b + c || checksum(data + sizeof(h), size - sizeof(h)) != h.check) return false;
        players_.resize(h.players); nations_.resize(h.nations); cards_.resize(static_cast<size_t>(h.nations) * h.cards); deck_ = h.cards;
        if (a) std::memcpy(static_cast<void*>(players_.data()), data + sizeof(h), a);
        if (b) std::memcpy(nations_.data(), data + sizeof(h) + a, b);
        if (c) std::memcpy(static_cast<void*>(cards_.data()), data + sizeof(h) + a + b, c);
        bool good = true;
        for (size_t i = 1; i < players_.size(); ++i) good = good && players_[i - 1].uid < players_[i].uid;
        for (size_t i = 1; i < nations_.size(); ++i) good = good && nations_[i - 1] < nations_[i];
        auto sane = [](Traits t) { return t.hair_color() < HC_COUNT && t.hair_style() < HS_COUNT && t.beard() < BD_COUNT && t.beard_color() < HC_COUNT; };
        for (const Player& p : players_) good = good && sane(p.t);
        for (Traits t : cards_) good = good && sane(t);
        if (!good) { players_.clear(); nations_.clear(); cards_.clear(); }
        return good;
    }
    bool load(const std::wstring& path) {
        const std::vector<uint8_t> bytes = read_whole(path);
        return parse(bytes.data(), bytes.size());
    }
    const Traits* find(uint32_t uid) const {
        const auto it = std::lower_bound(players_.begin(), players_.end(), uid, [](const Player& p, uint32_t key) { return p.uid < key; });
        return uid != 0u && it != players_.end() && it->uid == uid ? &it->t : nullptr;
    }
    // The card of a countryman nobody has a picture of.
    const Traits* deal(uint32_t nation, uint32_t card) const {
        const auto it = std::lower_bound(nations_.begin(), nations_.end(), nation);
        return it != nations_.end() && *it == nation ? &cards_[static_cast<size_t>(it - nations_.begin()) * deck_ + card % deck_] : nullptr;
    }
    size_t size() const { return players_.size(); }
    size_t nations() const { return nations_.size(); }

    static std::vector<uint8_t> read_whole(const std::wstring& path) {
        std::vector<uint8_t> bytes;
        FILE* f = _wfopen(path.c_str(), L"rb");
        if (!f) return bytes;
        std::fseek(f, 0, SEEK_END);
        const long n = std::ftell(f);
        std::fseek(f, 0, SEEK_SET);
        if (n > 0 && n < 64 * 1024 * 1024) {
            bytes.resize(static_cast<size_t>(n));
            if (std::fread(bytes.data(), 1, bytes.size(), f) != bytes.size()) bytes.clear();
        }
        std::fclose(f);
        return bytes;
    }

private:
    std::vector<Player>   players_;
    std::vector<uint32_t> nations_;
    std::vector<Traits>   cards_;
    uint32_t              deck_ = 1;
};

namespace looks {

enum Region : uint8_t { NORDIC, BRITISH, WEST_EU, EAST_EU, SOUTH_EU, MENA, AFRICA, EAST_ASIA, SOUTH_ASIA, LATIN, PACIFIC };

struct Share { uint8_t upto; Region region; };
// Nations with a mixed population: cumulative percentages.
struct Mixed { uint32_t nation; Share s[4]; };
inline constexpr Mixed kMixed[] = {
    { 769, { { 52, WEST_EU }, { 84, AFRICA }, { 100, MENA } } },
    { 765, { { 64, BRITISH }, { 93, AFRICA }, { 100, SOUTH_ASIA } } },
    { 784, { { 63, WEST_EU }, { 88, AFRICA }, { 100, MENA } } },
    { 757, { { 66, WEST_EU }, { 89, AFRICA }, { 100, MENA } } },
    { 771, { { 73, WEST_EU }, { 88, MENA }, { 100, AFRICA } } },
    { 797, { { 70, NORDIC }, { 87, MENA }, { 100, AFRICA } } },
    { 788, { { 72, SOUTH_EU }, { 100, AFRICA } } },
    { 798, { { 74, WEST_EU }, { 88, SOUTH_EU }, { 100, AFRICA } } },
    { 755, { { 84, WEST_EU }, { 93, AFRICA }, { 100, MENA } } },
    { 764, { { 84, NORDIC }, { 93, AFRICA }, { 100, MENA } } },
    { 786, { { 84, NORDIC }, { 93, AFRICA }, { 100, MENA } } },
    { 776, { { 86, SOUTH_EU }, { 95, AFRICA }, { 100, LATIN } } },
    { 796, { { 86, SOUTH_EU }, { 95, AFRICA }, { 100, LATIN } } },
    { 768, { { 94, NORDIC }, { 100, AFRICA } } }, { 767, { { 94, NORDIC }, { 100, AFRICA } } }, { 774, { { 94, NORDIC }, { 100, AFRICA } } },
    { 785, { { 92, BRITISH }, { 100, AFRICA } } }, { 789, { { 92, BRITISH }, { 100, AFRICA } } },
    { 793, { { 92, BRITISH }, { 100, AFRICA } } }, { 801, { { 92, BRITISH }, { 100, AFRICA } } },
    { 5, { { 86, MENA }, { 100, AFRICA } } }, { 16, { { 86, MENA }, { 100, AFRICA } } }, { 28, { { 86, MENA }, { 100, AFRICA } } },
    { 34, { { 86, MENA }, { 100, AFRICA } } }, { 51, { { 86, MENA }, { 100, AFRICA } } },
    { 45, { { 78, AFRICA }, { 90, LATIN }, { 100, WEST_EU } } },
    { 1651, { { 45, LATIN }, { 78, SOUTH_EU }, { 100, AFRICA } } },
    { 1649, { { 72, SOUTH_EU }, { 100, LATIN } } }, { 1657, { { 72, SOUTH_EU }, { 100, LATIN } } },
    { 1653, { { 56, LATIN }, { 86, AFRICA }, { 100, SOUTH_EU } } }, { 1654, { { 56, LATIN }, { 86, AFRICA }, { 100, SOUTH_EU } } },
    { 1658, { { 56, LATIN }, { 86, AFRICA }, { 100, SOUTH_EU } } },
    { 390, { { 52, WEST_EU }, { 76, AFRICA }, { 93, LATIN }, { 100, EAST_ASIA } } }, { 364, { { 52, WEST_EU }, { 76, AFRICA }, { 93, LATIN }, { 100, EAST_ASIA } } },
    { 1435, { { 74, BRITISH }, { 90, PACIFIC }, { 100, EAST_ASIA } } }, { 1438, { { 74, BRITISH }, { 90, PACIFIC }, { 100, EAST_ASIA } } },
};
struct Group { Region region; uint8_t other_from; Region other; uint32_t n[24]; };
inline constexpr Group kGroups[] = {
    { EAST_EU, 100, EAST_EU, { 758, 759, 760, 761, 763, 766, 773, 777, 779, 783, 787, 790, 791, 794, 795, 800, 802, 68002127, 68002128 } },
    { SOUTH_EU, 100, SOUTH_EU, { 752, 753, 754, 756, 762, 770, 772, 775, 780, 781, 782, 799, 778, 68002129 } },
    { LATIN, 82, SOUTH_EU, { 1650, 1652, 1655, 1656, 379, 366, 373, 362, 382, 383 } },
    { EAST_ASIA, 100, EAST_ASIA, { 110, 111, 116, 124, 129, 135, 138, 129505 } },
    { MENA, 100, MENA, { 107, 114, 115, 117, 123, 130, 132, 133, 137, 143, 146, 1662 } },
    { EAST_ASIA, 55, MENA, { 119, 121, 139, 142, 144 } },
};

inline Region region_of(uint32_t nat, uint32_t roll) {
    for (const Mixed& m : kMixed)
        if (m.nation == nat) for (const Share& s : m.s) if (roll < s.upto) return s.region;
    for (const Group& g : kGroups)
        for (uint32_t n : g.n) if (n == nat && n) return roll < g.other_from ? g.region : g.other;
    if ((nat >= 5 && nat <= 55) || nat == 129511 || nat == 917510 || nat == 918740 || nat == 919586) return AFRICA;
    if ((nat >= 359 && nat <= 389) || nat == 129517 || nat == 129523 || nat == 142527 || (nat >= 917496 && nat <= 917508)) return roll < 82 ? AFRICA : LATIN;
    if ((nat >= 1436 && nat <= 1444) || nat == 129504 || nat == 129532 || nat == 129508) return PACIFIC;
    if ((nat >= 107 && nat <= 146) || nat == 131012 || nat == 5626837) return SOUTH_ASIA;
    return WEST_EU;
}

template <size_t N> inline uint8_t pick(uint32_t rnd, const uint8_t (&w)[N]) {
    uint32_t sum = 0, acc = 0;
    for (uint8_t v : w) sum += v;
    const uint32_t r = rnd % sum;
    for (size_t i = 0; i < N; ++i) if (r < (acc += w[i])) return static_cast<uint8_t>(i);
    return static_cast<uint8_t>(N - 1);
}

inline constexpr uint8_t kSkinOdds[11][6] = {
    { 38, 48, 12, 2, 0, 0 }, { 32, 50, 15, 3, 0, 0 }, { 18, 48, 28, 6, 0, 0 }, { 22, 46, 26, 6, 0, 0 }, { 5, 25, 48, 20, 2, 0 }, { 2, 12, 42, 34, 9, 1 },
    { 0, 0, 2, 14, 48, 36 }, { 14, 48, 32, 6, 0, 0 }, { 0, 5, 24, 46, 22, 3 }, { 2, 14, 42, 34, 8, 0 }, { 0, 4, 24, 48, 22, 2 } };
inline constexpr uint8_t kHairOdds[11][7] = {
    { 34, 32, 22, 4, 3, 1, 4 }, { 12, 28, 34, 10, 10, 1, 5 }, { 12, 26, 38, 16, 2, 1, 5 }, { 14, 28, 36, 15, 2, 1, 4 }, { 3, 10, 34, 46, 1, 1, 5 }, { 0, 4, 20, 69, 0, 1, 6 },
    { 1, 1, 4, 83, 0, 1, 10 }, { 1, 3, 10, 82, 0, 1, 3 }, { 0, 2, 14, 80, 0, 1, 3 }, { 1, 6, 26, 62, 0, 1, 4 }, { 1, 3, 14, 78, 0, 1, 3 } };
inline constexpr uint8_t kStyleOdds[11][6] = {
    { 12, 46, 30, 8, 1, 3 }, { 16, 52, 24, 4, 1, 3 }, { 15, 48, 27, 6, 1, 3 }, { 22, 50, 21, 4, 1, 2 }, { 14, 44, 28, 9, 2, 3 }, { 16, 48, 24, 4, 6, 2 },
    { 30, 34, 12, 5, 17, 2 }, { 10, 50, 34, 4, 0, 2 }, { 12, 54, 28, 4, 1, 1 }, { 14, 46, 26, 9, 2, 3 }, { 12, 34, 24, 18, 10, 2 } };

} // namespace looks

struct RawLook { uint8_t skin = 1, hair_color = 2, hair_style = 1; bool known = false; };

inline RawLook resolve_raw_look(uint32_t uid, uint32_t nation, uint32_t nation2, const AppearanceCache* cache) {
    if (cache)
        if (const auto* e = cache->find(uid))
            return { e->skin < 6 ? e->skin : uint8_t{ 1 }, e->hair_color < 7 ? e->hair_color : uint8_t{ 2 }, e->hair_style < 6 ? e->hair_style : uint8_t{ 1 }, true };
    const uint32_t h0 = mix32(uid ^ (nation * 2654435761u)), h1 = mix32(h0 ^ 0xA511E9B3u), h2 = mix32(h1 ^ 0x63D83595u), h3 = mix32(h2 ^ 0x1B873593u);
    const uint32_t nat = (nation2 != 0u && nation2 != nation && h0 % 100u < 45u) ? nation2 : nation;
    const auto     r   = looks::region_of(nat, (h0 >> 8) % 100u);
    RawLook        out;
    out.skin       = looks::pick(h1, looks::kSkinOdds[r]);
    out.hair_color = looks::pick(h2, looks::kHairOdds[r]);
    out.hair_style = out.hair_color == 6 ? uint8_t{ 0 } : looks::pick(h3, looks::kStyleOdds[r]);
    return out;
}

inline Look to_look(const RawLook& r, uint32_t uid) { // the older numbers in the terms of the sprites
    static constexpr uint8_t kStyle[6] = { HS_BUZZ, HS_SHORT, HS_MEDIUM, HS_LONG, HS_AFRO, HS_BAND };
    static constexpr uint8_t kSkin[6][2] = { { 0, 0 }, { 1, 1 }, { 2, 3 }, { 4, 4 }, { 5, 6 }, { 6, 7 } }; // six tones then, eight now
    const uint32_t h = mix32(uid ^ 0x2545F491u);
    Look l;
    l.skin       = kSkin[r.skin < 6 ? r.skin : 1][h & 1u];
    l.hair_color = r.hair_color < 6 ? r.hair_color : (r.skin >= 3 ? uint8_t{ HC_BLACK } : uint8_t{ HC_BROWN });
    l.hair_style = r.hair_color == 6 ? uint8_t{ HS_BALD } : kStyle[r.hair_style < 6 ? r.hair_style : 1];
    if (l.hair_style == HS_SHORT && (h >> 4) % 100u < 38u) l.hair_style = HS_QUIFF;
    if (l.hair_style == HS_AFRO && (h >> 4) % 100u < 60u) l.hair_style = HS_CURLY;
    static constexpr uint8_t kBeard[BD_COUNT] = { 44, 24, 1, 6, 23, 2 };
    l.beard       = looks::pick(h >> 12, kBeard);
    l.beard_color = l.hair_color == HC_BLOND && (h & 2u) ? uint8_t{ HC_LIGHT } : l.hair_color;
    l.nudge       = hash01(uid) * 2.0f - 1.0f;
    return l;
}

// Height and weight to one of the sixteen figures. A man of whom nobody knows them (the
// database says 180 cm and 75 or 76 kg for half of its players) is given a little of his own.
inline uint8_t build_of(int cm, int kg, uint32_t uid, bool keeper) {
    const uint32_t h = mix32(uid ^ 0x7F4A7C15u);
    if (cm < 150 || (cm == 180 && kg >= 74 && kg <= 76)) {
        static constexpr int8_t kTall[8] = { -1, -1, 0, 0, 0, 0, 1, 1 };
        static constexpr uint8_t kWide[8] = { 0, 0, 1, 1, 1, 1, 1, 2 };
        return static_cast<uint8_t>(build_index(kTall[h & 7u] + (keeper ? 1 : 0), kWide[(h >> 3) & 7u]));
    }
    const int   tall = cm <= 172 ? -2 : (cm <= 176 ? -1 : (cm <= 183 ? 0 : (cm <= 189 ? 1 : (cm <= 196 ? 2 : 3))));
    const float m = static_cast<float>(cm) * 0.01f, bmi = kg >= 45 ? static_cast<float>(kg) / (m * m) : 22.8f;
    return static_cast<uint8_t>(build_index(tall, bmi < 21.7f ? 0 : (bmi < 24.3f ? 1 : 2)));
}

struct WhoIs { uint32_t uid = 0, nation = 0, nation2 = 0; int cm = 0, kg = 0; bool keeper = false; };

// A look that was made up, for a match before 2005: no quiffs, buns and mohawks, no full beards.
inline void old_school(Look& l) {
    if (l.hair_style == HS_QUIFF) l.hair_style = l.nudge > 0.0f ? uint8_t{ HS_CURTAIN } : uint8_t{ HS_SHORT };
    if (l.hair_style == HS_BUN) l.hair_style = HS_MEDIUM;
    if (l.hair_style == HS_MOHAWK) l.hair_style = HS_SPIKY;
    if (l.beard >= BD_FULL) l.beard = BD_STUBBLE;
}

// The one way to a look, for the men on the pitch and on the bench alike. `then` is the table of
// the season and only given for matches up to 2014: who is in it looks as he did then, who is not as
// he does in `traits`, and whom neither knows gets the look of a countryman of that time. For the
// years before 2005 there is neither a table of today nor the old cache: nobody wears a haircut that
// had not been thought of. `kept` is the table of the years in which a career began: it is asked last.
inline Look look_of(const WhoIs& w, const TraitTable* traits, const AppearanceCache* cache, const TraitTable* then = nullptr, const TraitTable* kept = nullptr) {
    const Traits* t = traits ? traits->find(w.uid) : nullptr;
    const Traits* o = then ? then->find(w.uid) : (kept ? kept->find(w.uid) : nullptr);
    Look          l;
    const Traits* own = t && t->seen() ? t : nullptr;
    const Traits* old = o && o->seen() ? o : nullptr;
    const Traits* past = then && kept ? kept->find(w.uid) : nullptr; // he has played on since those years
    const Traits* face = then ? (old ? old : (own ? own : (past && past->seen() ? past : nullptr))) : (own ? own : old);
    if (!face && !(cache && cache->find(w.uid))) {
        const uint32_t h = mix32(w.uid ^ 0x9E3779B9u);
        const bool     other = w.nation2 != 0u && w.nation2 != w.nation && h % 100u < 40u;
        for (const TraitTable* deck : { then, traits }) {
            if (!deck || face) continue;
            face = deck->deal(other ? w.nation2 : w.nation, h >> 8);
            if (!face) face = deck->deal(w.nation, h >> 8);
        }
    }
    if (face) {
        l.skin = face->skin(); l.hair_color = face->hair_color(); l.hair_style = face->hair_style(); l.beard = face->beard(); l.beard_color = face->beard_color(); l.band = face->band();
        l.nudge = hash01(w.uid) * 2.0f - 1.0f;
    } else {
        l = to_look(resolve_raw_look(w.uid, w.nation, w.nation2, cache), w.uid);
        if (then && !traits) old_school(l);
    }
    // What the game itself says comes first; 180 cm and 76 kg is what is sent when it knows nothing.
    int cm = w.cm, kg = w.kg;
    if (cm < 150 || (cm == 180 && kg >= 74 && kg <= 76)) {
        const Traits* first = then ? o : t; const Traits* next = then ? t : o;
        if (first && first->cm()) { cm = first->cm(); kg = first->kg(); }
        else if (next && next->cm()) { cm = next->cm(); kg = next->kg(); }
    } else if (then && kg == 75 && (cm >= 185 || cm < 175)) kg = o && o->kg() && std::abs(o->cm() - cm) <= 5 ? o->kg() : 0; // the databases of those years write 75 kg when they know the height alone
    l.build = build_of(cm, kg, w.uid, w.keeper);
    return l;
}

} // namespace px
