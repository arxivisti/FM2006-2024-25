// =============================================================================
// Phase 1 (Module 25): UEFA Euro-24 Format (6 Groups x 4 + 4 Best 3rd -> R16)
// =============================================================================
// Transforms INTER_EURO_CHAMP (UID 1301388) and INTER_EURO_CHAMP_QUAL (100109)
// cleanly at runtime using FM 2006's native GROUP_STAGE + CUP_STAGE classes:
//   * Finals Stage 0: 6 groups x 4 teams (24 teams, 4 pots of 6 with all hosts
//     in Pot 1 across distinct groups A..F), 36 group matches in 12 days,
//     native best-3rd flag (0x200 + 0x00B5D4A0(4)).
//   * Finals Stage 1 (COPA_AMERICA pattern via slot[72]): ranks all 6 third-
//     placed teams, selects the top 4, maps all 16 teams onto the official UEFA
//     Euro-24 15-combination Round of 16 bracket (guaranteed 0 group-stage
//     rematches in R16!), attaches native 4-round CUP_STAGE (R16->QF->SF->Final).
//   * Qualifiers (100109): 10 groups (top 2 direct = 20 teams) + November 2-leg
//     Play-off for exact remaining (4 - N_auto_hosts) spots = always 24 teams!
//   * Controlled by [ModernFormats] euro24=1 / env FM2006_NO_EURO24=1.
// =============================================================================
#pragma once

#include "modern_formats_common.h"

// Verified INTER_EURO_CHAMP & INTER_EURO_CHAMP_QUAL addresses
static constexpr uintptr_t VA_E24_EURO_VTBL          = 0x0115BC04u;
static constexpr uintptr_t VA_E24_EURO_VT_SLOT72     = VA_E24_EURO_VTBL + 72u * 4u; // orig 0x007560A0 (stub)
static constexpr uintptr_t VA_E24_STG1_PLACEHOLDER   = 0x00C2A960u; // 7B: 6A FF 68 23 AD DF 00
static constexpr uintptr_t VA_E24_SLOT71             = 0x00C31CF0u; // 8B: 6A FF 64 A1 00 00 00 00
static constexpr uintptr_t VA_E24_SLOT108            = 0x00C23980u; // 6B: 8B 44 24 0C 33 D2
static constexpr uintptr_t VA_E24_EURO_Q_STAGE1      = 0x00C2ACA0u; // 7B: 6A FF 68 9B A9 DF 00

// =============================================================================
// 1. Official UEFA Euro-24 15-Combination R16 Bracket Solver (Pure & Unit-Tested)
// =============================================================================
// Given 6 group winners W[0..5] (A1..F1), 6 runners-up R[0..5] (A2..F2),
// and the 6 third-placed teams T[0..5] (A3..F3) plus the sorted top-4 third-
// placed group indices (4 distinct values in 0..5):
// Outputs 16 team pointers in official UEFA R16 bracket order:
//   Tie 0 (M39 -> QF1): 1B vs 3_vs_1B
//   Tie 1 (M37 -> QF1): 1A vs 2C
//   Tie 2 (M41 -> QF2): 1F vs 3_vs_1F
//   Tie 3 (M42 -> QF2): 2D vs 2E
//   Tie 4 (M43 -> QF3): 1E vs 3_vs_1E
//   Tie 5 (M44 -> QF3): 1D vs 2F
//   Tie 6 (M40 -> QF4): 1C vs 3_vs_1C
//   Tie 7 (M38 -> QF4): 2A vs 2B
// Every single one of the 15 UEFA combinations guarantees 0 group rematches!
struct Euro24BracketSlot {
    int group_idx;     // 0..5 (A..F)
    int rank_in_group; // 0=1st, 1=2nd, 2=3rd
};

static inline bool euro24_lookup_3rd_opponents(uint8_t mask6,
                                               int* out_vs_1B, int* out_vs_1C,
                                               int* out_vs_1E, int* out_vs_1F) {
    // Bit i = group i (0=A,1=B,2=C,3=D,4=E,5=F). Official UEFA Regulation Art. 21.05 table:
    struct Row { uint8_t mask; int vs1B, vs1C, vs1E, vs1F; };
    static const Row kUefa15[15] = {
        { 0x0Fu, 0, 3, 1, 2 }, // A B C D -> 3A, 3D, 3B, 3C
        { 0x17u, 0, 4, 1, 2 }, // A B C E -> 3A, 3E, 3B, 3C
        { 0x27u, 0, 5, 1, 2 }, // A B C F -> 3A, 3F, 3B, 3C
        { 0x1Bu, 3, 4, 0, 1 }, // A B D E -> 3D, 3E, 3A, 3B
        { 0x2Bu, 3, 5, 0, 1 }, // A B D F -> 3D, 3F, 3A, 3B
        { 0x33u, 4, 5, 1, 0 }, // A B E F -> 3E, 3F, 3B, 3A
        { 0x1Du, 4, 3, 2, 0 }, // A C D E -> 3E, 3D, 3C, 3A
        { 0x2Du, 5, 3, 2, 0 }, // A C D F -> 3F, 3D, 3C, 3A
        { 0x35u, 4, 5, 2, 0 }, // A C E F -> 3E, 3F, 3C, 3A
        { 0x39u, 4, 5, 3, 0 }, // A D E F -> 3E, 3F, 3D, 3A
        { 0x1Eu, 4, 3, 1, 2 }, // B C D E -> 3E, 3D, 3B, 3C
        { 0x2Eu, 5, 3, 2, 1 }, // B C D F -> 3F, 3D, 3C, 3B
        { 0x36u, 5, 4, 2, 1 }, // B C E F -> 3F, 3E, 3C, 3B
        { 0x3Au, 5, 4, 3, 1 }, // B D E F -> 3F, 3E, 3D, 3B
        { 0x3Cu, 5, 4, 3, 2 }, // C D E F -> 3F, 3E, 3D, 3C
    };
    for (int i = 0; i < 15; ++i) {
        if (kUefa15[i].mask == mask6) {
            *out_vs_1B = kUefa15[i].vs1B;
            *out_vs_1C = kUefa15[i].vs1C;
            *out_vs_1E = kUefa15[i].vs1E;
            *out_vs_1F = kUefa15[i].vs1F;
            return true;
        }
    }
    return false;
}

static inline bool euro24_build_r16_bracket(const int best4_groups[4], Euro24BracketSlot out16[16]) {
    uint8_t mask = 0u;
    for (int i = 0; i < 4; ++i) {
        if (best4_groups[i] < 0 || best4_groups[i] >= 6) return false;
        mask |= static_cast<uint8_t>(1u << best4_groups[i]);
    }
    int v1B = 0, v1C = 0, v1E = 0, v1F = 0;
    if (!euro24_lookup_3rd_opponents(mask, &v1B, &v1C, &v1E, &v1F)) return false;

    // 8 ties (16 slots) in official UEFA QF/SF bracket halves:
    out16[0]  = { 1, 0 }; out16[1]  = { v1B, 2 }; // M39: 1B vs 3X
    out16[2]  = { 0, 0 }; out16[3]  = { 2,   1 }; // M37: 1A vs 2C
    out16[4]  = { 5, 0 }; out16[5]  = { v1F, 2 }; // M41: 1F vs 3W
    out16[6]  = { 3, 1 }; out16[7]  = { 4,   1 }; // M42: 2D vs 2E
    out16[8]  = { 4, 0 }; out16[9]  = { v1E, 2 }; // M43: 1E vs 3Z
    out16[10] = { 3, 0 }; out16[11] = { 5,   1 }; // M44: 1D vs 2F
    out16[12] = { 2, 0 }; out16[13] = { v1C, 2 }; // M40: 1C vs 3Y
    out16[14] = { 0, 1 }; out16[15] = { 1,   1 }; // M38: 2A vs 2B
    return true;
}

