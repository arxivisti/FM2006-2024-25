#pragma once
/*
 * balance_hooks_mod.h -- Module 17: Minimal Toggleable Balance Hooks for FM 2006 v6.0.2f72973
 *
 * Strictly scoped to hardcoded fm.exe (6.0.2f72973) behaviors that .dat alone cannot resolve:
 *   17A. VA 0x0089AA70 (PLAYER::get_transfer_interest_in_club entry):
 *        Symmetric RUS/BLR <-> UKR transfer filter (exempts players holding 2nd citizenship
 *        of target nation). Returns -200000 when blocked. Flag: [BalanceHooks] ukr_rus_filter=1.
 *   17B. VA 0x0089C691..0x0089C699 (covers 0x0089C695 Developed -> Developing hard-kill branch):
 *        Keeps HARD_KILL (-200000) when src_dev < tgt_dev AND player_rep > eff_tgt_rep + 1500
 *        (or Underdeveloped / Tier-4 tgt_lstd < 6). When eff_tgt_rep >= player_rep - 500, replaces
 *        -75000 + HARD_KILL with smooth adaptation penalty -2500..-6000. Flag: hard_kill_curve=1.
 *   17C. VA 0x00774E10 (REGENERATION_MANAGER::can_use_foreign_player_for_nation [esp+0x40]):
 *        Reuses FM 2006's native Japan isolation flag [esp+0x40]=1 to prevent RUS/BLR <-> UKR
 *        foreign youth intake without NULL pointers, empty slots or roster underfill (native
 *        2nd-citizenship exemption at 0x00774E4A remains intact). Flag: ukr_rus_filter=1.
 *   17D. VA 0x0089AEF5 (target nation dev-state load / Module 6 dynrep Hook 3A override):
 *        Lowers dynrep threshold from unreachable eff_rep >= 7500 to raw_club_rep >= 5500
 *        (configurable via dynrep_raw_rep_min), while keeping strong-dislike check and superstar
 *        guard (player_rep <= eff_tgt_rep + 1500) so Mbappé/Haaland still refuse Tier 3-4 clubs.
 *        Flag: dynrep_threshold=1.
 *
 * STRICT SAFETY RULES:
 *   - NEVER touches training engine or vanilla CLUB_FINANCE @ 0x00A7CE4F (deferred to Beta 0.2).
 *   - ZERO GCC inline-asm (100% pure C++ + position-independent machine-code stubs in g_tramp_page).
 *   - Toggleable via fm2006_speedup.ini ([BalanceHooks] enabled, hard_kill_curve, dynrep_threshold,
 *     dynrep_raw_rep_min, ukr_rus_filter) and env kill switch FM2006_NO_BALANCE_HOOKS=1.
 *   - All .dat fixes work 100% standalone even if this DLL or module is disabled.
 */

static constexpr uintptr_t VA_XFER_INTEREST_ENTRY = 0x0089AA70; // 7B: 6A FF 68 70 94 DD 00
static constexpr uintptr_t VA_DYNREP_TGT_DEV_SITE = 0x0089AEF5; // 6B: E8 26 5E 59 00 90 (Mod6) or 8A 8D E4 00 00 00 (orig)
static constexpr uintptr_t VA_XFER_HARD_KILL      = 0x0089C691; // 9B: 29 5C 24 14 C6 44 24 7C 00 (covers 0x0089C695)
static constexpr uintptr_t VA_XFER_HARD_KILL_RET  = 0x0089C69A; // jmp 0x0089C8EB
static constexpr uintptr_t VA_REGEN_ISOLATE_CHK   = 0x00774E10; // 6B: 8B 46 04 8B 48 04
static constexpr uintptr_t VA_REGEN_ISOLATE_RET   = 0x00774E16;
// v0.4.1.8 Friendly Scheduling Chokepoints (Club & National Teams, binary-verified in fm2006_2024.exe):
static constexpr uintptr_t VA_FR_CAN_NATIONS_PLAY = 0x00B31B80; // 8B: 83 EC 10 53 8B 5C 24 18 (__thiscall bool(TEAM*, TEAM*))
static constexpr uintptr_t VA_FR_WILL_TEAM_ACCEPT = 0x00B34D40; // 6B: 64 A1 00 00 00 00       (__cdecl bool(TEAM*, TEAM*, int, PF*))
static constexpr uintptr_t VA_FR_INVITE_TEAM      = 0x00B371E0; // 7B: 6A FF 68 18 E8 DE 00    (__thiscall bool(PF*, TEAM*, int))
static constexpr uintptr_t VA_FR_PROPOSE_MATCH    = 0x00B38050; // 8B: 83 EC 0C 55 6A 00 8B E9 (__thiscall void(TEAM*, u8, TEAM*, void*, void*))
static constexpr uintptr_t VA_BAL_TEAM_GET_NATION = 0x00A18CE0; // __thiscall NATION*(TEAM*)

