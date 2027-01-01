// =============================================================================
// Module 50: Season speed-up (holiday and "Continue")
// =============================================================================
// Switches and shared state: season_speed_cfg.h. What a sampling profile of holiday weeks showed outside the match
// engine, and what is done about it here:
//
//   1. The main loop (0x00C68A50) sleeps 20 ms after every pass in which no manager asks for an earlier call. GAME
//      itself lets three passes go by between two steps of the clock, so a game day has about 60 such sleeps, a full
//      second, while the next step is already due. With season_no_idle_wait=1 those passes follow each other at once.
//      Their number and order do not change, and window messages are still handled in every pass.
//
//   2. MEDIA_COMMENT_MANAGER answers "how many days ago was the last comment of this kind about this person"
//      (0x00701450) by walking all comments from the newest to the oldest, 27,000 times a day over 5,000..10,000
//      entries. With season_comment_index=1 the entries are linked by person. Entries are never edited after they
//      were made, the list only grows or is cleared, and the index checks the list before every answer.
//
//   3. The AI transfer search asks the cheap question that turns most candidates down after the expensive ones. With
//      season_shortlist_filter=1 it comes first. Random numbers are drawn for the same candidates in the same order.
#pragma once

#include <windows.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// -----------------------------------------------------------------------------
// 1. Passes of the main loop
// -----------------------------------------------------------------------------
static constexpr uintptr_t VA_SEASON_GAME       = 0x0131F708u; // GAME: +0x90 the clock is running, +0xAC it has to wait
static constexpr uintptr_t VA_SEASON_LOOP_PASS  = 0x00C64470u; // int __cdecl(): one pass over all managers -> ms until the next
static constexpr uintptr_t VA_SEASON_LOOP_WAIT  = 0x00C68AE4u; // mov ebx, [MsgWaitForMultipleObjectsEx], once at the start
static constexpr uintptr_t VA_SEASON_WAIT_IAT   = 0x00E31200u;
static constexpr DWORD     SEASON_PASS_DELAY_MS = 20;          // what 0x00C64470 returns when nobody asked for less

using SeasonPassFn = int (__cdecl*)();
using SeasonWaitFn = DWORD (WINAPI*)(DWORD, const HANDLE*, DWORD, DWORD, DWORD);
static SeasonPassFn g_season_orig_pass = nullptr;
static uint32_t     g_season_waits_skipped = 0;
static uint32_t     g_season_dropped = 0, g_season_drawn = 0; // candidates turned down early, numbers drawn for them

static bool season_clock_is_running(const uint8_t* game) {
    return game[0x90] != 0u && game[0xACu] == 0u;
}

static DWORD season_wait_ms(DWORD ms, const uint8_t* game) {
    return ms == SEASON_PASS_DELAY_MS && season_clock_is_running(game) ? 0u : ms;
}

static DWORD WINAPI season_main_loop_wait(DWORD n, const HANDLE* handles, DWORD ms, DWORD mask, DWORD flags) {
    const DWORD use = season_wait_ms(ms, reinterpret_cast<const uint8_t*>(VA_SEASON_GAME));
    if (use != ms) ++g_season_waits_skipped;
    return (*reinterpret_cast<SeasonWaitFn*>(VA_SEASON_WAIT_IAT))(n, handles, use, mask, flags);
}

static void season_log_compare(const SeasonCompare& c, int mode) {
    if (mode == 2 && c.calls) log_newgame_diag("SEASON_COMPARE %s: %u compared, %u different", c.name, c.calls, c.diffs);
}

static int __cdecl hook_season_loop_pass() {
    ++g_season_step;
    static uint32_t last_date = 0u;
    const uint32_t date = *reinterpret_cast<const uint32_t*>(0x014EAB38u); // day of the year, year
    if (date != last_date) { // once per game day: the running result of the compare modes
        last_date = date;
        season_log_compare(g_season_cmp_squad,   g_season_cfg.squad_cache);
        season_log_compare(g_season_cmp_comment, g_season_cfg.comment_index);
        season_log_compare(g_season_cmp_filter,  g_season_cfg.shortlist_filter);
        season_log_compare(g_season_cmp_listed,  g_season_cfg.shortlist_filter);
        if (g_season_cfg.shortlist_filter == 2) {
            log_newgame_diag("SEASON_COMPARE shortlist_filter: %u players turned down early, a random number drawn for %u of them",
                             g_season_dropped, g_season_drawn);
        }
    }
    return g_season_orig_pass();
}

// -----------------------------------------------------------------------------
// 2. Last press comment about a person
// -----------------------------------------------------------------------------
static constexpr uintptr_t VA_SEASON_LAST_COMMENT = 0x00701450u; // int16 __thiscall(manager, person, kind) -> days
static constexpr uintptr_t VA_SEASON_DAYS_SINCE   = 0x00C56210u; // int __thiscall(date, earlier date)
static constexpr uintptr_t VA_SEASON_TODAY        = 0x014EAB34u;
static constexpr int32_t   SEASON_NO_COMMENT      = 0x1F4;       // "500 days": the game's answer for "never"

struct SeasonComment {      // MEDIA_COMMENT_HISTORY, 0x34 bytes
    int32_t     number;
    int32_t     topic;      // index into the manager's list of topics, -1 = none
    const void* who[2];
    uint8_t     pad[0x18];
    uint8_t     date[8];    // +0x28
};
static_assert(offsetof(SeasonComment, date) == 0x28, "MEDIA_COMMENT_HISTORY layout");

// entries[i]: the comment the index knows as number i. Every comment hangs in the chains of its one or two persons,
// newest first; a link is 2 * i + side.
struct SeasonCommentIndex {
    static constexpr uint32_t SLOTS = 65536u; // open addressing by person
    struct Slot { const void* who; int32_t newest; };