// Pure Euro-24 Qualifying row fate byte resolver ([LEAGUE_STAGE row + 0x46]):
//   5 = Qualified ('Q'), 2 = Play-off ('Pl'), 0 = Eliminated (none)!
//   Fixes inverted 'Pl' badge bug where ALL 10 3rd-placed teams kept 'Pl' even when NOT in Play-offs!
static inline uint8_t euro24_sync_qual_fate_byte_pure(int rank_0based, bool is_selected_po) {
    if (rank_0based == 0 || rank_0based == 1) return 5u; // Q (Direct)
    if (rank_0based == 2 && is_selected_po)   return 2u; // Pl (Actual Play-off entrant ONLY!)
    return 0u;
}

// Pure Euro-24 Finals calendar specs & chronology verifier (shared by runtime slot71, audit & unit tests!)
static const uint8_t kEuro24MdDays[6][3] = {
    { 14, 19, 23 }, // Group A (gaps: 5d, 4d)
    { 15, 19, 24 }, // Group B (gaps: 4d, 5d)
    { 16, 20, 25 }, // Group C (gaps: 4d, 5d)
    { 16, 21, 25 }, // Group D (gaps: 5d, 4d)
    { 17, 21, 26 }, // Group E (gaps: 4d, 5d)
    { 18, 22, 26 }, // Group F (gaps: 4d, 4d)
};
struct Euro24KoRoundSpec {
    uint8_t  rid;
    uint8_t  prev_rid;
    uint16_t n_teams;
    uint16_t n_matches;
    uint16_t new_teams;
    uint8_t  day;
    uint8_t  month0; // 5=Jun, 6=Jul
    uint16_t hhmm;
};
static const Euro24KoRoundSpec kEuro24KoRounds[4] = {
    { MF_STAGE_ID_R16, 0x00u,           16u, 8u, 16u, 29u, 5u, 2000u }, // R16 (Jun 29, +3d after GS end)
    { 0x11u,           MF_STAGE_ID_R16,  8u, 4u,  0u,  5u, 6u, 2000u }, // QF  (Jul 5, +6d)
    { 0x12u,           0x11u,            4u, 2u,  0u,  9u, 6u, 2000u }, // SF  (Jul 9, +4d)
    { 0x14u,           0x12u,            2u, 1u,  0u, 14u, 6u, 2000u }, // Final (Jul 14, +5d -> QF..Final = 9d!)
};

static inline bool euro24_verify_calendar_pure(int* out_min_gs_rest = nullptr, int* out_qf_to_final = nullptr) {
    int min_gs = 999;
    for (int g = 0; g < 6; ++g) {
        int d1 = static_cast<int>(kEuro24MdDays[g][1]) - static_cast<int>(kEuro24MdDays[g][0]);
        int d2 = static_cast<int>(kEuro24MdDays[g][2]) - static_cast<int>(kEuro24MdDays[g][1]);
        if (d1 < 3 || d2 < 3) return false;
        if (d1 < min_gs) min_gs = d1;
        if (d2 < min_gs) min_gs = d2;
    }
    auto dnum = [](uint8_t m0, uint8_t d) { return (m0 == 5u) ? static_cast<int>(d) : (30 + static_cast<int>(d)); };
    int gs_end = dnum(5u, 26u);
    int r16 = dnum(kEuro24KoRounds[0].month0, kEuro24KoRounds[0].day);
    int qf  = dnum(kEuro24KoRounds[1].month0, kEuro24KoRounds[1].day);
    int sf  = dnum(kEuro24KoRounds[2].month0, kEuro24KoRounds[2].day);
    int fin = dnum(kEuro24KoRounds[3].month0, kEuro24KoRounds[3].day);
    if (!(gs_end + 3 <= r16 && r16 + 4 <= qf && qf + 3 <= sf && sf + 4 <= fin)) return false;
    if ((fin - qf) > 10) return false; // Never 13-day skewed gap!
    if (out_min_gs_rest) *out_min_gs_rest = min_gs;
    if (out_qf_to_final) *out_qf_to_final = (fin - qf);
    return true;
}

// Audit telemetry for season_audit.log
struct Euro24QualAuditSnapshot {
    uint16_t year;
    int      po_entrants;
    int      pl_badges_set;
    int      pl_badges_cleared;
    bool     exact_match;
};
static Euro24QualAuditSnapshot g_e24_qual_audit = {};

// Pure Euro-24 qualifier quota math: 10 groups x top-2 direct (=20) + auto_hosts + playoff winners = 24!
static inline int euro24_calc_playoff_winners(int auto_hosts) {
    int need = 24 - 20 - auto_hosts;
    if (need < 0) need = 0;
    if (need > 4) need = 4;
    return need;
}

// Pure 24-team seeding into 4 pots of 6 (ALL hosts placed in Pot 1 so hosts never share a group!)
static inline void euro24_assign_pots_24(const uint8_t is_host[24], uint8_t out_pots[24]) {
    int pot_cnt[4] = { 0, 0, 0, 0 };
    for (int i = 0; i < 24; ++i) out_pots[i] = 0u;
    // Pass 1: all hosts go into Pot 1 (capped at 6)
    for (int i = 0; i < 24; ++i) {
        if (is_host[i] && pot_cnt[0] < 6) {
            out_pots[i] = 1u;
            pot_cnt[0]++;
        }
    }
    // Pass 2: remaining teams fill Pots 1..4 in rank order (6 per pot)
    int cur_pot = 0;
    for (int i = 0; i < 24; ++i) {
        if (out_pots[i] != 0u) continue;
        while (cur_pot < 3 && pot_cnt[cur_pot] >= 6) ++cur_pot;
        out_pots[i] = static_cast<uint8_t>(cur_pot + 1);
        pot_cnt[cur_pot]++;
    }
}

// =============================================================================
// 2. Runtime Hooks for INTER_EURO_CHAMP (1301388) & INTER_EURO_CHAMP_QUAL (100109)
// =============================================================================
using E24Stg1PhFn  = void  (__thiscall*)(void* ec);
using E24Slot71Fn  = void* (__thiscall*)(void* ec, uint8_t stg_idx, uint16_t* p_cnt);
using E24Slot72Fn  = void  (__thiscall*)(void* ec, void* stage);
using E24Slot108Fn = uint8_t (__thiscall*)(void* ec, uint8_t idx, void* out_rec, uint8_t* out_tot);
using E24EqStg1Fn  = void  (__thiscall*)(void* eq);

static E24Stg1PhFn  g_orig_e24_stg1_ph  = nullptr;
static E24Slot71Fn  g_orig_e24_slot71   = nullptr;
static E24Slot72Fn  g_orig_e24_slot72   = nullptr;
static E24Slot108Fn g_orig_e24_slot108  = nullptr;
static E24EqStg1Fn  g_orig_e24_eq_stg1  = nullptr;

// Helper: construct an empty STEP_ARRAY<TEAM*> on stack cleanly
struct FmTeamVec {
    void*    vtbl;
    void**   data;
    uint16_t count;
    uint16_t pad1;
    uint16_t cap;
    uint16_t pad2;
};

static inline void fm_team_vec_init(FmTeamVec* v) {
    v->vtbl  = reinterpret_cast<void*>(VA_TEAM_PTR_VEC_VT);
    v->data  = nullptr;
    v->count = 0u;
    v->pad1  = 0u;
    v->cap   = 0u;
    v->pad2  = 0u;
}

static inline void fm_team_vec_push(FmTeamVec* v, void* tm) {
    reinterpret_cast<void (__thiscall*)(void*, void*)>(VA_MF_TEAM_VEC_PUSH)(v, tm);
}

static inline void fm_team_vec_destroy(FmTeamVec* v) {
    reinterpret_cast<void (__thiscall*)(void*)>(VA_MF_TEAM_VEC_DTOR)(v);
}

// Helper: resolve Euro Finals year from EURO_Q (100109) parent pointer or eq->year + 2
static inline uint16_t e24_resolve_parent_euro_year_pure(uint16_t parent_yr, uint16_t eq_yr) {
    if (parent_yr >= 1996u && parent_yr <= 2200u) return parent_yr;
    if (eq_yr >= 1994u && eq_yr <= 2200u) return static_cast<uint16_t>(eq_yr + 2u);
    return 2024u;
}