static constexpr uint32_t UID_NAT_UKR = 800u;
static constexpr uint32_t UID_NAT_RUS = 791u;
static constexpr uint32_t UID_NAT_BLR = 758u;

static bool    g_bal_hooks_enabled    = true;
static bool    g_bal_hard_kill_curve  = true;
static bool    g_bal_dynrep_threshold = true;
static int32_t g_bal_dynrep_raw_min   = 5500;
static bool    g_bal_ukr_rus_filter   = true;
static volatile LONG g_bal_friendly_blocks = 0;

using XferInterestFn    = int32_t (__thiscall*)(void* player, void* club,
                                                uint32_t a2, uint32_t a3, uint32_t a4,
                                                uint32_t a5, uint32_t a6);
using FrCanNationsFn    = uint8_t (__thiscall*)(void* self, void* team_a, void* team_b);
using FrWillAcceptFn    = uint8_t (__cdecl*)(void* proposer, void* invitee, int32_t fee, void* pf);
using FrInviteTeamFn    = uint8_t (__thiscall*)(void* self, void* pf, void* invitee, int32_t idx);
using FrProposeMatchFn  = void    (__thiscall*)(void* self, void* proposer, uint32_t is_home,
                                                void* invitee, void* date_ptr, void* extra);

static XferInterestFn   g_orig_xfer_interest   = nullptr;
static FrCanNationsFn   g_orig_fr_can_nations  = nullptr;
static FrWillAcceptFn   g_orig_fr_will_accept  = nullptr;
static FrInviteTeamFn   g_orig_fr_invite_team  = nullptr;
static FrProposeMatchFn g_orig_fr_propose_match= nullptr;

// Pure unit-testable decision functions
static bool is_ukr_rus_blr_blocked_pair(uint32_t nat_a, uint32_t nat_b, uint32_t nat_a_2nd) {
    if (nat_a == 0u || nat_b == 0u || nat_a == nat_b) return false;
    bool a_ru_by = (nat_a == UID_NAT_RUS || nat_a == UID_NAT_BLR);
    bool b_ru_by = (nat_b == UID_NAT_RUS || nat_b == UID_NAT_BLR);
    bool cross = (a_ru_by && nat_b == UID_NAT_UKR) || (nat_a == UID_NAT_UKR && b_ru_by);
    if (!cross) return false;
    if (nat_a_2nd != 0u && nat_a_2nd == nat_b) return false;
    return true;
}

// Pure symmetric RUS (791) <-> UKR (800) friendly separation check (clubs & national teams!)
static inline bool is_rus_ukr_friendly_blocked_pure(uint32_t nat_a, uint32_t nat_b) {
    if (nat_a == 0u || nat_b == 0u || nat_a == nat_b) return false;
    return ((nat_a == UID_NAT_RUS && nat_b == UID_NAT_UKR) ||
            (nat_a == UID_NAT_UKR && nat_b == UID_NAT_RUS));
}

static bool eval_smooth_dev_decision(int32_t orig_pen, int8_t src_dev, int8_t tgt_dev,
                                     int8_t tgt_lstd, int32_t eff_rep, int32_t player_rep,
                                     int32_t* out_pen) {
    if (orig_pen == 75000 && src_dev < tgt_dev && tgt_lstd >= 6) {
        if (player_rep > eff_rep + 1500) {
            if (out_pen) *out_pen = orig_pen;
            return false; // HARD_KILL (-200,000)
        }
        int32_t diff = player_rep - eff_rep;
        int32_t pen;
        if (diff <= 500) {
            if (diff <= -1500) {
                pen = 2500;
            } else {
                pen = 2500 + ((diff + 1500) * 3500) / 2000;
            }
            if (pen < 2500) pen = 2500;
            if (pen > 6000) pen = 6000;
        } else {
            pen = 6000 + ((diff - 500) * 16000) / 1000;
        }
        if (out_pen) *out_pen = pen;
        return true; // keep_flag = 1 (no hard-kill)
    }
    if (out_pen) *out_pen = orig_pen;
    return false;
}