    Slot*                 slots;
    const SeasonComment** entries;
    int32_t*              older;
    int32_t               cap;
    int32_t               count;
    uint32_t              persons;
    uint32_t              step;
    uint32_t              game;
    const void*           list;
    uint32_t              rebuilds;
    uint32_t              full_game; // this game has more persons than the table takes

    static uint32_t hash(const void* who) {
        return (static_cast<uint32_t>(reinterpret_cast<uintptr_t>(who)) * 2654435761u) >> 16;
    }

    Slot& slot_of(const void* who) {
        uint32_t h = hash(who);
        while (slots[h].who && slots[h].who != who) h = (h + 1u) & (SLOTS - 1u);
        return slots[h];
    }

    bool reserve(int32_t n) {
        if (!slots) slots = static_cast<Slot*>(VirtualAlloc(nullptr, SLOTS * sizeof(Slot), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
        if (!slots) return false;
        if (n <= cap) return true;
        const int32_t want = n + n / 2 + 4096;
        auto* mem = static_cast<uint8_t*>(VirtualAlloc(nullptr, static_cast<size_t>(want) * (sizeof(void*) + 2u * sizeof(int32_t)),
                                                       MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
        if (!mem) return false;
        if (entries) VirtualFree(entries, 0, MEM_RELEASE);
        entries = reinterpret_cast<const SeasonComment**>(mem);
        older   = reinterpret_cast<int32_t*>(mem + static_cast<size_t>(want) * sizeof(void*));
        cap     = want;
        forget();
        return true;
    }

    void forget() {
        if (slots) memset(slots, 0, SLOTS * sizeof(Slot));
        count   = 0;
        persons = 0u;
        ++rebuilds;
    }

    bool link(const void* who, int32_t link_no) {
        older[link_no] = -1;
        if (!who) return true;
        Slot& s = slot_of(who);
        if (!s.who) {
            if (persons >= SLOTS / 4u * 3u) return false; // never fill the table: a search ends at a free slot
            ++persons;
            s.who    = who;
            s.newest = -1;
        }
        older[link_no] = s.newest;
        s.newest = link_no;
        return true;
    }

    // Brings the index in line with the list. false = it cannot be used.
    bool follow(const SeasonComment* const* data, int32_t n, uint32_t now_step, uint32_t now_game) {
        if (n < 0 || n > 4000000 || (n > 0 && !data) || full_game == now_game) return false;
        const bool quick = now_step == step && now_game == game && data == list && n >= count &&
                           (count == 0 || (entries[0] == data[0] && entries[count - 1] == data[count - 1]));
        if (!quick) {
            const bool same = now_game == game && n >= count &&
                              (count == 0 || memcmp(entries, data, static_cast<size_t>(count) * sizeof(void*)) == 0);
            if (!same && persons) forget();
            if (!same) count = 0;
            step = now_step;
            game = now_game;
            list = data;
        }
        if ((n > cap || !slots) && !reserve(n)) return false;
        for (int32_t i = count; i < n; ++i) {
            const SeasonComment* c = data[i];
            entries[i] = c;
            const void* a = c ? c->who[0] : nullptr;
            const void* b = c ? c->who[1] : nullptr;
            if (!link(a, 2 * i) || !link(b != a ? b : nullptr, 2 * i + 1)) {
                full_game = now_game;
                forget();
                return false;
            }
            count = i + 1;
        }
        return true;
    }
};
static SeasonCommentIndex g_season_comments = {};

using SeasonLastCommentFn = int32_t (__thiscall*)(void* manager, const void* who, uint32_t kind);
using SeasonDaysSinceFn   = int32_t (__thiscall*)(const void* date, const void* earlier);
using SeasonArrayAtFn     = const uint8_t* (__thiscall*)(const void* array, int32_t i);
static SeasonLastCommentFn g_season_orig_last_comment = nullptr;
static SeasonDaysSinceFn   g_season_days_since = reinterpret_cast<SeasonDaysSinceFn>(VA_SEASON_DAYS_SINCE); // tests replace it

static bool season_last_comment(const uint8_t* manager, const void* who, uint8_t kind, int32_t* days) {
    *days = SEASON_NO_COMMENT;
    if (!who || kind == 0u) return true;
    const auto* data = *reinterpret_cast<const SeasonComment* const* const*>(manager + 0x0C);
    const int32_t n  = *reinterpret_cast<const int32_t*>(manager + 0x10);
    SeasonCommentIndex& ix = g_season_comments;
    if (!ix.follow(data, n, g_season_step, g_season_game)) return false;
    const SeasonCommentIndex::Slot& s = ix.slot_of(who);
    if (!s.who) return true;
    const uint8_t* topics = manager + 0x38;
    const auto topic_at = reinterpret_cast<SeasonArrayAtFn>((*reinterpret_cast<void* const* const*>(topics))[10]);
    for (int32_t k = s.newest; k >= 0; k = ix.older[k]) {
        const SeasonComment* c = ix.entries[k >> 1];
        if (c->topic <= -1) continue;
        const uint8_t* topic = topic_at(topics, c->topic);
        if (!topic || topic[0x14] != kind) continue;
        *days = static_cast<int16_t>(g_season_days_since(reinterpret_cast<const void*>(VA_SEASON_TODAY), c->date));
        return true;
    }
    return true;
}

static int32_t __fastcall hook_season_last_comment(void* manager, void* /*edx*/, const void* who, uint32_t kind) {
    int32_t days = 0;
    const bool ok = season_last_comment(static_cast<const uint8_t*>(manager), who, static_cast<uint8_t>(kind), &days);
    if (ok && g_season_cfg.comment_index == 1) return days;
    const int32_t walked = static_cast<int16_t>(g_season_orig_last_comment(manager, who, kind));
    if (ok && g_season_cfg.comment_index == 2 && !season_compare(g_season_cmp_comment, walked == days)) {
        log_newgame_diag("SEASON_COMPARE comment_index: person=%p kind=%u walk=%d index=%d", who,
                         static_cast<unsigned>(kind & 0xFFu), walked, days);
    }
    return walked;
}

// -----------------------------------------------------------------------------
// 3. Candidates of the AI transfer search
// -----------------------------------------------------------------------------
// SHORTLIST_MAN::get_playing_staff_for_position (0x004179C0) judges some millions of candidates a day for about 80 clubs.
// Seven out of eight fail the question "does the club want him" (0x00A2B8C0), but it comes late: before it the game works
// out the player's reputation in the manager's eyes, his nationality, his injuries and his bans.
//
// Nothing before that question changes any data. The only trace a rejected candidate leaves is one number drawn from the
// job's own generator (0x00417E64, rand(50)), and only if he is a foreigner who gets that far. So the judge asks the question
// first, and for a rejected player it draws exactly the number the game would have drawn, at the same place in the order.
// Everybody else goes to the game untouched.
static constexpr uintptr_t VA_SEASON_RAND       = 0x00C4E1F0u; // int __thiscall(generator, n): one number per call
static constexpr uintptr_t VA_SEASON_REP_SEEN   = 0x00A25B60u; // int16 __thiscall(person, manager person, 1)
static constexpr uintptr_t VA_SEASON_TEAM_NAT2  = 0x00A18D10u;
static constexpr uintptr_t VA_SEASON_YEAR       = 0x014EAB3Au;
static constexpr int32_t   SEASON_RAND_LEFT     = 8 + 0x9C0;   // numbers left before the generator refills (to 625)

struct SeasonSearch { // what stays the same while one position is searched for one club
    bool                   valid;
    bool                   no_foreign;
    int32_t                team_rep;
    int32_t                club_uid;
    const uint8_t*         team;
    const uint8_t*         club;
    const uint8_t*         team0;
    const uint8_t*         nat1;
    const uint8_t*         nat2;
    const uint8_t*         manager; // PERSON interface, may be null
    uint8_t*               random;
    HoistedClubInterestV54 hc;
    TmHoardClub            hoard;
    TmSquadProfile         squad;   // own copy: the table of profiles may give the slot to another club meanwhile
};
static SeasonSearch g_season_search = {};

static uint8_t season_nation_fallback(void* person, void* nation, uint8_t f1, uint8_t f2) {
    return g_orig_person_is_foreign_nat ? g_orig_person_is_foreign_nat(person, nation, f1, f2) : 1u;
}

static void season_start_search(SeasonSearch& s, const uint8_t* frame) {
    s = {};
    s.team = *reinterpret_cast<const uint8_t* const*>(frame + 0xD8);
    s.club = *reinterpret_cast<const uint8_t* const*>(frame + 0x1C);
    uint8_t* job = *reinterpret_cast<uint8_t* const*>(frame + 0x38);
    if (!s.team || !s.club || !job) return;
    s.hc = perf_hoist_club_interest_v54(s.club, 0x0049A540u, [](void* tm) -> void* { return hook_team_get_nation(tm); },
                                        [](void* tm) -> void* { return reinterpret_cast<void* (__thiscall*)(void*)>(VA_SEASON_TEAM_NAT2)(tm); });
    if (!s.hc.valid) return;
    s.no_foreign = frame[0xF0] != 0u;
    s.team_rep   = *reinterpret_cast<const int16_t*>(s.team + 0x6C);
    s.team0      = s.hc.team0;
    if (s.team0) {
        s.nat1 = reinterpret_cast<const uint8_t*>(hook_team_get_nation(const_cast<uint8_t*>(s.team0)));
        s.nat2 = reinterpret_cast<const uint8_t*>(reinterpret_cast<void* (__thiscall*)(const void*)>(VA_SEASON_TEAM_NAT2)(s.team0));
        const uint8_t* club = *reinterpret_cast<const uint8_t* const*>(s.team0 + 0x38);
        s.club_uid = club ? perf_get_uid_fast_v51(club) : 0;
    }
    if (const uint8_t* m = *reinterpret_cast<const uint8_t* const*>(frame + 0x4C)) { // NON_PLAYER -> its PERSON interface
        s.manager = m + 4 + (*reinterpret_cast<const int32_t* const*>(m + 4))[1];
    }
    if (g_season_cfg.squad_cache == 1) { // the squad check's club side as well, if its switch is on
        struct Ask { const void* club; TmHoardClub* out; } ask{ s.club, &s.hoard };
        if (!run_guarded_call([](void* a) { tm_hoard_prepare_club(static_cast<Ask*>(a)->club, static_cast<Ask*>(a)->out); }, &ask)) return;
        if (s.hoard.squad) {
            s.squad = *s.hoard.squad;
            s.hoard.squad = &s.squad;
        }
    }
    s.random = job + 0x3780;
    s.valid  = true;
}

// Same answer as hook_fast_person_is_foreign_club(person, club, 1, 1), with the club's side prepared. For a player with
// one nationality the day's index already holds the answer per nation.
static bool season_is_foreign(const SeasonSearch& s, const SeasonCandidate& c) {
    if (!s.team0) return false;
    if (c.query->hc_person_forgn_ok && (c.flat->flags & (BPF_FLAG_FALLBACK | BPF_FLAG_HAS_DUAL_NAT)) == 0u) {
        const uint8_t* others = *reinterpret_cast<const uint8_t* const*>(c.p - 0x34);
        const uint16_t slot   = c.flat->pnat_slot;
        if ((!others || others[8] == 0u) && c.index->nats[slot].pnat == *reinterpret_cast<const uint8_t* const*>(c.p - 0xAC)) {
            return ((c.query->nat_forgn_p[slot >> 6] >> (slot & 63u)) & 1ull) != 0ull;
        }
    }
    if (s.club_uid != 0x210B9 && s.club_uid != 0x55DBCD && s.nat1 &&
        perf_person_is_foreign_for_nation_core_v53(c.person, s.nat1, 1u, 1u, &season_nation_fallback) == 0u) return false;
    if (s.nat2 && s.nat2 != s.nat1 &&
        perf_person_is_foreign_for_nation_core_v53(c.person, s.nat2, 1u, 1u, &season_nation_fallback) == 0u) return false;
    return true;
}

// Would the game have drawn a number for this rejected foreigner? (0x00417CEF .. 0x00417E64) All conditions have to hold
// and none of them changes anything, so the cheap ones come first here.
static bool season_draws_number(const SeasonSearch& s, const SeasonCandidate& c) {
    const uint8_t* p  = c.p;
    const int32_t rep = *reinterpret_cast<const int16_t*>(c.player + 0x10);
    if (rep > 7000) return false;
    if (4 * s.team_rep < 5 * rep && *reinterpret_cast<const int16_t*>(c.player + 0x14) > 75) { // rep > 0.8 * team_rep
        // Too good to be a gamble if his reputation and the one the manager sees exceed 6000. What the manager sees is one of
        // the three reputations or the mean of two of them, so the smallest and the largest usually decide already.
        const int32_t a = *reinterpret_cast<const int16_t*>(c.player + 0x0E), b = *reinterpret_cast<const int16_t*>(c.player + 0x12);
        const int32_t lo = a < b ? (a < rep ? a : rep) : (b < rep ? b : rep);
        const int32_t hi = a > b ? (a > rep ? a : rep) : (b > rep ? b : rep);
        if (rep + lo > 6000) return false;
        if (rep + hi > 6000) {
            using RepSeenFn = int32_t (__thiscall*)(const void* person, const void* manager, uint32_t flag);
            if (rep + static_cast<int16_t>(reinterpret_cast<RepSeenFn>(VA_SEASON_REP_SEEN)(c.person, s.manager, 1u)) > 6000) return false;
        }
    }
    void* club_team = perf_person_get_club_team_core_v50(p, 0x0049A540u);
    if (club_team == s.team) return false;
    // Did he join his club only recently?
    const int32_t days = g_season_days_since(reinterpret_cast<const void*>(VA_SEASON_TODAY), p - 0x84);
    if (!club_team || days >= (127 + 15) * 10) return true;
    const uint8_t* details = *reinterpret_cast<const uint8_t* const*>(p - 0x38);
    const int32_t loyalty  = details ? static_cast<int32_t>(*reinterpret_cast<const int8_t*>(details + 0x1E)) : 0;
    if (days >= (loyalty + 15) * 10) return true;
    const uint8_t* nat = reinterpret_cast<const uint8_t*>(hook_team_get_nation(club_team));
    return !nat || (days >= 30 && *reinterpret_cast<const uint16_t*>(VA_SEASON_YEAR) == 2005u && perf_get_uid_fast_v51(nat) == 0x59B);
}

// Compare mode: what the judge said about the player the game is judging right now.
struct SeasonVerdict {
    bool           open;
    bool           drop;
    bool           draw;
    const uint8_t* player;
    int32_t        left;       // numbers left in the generator
    uint32_t       found[7];   // the loop's best two candidates so far
};
static SeasonVerdict g_season_verdict = {};

static void season_read_found(const uint8_t* frame, uint32_t out[7]) {
    static const uint16_t at[7] = { 0x6C, 0x78, 0x88, 0x98, 0xA0, 0xA8, 0x20 }; // 0x23 is the last byte of 0x20
    for (int i = 0; i < 7; ++i) memcpy(&out[i], frame + at[i], 4);
    out[6] &= 0xFF000000u;
}

static void season_check_verdict(const uint8_t* frame) {
    SeasonVerdict& v = g_season_verdict;
    if (!v.open) return;
    v.open = false;
    if (!v.drop) return;
    const int32_t left = *reinterpret_cast<const int32_t*>(g_season_search.random + SEASON_RAND_LEFT);
    const int32_t want = !v.draw ? v.left : (v.left >= 1 ? v.left - 1 : 0x270);
    uint32_t found[7];
    season_read_found(frame, found);
    const bool wanted = g_season_asked.player == v.player && g_season_asked.answer != 0u;
    const bool same   = left == want && !wanted && memcmp(found, v.found, sizeof(found)) == 0;
    if (!season_compare(g_season_cmp_filter, same)) {
        log_newgame_diag("SEASON_COMPARE shortlist_filter: player=%p club=%p generator %d -> %d (expected %d), club wants him=%d, result changed=%d",
                         v.player, g_season_search.club, v.left, left, want, wanted ? 1 : 0, memcmp(found, v.found, sizeof(found)) != 0 ? 1 : 0);
    }
}

static void season_enter_candidates(uint8_t* frame) {
    if (*reinterpret_cast<const int32_t*>(frame + 0x68) == 0) { // first candidate: another search begins
        g_season_verdict.open = false;
        season_start_search(g_season_search, frame);
    } else if (g_season_cfg.shortlist_filter == 2) {
        season_check_verdict(frame);
    }
    g_season_wanted.player = nullptr;
}

static bool season_judge_candidate(const SeasonCandidate& c) {
    SeasonSearch& s = g_season_search;
    if (!s.valid) return false;
    using PlayerIsListedFn = uint8_t (__thiscall*)(const void*);
    uint8_t wants = perf_club_wants_player_lazy_v60(s.hc, c.p, c.player, reinterpret_cast<const uint8_t*>(VA_SEASON_TODAY),
                                                    [](void* tm) -> void* { return hook_team_get_nation(tm); },
                                                    [](void* pl) -> bool { return reinterpret_cast<PlayerIsListedFn>(0x00A447F0u)(pl) != 0u; });
    if (g_season_cfg.squad_cache == 1 && g_tm_cfg.enabled) {
        int ca = 0, eff_pa = 0;
        if (tm_hoard_may_change(c.player, wants, &ca, &eff_pa)) wants = tm_hoard_decide(s.hoard, c.player, wants, ca, eff_pa);
    } else {
        wants = transfer_market_post_club_wants_player(s.club, c.player, wants);
    }
    const bool drop = wants == 0u;
    const bool draw = drop && !s.no_foreign && season_is_foreign(s, c) && season_draws_number(s, c);
    if (drop) ++g_season_dropped;
    if (draw) ++g_season_drawn;
    if (g_season_cfg.shortlist_filter == 2) { // the game decides, season_check_verdict looks at what it did
        SeasonVerdict& v = g_season_verdict;
        v.open = true;
        v.drop = drop;
        v.draw = draw;
        v.player = c.player;
        v.left = *reinterpret_cast<const int32_t*>(s.random + SEASON_RAND_LEFT);
        season_read_found(c.frame, v.found);
        g_season_asked.player = nullptr;
        return false;
    }
    if (!drop) {
        g_season_wanted = { s.club, c.player, wants };
        return false;
    }
    if (draw) reinterpret_cast<int32_t (__thiscall*)(void*, int32_t)>(VA_SEASON_RAND)(s.random, 50);
    return true;
}

// -----------------------------------------------------------------------------
// 4. Installation
// -----------------------------------------------------------------------------
static bool season_install_wait() {
    static const uint8_t expect[6] = { 0x8B, 0x1D, 0x00, 0x12, 0xE3, 0x00 }; // mov ebx, dword ptr [0x00E31200]
    if (!verify_bytes(VA_SEASON_LOOP_WAIT, expect, sizeof(expect))) return false;
    uint8_t patch[6] = { 0xBB, 0, 0, 0, 0, 0x90 };                           // mov ebx, season_main_loop_wait; nop
    const uint32_t to = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&season_main_loop_wait));
    memcpy(patch + 1, &to, 4);
    return patch_code_bytes(VA_SEASON_LOOP_WAIT, patch, sizeof(patch));
}

static void install_season_speed_hooks() {
    const SeasonSpeedConfig want = g_season_cfg;
    if (!want.squad_cache && !want.no_idle_wait && !want.comment_index && !want.staff_scan && !want.shortlist_filter) {
        log_newgame_diag("SeasonSpeed (Module 50): off");
        return;
    }
    static const uint8_t b_pass[6]    = { 0x8B, 0x0D, 0xC8, 0xDB, 0x4E, 0x01 };
    static const uint8_t b_comment[6] = { 0x64, 0xA1, 0x00, 0x00, 0x00, 0x00 };
    if (want.squad_cache || want.comment_index || want.shortlist_filter == 2) { // pass counter, and the daily compare line
        g_season_orig_pass = reinterpret_cast<SeasonPassFn>(
            install_hook(VA_SEASON_LOOP_PASS, b_pass, sizeof(b_pass), reinterpret_cast<void*>(&hook_season_loop_pass), true));
        if (!g_season_orig_pass) g_season_cfg.squad_cache = g_season_cfg.comment_index = 0;
    }
    if (g_season_cfg.comment_index) {
        g_season_orig_last_comment = reinterpret_cast<SeasonLastCommentFn>(
            install_hook(VA_SEASON_LAST_COMMENT, b_comment, sizeof(b_comment), reinterpret_cast<void*>(&hook_season_last_comment), true));
        if (!g_season_orig_last_comment) g_season_cfg.comment_index = 0;
    }
    if (g_season_cfg.no_idle_wait && !season_install_wait()) g_season_cfg.no_idle_wait = 0;
    if (g_season_cfg.shortlist_filter) { // lives inside the mod's own candidate loop and its club-wants hook
        if (g_speedup_fast_ai_transfer_scan && g_speedup_fast_ai_bucket_index && g_speedup_fast_club_wants_player && g_orig_club_wants_player) {
            g_season_enter = &season_enter_candidates;
            g_season_judge = &season_judge_candidate;
        } else {
            g_season_cfg.shortlist_filter = 0;
        }
    }
    const bool ok = memcmp(&want, &g_season_cfg, sizeof(want)) == 0;
    log_newgame_diag("SeasonSpeed (Module 50): squad_cache=%d no_idle_wait=%d comment_index=%d staff_scan=%d shortlist_filter=%d%s",
                     g_season_cfg.squad_cache, g_season_cfg.no_idle_wait, g_season_cfg.comment_index, g_season_cfg.staff_scan,
                     g_season_cfg.shortlist_filter, ok ? "" : " (the rest NOT INSTALLED: unexpected code bytes or a switch it needs is off)");
}

// -----------------------------------------------------------------------------
// 5. Tests (run_x86_tests.exe; the compare modes check the same against the running game)
// -----------------------------------------------------------------------------
static uint32_t g_season_test_rng = 1u;
static uint32_t season_test_rand(uint32_t n) { // 0 .. n - 1
    g_season_test_rng = g_season_test_rng * 1664525u + 1013904223u;
    return static_cast<uint32_t>((static_cast<uint64_t>(g_season_test_rng) * n) >> 32);
}

// Squad profile against the walk over the squad: same answer for random squads, also when they change within a pass.
extern "C" __declspec(dllexport) int __cdecl fm2006_test_season_squad_profile(double* out_m) {
    struct Player { alignas(16) uint8_t buf[0x300]; };
    static Player pl[260];
    static uint8_t ratings[260][0x40];
    static void* squad[64];
    static uint8_t club_mem[6][0x200], team_mem[6][0x100];
    static void* teams[6][1];
    static void* step_vt[16];
    const TransferMarketConfig saved_tm = g_tm_cfg;
    const SeasonSpeedConfig saved_cfg = g_season_cfg;
    g_tm_cfg.enabled = g_tm_cfg.anti_hoarding = g_tm_cfg.youth_loans = true;
    g_season_test_rng = 50u;
    step_vt[10] = reinterpret_cast<void*>(VA_STEP_ARR_AT_FAST);

    uint32_t bucket_diffs = 0u;
    for (int i = 0; i < 260; ++i) {
        uint8_t* b = pl[i].buf;
        const bool np = season_test_rand(8u) == 0u; // also a player who is a coach
        static int32_t vb_pl[2], vb_np[2];
        vb_pl[1] = 0xC8; vb_np[1] = 0x110;
        *reinterpret_cast<uintptr_t*>(b) = np ? VA_TM_VT_ACTUAL_PL_NP : VA_TM_VT_ACTUAL_PLAYER;
        *reinterpret_cast<int32_t**>(b + 4) = np ? vb_np : vb_pl;
        uint8_t* iface = b + 4 + (np ? 0x110 : 0xC8);
        *reinterpret_cast<uintptr_t*>(iface) = np ? VA_TM_VT_ACTUAL_PLNP_PER : VA_TM_VT_ACTUAL_PL_PERS;
        *reinterpret_cast<int32_t*>(iface - 4) = 0;
        const int ca = 60 + static_cast<int>(season_test_rand(130u));
        *reinterpret_cast<int16_t*>(b + 0x14) = static_cast<int16_t>(ca);
        *reinterpret_cast<int16_t*>(b + 0x16) = static_cast<int16_t>(season_test_rand(5u) ? ca + static_cast<int>(season_test_rand(40u))
                                                                                          : -10 + static_cast<int>(season_test_rand(5u)));
        uint8_t* p = iface + 0x100;
        *reinterpret_cast<uint16_t*>(p - 0xB8) = static_cast<uint16_t>(season_test_rand(366u));
        *reinterpret_cast<uint16_t*>(p - 0xB6) = static_cast<uint16_t>(1985u + season_test_rand(24u));
        *reinterpret_cast<uint8_t**>(b + 0xAC) = season_test_rand(40u) ? ratings[i] : nullptr;
        const uint32_t top = 1u + season_test_rand(20u);
        for (int k = 0; k < 0x40; ++k) ratings[i][k] = static_cast<uint8_t>(season_test_rand(6u) ? season_test_rand(top) : 200u);
        for (int k = 0; k < 15; ++k) ratings[i][0x1C + k] = static_cast<uint8_t>(season_test_rand(30u) ? season_test_rand(top) : 0u);
    }
    for (int r = 0; r < 200000; ++r) {
        uint8_t* pos = ratings[0] + 0x1C;
        const uint32_t top = 1u + season_test_rand(r & 1 ? 21u : 255u);
        for (int k = 0; k < 16; ++k) pos[k] = static_cast<uint8_t>(season_test_rand(top));
        *reinterpret_cast<uint8_t**>(pl[0].buf + 0xAC) = ratings[0];
        if (tm_primary_bucket_sse2(pl[0].buf) != tm_read_player_primary_bucket_raw(pl[0].buf)) ++bucket_diffs;
    }

    uint32_t pairs = 0u, diffs = 0u, blocked = 0u, promoted = 0u;
    for (int round = 0; round < 400; ++round) {
        const int c = static_cast<int>(season_test_rand(6u));
        uint8_t* club = club_mem[c];
        uint8_t* team = team_mem[c];
        *reinterpret_cast<uintptr_t*>(club) = VA_TM_VT_CLUB;
        club[0x6C] = 1;
        teams[c][0] = team;
        *reinterpret_cast<void***>(club + 0x64) = step_vt;
        *reinterpret_cast<void***>(club + 0x68) = teams[c];
        *reinterpret_cast<int16_t*>(team + 0x6C) = static_cast<int16_t>(season_test_rand(3u) ? 5000 : 8000);
        team[0x52] = season_test_rand(12u) ? 0u : 1u;
        const int n = static_cast<int>(season_test_rand(10u) ? 14u + season_test_rand(45u) : season_test_rand(14u));
        for (int i = 0; i < 64; ++i) {
            uint8_t* b = pl[season_test_rand(260u)].buf;
            const bool np = *reinterpret_cast<uintptr_t*>(b) == VA_TM_VT_ACTUAL_PL_NP;
            squad[i] = season_test_rand(25u) == 0u ? nullptr : (season_test_rand(2u) ? b : b + 4 + (np ? 0x110 : 0xC8));
        }
        *reinterpret_cast<void***>(team + 0x80) = step_vt;
        *reinterpret_cast<void***>(team + 0x84) = squad;
        *reinterpret_cast<int32_t*>(team + 0x88) = n;
        if (round & 1) ++g_season_step; // every other squad arrives inside the same pass
        for (int q = 0; q < 400; ++q) {
            if (q == 200 && n > 15) squad[season_test_rand(static_cast<uint32_t>(n))] = pl[season_test_rand(260u)].buf; // a transfer
            const void* who = pl[season_test_rand(260u)].buf;
            const uint8_t orc = season_test_rand(4u) ? 1u : 0u;
            TmClubWantsCtx a{ club, who, orc, orc }, b{ club, who, orc, orc };
            tm_club_wants_post_inner(&a);
            tm_club_wants_post_profile_inner(&b);
            ++pairs;
            if (a.out_rc != b.out_rc) ++diffs;
            if (orc && !a.out_rc) ++blocked;
            if (!orc && a.out_rc) ++promoted;
        }
    }
    // The switch itself: 0 and 1 go through the same entry and agree, 2 counts what it compared.
    g_season_cmp_squad.calls = g_season_cmp_squad.diffs = 0u;
    uint32_t entry_diffs = 0u;
    for (int q = 0; q < 3000; ++q) {
        const void* who = pl[season_test_rand(260u)].buf;
        uint8_t rc[3];
        for (int m = 0; m < 3; ++m) {
            g_season_cfg.squad_cache = m;
            rc[m] = transfer_market_post_club_wants_player(club_mem[q % 6], who, 1u);
        }
        if (rc[0] != rc[1] || rc[0] != rc[2]) ++entry_diffs;
    }
    const uint32_t compared = g_season_cmp_squad.calls, compare_diffs = g_season_cmp_squad.diffs;
    g_season_cmp_squad.calls = g_season_cmp_squad.diffs = 0u;
    g_season_cfg = saved_cfg;
    g_tm_cfg = saved_tm;
    if (out_m) { out_m[0] = pairs; out_m[1] = diffs; out_m[2] = blocked; out_m[3] = promoted; out_m[4] = bucket_diffs; }
    if (bucket_diffs) return 1;
    if (diffs) return 2;
    if (blocked < 1000u || promoted < 20u) return 3; // the random squads must reach both decisions
    if (entry_diffs || compared != 3000u || compare_diffs) return 4;
    return 0;
}

static const uint8_t* __fastcall season_test_topic_at(const void* array, void* /*edx*/, int32_t i) {
    const auto* const* topics = *reinterpret_cast<const uint8_t* const* const*>(static_cast<const uint8_t*>(array) + 4);
    return i < *reinterpret_cast<const int32_t*>(static_cast<const uint8_t*>(array) + 8) ? topics[i] : nullptr;
}
static int32_t __fastcall season_test_days(const void* /*today*/, void* /*edx*/, const void* date) {
    return *static_cast<const int32_t*>(date);
}

// Comment index against the walk from the newest to the oldest entry (the loop of 0x00701450).
extern "C" __declspec(dllexport) int __cdecl fm2006_test_season_comment_index(double* out_m) {
    static SeasonComment item[9000];
    static const SeasonComment* list[9000];
    static const SeasonComment* moved[9000];
    static uint8_t topic_mem[40][0x20], person[700];
    static const uint8_t* topics[40];
    static void* topic_vt[16];
    alignas(8) uint8_t manager[0x60] = {};
    const SeasonDaysSinceFn saved_days = g_season_days_since;
    g_season_days_since = reinterpret_cast<SeasonDaysSinceFn>(&season_test_days);
    topic_vt[10] = reinterpret_cast<void*>(&season_test_topic_at);
    *reinterpret_cast<void***>(manager + 0x38) = topic_vt;
    *reinterpret_cast<const uint8_t* const**>(manager + 0x3C) = topics;
    *reinterpret_cast<int32_t*>(manager + 0x40) = 40;
    g_season_test_rng = 77u;
    for (int i = 0; i < 40; ++i) {
        topic_mem[i][0x14] = static_cast<uint8_t>(season_test_rand(6u));
        topics[i] = season_test_rand(12u) ? topic_mem[i] : nullptr;
    }
    const SeasonComment** data = list;
    int32_t n = 0;
    uint32_t asked = 0u, diffs = 0u, found = 0u, number = 0u;
    for (int round = 0; round < 3000; ++round) {
        const uint32_t what = season_test_rand(300u);
        if (what == 0u || n > 8900) { // another game: the same list object and the same addresses, other contents
            n = 0;
            season_on_game_replaced();
            if (season_test_rand(2u)) data = data == list ? moved : list;
        } else if (what == 1u) {       // cleared without notice: must be seen from the list alone
            n = 0;
            ++g_season_step;
        } else if (what < 20u) {       // the array grew and moved
            const SeasonComment** to = data == list ? moved : list;
            memcpy(to, data, static_cast<size_t>(n) * sizeof(void*));
            data = to;
        }
        const int add = static_cast<int>(season_test_rand(n < 2000 ? 40u : 6u));
        for (int k = 0; k < add; ++k) {
            SeasonComment* c = &item[n];
            c->number  = static_cast<int32_t>(number++);
            c->topic   = static_cast<int32_t>(season_test_rand(44u)) - 2;
            c->who[0]  = season_test_rand(20u) ? &person[season_test_rand(700u)] : nullptr;
            c->who[1]  = season_test_rand(3u) ? &person[season_test_rand(700u)] : (season_test_rand(2u) ? c->who[0] : nullptr);
            const int32_t days = static_cast<int32_t>(season_test_rand(480u));
            memcpy(c->date, &days, 4);
            data[n++] = season_test_rand(60u) ? c : nullptr;
        }
        *reinterpret_cast<const SeasonComment***>(manager + 0x0C) = data;
        *reinterpret_cast<int32_t*>(manager + 0x10) = n;
        if (season_test_rand(3u) == 0u) ++g_season_step;
        for (int q = 0; q < 100; ++q) {
            const void* who = season_test_rand(50u) ? &person[season_test_rand(700u)] : nullptr;
            const uint8_t kind = static_cast<uint8_t>(season_test_rand(7u));
            int32_t want = SEASON_NO_COMMENT, got = -1;
            for (int32_t i = n - 1; i >= 0 && who && kind; --i) {
                const SeasonComment* c = data[i];
                if (!c || (c->who[0] != who && c->who[1] != who) || c->topic <= -1) continue;
                const uint8_t* t = season_test_topic_at(manager + 0x38, nullptr, c->topic);
                if (!t || t[0x14] != kind) continue;
                memcpy(&want, c->date, 4);
                ++found;
                break;
            }
            ++asked;
            if (!season_last_comment(manager, who, kind, &got) || got != want) ++diffs;
        }
    }
    const uint32_t rebuilds = g_season_comments.rebuilds;
    g_season_days_since = saved_days;
    season_on_game_replaced();
    if (out_m) { out_m[0] = asked; out_m[1] = diffs; out_m[2] = found; out_m[3] = rebuilds; out_m[4] = n; }
    if (diffs) return 1;
    return found > 10000u ? 0 : 2;
}

// Which waits are dropped, which values the switches accept, and that the clean-up asks no virtual player.
extern "C" __declspec(dllexport) int __cdecl fm2006_test_season_wait_and_scan(double* out_m) {
    uint8_t game[0x100] = {};
    if (season_wait_ms(20u, game) != 20u) return 1;                 // the player looks at a screen
    game[0x90] = 1u;
    if (season_wait_ms(20u, game) != 0u) return 2;                  // the clock is running
    if (season_wait_ms(5u, game) != 5u || season_wait_ms(50u, game) != 50u) return 3; // somebody asked for this delay
    game[0xAC] = 1u;
    if (season_wait_ms(20u, game) != 20u) return 4;                 // the clock is held
    if (season_clamp_mode(0u, 2) != 0 || season_clamp_mode(1u, 2) != 1 || season_clamp_mode(2u, 2) != 2 ||
        season_clamp_mode(3u, 2) != 0 || season_clamp_mode(2u, 1) != 0 || season_clamp_mode(0xFFFFFFFFu, 2) != 0) return 5;

    static uintptr_t real_vt[0x100 / 4];
    alignas(8) uint8_t rec[3][0x100] = {};
    StepArray people = {};
    void* data[4] = { rec[0] + 0x40, rec[1] + 0x40, nullptr, rec[2] + 0x40 };
    people.data = data;
    people.count = 4;
    for (auto& r : rec) *reinterpret_cast<uintptr_t*>(r + 0x40) = reinterpret_cast<uintptr_t>(real_vt); // no job functions: not a hit
    *reinterpret_cast<uintptr_t*>(rec[1] + 0x40) = VA_COMP_VT_VIRTUAL_PL_PERS; // not mapped here: reading its table would fault
    uint32_t virtuals = 0u;
    uint8_t* out[4] = {};
    const uint32_t hits = comp_list_roleless_staff(&people, false, out, 4u, &virtuals);
    if (out_m) { out_m[0] = hits; out_m[1] = virtuals; }
    return hits == 0u && virtuals == 1u ? 0 : 6;
}

// "Does the club want him" with the transfer list looked up only when it matters, against the rule that always looks.
extern "C" __declspec(dllexport) int __cdecl fm2006_test_season_club_wants_lazy(double* out_m) {
    static uint8_t club[0x200], nation[6][0x200], team[8][0x100], owner[8], person[0x300], player[0x100];
    static const int32_t uids[8] = { 0x2FD, 0x319, 0x7C, 0x6E, 0x2F8, 0x59B, 0x77, 0x1234 }; // some with special rules
    HoistedClubInterestV54 hc{};
    hc.valid    = true;
    hc.club     = club;
    hc.club_nat = nation[0];
    int16_t today[4] = { 0, 0, 180, 2025 };
    uint8_t* p = person + 0x180;
    uint32_t asked[2] = {}, wanted = 0u, diffs = 0u;
    g_season_test_rng = 99u;
    for (int round = 0; round < 400000; ++round) {
        hc.dom_adj_rep = static_cast<int16_t>(1500 + season_test_rand(8500u));
        hc.t0_rep      = static_cast<int16_t>(season_test_rand(9000u));
        club[0xEA]     = static_cast<uint8_t>(season_test_rand(3u));
        for (auto& n : nation) {
            *reinterpret_cast<uintptr_t*>(n)      = VA_VT_NATION_ORG;
            *reinterpret_cast<int32_t*>(n + 0x14) = uids[season_test_rand(8u)];
            n[0xE5] = static_cast<uint8_t>(season_test_rand(3u));
            n[0xE4] = static_cast<uint8_t>(season_test_rand(3u));
            n[0xE7] = static_cast<uint8_t>(season_test_rand(21u));
        }
        const uint32_t t = season_test_rand(9u);
        if (t < 8u) { // his team, sometimes without a club
            team[t][0x40] = season_test_rand(6u) ? 0u : 1u;
            *reinterpret_cast<void**>(team[t] + 0x38) = season_test_rand(10u) ? &owner[t] : nullptr;
        }
        const uint32_t nat = season_test_rand(7u);
        *reinterpret_cast<void**>(p - 0xAC)   = nat < 6u ? nation[season_test_rand(2u) ? nat : 0u] : nullptr;
        *reinterpret_cast<void**>(p - 0x8C)   = t < 8u ? team[t] : nullptr;
        *reinterpret_cast<int16_t*>(p - 0xB8) = static_cast<int16_t>(season_test_rand(366u));
        *reinterpret_cast<int16_t*>(p - 0xB6) = static_cast<int16_t>(1985 + season_test_rand(25u));
        *reinterpret_cast<int16_t*>(player + 0x10) = static_cast<int16_t>(season_test_rand(10000u));
        *reinterpret_cast<int16_t*>(player + 0x12) = static_cast<int16_t>(season_test_rand(10000u));
        const bool listed = season_test_rand(4u) == 0u;
        int k = 0;
        const auto is_listed = [&](void*) -> bool { ++asked[k]; return listed; };
        const auto team_nat  = [&](void* tm) -> void* { return nation[(static_cast<uint8_t*>(tm) - team[0]) / 0x100 % 6]; };
        const uint8_t* day = reinterpret_cast<const uint8_t*>(today);
        const uint8_t a = perf_club_wants_player_hoisted_v54(hc, p, player, day, team_nat, is_listed);
        k = 1;
        const uint8_t b = perf_club_wants_player_lazy_v60(hc, p, player, day, team_nat, is_listed);
        if (a != b) ++diffs;
        wanted += a;
    }
    if (out_m) { out_m[0] = 400000; out_m[1] = diffs; out_m[2] = wanted; out_m[3] = asked[0]; out_m[4] = asked[1]; }
    if (diffs) return 1;
    return wanted > 20000u && wanted < 380000u && asked[1] * 2u < asked[0] ? 0 : 2;
}