static inline uint16_t e24_resolve_parent_euro_year(void* eq) {
    if (!is_plausible_ptr(eq)) return 0u;
    uint8_t* eb = reinterpret_cast<uint8_t*>(eq);
    void* parent = *reinterpret_cast<void* const*>(eb + 0xD4);
    uint16_t py = is_plausible_ptr(parent) ? mf_comp_year(parent) : 0u;
    return e24_resolve_parent_euro_year_pure(py, mf_comp_year(eq));
}

// --- A. EURO_CH::pick_teams (called via Module 9 hook_euro_champ_pick_teams) ---
struct E24PickCtx {
    void* ec;
    bool  handled;
};

static void __cdecl e24_pick_teams_inner(void* raw) {
    auto* c = reinterpret_cast<E24PickCtx*>(raw);
    c->handled = false;
    void* ec = c->ec;
    if (!is_plausible_ptr(ec)) return;
    if (safe_get_uid(ec) != MF_UID_EURO_CHAMP) return;
    uint16_t yr = mf_comp_year(ec);
    if (!mf_euro24_active_for_year(yr) || yr <= 2004u) return;

    uint8_t* eb = reinterpret_cast<uint8_t*>(ec);
    FmTeamVec tvec;
    fm_team_vec_init(&tvec);

    uint8_t is_host[24] = {};
    void*   teams24[24] = {};
    int     n_got = 0;

    MultiHostCycle cyc = mh_resolve_cycle(MF_UID_EURO_CHAMP, yr);

    // Collect qualified teams from [ec + 0x118] (hosts first, then qualifiers; deduplicated!)
    int16_t qcnt = *reinterpret_cast<const int16_t*>(eb + 0x120);
    if (qcnt > 0 && qcnt <= 256) {
        void* qvec = eb + 0x118;
        void** qvt = *reinterpret_cast<void***>(qvec);
        if (is_plausible_ptr(qvt)) {
            using VecGetFn = void* (__thiscall*)(void* v, int idx);
            auto qget = reinterpret_cast<VecGetFn>(qvt[10]);
            for (int pass = 0; pass < 2 && n_got < 24; ++pass) {
                for (int i = 0; i < qcnt && n_got < 24; ++i) {
                    uint8_t* ent = reinterpret_cast<uint8_t*>(qget(qvec, i));
                    if (!is_plausible_ptr(ent)) continue;
                    void* tm = *reinterpret_cast<void**>(ent);
                    if (!is_plausible_ptr(tm)) continue;
                    bool host_flag = (ent[4] == 0u) || mh_is_auto_host_uid(cyc, mf_get_team_nation_uid(tm));
                    if ((pass == 0) != host_flag) continue;
                    bool dup = false;
                    for (int k = 0; k < n_got; ++k) if (teams24[k] == tm) { dup = true; break; }
                    if (dup) continue;
                    teams24[n_got] = tm;
                    is_host[n_got] = host_flag ? 1u : 0u;
                    ++n_got;
                }
            }
        }
    }

    for (int i = 0; i < n_got; ++i) fm_team_vec_push(&tvec, teams24[i]);

    // Top up to exactly 24 teams via native COMP::fill_teams (0x00ACDEF0) if any slot is missing
    if (tvec.count < 24u) {
        using FillTeamsFn = void (__thiscall*)(void* comp, void* vec, int16_t target, int32_t ttype);
        reinterpret_cast<FillTeamsFn>(0x00ACDEF0u)(ec, &tvec, 24, 0);
    }

    // Sort non-host teams by reputation descending so Pots 1..4 reflect UEFA seeding!
    int final_n = (tvec.count > 24u) ? 24 : static_cast<int>(tvec.count);
    for (int i = 0; i < final_n; ++i) {
        void* tm = tvec.data ? tvec.data[i] : nullptr;
        is_host[i] = mh_is_auto_host_uid(cyc, mf_get_team_nation_uid(tm)) ? 1u : 0u;
    }
    uint8_t pots[24] = {};
    euro24_assign_pots_24(is_host, pots);

    // Construct native GROUP_STAGE (0x34B -> 0x00B5ADC0) and attach as Stage 0!
    using GameNewFn = void* (__cdecl*)(uint32_t bytes);
    using GsCtorFn  = void* (__thiscall*)(void* gs, uint8_t stg_idx, void* vec, const uint8_t* pot_arr);
    using AttachFn  = uint8_t (__thiscall*)(void* comp, void* stg, uint8_t flg);

    void* gs_mem = reinterpret_cast<GameNewFn>(VA_GAME_NEW)(0x34u);
    void* gs = gs_mem ? reinterpret_cast<GsCtorFn>(VA_MF_GS_CTOR)(gs_mem, 0u, &tvec, pots) : nullptr;
    if (gs) {
        reinterpret_cast<AttachFn>(VA_COMP_ATTACH_STAGE)(ec, gs, 1u);
        c->handled = true;
        if (g_mf_cfg.log_events) {
            log_newgame_diag("EURO24_STAGE0: yr=%u teams=%u (from_qual=%d) 6x4 GROUP_STAGE attached!",
                             static_cast<unsigned>(yr), static_cast<unsigned>(tvec.count), n_got);
        }
    }
    fm_team_vec_destroy(&tvec);
}

static bool mf_euro24_handle_pick_teams(void* ec) {
    if (!is_plausible_ptr(ec) || !mf_euro24_active_for_year(mf_comp_year(ec))) return false;
    E24PickCtx ctx{ ec, false };
    return (run_guarded_call(&e24_pick_teams_inner, &ctx) && ctx.handled);
}

// --- B. EURO_CH::stage1_placeholder (0x00C2A960): defer Stage 1 until Stage 0 completes ---
struct E24Stg1DeferCtx {
    void* ec;
    bool  handled;
};

static void __cdecl e24_defer_stage1_inner(void* raw) {
    auto* c = reinterpret_cast<E24Stg1DeferCtx*>(raw);
    c->handled = false;
    if (!is_plausible_ptr(c->ec) || safe_get_uid(c->ec) != MF_UID_EURO_CHAMP) return;
    uint16_t yr = mf_comp_year(c->ec);
    if (!mf_euro24_active_for_year(yr) || yr <= 2004u) return;

    // Run native squad/draw/news setup calls (0x00ACD4B0, 0x00ACD7B0, 0x00AC7EF0) WITHOUT
    // attaching premature 8-team Stage 1 — Stage 1 (16 teams) attaches cleanly on slot[72]!
    FmTeamVec empty_v;
    fm_team_vec_init(&empty_v);
    using PostAFn = void (__thiscall*)(void* comp, void* vec, int32_t a2, int32_t a3, int32_t a4);
    using PostBFn = void (__thiscall*)(void* comp);
    reinterpret_cast<PostAFn>(VA_MF_COMP_POST_STAGE1_A)(c->ec, &empty_v, -1, -1, -1);
    reinterpret_cast<PostBFn>(VA_MF_COMP_POST_STAGE1_B)(c->ec);
    reinterpret_cast<PostBFn>(VA_MF_COMP_POST_STAGE1_C)(c->ec);
    fm_team_vec_destroy(&empty_v);
    c->handled = true;
}

static void __fastcall hook_e24_stage1_placeholder(void* ec, void* /*edx*/) {
    if (is_plausible_ptr(ec) && mf_euro24_active_for_year(mf_comp_year(ec))) {
        E24Stg1DeferCtx ctx{ ec, false };
        if (run_guarded_call(&e24_defer_stage1_inner, &ctx) && ctx.handled) {
            return;
        }
    }
    if (g_orig_e24_stg1_ph) g_orig_e24_stg1_ph(ec);
}

// --- C. EURO_CH::slot[72] (on_stage_done): build 16-team R16 CUP_STAGE after 6 groups finish! ---
struct E24StageDoneCtx {
    void* ec;
    void* stage;
    bool  handled;
};