static uint8_t eval_dynrep_tgt_dev(int8_t nat_dev, int32_t raw_rep, int32_t eff_rep,
                                   int8_t nat_lstd, int32_t player_rep,
                                   bool strongly_disliked, int32_t min_raw_rep) {
    if (nat_dev <= 1 || strongly_disliked) return static_cast<uint8_t>(nat_dev);
    if (raw_rep >= min_raw_rep && nat_lstd >= 6 && player_rep <= (eff_rep + 1500)) {
        return static_cast<uint8_t>(nat_dev - 1);
    }
    return static_cast<uint8_t>(nat_dev);
}

struct BalReadCtx {
    void*    player;
    void*    club;
    void*    team0;
    void*    target_nat;
    bool     check_dislike;
    uint32_t p_nat1;
    uint32_t p_nat2;
    uint32_t c_nat;
    int8_t   c_dev;
    int8_t   c_lstd;
    int32_t  c_raw_rep;
    int32_t  p_crep;
    bool     strongly_disliked;
};

static uint32_t read_nation_uid_raw(void* nat) {
    if (!is_plausible_ptr(nat)) return 0u;
    void** vt = *reinterpret_cast<void***>(nat);
    if (!is_plausible_ptr(vt)) return 0u;
    using GetUidFn = uint32_t (__thiscall*)(void*);
    auto fn = reinterpret_cast<GetUidFn>(vt[0x10 / 4]);
    if (!is_plausible_ptr(reinterpret_cast<void*>(fn))) return 0u;
    return fn(nat);
}

static void* resolve_person_base_raw(void* player) {
    if (!is_plausible_ptr(player)) return nullptr;
    const int32_t* vb = *reinterpret_cast<const int32_t* const*>(reinterpret_cast<const char*>(player) + 4);
    if (!is_plausible_ptr(vb)) return nullptr;
    int32_t disp = vb[1];
    if (disp < -4096 || disp > 4096) return nullptr;
    void* pbase = reinterpret_cast<char*>(player) + 4 + disp;
    return is_plausible_ptr(pbase) ? pbase : nullptr;
}

static void read_player_nations_raw(void* player, uint32_t* out_n1, uint32_t* out_n2) {
    *out_n1 = 0u;
    *out_n2 = 0u;
    void* pbase = resolve_person_base_raw(player);
    if (!pbase) return;
    void** vt = *reinterpret_cast<void***>(pbase);
    if (!is_plausible_ptr(vt)) return;
    using GetNatFn = void* (__thiscall*)(void*);
    auto fn_nat1 = reinterpret_cast<GetNatFn>(vt[0xB0 / 4]);
    auto fn_nat2 = reinterpret_cast<GetNatFn>(vt[0xB4 / 4]);
    if (is_plausible_ptr(reinterpret_cast<void*>(fn_nat1))) {
        void* n1 = fn_nat1(pbase);
        *out_n1 = read_nation_uid_raw(n1);
    }
    if (is_plausible_ptr(reinterpret_cast<void*>(fn_nat2))) {
        void* n2 = fn_nat2(pbase);
        *out_n2 = read_nation_uid_raw(n2);
    }
}

static bool read_player_dislikes_club_raw(void* player, void* club) {
    if (!is_plausible_ptr(club)) return false;
    void* pbase = resolve_person_base_raw(player);
    if (!pbase) return false;
    void** vt = *reinterpret_cast<void***>(pbase);
    if (!is_plausible_ptr(vt)) return false;
    using GetClubOpFn = int8_t (__thiscall*)(void*, void*);
    auto fn_op = reinterpret_cast<GetClubOpFn>(vt[0x240 / 4]);
    if (!is_plausible_ptr(reinterpret_cast<void*>(fn_op))) return false;
    return fn_op(pbase, club) <= -50;
}

static void __cdecl bal_read_xfer_ctx_inner(void* arg) {
    BalReadCtx* ctx = reinterpret_cast<BalReadCtx*>(arg);
    read_player_nations_raw(ctx->player, &ctx->p_nat1, &ctx->p_nat2);
    if (is_plausible_ptr(ctx->player)) {
        ctx->p_crep = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(
            reinterpret_cast<const char*>(ctx->player) + 0x12));
    }
    if (is_plausible_ptr(ctx->team0)) {
        ctx->c_raw_rep = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(
            reinterpret_cast<const char*>(ctx->team0) + 0x6C));
    }
    void* nat = ctx->target_nat;
    if (!nat && is_plausible_ptr(ctx->club)) {
        nat = *reinterpret_cast<void* const*>(reinterpret_cast<const char*>(ctx->club) + 0xDC);
    }
    if (is_plausible_ptr(nat)) {
        ctx->c_nat  = read_nation_uid_raw(nat);
        ctx->c_dev  = *reinterpret_cast<const int8_t*>(reinterpret_cast<const char*>(nat) + 0xE4);
        ctx->c_lstd = *reinterpret_cast<const int8_t*>(reinterpret_cast<const char*>(nat) + 0xE7);
    }
    if (ctx->check_dislike && is_plausible_ptr(ctx->player) && is_plausible_ptr(ctx->club)) {
        ctx->strongly_disliked = read_player_dislikes_club_raw(ctx->player, ctx->club);
    }
}

static int32_t transfer_market_adjust_player_interest(const void* player, const void* club, int32_t orig_interest);

static int32_t __fastcall hook_xfer_interest_entry(
    void* player, void* /*edx*/, void* club,
    uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6) {
    if (g_bal_ukr_rus_filter && is_plausible_ptr(player) && is_plausible_ptr(club)) {
        BalReadCtx ctx = {};
        ctx.player = player;
        ctx.club   = club;
        if (run_guarded_call(&bal_read_xfer_ctx_inner, &ctx)) {
            if (is_ukr_rus_blr_blocked_pair(ctx.p_nat1, ctx.c_nat, ctx.p_nat2)) {
                return -200000;
            }
        }
    }
    int32_t rc = g_orig_xfer_interest ? g_orig_xfer_interest(player, club, a2, a3, a4, a5, a6) : -200000;
    return transfer_market_adjust_player_interest(player, club, rc);
}

extern "C" void __cdecl bal_apply_smooth_dev_c(uint8_t* frame_esp, void* player_esi, int32_t orig_pen_ebx) {
    int32_t pen = orig_pen_ebx;
    bool keep = false;
    if (g_bal_hard_kill_curve && orig_pen_ebx == 75000 &&
        is_plausible_ptr(frame_esp) && is_plausible_ptr(player_esi)) {
        void* club      = *reinterpret_cast<void* const*>(frame_esp + 0xE4);
        int32_t eff_rep = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(frame_esp + 0x4C));
        int8_t src_dev  = static_cast<int8_t>(frame_esp[0x43]);
        int8_t tgt_dev  = static_cast<int8_t>(frame_esp[0x7D]);
        if (is_plausible_ptr(club)) {
            BalReadCtx ctx = {};
            ctx.player = player_esi;
            ctx.club   = club;
            if (run_guarded_call(&bal_read_xfer_ctx_inner, &ctx)) {
                keep = eval_smooth_dev_decision(orig_pen_ebx, src_dev, tgt_dev,
                                                ctx.c_lstd, eff_rep, ctx.p_crep, &pen);
            }
        }
    }
    *reinterpret_cast<int32_t*>(frame_esp + 0x14) -= pen;
    if (!keep) {
        frame_esp[0x7C] = 0;
    }
}

extern "C" void __cdecl bal_regen_isolate_chk_c(uint8_t* frame_esp, void* player_esi, void* target_nat_edi) {
    if (!g_bal_ukr_rus_filter || !is_plausible_ptr(frame_esp) ||
        !is_plausible_ptr(player_esi) || !is_plausible_ptr(target_nat_edi)) {
        return;
    }
    if (frame_esp[0x40] != 0) return;
    BalReadCtx ctx = {};
    ctx.player     = player_esi;
    ctx.target_nat = target_nat_edi;
    if (run_guarded_call(&bal_read_xfer_ctx_inner, &ctx)) {
        if (is_ukr_rus_blr_blocked_pair(ctx.p_nat1, ctx.c_nat, ctx.p_nat2)) {
            frame_esp[0x40] = 1;
        }
    }
}