static void __cdecl e24_on_stage_done_inner(void* raw) {
    auto* c = reinterpret_cast<E24StageDoneCtx*>(raw);
    c->handled = false;
    if (!is_plausible_ptr(c->ec) || !is_plausible_ptr(c->stage)) return;
    if (safe_get_uid(c->ec) != MF_UID_EURO_CHAMP) return;
    uint8_t stg_idx = reinterpret_cast<const uint8_t*>(c->stage)[0x08];
    if (stg_idx == 1u) {
        // Stage 1 (Euro-24 Final KO) done -> immediately record Champion & Runner-Up into COMP_HISTORY!
        mf_record_cup_stage_winner_once(c->ec, c->stage);
        c->handled = true;
        return;
    }
    if (stg_idx != 0u) return; // Only trigger when Stage 0 (6-group GROUP_STAGE) finishes!

    uint8_t ng = reinterpret_cast<const uint8_t*>(c->stage)[0x30];
    if (ng != 6u) return; // Safety: if loading an old 4-group Beta 0.1.33 save, do not interfere!

    RankedGroupTeam winners[6]{}, runners[6]{}, thirds[6]{};
    for (int g = 0; g < 6; ++g) {
        if (!mf_read_group_row(c->stage, g, 0, &winners[g])) return;
        if (!mf_read_group_row(c->stage, g, 1, &runners[g])) return;
        if (!mf_read_group_row(c->stage, g, 2, &thirds[g]))  return;
    }

    RankedGroupTeam thirds_sorted[6];
    memcpy(thirds_sorted, thirds, sizeof(thirds));
    mf_sort_ranked_teams(thirds_sorted, 6, false);

    int best4_grps[4] = {
        thirds_sorted[0].group_idx, thirds_sorted[1].group_idx,
        thirds_sorted[2].group_idx, thirds_sorted[3].group_idx
    };
    Euro24BracketSlot slots16[16]{};
    if (!euro24_build_r16_bracket(best4_grps, slots16)) return;

    FmTeamVec ko_vec;
    fm_team_vec_init(&ko_vec);
    for (int i = 0; i < 16; ++i) {
        int g = slots16[i].group_idx;
        int r = slots16[i].rank_in_group;
        void* tm = (r == 0) ? winners[g].team : ((r == 1) ? runners[g].team : thirds[g].team);
        fm_team_vec_push(&ko_vec, tm);
    }

    using GameNewFn  = void*   (__cdecl*)(uint32_t bytes);
    using CupCtorFn  = void*   (__thiscall*)(void* cs, uint8_t stg_idx, void* vec, void* rounds, uint8_t flg);
    using AttachFn   = uint8_t (__thiscall*)(void* comp, void* stg, uint8_t flg);

    void* cs_mem = reinterpret_cast<GameNewFn>(VA_GAME_NEW)(0x30u);
    void* cs = cs_mem ? reinterpret_cast<CupCtorFn>(VA_CUP_STAGE_CTOR)(cs_mem, 1u, &ko_vec, nullptr, 0u) : nullptr;
    if (cs) {
        reinterpret_cast<AttachFn>(VA_COMP_ATTACH_STAGE)(c->ec, cs, 1u);
        c->handled = true;
        if (g_mf_cfg.log_events) {
            log_newgame_diag("EURO24_STAGE1: yr=%u best4_3rd={%c,%c,%c,%c} -> 16-team R16 CUP_STAGE attached!",
                             static_cast<unsigned>(mf_comp_year(c->ec)),
                             'A' + best4_grps[0], 'A' + best4_grps[1],
                             'A' + best4_grps[2], 'A' + best4_grps[3]);
        }
    }
    fm_team_vec_destroy(&ko_vec);
}

static void __fastcall hook_e24_slot72_on_stage_done(void* ec, void* /*edx*/, void* stage) {
    if (is_plausible_ptr(ec) && is_plausible_ptr(stage) && mf_euro24_active_for_year(mf_comp_year(ec))) {
        E24StageDoneCtx ctx{ ec, stage, false };
        if (run_guarded_call(&e24_on_stage_done_inner, &ctx) && ctx.handled) {
            return;
        }
    }
    if (g_orig_e24_slot72) g_orig_e24_slot72(ec, stage);
}

// Native FM 2006 per-match slot descriptor for EURO-24/28 Knockout Stage ([cb + 0x58]):
//   * R16 (r=0, 8 matches): 4 matchdays x 2 matches/day (day_offset 0,0,1,1,2,2,3,3)
//   * QF  (r=1, 4 matches): 2 matchdays x 2 matches/day (day_offset 0,0,1,1)
//   * SF  (r=2, 2 matches): 2 matchdays x 1 match/day   (day_offset 0,1)
//   * Fin (r=3, 1 match)  : single matchday             (day_offset 0)
struct Euro24KoMatchSlot {
    uint8_t  venue_type;
    int8_t   day_offset;
    uint16_t hhmm;
};

static inline uint32_t euro24_pack_match_slot_pure(const Euro24KoMatchSlot& s) {
    return static_cast<uint32_t>(s.venue_type) |
           (static_cast<uint32_t>(static_cast<uint8_t>(s.day_offset)) << 8) |
           (static_cast<uint32_t>(s.hhmm) << 16);
}

static inline int euro24_get_ko_round_match_slots_pure(int round_idx, Euro24KoMatchSlot out_slots[8]) {
    if (!out_slots || round_idx < 0 || round_idx >= 4) return 0;
    if (round_idx == 0) {
        static const int8_t   kDays[8]  = { 0, 0, 1, 1, 2, 2, 3, 3 };
        static const uint16_t kTimes[8] = { 1700, 2000, 1700, 2000, 1700, 2000, 1700, 2000 };
        for (int m = 0; m < 8; ++m) {
            out_slots[m].venue_type = static_cast<uint8_t>(6u + m);
            out_slots[m].day_offset = kDays[m];
            out_slots[m].hhmm       = kTimes[m];
        }
        return 8;
    }
    if (round_idx == 1) {
        static const int8_t   kDays[4]  = { 0, 0, 1, 1 };
        static const uint16_t kTimes[4] = { 1700, 2000, 1700, 2000 };
        for (int m = 0; m < 4; ++m) {
            out_slots[m].venue_type = static_cast<uint8_t>(6u + m);
            out_slots[m].day_offset = kDays[m];
            out_slots[m].hhmm       = kTimes[m];
        }
        return 4;
    }
    if (round_idx == 2) {
        out_slots[0] = { 6u, 0, 2000u };
        out_slots[1] = { 7u, 1, 2000u };
        return 2;
    }
    out_slots[0] = { 6u, 0, 2000u };
    return 1;
}

static inline uint32_t euro24_slot108_total_teams_pure() {
    static const uint16_t kCnts[7] = { 1u, 1u, 2u, 4u, 8u, 2u, 6u };
    uint32_t sum = 0u;
    for (int i = 0; i < 7; ++i) sum += kCnts[i];
    return sum;
}

// --- D. EURO_CH::slot[71] (0x00C31CF0): 6-group GROUP_STAGE_SETTINGS + 16-team 4-round CUP_STAGE_SETTINGS ---
struct E24Slot71Ctx {
    void*     ec;
    uint8_t   stg_idx;
    uint16_t* p_cnt;
    void*     out_settings;
};