extern "C" uint8_t __cdecl bal_eval_dynrep_tgt_dev_c(uint8_t* frame_esp, void* player_esi, void* target_nat_ebp) {
    if (!is_plausible_ptr(target_nat_ebp)) return 1u;
    int8_t nat_dev = *reinterpret_cast<const int8_t*>(reinterpret_cast<const char*>(target_nat_ebp) + 0xE4);
    if (!g_bal_dynrep_threshold || nat_dev <= 1 ||
        !is_plausible_ptr(frame_esp) || !is_plausible_ptr(player_esi)) {
        return static_cast<uint8_t>(nat_dev);
    }
    void* club      = *reinterpret_cast<void* const*>(frame_esp + 0xE4);
    void* team0     = *reinterpret_cast<void* const*>(frame_esp + 0x58);
    int32_t eff_rep = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(frame_esp + 0x4C));
    BalReadCtx ctx = {};
    ctx.player        = player_esi;
    ctx.club          = club;
    ctx.team0         = team0;
    ctx.target_nat    = target_nat_ebp;
    ctx.check_dislike = true;
    ctx.c_raw_rep     = eff_rep;
    if (run_guarded_call(&bal_read_xfer_ctx_inner, &ctx)) {
        return eval_dynrep_tgt_dev(nat_dev, ctx.c_raw_rep, eff_rep, ctx.c_lstd,
                                   ctx.p_crep, ctx.strongly_disliked, g_bal_dynrep_raw_min);
    }
    return static_cast<uint8_t>(nat_dev);
}

static void load_balance_hooks_ini() {
    if (env_flag_enabled("FM2006_NO_BALANCE_HOOKS")) {
        g_bal_hooks_enabled = false;
        return;
    }
    char ini_path[MAX_PATH] = {};
    DWORD n = GetModuleFileNameA(nullptr, ini_path, MAX_PATH);
    if (n > 0 && n < MAX_PATH - 32) {
        char* slash = strrchr(ini_path, '\\');
        if (slash) {
            strcpy(slash + 1, "fm2006_speedup.ini");
            g_bal_hooks_enabled = (GetPrivateProfileIntA("BalanceHooks", "enabled", 1, ini_path) != 0);
            int legacy_smooth   = GetPrivateProfileIntA("BalanceHooks", "smooth_dev_curve", 1, ini_path);
            g_bal_hard_kill_curve  = (GetPrivateProfileIntA("BalanceHooks", "hard_kill_curve", legacy_smooth, ini_path) != 0);
            g_bal_dynrep_threshold = (GetPrivateProfileIntA("BalanceHooks", "dynrep_threshold", 1, ini_path) != 0);
            int raw_min            = GetPrivateProfileIntA("BalanceHooks", "dynrep_raw_rep_min", 5500, ini_path);
            if (raw_min < 4000) raw_min = 4000;
            if (raw_min > 9000) raw_min = 9000;
            g_bal_dynrep_raw_min   = raw_min;
            g_bal_ukr_rus_filter   = (GetPrivateProfileIntA("BalanceHooks", "ukr_rus_filter", 1, ini_path) != 0);
        }
    }
}

static bool patch_site_with_op(uintptr_t site_va, uint8_t opcode, const uint8_t* exp, size_t len, const uint8_t* target) {
    if (!verify_bytes(site_va, exp, len)) return false;
    DWORD old_prot = 0;
    if (!VirtualProtect(reinterpret_cast<void*>(site_va), len, PAGE_EXECUTE_READWRITE, &old_prot)) {
        return false;
    }
    uint8_t* p = reinterpret_cast<uint8_t*>(site_va);
    p[0] = opcode;
    int32_t rel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(target) - (site_va + 5));
    memcpy(p + 1, &rel, 4);
    for (size_t i = 5; i < len; ++i) p[i] = 0x90;
    VirtualProtect(reinterpret_cast<void*>(site_va), len, old_prot, &old_prot);
    FlushInstructionCache(GetCurrentProcess(), p, len);
    return true;
}

// VEH-guarded TEAM* -> Nation UID resolver for BOTH Club teams ([team+0x40]==0) & National teams ([team+0x40]==1)
struct BalFriendlyPairCtx {
    void*    team_a;
    void*    team_b;
    void*    pf;
    uint32_t nat_a;
    uint32_t nat_b;
};

static uint32_t bal_read_team_nation_uid_raw(void* tm) {
    if (!is_plausible_ptr(tm)) return 0u;
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(tm);
    uint8_t kind = tb[0x40];
    void* owner = *reinterpret_cast<void* const*>(tb + 0x38);
    void* nat = nullptr;
    if (kind == 0u) {
        if (is_plausible_ptr(owner)) {
            nat = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(owner) + 0xDC);
        }
    } else if (kind == 1u) {
        nat = owner;
    }
    if (!is_plausible_ptr(nat)) {
        using TeamGetNatFn = void* (__thiscall*)(void*);
        nat = reinterpret_cast<TeamGetNatFn>(VA_BAL_TEAM_GET_NATION)(tm);
    }
    return read_nation_uid_raw(nat);
}

static void __cdecl bal_read_friendly_pair_inner(void* arg) {
    auto* ctx = reinterpret_cast<BalFriendlyPairCtx*>(arg);
    void* ta = ctx->team_a;
    if (!ta && is_plausible_ptr(ctx->pf)) {
        ta = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(ctx->pf) + 0x04);
    }
    ctx->nat_a = bal_read_team_nation_uid_raw(ta);
    ctx->nat_b = bal_read_team_nation_uid_raw(ctx->team_b);
}

static inline bool bal_is_friendly_pair_blocked_safe(void* team_a, void* team_b, void* pf = nullptr) {
    if (!g_bal_ukr_rus_filter) return false;
    if (!is_plausible_ptr(team_b)) return false;
    if (!is_plausible_ptr(team_a) && !is_plausible_ptr(pf)) return false;
    BalFriendlyPairCtx ctx{ team_a, team_b, pf, 0u, 0u };
    if (run_guarded_call(&bal_read_friendly_pair_inner, &ctx)) {
        if (is_rus_ukr_friendly_blocked_pure(ctx.nat_a, ctx.nat_b)) {
            InterlockedIncrement(&g_bal_friendly_blocks);
            return true;
        }
    }
    return false;
}

static uint8_t __fastcall hook_fr_can_nations_play(void* self, void* /*edx*/, void* team_a, void* team_b) {
    if (bal_is_friendly_pair_blocked_safe(team_a, team_b)) return 0u;
    return g_orig_fr_can_nations ? g_orig_fr_can_nations(self, team_a, team_b) : 0u;
}

static uint8_t __cdecl hook_fr_will_team_accept(void* proposer, void* invitee, int32_t fee, void* pf) {
    if (bal_is_friendly_pair_blocked_safe(proposer, invitee, pf)) return 0u;
    return g_orig_fr_will_accept ? g_orig_fr_will_accept(proposer, invitee, fee, pf) : 0u;
}

static uint8_t __fastcall hook_fr_invite_team(void* self, void* /*edx*/, void* pf, void* invitee, int32_t idx) {
    if (bal_is_friendly_pair_blocked_safe(nullptr, invitee, pf)) return 0u;
    return g_orig_fr_invite_team ? g_orig_fr_invite_team(self, pf, invitee, idx) : 0u;
}

static void __fastcall hook_fr_propose_match(void* self, void* /*edx*/, void* proposer, uint32_t is_home,
                                             void* invitee, void* date_ptr, void* extra) {
    if (bal_is_friendly_pair_blocked_safe(proposer, invitee)) return;
    if (g_orig_fr_propose_match) g_orig_fr_propose_match(self, proposer, is_home, invitee, date_ptr, extra);
}