static void __cdecl e24_slot71_inner(void* raw) {
    auto* c = reinterpret_cast<E24Slot71Ctx*>(raw);
    c->out_settings = nullptr;
    void* ec = c->ec;
    if (!is_plausible_ptr(ec) || safe_get_uid(ec) != MF_UID_EURO_CHAMP) return;
    uint16_t yr = mf_comp_year(ec);
    if (!mf_euro24_active_for_year(yr) || yr <= 2004u) return;

    using GameNewFn       = void* (__cdecl*)(uint32_t);
    using GsSettingsCtor  = void* (__thiscall*)(void*);
    using SetStageNameFn  = void  (__thiscall*)(void*, uint8_t);
    using GsBestPlacedFn  = void  (__thiscall*)(void*, uint8_t, int32_t, uint8_t, int32_t, uint8_t);
    using GsAddGroupFn    = void  (__thiscall*)(void*, int32_t, void*);
    using LssCtorFn       = void* (__thiscall*)(void*);
    using LsBuilderCtor   = void  (__thiscall*)(void*, uint16_t, void*, void*);
    using LsBuilderDtor   = void  (__thiscall*)(void*);
    using LsSetDiscFn     = void  (__thiscall*)(void*, const uint8_t*, const uint8_t*, const uint8_t*);
    using LsSetDrawFn     = void  (__thiscall*)(void*, uint8_t, uint16_t, uint8_t);
    using LsAddDateFn     = void  (__thiscall*)(void*, uint8_t, uint8_t, uint16_t, uint16_t, uint8_t, uint8_t);
    using LsAddCondFn     = void  (__thiscall*)(void*, uint8_t, const void*);
    using CssCtorFn       = void* (__thiscall*)(void*);
    using CsBuilderCtor   = void  (__thiscall*)(void*, uint16_t, void*, void*);
    using CsSetRoundFn    = void  (__thiscall*)(void*, uint8_t);
    using CsSetDrawFn     = void  (__thiscall*)(void*, void*);
    using CsSetDateFn     = void  (__thiscall*)(void*, uint16_t, uint8_t, uint8_t, uint16_t, uint8_t, uint8_t);
    using CsLinkPrevFn    = void  (__thiscall*)(void*, uint16_t, uint8_t, uint8_t);
    using CsSetETFn       = void  (__thiscall*)(void*, uint8_t, uint8_t, int32_t, int32_t);
    using CsCommitFn      = void  (__thiscall*)(void*);
    using CsDtorFn        = void  (__thiscall*)(void*);

    auto gnew = reinterpret_cast<GameNewFn>(VA_GAME_NEW);

    if (c->stg_idx == 0u) {
        // Stage 0: 6 groups x 4 teams + 4 best 3rd-placed (COPA_AMERICA pattern!)
        void* gss_mem = gnew(0x24u);
        if (!gss_mem) return;
        uint8_t* gss = reinterpret_cast<uint8_t*>(reinterpret_cast<GsSettingsCtor>(VA_MF_GS_SETTINGS_CTOR)(gss_mem));
        gss[0x08] = 6u; // 6 groups (A..F)!
        gss[0x09] = 0u;
        reinterpret_cast<SetStageNameFn>(VA_MF_GS_SET_STAGE_NAME)(gss, 0x49u); // "Group Stage"
        *reinterpret_cast<uint16_t*>(gss + 0x0A) = 0x0204u; // 0x200 = best-3rd enabled + 0x04 = international draw
        reinterpret_cast<GsBestPlacedFn>(VA_MF_GS_ADD_BEST_PLACED)(gss, 4u, -1, 0u, -1, 1u); // Top 4 best 3rd!

        static const uint8_t kDiscA[4] = { 0, 0, 4, 5 };
        static const uint8_t kDiscB[4] = { 0, 0, 4, 5 };
        static const uint8_t kDiscC[4] = { 3, 3, 4, 5 };

        for (int g = 0; g < 6; ++g) {
            void* lss_mem = gnew(0xA8u);
            if (!lss_mem) break;
            uint8_t* lss = reinterpret_cast<uint8_t*>(reinterpret_cast<LssCtorFn>(VA_LSS_CTOR)(lss_mem));
            uint8_t builder[0x60] = {};
            reinterpret_cast<LsBuilderCtor>(VA_LS_CTOR)(builder, yr, ec, lss);

            *reinterpret_cast<uint32_t*>(lss + 0x04) = 0u;
            *reinterpret_cast<uint16_t*>(lss + 0x08) = 0u;
            lss[0x0A] = 1u;  // single round-robin (1 meeting)
            lss[0x0B] = 4u;  // 4 teams per group
            *reinterpret_cast<uint16_t*>(lss + 0x0C) = 4u;
            lss[0x11] = 2u;  // Top 2 direct qualifiers
            lss[0x12] = 0u;
            lss[0x13] = 0u;
            lss[0x14] = 0u;
            lss[0x15] = 3u;  // 3 pts for win
            lss[0x18] = 1u;  // 1 pt for draw
            lss[0x2C] = 9u;  // 23-man match squad / 9 bench
            lss[0x2D] = 8u;
            lss[0x2E] = 0u;

            // Tiebreakers: Points -> H2H/GD -> GF (standard UEFA!)
            void* tb_arr = lss + 0x1C;
            void** tb_vt = *reinterpret_cast<void***>(tb_arr);
            using PushU8Fn = void (__thiscall*)(void*, uint8_t);
            auto tb_push = reinterpret_cast<PushU8Fn>(tb_vt[0]);
            tb_push(tb_arr, 0u);
            tb_push(tb_arr, 1u);
            tb_push(tb_arr, 3u);

            reinterpret_cast<LsSetDiscFn>(VA_MF_LS_SET_RULE_ARR)(lss, kDiscA, kDiscB, kDiscC);

            // Qualification marker (0xA5 = Round of 16 / 1/8 финала)
            uint32_t qcond[4] = { 0x01117604u, 0x011175F8u, static_cast<uint32_t>(MF_STAGE_ID_R16), 0xFFFFFFFFu };
            reinterpret_cast<LsAddCondFn>(VA_MF_LS_ADD_RULE_COND)(lss, 5u, qcond);

            // v0.4.1.5 Fix: exact tournament year `yr` + host-nation neutral venues (6..15)!
            reinterpret_cast<LsSetDrawFn>(VA_MF_LS_SET_DRAW_RULE)(builder, 0u, 1900u, 8u);
            int fin_delta = static_cast<int>(mf_euro24_final_jul_day(yr)) - 14; // anchor relative to Sun Jul 14 baseline
            for (int md = 0; md < 3; ++md) {
                uint16_t hhmm = (md == 2) ? 2000u : ((g & 1) ? 2000u : 1700u);
                uint8_t venue_type = static_cast<uint8_t>(6u + ((g * 3 + md) % 10));
                int dnum = static_cast<int>(kEuro24MdDays[g][md]) + fin_delta;
                if (dnum < 5) dnum = 5;
                uint8_t emon0 = (dnum <= 30) ? 5u : 6u;
                uint8_t eday  = static_cast<uint8_t>((dnum <= 30) ? dnum : (dnum - 30));
                reinterpret_cast<LsAddDateFn>(VA_MF_LS_ADD_MATCH_DATE)(
                    builder, eday, emon0, yr, hhmm,
                    0u /* exact date, NO weekday snap! */, venue_type);
            }
            reinterpret_cast<GsAddGroupFn>(VA_MF_GS_ADD_GROUP)(gss, g, lss);
            reinterpret_cast<LsBuilderDtor>(VA_LS_DTOR_OFF8)(builder + 8);
        }
        c->out_settings = gss;
        return;
    }

    if (c->stg_idx == 1u) {
        // Stage 1: 16-team 4-round Knockout CUP_STAGE (R16 -> QF -> SF -> Final, Jun 29..Jul 14!)
        if (c->p_cnt && *c->p_cnt == 0xFFFFu) *c->p_cnt = 16u;
        void* css_mem = gnew(0x48u);
        if (!css_mem) return;
        uint8_t* css = reinterpret_cast<uint8_t*>(reinterpret_cast<CssCtorFn>(VA_CSS_CTOR)(css_mem));
        *reinterpret_cast<uint32_t*>(css + 0x04) = 0u;
        *reinterpret_cast<uint16_t*>(css + 0x08) = 16u;

        uint8_t cb[0x98] = {};
        reinterpret_cast<CsBuilderCtor>(VA_CS_CTOR)(cb, yr, ec, css);

        // Base match rules (0x00B49B85: cb[0x32] IS venue_type! Default=1=Home!)
        *reinterpret_cast<uint16_t*>(cb + 0x20) = 4u;    // ET + Pens
        *reinterpret_cast<uint16_t*>(cb + 0x22) = 6u;
        cb[0x25] = 9u;                                   // 9 subs on bench
        *reinterpret_cast<uint16_t*>(cb + 0x2E) = 0u;
        *reinterpret_cast<uint16_t*>(cb + 0x30) = 0u;
        cb[0x32] = 6u;                                   // v0.4.1.5 CRITICAL: host-nation neutral venue for ALL Euro KO rounds!
        cb[0x33] = 0u;
        cb[0x34] = 1u;                                   // 1 leg
        cb[0x3E] = 8u;                                   // international KO flag
        cb[0x4D] = 0xFFu;                                // winner -> round + 1
        cb[0x4E] = 0xFEu;                                // loser -> eliminated (0xFF)

        int fin_delta = static_cast<int>(mf_euro24_final_jul_day(yr)) - 14;
        for (int r = 0; r < 4; ++r) {
            const auto& kr = kEuro24KoRounds[r];
            reinterpret_cast<CsSetRoundFn>(VA_CS_SET_ROUND)(cb, kr.rid);
            if (r == 0) {
                reinterpret_cast<CsSetDrawFn>(VA_MF_CS_SET_DRAW_DATE)(cb, reinterpret_cast<void*>(0x014EAB34u));
            } else {
                reinterpret_cast<CsLinkPrevFn>(VA_CS_LINK_PREV_ROUND)(cb, 2100u, kr.prev_rid, 0u);
            }
            int dnum = ((kr.month0 == 5u) ? static_cast<int>(kr.day) : (30 + static_cast<int>(kr.day))) + fin_delta;
            uint8_t rmon0 = (dnum <= 30) ? 5u : 6u;
            uint8_t rday  = static_cast<uint8_t>((dnum <= 30) ? dnum : (dnum - 30));
            reinterpret_cast<CsSetDateFn>(VA_CS_SET_ROUND_DATE)(cb, kr.hhmm, rday, rmon0, yr, 0u, 0u);
            // Populate native FM 2006 per-match slot vector [cb + 0x58] so EURO knockout rounds spread
            // realistically across multiple days (R16: 4d x 2/d, QF: 2d x 2/d, SF: 2d x 1/d)!
            if (r <= 2) {
                Euro24KoMatchSlot mslots[8]{};
                int n_ms = euro24_get_ko_round_match_slots_pure(r, mslots);
                void* slot_vec = cb + 0x58;
                void** sv_vt = *reinterpret_cast<void***>(slot_vec);
                if (is_plausible_ptr(sv_vt)) {
                    using PushSlotFn = void (__thiscall*)(void*, uint32_t);
                    auto push_slot = reinterpret_cast<PushSlotFn>(sv_vt[0]);
                    for (int m = 0; m < n_ms; ++m) {
                        push_slot(slot_vec, euro24_pack_match_slot_pure(mslots[m]));
                    }
                }
            }
            *reinterpret_cast<uint16_t*>(cb + 0x26) = kr.n_teams;
            *reinterpret_cast<uint16_t*>(cb + 0x28) = kr.n_matches;
            *reinterpret_cast<uint16_t*>(cb + 0x2A) = kr.new_teams;
            cb[0x32] = (r == 3) ? 6u : static_cast<uint8_t>(6u + r);
            cb[0x34] = 1u; // 1 leg
            cb[0x4D] = (r == 3) ? 0xFEu : 0xFFu;
            cb[0x4E] = 0xFEu;
            // Extra Time + Penalties (same as COPA_AMERICA / EURO_CH)
            reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 0u, 0u, (r == 3) ? -1 : 3, (r == 3) ? -1 : 0);
            reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 1u, (r == 3) ? 1u : 3u, -1, -1);
            reinterpret_cast<CsCommitFn>(VA_CS_COMMIT_ROUND)(cb);
        }

        // Register official knockout outcomes so COMP_FATES & COMP_HISTORY record Euro Champion & Runner-Up!
        using CssFlagsFn   = void (__thiscall*)(void*, uint8_t, uint8_t);
        using CssOutcomeFn = void (__thiscall*)(void*, uint8_t, uint8_t, int32_t, int32_t);
        reinterpret_cast<CssFlagsFn>(VA_CSS_SET_FLAGS)(css, 0u, 0u);
        for (int r = 0; r < 4; ++r) {
            reinterpret_cast<CssOutcomeFn>(VA_CSS_ADD_OUTCOME)(css, kEuro24KoRounds[r].rid, 1u, -1, -1);
        }
        reinterpret_cast<CssOutcomeFn>(VA_CSS_ADD_OUTCOME)(css, 0x14u, 0u, -1, -1); // Euro Champion!

        reinterpret_cast<CsDtorFn>(VA_CS_DTOR)(cb);
        c->out_settings = css;
    }
}

static void* __fastcall hook_e24_slot71(void* ec, void* /*edx*/, uint8_t stg_idx, uint16_t* p_cnt) {
    if (is_plausible_ptr(ec) && mf_euro24_active_for_year(mf_comp_year(ec))) {
        E24Slot71Ctx ctx{ ec, stg_idx, p_cnt, nullptr };
        if (run_guarded_call(&e24_slot71_inner, &ctx) && ctx.out_settings) {
            return ctx.out_settings;
        }
    }
    return g_orig_e24_slot71 ? g_orig_e24_slot71(ec, stg_idx, p_cnt) : nullptr;
}

// --- E. EURO_CH::slot[108] (0x00C23980): board expectations metadata (adds R16 = 0x07!) ---
static uint8_t __fastcall hook_e24_slot108(void* ec, void* /*edx*/,
                                           uint8_t idx, void* out_rec, uint8_t* out_tot) {
    if (!is_plausible_ptr(ec) || !mf_euro24_active_for_year(mf_comp_year(ec))) {
        return g_orig_e24_slot108 ? g_orig_e24_slot108(ec, idx, out_rec, out_tot) : 0u;
    }
    if (out_tot) *out_tot = 7u;
    if (!out_rec) return 1u;
    uint8_t* r = reinterpret_cast<uint8_t*>(out_rec);
    struct Meta { uint16_t cnt; uint32_t stage_id; uint8_t a8; uint8_t a9; };
    static const Meta kMeta[7] = {
        { 1u, 0x14u, 0u, 0u }, // Winner (1)
        { 1u, 0x14u, 1u, 0u }, // Finalist (1)
        { 2u, 0x12u, 1u, 0u }, // Semi-Final (2)
        { 4u, 0x11u, 1u, 0u }, // Quarter-Final (4)
        { 8u, static_cast<uint32_t>(MF_STAGE_ID_R16), 1u, 0u }, // Round of 16 (8)
        { 2u, 0x49u, 0x0Cu, 0u }, // Group Stage: 2 eliminated 3rd-placed teams (exact sum = 24!)
        { 6u, 0x49u, 0x0Cu, 0u }, // Group Stage: 6 4th-placed teams (1+1+2+4+8+2+6 = 24!)
    };
    if (idx >= 7u) return 0u;
    *reinterpret_cast<uint16_t*>(r + 0x00) = kMeta[idx].cnt;
    *reinterpret_cast<uint32_t*>(r + 0x04) = kMeta[idx].stage_id;
    r[0x08] = kMeta[idx].a8;
    r[0x09] = kMeta[idx].a9;
    return 1u;
}