static void install_balance_hooks() {
    load_balance_hooks_ini();
    if (!g_bal_hooks_enabled) {
        log_newgame_diag("BalanceHooks disabled by config/env");
        return;
    }
    if (!g_tramp_page) {
        g_tramp_page = reinterpret_cast<uint8_t*>(
            VirtualAlloc(nullptr, TRAMP_PAGE_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!g_tramp_page) return;
    }

    bool ok_17a = false, ok_17b = false, ok_17c = false, ok_17d = false;
    bool ok_17e1 = false, ok_17e2 = false, ok_17e3 = false, ok_17e4 = false;

    if (g_bal_ukr_rus_filter) {
        static const uint8_t exp_entry[7] = { 0x6A, 0xFF, 0x68, 0x70, 0x94, 0xDD, 0x00 };
        g_orig_xfer_interest = reinterpret_cast<XferInterestFn>(
            install_hook(VA_XFER_INTEREST_ENTRY, exp_entry, sizeof(exp_entry),
                         reinterpret_cast<void*>(&hook_xfer_interest_entry), true));
        ok_17a = (g_orig_xfer_interest != nullptr);

        // 17E: RUS (791) <-> UKR (800) Friendly Match / Invitation Separation (Clubs & National Teams!)
        static const uint8_t exp_fr_can[8]  = { 0x83, 0xEC, 0x10, 0x53, 0x8B, 0x5C, 0x24, 0x18 };
        static const uint8_t exp_fr_acc[6]  = { 0x64, 0xA1, 0x00, 0x00, 0x00, 0x00 };
        static const uint8_t exp_fr_inv[7]  = { 0x6A, 0xFF, 0x68, 0x18, 0xE8, 0xDE, 0x00 };
        static const uint8_t exp_fr_prop[8] = { 0x83, 0xEC, 0x0C, 0x55, 0x6A, 0x00, 0x8B, 0xE9 };
        g_orig_fr_can_nations = reinterpret_cast<FrCanNationsFn>(
            install_hook(VA_FR_CAN_NATIONS_PLAY, exp_fr_can, sizeof(exp_fr_can),
                         reinterpret_cast<void*>(&hook_fr_can_nations_play), true));
        g_orig_fr_will_accept = reinterpret_cast<FrWillAcceptFn>(
            install_hook(VA_FR_WILL_TEAM_ACCEPT, exp_fr_acc, sizeof(exp_fr_acc),
                         reinterpret_cast<void*>(&hook_fr_will_team_accept), true));
        g_orig_fr_invite_team = reinterpret_cast<FrInviteTeamFn>(
            install_hook(VA_FR_INVITE_TEAM, exp_fr_inv, sizeof(exp_fr_inv),
                         reinterpret_cast<void*>(&hook_fr_invite_team), true));
        g_orig_fr_propose_match = reinterpret_cast<FrProposeMatchFn>(
            install_hook(VA_FR_PROPOSE_MATCH, exp_fr_prop, sizeof(exp_fr_prop),
                         reinterpret_cast<void*>(&hook_fr_propose_match), true));
        ok_17e1 = (g_orig_fr_can_nations != nullptr);
        ok_17e2 = (g_orig_fr_will_accept != nullptr);
        ok_17e3 = (g_orig_fr_invite_team != nullptr);
        ok_17e4 = (g_orig_fr_propose_match != nullptr);
    }

    if (g_bal_hard_kill_curve && g_tramp_used + 32 <= TRAMP_PAGE_SIZE) {
        static const uint8_t exp_hk[9] = { 0x29, 0x5C, 0x24, 0x14, 0xC6, 0x44, 0x24, 0x7C, 0x00 };
        uint8_t* stub = g_tramp_page + g_tramp_used;
        size_t o = 0;
        stub[o++] = 0x60;
        stub[o++] = 0x8D; stub[o++] = 0x44; stub[o++] = 0x24; stub[o++] = 0x20;
        stub[o++] = 0x53;
        stub[o++] = 0x56;
        stub[o++] = 0x50;
        stub[o++] = 0xE8;
        int32_t rel_call = static_cast<int32_t>(
            reinterpret_cast<uintptr_t>(&bal_apply_smooth_dev_c) - (reinterpret_cast<uintptr_t>(stub) + o + 4));
        memcpy(stub + o, &rel_call, 4); o += 4;
        stub[o++] = 0x83; stub[o++] = 0xC4; stub[o++] = 0x0C;
        stub[o++] = 0x61;
        stub[o++] = 0xE9;
        int32_t rel_ret = static_cast<int32_t>(
            VA_XFER_HARD_KILL_RET - (reinterpret_cast<uintptr_t>(stub) + o + 4));
        memcpy(stub + o, &rel_ret, 4); o += 4;
        g_tramp_used = (g_tramp_used + o + 15) & ~size_t(15);
        ok_17b = patch_site_with_op(VA_XFER_HARD_KILL, 0xE9, exp_hk, sizeof(exp_hk), stub);
    }

    if (g_bal_ukr_rus_filter && g_tramp_used + 48 <= TRAMP_PAGE_SIZE) {
        static const uint8_t exp_reg[6] = { 0x8B, 0x46, 0x04, 0x8B, 0x48, 0x04 };
        uint8_t* stub = g_tramp_page + g_tramp_used;
        size_t o = 0;
        stub[o++] = 0x60;
        stub[o++] = 0x8D; stub[o++] = 0x44; stub[o++] = 0x24; stub[o++] = 0x20;
        stub[o++] = 0x57;
        stub[o++] = 0x56;
        stub[o++] = 0x50;
        stub[o++] = 0xE8;
        int32_t rel_call = static_cast<int32_t>(
            reinterpret_cast<uintptr_t>(&bal_regen_isolate_chk_c) - (reinterpret_cast<uintptr_t>(stub) + o + 4));
        memcpy(stub + o, &rel_call, 4); o += 4;
        stub[o++] = 0x83; stub[o++] = 0xC4; stub[o++] = 0x0C;
        stub[o++] = 0x61;
        memcpy(stub + o, exp_reg, sizeof(exp_reg)); o += sizeof(exp_reg);
        stub[o++] = 0xE9;
        int32_t rel_ret = static_cast<int32_t>(
            VA_REGEN_ISOLATE_RET - (reinterpret_cast<uintptr_t>(stub) + o + 4));
        memcpy(stub + o, &rel_ret, 4); o += 4;
        g_tramp_used = (g_tramp_used + o + 15) & ~size_t(15);
        ok_17c = patch_site_with_op(VA_REGEN_ISOLATE_CHK, 0xE9, exp_reg, sizeof(exp_reg), stub);
    }

    if (g_bal_dynrep_threshold && g_tramp_used + 32 <= TRAMP_PAGE_SIZE) {
        static const uint8_t exp_mod6[6] = { 0xE8, 0x26, 0x5E, 0x59, 0x00, 0x90 };
        static const uint8_t exp_orig[6] = { 0x8A, 0x8D, 0xE4, 0x00, 0x00, 0x00 };
        const uint8_t* matched_exp = nullptr;
        if (verify_bytes(VA_DYNREP_TGT_DEV_SITE, exp_mod6, sizeof(exp_mod6))) {
            matched_exp = exp_mod6;
        } else if (verify_bytes(VA_DYNREP_TGT_DEV_SITE, exp_orig, sizeof(exp_orig))) {
            matched_exp = exp_orig;
        }
        if (matched_exp) {
            uint8_t* stub = g_tramp_page + g_tramp_used;
            size_t o = 0;
            stub[o++] = 0x50;
            stub[o++] = 0x52;
            stub[o++] = 0x8D; stub[o++] = 0x44; stub[o++] = 0x24; stub[o++] = 0x0C;
            stub[o++] = 0x55;
            stub[o++] = 0x56;
            stub[o++] = 0x50;
            stub[o++] = 0xE8;
            int32_t rel_call = static_cast<int32_t>(
                reinterpret_cast<uintptr_t>(&bal_eval_dynrep_tgt_dev_c) - (reinterpret_cast<uintptr_t>(stub) + o + 4));
            memcpy(stub + o, &rel_call, 4); o += 4;
            stub[o++] = 0x83; stub[o++] = 0xC4; stub[o++] = 0x0C;
            stub[o++] = 0x88; stub[o++] = 0xC1;
            stub[o++] = 0x5A;
            stub[o++] = 0x58;
            stub[o++] = 0xC3;
            g_tramp_used = (g_tramp_used + o + 15) & ~size_t(15);
            ok_17d = patch_site_with_op(VA_DYNREP_TGT_DEV_SITE, 0xE8, matched_exp, 6, stub);
        }
    }

    log_newgame_diag("BalanceHooks installed: 17A(xfer_ukr_rus)=%d 17B(hard_kill)=%d 17C(regen_ukr_rus)=%d 17D(dynrep_min=%d)=%d 17E(fr_ukr_rus=%d/%d/%d/%d)",
                     ok_17a ? 1 : 0, ok_17b ? 1 : 0, ok_17c ? 1 : 0, g_bal_dynrep_raw_min, ok_17d ? 1 : 0,
                     ok_17e1 ? 1 : 0, ok_17e2 ? 1 : 0, ok_17e3 ? 1 : 0, ok_17e4 ? 1 : 0);
}