// --- F. EURO_Q (100109) Integration (10 groups x top-2 direct = 20 + PO for remaining 4 - N_auto_hosts!) ---
static bool mf_euro24_handle_euro_q_slot69(void* eq, uint32_t /*arg*/) {
    if (!is_plausible_ptr(eq)) return false;
    uint16_t pyr = e24_resolve_parent_euro_year(eq);
    if (!mf_euro24_active_for_year(pyr)) return false;
    uint8_t* eb = reinterpret_cast<uint8_t*>(eq);
    void* parent = *reinterpret_cast<void* const*>(eb + 0xD4);
    MultiHostCycle cyc = mh_resolve_cycle(MF_UID_EURO_CHAMP, pyr);
    // Explicitly purge any stale vanilla Euro-2008 (SUI 798 / AUT 755) HOST_RECORD on parent BEFORE
    // VA_EURO_Q_PICK_START(eq) runs so Euro 2028 qualifying has ZERO SUI/AUT host residue!
    if (is_plausible_ptr(parent) && cyc.total_hosts > 0u) {
        using GetHostsFn = void* (__thiscall*)(void* comp, uint8_t flag);
        void* hrec = reinterpret_cast<GetHostsFn>(VA_COMP_GET_HOSTS)(parent, 0u);
        if (is_plausible_ptr(hrec)) {
            void* n0 = mf_find_nation_by_uid(cyc.host_uids[0]);
            void* n1 = (cyc.total_hosts >= 2u) ? mf_find_nation_by_uid(cyc.host_uids[1]) : nullptr;
            if (n0) *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(hrec) + 0x08) = n0;
            *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(hrec) + 0x0C) = n1;
        }
    }
    // Store 1 in [eq + 0x190] so vanilla EURO_Q always takes the clean 10-group codepath!
    eb[0x190] = 1u;
    int need_po = euro24_calc_playoff_winners(cyc.auto_qual_count);
    using SetNumStagesFn = void (__thiscall*)(void*, uint8_t);
    reinterpret_cast<SetNumStagesFn>(VA_COMP_INIT_FLAGS)(eq, (need_po > 0) ? 2u : 1u);
    // Call native EURO_Q::pick_and_seed (0x00C2AA60) — which uses our hooked 0x00C3E570 to skip ALL auto_hosts!
    reinterpret_cast<void (__thiscall*)(void*)>(VA_EURO_Q_PICK_START)(eq);
    if (g_mf_cfg.log_events) {
        log_newgame_diag("EURO24_QUAL_INIT: yr=%u parent_yr=%u auto_hosts=%u -> 10 groups (top-2=20) + PO winners=%d (=24)",
                         static_cast<unsigned>(mf_comp_year(eq)), static_cast<unsigned>(pyr),
                         static_cast<unsigned>(cyc.auto_qual_count), need_po);
    }
    return true;
}

// Pre-adjust EURO_Q::slot71 Stage 1 team count byte (0x00C32805: B0 <2*need_po>) right before native slot71!
static bool g_e24_eq_s1_cnt_patched = false;
static uint8_t g_e24_eq_s1_cnt_orig = 0x0Au;

static void mf_euro24_pre_euro_q_slot71(void* eq, uint8_t stg_idx) {
    g_e24_eq_s1_cnt_patched = false;
    if (!is_plausible_ptr(eq) || stg_idx != 1u) return;
    uint16_t pyr = e24_resolve_parent_euro_year(eq);
    if (!mf_euro24_active_for_year(pyr)) return;
    MultiHostCycle cyc = mh_resolve_cycle(MF_UID_EURO_CHAMP, pyr);
    int need_po = euro24_calc_playoff_winners(cyc.auto_qual_count);
    uint8_t po_teams = static_cast<uint8_t>((need_po > 0) ? (need_po * 2) : 2);
    if (*reinterpret_cast<const uint8_t*>(0x00C32805u) == 0xB0u) {
        g_e24_eq_s1_cnt_orig = *reinterpret_cast<const uint8_t*>(0x00C32806u);
        patch_code_bytes(0x00C32806u, &po_teams, 1);
        g_e24_eq_s1_cnt_patched = true;
    }
}

// Post-adjust EURO_Q::slot71 settings for Euro-24 (top 2 direct in all 10 groups -> 20 direct qualifiers!)
static void mf_euro24_post_euro_q_slot71(void* eq, uint8_t stg_idx, void* settings) {
    if (g_e24_eq_s1_cnt_patched) {
        patch_code_bytes(0x00C32806u, &g_e24_eq_s1_cnt_orig, 1);
        g_e24_eq_s1_cnt_patched = false;
    }
    if (!is_plausible_ptr(eq) || !is_plausible_ptr(settings)) return;
    uint16_t pyr = e24_resolve_parent_euro_year(eq);
    if (!mf_euro24_active_for_year(pyr)) return;
    MultiHostCycle cyc = mh_resolve_cycle(MF_UID_EURO_CHAMP, pyr);
    int need_po = euro24_calc_playoff_winners(cyc.auto_qual_count);

    if (stg_idx == 0u) {
        // Patch each of the 10 group LEAGUE_STAGE_SETTINGS inside GROUP_STAGE_SETTINGS:
        //   [lss + 0x11] = 2 (top 2 direct -> 20 teams to EURO_CHAMP!)
        //   [lss + 0x12] = 0 (FIX inverted 'Pl' badge bug: DO NOT mark all 10 3rd-placed teams as 'Pl'!)
        //   Instead enable native best-N 3rd-placed Play-off tracking (gss[0x0A] |= 0x0200 + GS_ADD_BEST_PLACED)!
        uint8_t* gss = reinterpret_cast<uint8_t*>(settings);
        int8_t ng = static_cast<int8_t>(gss[0x08]);
        if (ng == 10) {
            void* arr = gss + 0x0C;
            void** avt = *reinterpret_cast<void***>(arr);
            if (is_plausible_ptr(avt)) {
                using GetFn = void* (__thiscall*)(void*, int);
                auto get_g = reinterpret_cast<GetFn>(avt[10]);
                for (int g = 0; g < ng; ++g) {
                    uint8_t* lss = reinterpret_cast<uint8_t*>(get_g(arr, g));
                    if (is_plausible_ptr(lss)) {
                        lss[0x11] = 2u;
                        lss[0x12] = 0u;
                    }
                }
            }
            if (need_po > 0) {
                *reinterpret_cast<uint16_t*>(gss + 0x0A) |= 0x0200u;
                using GsBestPlacedFn = void (__thiscall*)(void*, uint8_t, int32_t, uint8_t, int32_t, uint8_t);
                reinterpret_cast<GsBestPlacedFn>(VA_MF_GS_ADD_BEST_PLACED)(
                    gss, static_cast<uint8_t>(need_po * 2), -1, 1u /*Play-off outcome -> 'Pl'!*/, -1, 1u);
            }
        }
    }
}

// Hook EURO_Q::stage1_setup (0x00C2ACA0): pick top 2*need_po best 3rd-placed teams across 10 groups!
struct E24EqStg1Ctx {
    void* eq;
    bool  handled;
};

static void __cdecl e24_eq_stage1_inner(void* raw) {
    auto* c = reinterpret_cast<E24EqStg1Ctx*>(raw);
    c->handled = false;
    void* eq = c->eq;
    if (!is_plausible_ptr(eq) || safe_get_uid(eq) != MF_UID_EURO_QUAL) return;

    uint8_t* eb = reinterpret_cast<uint8_t*>(eq);
    void* parent = *reinterpret_cast<void* const*>(eb + 0xD4);
    uint16_t pyr = is_plausible_ptr(parent) ? mf_comp_year(parent) : (mf_comp_year(eq) + 2u);
    MultiHostCycle cyc = mh_resolve_cycle(MF_UID_EURO_CHAMP, pyr);
    int need_po = euro24_calc_playoff_winners(cyc.auto_qual_count);
    if (need_po <= 0) {
        c->handled = true; // 20 direct + 4 hosts = 24, no playoff needed!
        return;
    }

    using GetStageFn = void* (__thiscall*)(void* comp, int stg, int a2, int a3);
    void* stg0 = reinterpret_cast<GetStageFn>(VA_COMP_GET_STAGE)(eq, 0, -1, 0);
    if (!is_plausible_ptr(stg0)) return;
    int8_t ng = static_cast<int8_t>(reinterpret_cast<const uint8_t*>(stg0)[0x30]);
    if (ng != 10) return;

    RankedGroupTeam thirds[10]{};
    int n3 = 0;
    for (int g = 0; g < 10; ++g) {
        if (mf_read_group_row(stg0, g, 2, &thirds[n3])) ++n3;
    }
    int po_cnt = need_po * 2;
    if (n3 < po_cnt) return;

    // Rank 3rd-placed teams with PPG normalization (fair across 5-team and 6-team groups!)
    mf_sort_ranked_teams(thirds, n3, true);

    // Explicitly sync row[+0x46] fate badge across ALL 10 groups so ONLY the actual po_cnt selected
    // play-off teams display 'Pl' (2), top-2 display 'Q' (5), and ALL eliminated teams display nothing (0)!
    int pl_set = 0, pl_clr = 0;
    {
        uint8_t* gs = reinterpret_cast<uint8_t*>(stg0);
        void* grp_vec = gs + 0x28;
        void** gvt = *reinterpret_cast<void***>(grp_vec);
        if (is_plausible_ptr(gvt)) {
            using VecGetFn = void* (__thiscall*)(void*, int);
            auto vget = reinterpret_cast<VecGetFn>(gvt[10]);
            for (int g = 0; g < 10; ++g) {
                uint8_t* grp = reinterpret_cast<uint8_t*>(vget(grp_vec, g));
                if (!is_plausible_ptr(grp)) continue;
                uint8_t* lss = *reinterpret_cast<uint8_t**>(grp + 0x24);
                uint8_t* rows = *reinterpret_cast<uint8_t**>(grp + 0x1C);
                if (!is_plausible_ptr(lss) || !is_plausible_ptr(rows)) continue;
                int nt = static_cast<int>(static_cast<int8_t>(lss[0x0B]));
                if (nt <= 0 || nt > 16) continue;
                for (int r = 0; r < nt; ++r) {
                    uint8_t* row = rows + static_cast<size_t>(r) * 0x4Cu;
                    void* rtm = *reinterpret_cast<void**>(row + 0x00);
                    bool in_po = false;
                    if (r == 2 && is_plausible_ptr(rtm)) {
                        for (int k = 0; k < po_cnt; ++k) if (thirds[k].team == rtm) { in_po = true; break; }
                    }
                    uint8_t old_f = row[0x46];
                    uint8_t new_f = euro24_sync_qual_fate_byte_pure(r, in_po);
                    row[0x46] = new_f;
                    if (new_f == 2u) ++pl_set;
                    else if (old_f == 2u) ++pl_clr;
                }
            }
        }
    }
    g_e24_qual_audit.year              = mf_comp_year(eq);
    g_e24_qual_audit.po_entrants       = po_cnt;
    g_e24_qual_audit.pl_badges_set     = pl_set;
    g_e24_qual_audit.pl_badges_cleared = pl_clr;
    g_e24_qual_audit.exact_match       = (pl_set == po_cnt);

    FmTeamVec po_vec;
    fm_team_vec_init(&po_vec);
    // Pair seeded vs unseeded: (0 vs po_cnt-1), (1 vs po_cnt-2), ...
    for (int i = 0; i < need_po; ++i) {
        fm_team_vec_push(&po_vec, thirds[i].team);
        fm_team_vec_push(&po_vec, thirds[po_cnt - 1 - i].team);
    }

    using GameNewFn = void*   (__cdecl*)(uint32_t);
    using CupCtorFn = void*   (__thiscall*)(void*, uint8_t, void*, void*, uint8_t);
    using AttachFn  = uint8_t (__thiscall*)(void*, void*, uint8_t);
    void* cs_mem = reinterpret_cast<GameNewFn>(VA_GAME_NEW)(0x30u);
    void* cs = cs_mem ? reinterpret_cast<CupCtorFn>(VA_CUP_STAGE_CTOR)(cs_mem, 1u, &po_vec, nullptr, 0u) : nullptr;
    if (cs) {
        reinterpret_cast<AttachFn>(VA_COMP_ATTACH_STAGE)(eq, cs, 1u);
        c->handled = true;
        if (g_mf_cfg.log_events) {
            log_newgame_diag("EURO24_QUAL_PO: yr=%u selected %d best 3rd-placed teams -> %d winners (Pl_badges=%d cleared=%d match=%d)",
                             static_cast<unsigned>(mf_comp_year(eq)), po_cnt, need_po, pl_set, pl_clr,
                             g_e24_qual_audit.exact_match ? 1 : 0);
        }
    }
    fm_team_vec_destroy(&po_vec);
}

static void __fastcall hook_e24_eq_stage1(void* eq, void* /*edx*/) {
    if (is_plausible_ptr(eq) && mf_euro24_active_for_year(e24_resolve_parent_euro_year(eq))) {
        E24EqStg1Ctx ctx{ eq, false };
        if (run_guarded_call(&e24_eq_stage1_inner, &ctx) && ctx.handled) {
            return;
        }
    }
    if (g_orig_e24_eq_stg1) g_orig_e24_eq_stg1(eq);
}

// =============================================================================
// 3. Phase 1 Installation
// =============================================================================
static void install_modern_euro24_hooks() {
    mf_load_ini_config();
    if (!g_mf_cfg.enabled || !g_mf_cfg.euro24 ||
        (!era_is_modern_formats() && !era_dynamic_format_evolution_enabled())) {
        log_newgame_diag("ModernFormats Phase 1 (Euro-24): disabled via [ModernFormats] euro24=0 / FM2006_NO_EURO24=1");
        return;
    }

    static const uint8_t exp_stg1[7]  = { 0x6A, 0xFF, 0x68, 0x23, 0xAD, 0xDF, 0x00 };
    static const uint8_t exp_s71[8]   = { 0x6A, 0xFF, 0x64, 0xA1, 0x00, 0x00, 0x00, 0x00 };
    static const uint8_t exp_s108[6]  = { 0x8B, 0x44, 0x24, 0x0C, 0x33, 0xD2 };
    static const uint8_t exp_eqs1[7]  = { 0x6A, 0xFF, 0x68, 0x9B, 0xA9, 0xDF, 0x00 };

    g_orig_e24_stg1_ph = reinterpret_cast<E24Stg1PhFn>(
        install_hook(VA_E24_STG1_PLACEHOLDER, exp_stg1, sizeof(exp_stg1),
                     reinterpret_cast<void*>(&hook_e24_stage1_placeholder), true));
    g_orig_e24_slot71 = reinterpret_cast<E24Slot71Fn>(
        install_hook(VA_E24_SLOT71, exp_s71, sizeof(exp_s71),
                     reinterpret_cast<void*>(&hook_e24_slot71), true));
    g_orig_e24_slot108 = reinterpret_cast<E24Slot108Fn>(
        install_hook(VA_E24_SLOT108, exp_s108, sizeof(exp_s108),
                     reinterpret_cast<void*>(&hook_e24_slot108), true));
    g_orig_e24_eq_stg1 = reinterpret_cast<E24EqStg1Fn>(
        install_hook(VA_E24_EURO_Q_STAGE1, exp_eqs1, sizeof(exp_eqs1),
                     reinterpret_cast<void*>(&hook_e24_eq_stage1), true));

    // Patch INTER_EURO_CHAMP vtable slot[72] (0x0115BC04 + 0x120, orig 0x007560A0 stub)
    bool vt72_ok = false;
    uint32_t cur_s72 = *reinterpret_cast<const uint32_t*>(VA_E24_EURO_VT_SLOT72);
    if (cur_s72 == 0x007560A0u) {
        g_orig_e24_slot72 = reinterpret_cast<E24Slot72Fn>(cur_s72);
        uint32_t nv = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&hook_e24_slot72_on_stage_done));
        patch_code_bytes(VA_E24_EURO_VT_SLOT72, reinterpret_cast<const uint8_t*>(&nv), 4);
        vt72_ok = true;
    }

    log_newgame_diag("ModernFormats Phase 1 (Euro-24): installed (stg1=%d s71=%d s72_vt=%d s108=%d eq_po=%d)",
                     g_orig_e24_stg1_ph ? 1 : 0, g_orig_e24_slot71 ? 1 : 0,
                     vt72_ok ? 1 : 0, g_orig_e24_slot108 ? 1 : 0,
                     g_orig_e24_eq_stg1 ? 1 : 0);
}
