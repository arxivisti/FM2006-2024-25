// =============================================================================
// Module 47: Personal Life 2.0 — FM Graphics Portraits + Living AI Son (v0.5.5)
// =============================================================================
// Clean-Room (CC0 1.0). Strictly opt-in via [PersonalLife] Enabled=1 and locked
// at save creation in <save>.fm.ecosystem.json ("locked": true).
//
// Binary-Verified Native Anchors (FM 2006 v6.0.2f72973):
//   - GAME_DATE:          0x014EAB38 (+0x00 int16 doy, +0x02 int16 year)
//   - g_PERSON_DB:        0x014EAA54 (DbTable* -> StepArray* of PERSON*)
//   - PERSON base p:      p-0xEC int32 DB UID, p-0xB8 uint16 dob_doy, p-0xB6 uint16 dob_yr,
//                         p-0x8C cur_team*, p-0x6C contracts TINY_ARRAY,
//                         p-0x34 RELATIONSHIPS* (ARRAY of 8B entries: +0x00 target*, +0x05 type, +0x06 str)
//   - ACTUAL_PLAYER:      +0x14 int16 CA, +0x16 int16 PA (vt 0x010F12F4)
//   - FULL_CONTRACT:      +0x08 org*, +0x10 int32 weekly_wage_gbp
//
// Core Design Guarantees:
//   1. Partner & Son portraits resolve through standard FM 2006 graphics config.xml
//      tags (graphics/pictures/personal/partner/portrait, .../son/portrait, and
//      graphics/pictures/players/<uid>/portrait) + direct .png fallback; WIC->D2D1
//      cached bitmaps (dGDI=+0, dUSER=+0); dignified vector silhouette when absent.
//   2. AI Footballer Son is 100% anti-cheat & realistic:
//      - Honest age ticking from GAME_DATE; academy intake at age 15-16 binds to a
//        fresh young player of the user's club in g_PERSON_DB and links FavPerson
//        (type=1) in RELATIONSHIPS if a free slot exists.
//      - Honest Football Pyramid PA roll:
//          ~60% modest (PA 65-110), ~30% solid pro (PA 111-140),
//          ~9% top-flight (PA 141-165), ~1% rare talent (PA 166-180); NEVER >180!
//      - Strictly AI-controlled: zero manual attribute editing; clickable profile jump.
//   3. Zero raw hex, zero internal filenames (.json/.dat/.ini) in UI strings.
// =============================================================================
#pragma once

#include <windows.h>
#include <wincodec.h>
#include <d2d1.h>
#include <dwrite.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <algorithm>

static constexpr int16_t PL2_SON_MIN_PA = EcoBalCfg::SON_PA_MIN;
static constexpr int16_t PL2_SON_MAX_PA = EcoBalCfg::SON_PA_MAX;

// -----------------------------------------------------------------------------
// 1. PERSISTENT & RUNTIME STATE (STRICTLY KEYED BY DB UIDs — NEVER ROW_ID!)
// -----------------------------------------------------------------------------
struct Pl2SaveState {
    bool    initialized;
    uint8_t family_status;             // 0=Single, 1=Partner, 2=Family (with Son)
    char    partner_name[64];
    char    partner_tag[48];           // Default: "partner" -> graphics/pictures/personal/partner/portrait
    char    son_name[64];
    char    son_tag[48];               // Default: "son"     -> graphics/pictures/personal/son/portrait
    int16_t son_birth_year;            // Ticks honestly by GAME_DATE (0x014EAB38)
    int16_t son_birth_doy;

    // Living AI Footballer Son (bound to real g_PERSON_DB regen at age 15-16!)
    bool    son_graduated;
    int32_t son_person_uid;            // STRICT DB UID (p - 0xEC) — NEVER runtime row_id!
    int32_t son_club_uid;              // STRICT CLUB+0x14 DB UID
    int16_t son_rolled_pa;             // Honest football pyramid PA (65..180)
    uint8_t son_pa_tier;               // 0=Modest(65-110), 1=Pro(111-140), 2=TopFlight(141-165), 3=Rare(166-180)
    bool    son_fav_linked;            // True if native RELATIONSHIPS type=1 FavPerson written
    uint8_t son_career_phase;          // 0=Youth, 1=Active Player, 2=Retired->Coach/Staff, 3=Retired from Football
    int16_t son_retired_year;          // Recorded safely when son retires (0 dangling pointers!)

    // Organic Career & Relocation Axis (Zero Sims gimmicks)
    uint8_t lifestyle_tier;            // 0=Modest, 1=Comfort, 2=Premium, 3=Tycoon
    int32_t home_nation_uid;
    int32_t current_nation_uid;
    int32_t last_reloc_abs_day;
    int     family_adaptation_100;     // 0..100 (100=settled; dips gently on cross-border moves)
    int     stress_100;                // 0..100 (work-life balance)
    bool    charity_active;
    int     network_100;
    int32_t last_month_key;
};

struct Pl2SonLiveInfo {
    bool    bound;
    uint8_t career_phase;              // 0=Youth, 1=Active Player, 2=Coach/Staff, 3=Retired (pruned from DB)
    int32_t person_uid;
    char    display_name[72];
    char    club_name[64];
    char    pos_tag[16];
    int     age;
    int16_t ca;
    int16_t pa;
    int32_t value_gbp;
    int32_t weekly_wage_gbp;
};

struct Pl2PortraitSlot {
    wchar_t       loaded_path[MAX_PATH];
    bool          attempted;
    bool          has_image;
    ID2D1Bitmap*  bmp;
    ID2D1RenderTarget* owner_rt;

    void release() {
        if (bmp) { bmp->Release(); bmp = nullptr; }
        owner_rt = nullptr;
        has_image = false;
        attempted = false;
        loaded_path[0] = L'\0';
    }
};

struct Pl2Runtime {
    Pl2SaveState    state;
    Pl2SonLiveInfo  son_live;
    Pl2PortraitSlot partner_portrait;
    Pl2PortraitSlot son_portrait;

    // Live context read from engine
    int16_t cur_year;
    int16_t cur_doy;
    int32_t cur_abs_day;
    int32_t manager_uid;
    int32_t manager_weekly_wage_gbp;
    int64_t owner_personal_cash_gbp;
    char    manager_name[72];
    char    club_name[64];
    int32_t club_uid;
    int32_t club_nation_uid;

    // Inline zero-HWND text edit state (0=none, 1=partner_name, 2=son_name)
    uint8_t edit_field;
    char    edit_buf[64];
    char    status_ru[180];
    char    status_en[180];

    // Clickable rects
    D2D1_RECT_F rc_close;
    D2D1_RECT_F rc_fam_btn[3];
    D2D1_RECT_F rc_edit_partner;
    D2D1_RECT_F rc_edit_son;
    D2D1_RECT_F rc_edit_save;
    D2D1_RECT_F rc_edit_cancel;
    D2D1_RECT_F rc_open_son_profile;
    D2D1_RECT_F rc_refresh_portraits;
    D2D1_RECT_F rc_life_btn[4];
    D2D1_RECT_F rc_charity_btn;
    D2D1_RECT_F rc_rest_btn;
};

static Pl2Runtime g_pl2 = {};

// -----------------------------------------------------------------------------
// 2. HONEST FOOTBALL PYRAMID PA DISTRIBUTION (ANTI-CHEAT: 0% PA > 180!)
// -----------------------------------------------------------------------------
struct Pl2PaRollResult {
    int16_t pa;
    uint8_t tier; // 0=Modest(65..110), 1=Pro(111..140), 2=TopFlight(141..165), 3=Rare(166..180)
};

static inline uint64_t pl2_splitmix64(uint64_t& x) {
    uint64_t z = (x += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

static inline Pl2PaRollResult pl2_roll_son_pa_pure(uint64_t seed) {
    uint64_t s = seed ^ 0x51A7E29B44D9C3F1ULL;
    uint64_t r1 = pl2_splitmix64(s);
    uint64_t r2 = pl2_splitmix64(s);
    uint32_t bucket = static_cast<uint32_t>(r1 % 1000ULL);
    Pl2PaRollResult res{};
    if (bucket < 600u) {
        // ~60%: modest amateur / lower-division level (PA 65..110)
        res.tier = 0u;
        res.pa   = static_cast<int16_t>(65 + static_cast<int>(r2 % 46ULL));
    } else if (bucket < 900u) {
        // ~30%: solid professional (PA 111..140)
        res.tier = 1u;
        res.pa   = static_cast<int16_t>(111 + static_cast<int>(r2 % 30ULL));
    } else if (bucket < 990u) {
        // ~9%: strong top-flight player (PA 141..165)
        res.tier = 2u;
        res.pa   = static_cast<int16_t>(141 + static_cast<int>(r2 % 25ULL));
    } else {
        // ~1%: rare elite youth talent (PA 166..180) — NEVER guaranteed PA 200!
        res.tier = 3u;
        res.pa   = static_cast<int16_t>(166 + static_cast<int>(r2 % 15ULL));
    }
    if (res.pa < PL2_SON_MIN_PA) res.pa = PL2_SON_MIN_PA;
    if (res.pa > PL2_SON_MAX_PA) res.pa = PL2_SON_MAX_PA;
    return res;
}

static inline const char* pl2_son_tier_label(uint8_t tier, bool ru) {
    if (ru) {
        switch (tier) {
            case 1u: return "Крепкий профессионал";
            case 2u: return "Уровень высшей лиги";
            case 3u: return "Редкий талант";
            default: return "Уровень низших лиг";
        }
    }
    switch (tier) {
        case 1u: return "Solid Professional";
        case 2u: return "Top Division Player";
        case 3u: return "Rare Talent";
        default: return "Lower Division Player";
    }
}

static inline void pl2_init_default_state_pure(Pl2SaveState& st, int16_t cur_year, int32_t nat_uid,
                                               int32_t weekly_wage_gbp = 0, bool is_owner = false,
                                               int64_t owner_cash_gbp = 0) {
    memset(&st, 0, sizeof(st));
    st.initialized           = true;
    st.family_status         = 2u; // Family (Partner + Son)
    snprintf(st.partner_name, sizeof(st.partner_name), "Claire");
    snprintf(st.partner_tag,  sizeof(st.partner_tag),  "partner");
    snprintf(st.son_name,     sizeof(st.son_name),     "Lucas");
    snprintf(st.son_tag,      sizeof(st.son_tag),      "son");
    st.son_birth_year        = static_cast<int16_t>((cur_year >= 1980 ? cur_year : static_cast<int16_t>(era_start_year())) - 14);
    st.son_birth_doy         = 120;
    st.lifestyle_tier        = (weekly_wage_gbp > 0 || is_owner)
                             ? eco_bal_auto_lifestyle_tier_pure(weekly_wage_gbp, is_owner, owner_cash_gbp)
                             : 0u; // Modest by default when wage unknown -> never starts in deficit
    st.home_nation_uid       = nat_uid;
    st.current_nation_uid    = nat_uid;
    st.family_adaptation_100 = 88;
    st.stress_100            = 18;
    st.network_100           = 26;
}

static inline int pl2_compute_son_age_pure(const Pl2SaveState& st, int16_t cur_year, int16_t cur_doy) {
    if (st.son_birth_year <= 0 || cur_year <= 0) return 0;
    int age = static_cast<int>(cur_year) - static_cast<int>(st.son_birth_year);
    if (cur_doy < st.son_birth_doy) --age;
    return (age < 0) ? 0 : age;
}

static inline void pl2_sanitize_name_pure(const char* src, char* dst, size_t cap) {
    if (!dst || cap == 0) return;
    dst[0] = '\0';
    if (!src) return;
    size_t o = 0;
    for (size_t i = 0; src[i] && o + 1 < cap; ++i) {
        unsigned char c = static_cast<unsigned char>(src[i]);
        if (c < 0x20u || c == '"' || c == '\\' || c == '<' || c == '>') continue;
        dst[o++] = static_cast<char>(c);
    }
    while (o > 0 && dst[o - 1] == ' ') --o;
    dst[o] = '\0';
}

// -----------------------------------------------------------------------------
// 3. REAL NATIVE RELATIONSHIPS WRITE (FavPerson type=1, SAFE CAPACITY GUARD!)
//    Layout verified in FM 2006 binary:
//      rels = *(uint8_t**)(person_base - 0x34)
//      +0x04 uint8_t* data (8-byte entries: +0x00 void* target, +0x05 u8 type, +0x06 u8 str)
//      +0x08 int8_t count
//      +0x0C int32_t / int8_t capacity (in FM06 StepArray: +0x0C cap)
//    NEVER reallocates FM06 heap: only writes if existing entry matches OR
//    count < cap (with safe bounds 0 <= count < cap <= 24)!
// -----------------------------------------------------------------------------
static inline bool pl2_write_fav_person_rel_pure(uint8_t* rels_arr, const void* target_person_iface, uint8_t strength) {
    if (!rels_arr || !target_person_iface) return false;
    uint8_t* data = *reinterpret_cast<uint8_t* const*>(rels_arr + 0x04u);
    int8_t*  pcnt = reinterpret_cast<int8_t*>(rels_arr + 0x08u);
    int32_t  cap  = *reinterpret_cast<const int32_t*>(rels_arr + 0x0Cu);
    if (!data) return false;
    int cnt = static_cast<int>(*pcnt);
    if (cnt < 0 || cnt > 24) return false;
    // Clamp cap conservatively (some int8 StepArrays store byte cap at +0x09 or int32 at +0x0C)
    int eff_cap = (cap >= cnt && cap <= 32) ? cap : static_cast<int>(*reinterpret_cast<const int8_t*>(rels_arr + 0x09u));
    if (eff_cap < cnt || eff_cap > 32) eff_cap = cnt;

    uint8_t str = (strength > 100u) ? 100u : ((strength < 1u) ? 100u : strength);
    for (int i = 0; i < cnt; ++i) {
        uint8_t* ent = data + static_cast<size_t>(i) * 8u;
        if (*reinterpret_cast<const void* const*>(ent) == target_person_iface && ent[5] == 1u) {
            ent[6] = str;
            return true;
        }
    }
    if (cnt < eff_cap) {
        uint8_t* ent = data + static_cast<size_t>(cnt) * 8u;
        memset(ent, 0, 8u);
        *reinterpret_cast<const void**>(ent) = target_person_iface;
        ent[5] = 1u;  // FavPerson!
        ent[6] = str; // 100% bond
        *pcnt  = static_cast<int8_t>(cnt + 1);
        return true;
    }
    return false;
}

// Pure academy intake binder (shared by live engine & unit tests!)
static inline bool pl2_graduate_son_to_player_pure(
    Pl2SaveState& st, int32_t regen_uid, int32_t club_uid,
    uint8_t* actual_player_ptr, uint8_t* son_rels_ptr, const void* manager_person_iface,
    uint64_t rng_seed) {
    if (st.son_graduated || regen_uid <= 0 || !actual_player_ptr) return false;
    Pl2PaRollResult roll = pl2_roll_son_pa_pure(rng_seed);
    int16_t* p_ca = reinterpret_cast<int16_t*>(actual_player_ptr + 0x14u);
    int16_t* p_pa = reinterpret_cast<int16_t*>(actual_player_ptr + 0x16u);
    *p_pa = roll.pa;
    if (*p_ca > roll.pa) *p_ca = roll.pa; // Strictly consistent, NEVER boosts CA!

    st.son_graduated    = true;
    st.son_person_uid   = regen_uid;
    st.son_club_uid     = club_uid;
    st.son_rolled_pa    = roll.pa;
    st.son_pa_tier      = roll.tier;
    st.son_career_phase = 1u; // Active Player
    st.son_fav_linked   = (son_rels_ptr && manager_person_iface)
                        ? pl2_write_fav_person_rel_pure(son_rels_ptr, manager_person_iface, 100u)
                        : false;
    return true;
}

// Safe UID-only AI Son lifecycle resolver (50+ year safety: handles retirement to Coach/Staff OR DB removal with 0 dangling ptrs!)
struct Pl2UidProbeEntry {
    int32_t person_uid;
    bool    is_player;
    bool    is_non_player;
    int16_t ca;
    int16_t pa;
    int32_t value_gbp;
    int     age;
    char    display_name[72];
    char    club_name[64];
    char    pos_tag[16];
};

static inline void pl2_resolve_son_lifecycle_by_uid_pure(
    Pl2SaveState& st, const Pl2UidProbeEntry* db_entries, int db_count,
    int16_t cur_year, int16_t cur_doy, Pl2SonLiveInfo& out) {
    memset(&out, 0, sizeof(out));
    int age_cal = pl2_compute_son_age_pure(st, cur_year, cur_doy);
    out.age = age_cal;
    if (!st.son_graduated || st.son_person_uid <= 0) {
        st.son_career_phase = 0u;
        out.career_phase    = 0u;
        return;
    }
    for (int i = 0; i < db_count && db_entries; ++i) {
        if (db_entries[i].person_uid != st.son_person_uid) continue;
        out.bound      = true;
        out.person_uid = st.son_person_uid;
        out.age        = (db_entries[i].age > 0) ? db_entries[i].age : age_cal;
        snprintf(out.display_name, sizeof(out.display_name), "%s",
                 db_entries[i].display_name[0] ? db_entries[i].display_name : st.son_name);
        snprintf(out.club_name, sizeof(out.club_name), "%s", db_entries[i].club_name);
        if (db_entries[i].is_player) {
            st.son_career_phase = 1u;
            out.career_phase    = 1u;
            out.ca              = db_entries[i].ca;
            out.pa              = db_entries[i].pa;
            out.value_gbp       = db_entries[i].value_gbp;
            snprintf(out.pos_tag, sizeof(out.pos_tag), "%s",
                     db_entries[i].pos_tag[0] ? db_entries[i].pos_tag : "MID");
        } else if (db_entries[i].is_non_player) {
            if (st.son_career_phase < 2u && st.son_retired_year == 0) st.son_retired_year = cur_year;
            st.son_career_phase = 2u; // Retired player -> Coach / Staff!
            out.career_phase    = 2u;
            snprintf(out.pos_tag, sizeof(out.pos_tag), "Staff");
        } else {
            if (st.son_retired_year == 0) st.son_retired_year = cur_year;
            st.son_career_phase = 3u;
            out.career_phase    = 3u;
            out.bound           = false;
        }
        return;
    }
    // Not found in g_PERSON_DB -> cleanly retired & purged by engine (ZERO dangling pointers!)
    if (st.son_retired_year == 0) st.son_retired_year = cur_year;
    st.son_career_phase = 3u;
    out.career_phase    = 3u;
    out.bound           = false;
    out.person_uid      = 0;
    snprintf(out.display_name, sizeof(out.display_name), "%s", st.son_name[0] ? st.son_name : "Son");
}

// -----------------------------------------------------------------------------
// 4. STANDARD FM 2006 GRAPHICS TAG (config.xml) & DIRECT .PNG RESOLVER + WIC
// -----------------------------------------------------------------------------
static inline bool pl2_file_exists_w(const wchar_t* path) {
    if (!path || !path[0]) return false;
    DWORD attr = GetFileAttributesW(path);
    return (attr != INVALID_FILE_ATTRIBUTES) && ((attr & FILE_ATTRIBUTE_DIRECTORY) == 0u);
}

// Parses standard FM 2006 config.xml: <record from="alice" to="graphics/pictures/personal/partner/portrait"/>
static inline bool pl2_lookup_config_xml_tag_pure(
    const char* xml_text, const char* target_tag, char* out_from, size_t out_cap) {
    if (!xml_text || !target_tag || !target_tag[0] || !out_from || out_cap < 4) return false;
    out_from[0] = '\0';
    const char* p = xml_text;
    while ((p = strstr(p, "<record")) != nullptr) {
        const char* end = strchr(p, '>');
        if (!end) break;
        const char* to_k = strstr(p, "to=\"");
        const char* fr_k = strstr(p, "from=\"");
        if (to_k && fr_k && to_k < end && fr_k < end) {
            const char* to_v = to_k + 4;
            const char* to_e = strchr(to_v, '"');
            const char* fr_v = fr_k + 6;
            const char* fr_e = strchr(fr_v, '"');
            if (to_e && fr_e && to_e < end && fr_e < end) {
                size_t tlen = static_cast<size_t>(to_e - to_v);
                if (tlen == strlen(target_tag) && _strnicmp(to_v, target_tag, tlen) == 0) {
                    size_t flen = static_cast<size_t>(fr_e - fr_v);
                    if (flen > 0 && flen + 1 < out_cap) {
                        memcpy(out_from, fr_v, flen);
                        out_from[flen] = '\0';
                        return true;
                    }
                }
            }
        }
        p = end + 1;
    }
    return false;
}

static inline bool pl2_try_config_xml_dir_w(const wchar_t* dir_w, const char* target_tag, wchar_t* out_png, size_t cap) {
    if (!dir_w || !dir_w[0] || !target_tag || !out_png) return false;
    wchar_t xml_w[MAX_PATH] = {};
    _snwprintf(xml_w, MAX_PATH - 1, L"%ls\\config.xml", dir_w);
    HANDLE h = CreateFileW(xml_w, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    static char s_xbuf[65536];
    DWORD rd = 0;
    BOOL ok = ReadFile(h, s_xbuf, sizeof(s_xbuf) - 1, &rd, nullptr);
    CloseHandle(h);
    if (!ok || rd == 0) return false;
    s_xbuf[rd] = '\0';

    char rel[160] = {};
    if (!pl2_lookup_config_xml_tag_pure(s_xbuf, target_tag, rel, sizeof(rel))) return false;
    // Strip path traversal
    if (strstr(rel, "..")) return false;
    wchar_t rel_w[160] = {};
    MultiByteToWideChar(CP_UTF8, 0, rel, -1, rel_w, 160);
    for (wchar_t* c = rel_w; *c; ++c) if (*c == L'/') *c = L'\\';

    wchar_t cand[MAX_PATH] = {};
    size_t rlen = wcslen(rel_w);
    bool has_ext = (rlen >= 4 && (_wcsicmp(rel_w + rlen - 4, L".png") == 0 || _wcsicmp(rel_w + rlen - 4, L".jpg") == 0));
    if (has_ext) _snwprintf(cand, MAX_PATH - 1, L"%ls\\%ls", dir_w, rel_w);
    else         _snwprintf(cand, MAX_PATH - 1, L"%ls\\%ls.png", dir_w, rel_w);

    if (pl2_file_exists_w(cand)) {
        wcsncpy(out_png, cand, cap - 1);
        out_png[cap - 1] = L'\0';
        return true;
    }
    return false;
}

static inline bool pl2_resolve_portrait_in_root_w(
    const wchar_t* root_dir, const char* tag_key, int32_t person_uid, const char* display_name,
    wchar_t* out_png, size_t cap) {
    if (!root_dir || !root_dir[0] || !out_png || cap < 16) return false;
    out_png[0] = L'\0';

    wchar_t personal_dir[MAX_PATH] = {};
    wchar_t players_dir[MAX_PATH]  = {};
    _snwprintf(personal_dir, MAX_PATH - 1, L"%ls\\graphics\\pictures\\personal", root_dir);
    _snwprintf(players_dir,  MAX_PATH - 1, L"%ls\\graphics\\pictures\\players",  root_dir);

    // 1. Standard FM player facepack config.xml tag by real DB UID (for graduated AI Son!)
    if (person_uid > 0) {
        char uid_tag[96];
        snprintf(uid_tag, sizeof(uid_tag), "graphics/pictures/players/%d/portrait", person_uid);
        if (pl2_try_config_xml_dir_w(players_dir, uid_tag, out_png, cap)) return true;
        if (pl2_try_config_xml_dir_w(personal_dir, uid_tag, out_png, cap)) return true;
        wchar_t cand[MAX_PATH] = {};
        _snwprintf(cand, MAX_PATH - 1, L"%ls\\%d.png", players_dir, person_uid);
        if (pl2_file_exists_w(cand)) { wcsncpy(out_png, cand, cap - 1); out_png[cap - 1] = L'\0'; return true; }
        _snwprintf(cand, MAX_PATH - 1, L"%ls\\%d.png", personal_dir, person_uid);
        if (pl2_file_exists_w(cand)) { wcsncpy(out_png, cand, cap - 1); out_png[cap - 1] = L'\0'; return true; }
    }

    // 2. Standard personal graphics tag in config.xml (e.g. graphics/pictures/personal/partner/portrait)
    if (tag_key && tag_key[0]) {
        char ptag[112];
        snprintf(ptag, sizeof(ptag), "graphics/pictures/personal/%s/portrait", tag_key);
        if (pl2_try_config_xml_dir_w(personal_dir, ptag, out_png, cap)) return true;
        wchar_t t_w[64] = {};
        MultiByteToWideChar(CP_UTF8, 0, tag_key, -1, t_w, 64);
        wchar_t cand[MAX_PATH] = {};
        _snwprintf(cand, MAX_PATH - 1, L"%ls\\%ls.png", personal_dir, t_w);
        if (pl2_file_exists_w(cand)) { wcsncpy(out_png, cand, cap - 1); out_png[cap - 1] = L'\0'; return true; }
    }

    // 3. Direct PNG by clean display name (e.g. Claire.png / Lucas.png)
    if (display_name && display_name[0]) {
        char clean[64] = {};
        size_t o = 0;
        for (size_t i = 0; display_name[i] && o + 1 < sizeof(clean); ++i) {
            unsigned char c = static_cast<unsigned char>(display_name[i]);
            if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|') continue;
            clean[o++] = static_cast<char>(c);
        }
        if (o > 0) {
            wchar_t nm_w[64] = {};
            MultiByteToWideChar(CP_UTF8, 0, clean, -1, nm_w, 64);
            wchar_t cand[MAX_PATH] = {};
            _snwprintf(cand, MAX_PATH - 1, L"%ls\\%ls.png", personal_dir, nm_w);
            if (pl2_file_exists_w(cand)) { wcsncpy(out_png, cand, cap - 1); out_png[cap - 1] = L'\0'; return true; }
        }
    }
    return false;
}

static inline bool pl2_resolve_portrait_any_w(
    const wchar_t* game_base_dir, const char* tag_key, int32_t person_uid, const char* display_name,
    wchar_t* out_png, size_t cap) {
    // Root 1: User Documents\Sports Interactive\Football Manager 2006
    wchar_t docs[MAX_PATH] = {};
    if (GetEnvironmentVariableW(L"USERPROFILE", docs, MAX_PATH) > 0) {
        wchar_t si_root[MAX_PATH] = {};
        _snwprintf(si_root, MAX_PATH - 1, L"%ls\\Documents\\Sports Interactive\\Football Manager 2006", docs);
        if (pl2_resolve_portrait_in_root_w(si_root, tag_key, person_uid, display_name, out_png, cap)) return true;
    }
    // Root 2: Game directory data/
    if (game_base_dir && game_base_dir[0]) {
        wchar_t data_root[MAX_PATH] = {};
        _snwprintf(data_root, MAX_PATH - 1, L"%ls\\data", game_base_dir);
        if (pl2_resolve_portrait_in_root_w(data_root, tag_key, person_uid, display_name, out_png, cap)) return true;
        if (pl2_resolve_portrait_in_root_w(game_base_dir, tag_key, person_uid, display_name, out_png, cap)) return true;
    }
    return false;
}

// Loads a PNG file into a Direct2D ID2D1Bitmap* via WIC (0 GDI/USER handle leaks!)
static inline ID2D1Bitmap* pl2_load_png_d2d_bitmap(ID2D1RenderTarget* rt, const wchar_t* file_path) {
    return (rt && file_path && pl2_file_exists_w(file_path)) ? fmui_load_bitmap_w(rt, file_path) : nullptr;
}

static inline void pl2_ensure_portrait_slot(
    Pl2PortraitSlot& slot, ID2D1RenderTarget* rt, const wchar_t* game_base_dir,
    const char* tag_key, int32_t person_uid, const char* display_name) {
    if (slot.owner_rt != rt) {
        slot.release();
        slot.owner_rt = rt;
    }
    if (slot.attempted) return;
    slot.attempted = true;
    wchar_t found[MAX_PATH] = {};
    if (pl2_resolve_portrait_any_w(game_base_dir, tag_key, person_uid, display_name, found, MAX_PATH)) {
        slot.bmp = pl2_load_png_d2d_bitmap(rt, found);
        if (slot.bmp) {
            wcsncpy(slot.loaded_path, found, MAX_PATH - 1);
            slot.loaded_path[MAX_PATH - 1] = L'\0';
            slot.has_image = true;
        }
    }
}

// -----------------------------------------------------------------------------
// 5. SIDECAR JSON SERIALIZER & PARSER ("personal_life2" block inside ecosystem.json)
// -----------------------------------------------------------------------------
static inline bool pl2_append_json_block_pure(const Pl2SaveState& st, char* buf, size_t cap, size_t& pos) {
    char ep[120] = {}, ept[80] = {}, es[120] = {}, est[80] = {};
    dof_json_escape(st.partner_name, ep,  sizeof(ep));
    dof_json_escape(st.partner_tag,  ept, sizeof(ept));
    dof_json_escape(st.son_name,     es,  sizeof(es));
    dof_json_escape(st.son_tag,      est, sizeof(est));
    int n = snprintf(buf + pos, (pos < cap) ? (cap - pos) : 0,
        ",\n  \"personal_life2\": {\n"
        "    \"init\":%d,\"fam\":%u,\"pnm\":\"%s\",\"ptag\":\"%s\",\"snm\":\"%s\",\"stag\":\"%s\","
        "\"sby\":%d,\"sbd\":%d,\"sgrad\":%d,\"suid\":%d,\"scuid\":%d,\"spa\":%d,\"stier\":%u,\"sfav\":%d,\"sph\":%u,\"sry\":%d,"
        "\"ltier\":%u,\"hnat\":%d,\"cnat\":%d,\"rday\":%d,\"adap\":%d,\"str\":%d,\"char\":%d,\"net\":%d,\"mk\":%d\n"
        "  }",
        st.initialized ? 1 : 0, static_cast<unsigned>(st.family_status), ep, ept, es, est,
        static_cast<int>(st.son_birth_year), static_cast<int>(st.son_birth_doy),
        st.son_graduated ? 1 : 0, st.son_person_uid, st.son_club_uid,
        static_cast<int>(st.son_rolled_pa), static_cast<unsigned>(st.son_pa_tier), st.son_fav_linked ? 1 : 0,
        static_cast<unsigned>(st.son_career_phase), static_cast<int>(st.son_retired_year),
        static_cast<unsigned>(st.lifestyle_tier), st.home_nation_uid, st.current_nation_uid,
        st.last_reloc_abs_day, st.family_adaptation_100, st.stress_100,
        st.charity_active ? 1 : 0, st.network_100, st.last_month_key);
    if (n < 0 || pos + static_cast<size_t>(n) >= cap) return false;
    pos += static_cast<size_t>(n);
    return true;
}

static inline void pl2_parse_json_block_pure(const char* json, Pl2SaveState& out) {
    memset(&out, 0, sizeof(out));
    if (!json) return;
    const char* p = strstr(json, "\"personal_life2\"");
    if (!p) return;
    p = strchr(p, '{');
    if (!p) return;
    int depth = 0;
    const char* q = p;
    while (*q) {
        if (*q == '{') ++depth;
        else if (*q == '}') { if (--depth == 0) break; }
        ++q;
    }
    if (depth != 0) return;

    auto rd_i = [](const char* a, const char* b, const char* k, int def) -> int {
        char pat[32]; snprintf(pat, sizeof(pat), "\"%s\":", k);
        const char* f = strstr(a, pat);
        if (!f || f >= b) return def;
        f += strlen(pat);
        while (f < b && (*f == ' ' || *f == '\t')) ++f;
        return static_cast<int>(_strtoi64(f, nullptr, 10));
    };
    auto rd_s = [](const char* a, const char* b, const char* k, char* dst, size_t cap) {
        if (!dst || !cap) return;
        dst[0] = '\0';
        char pat[32]; snprintf(pat, sizeof(pat), "\"%s\":", k);
        const char* f = strstr(a, pat);
        if (!f || f >= b) return;
        f += strlen(pat);
        while (f < b && (*f == ' ' || *f == '\t')) ++f;
        if (f >= b || *f != '"') return;
        ++f;
        size_t o = 0;
        while (f < b && *f && *f != '"' && o + 1 < cap) {
            if (*f == '\\' && f + 1 < b) ++f;
            dst[o++] = *f++;
        }
        dst[o] = '\0';
    };

    out.initialized           = (rd_i(p, q, "init", 1) != 0);
    out.family_status         = static_cast<uint8_t>(std::max(0, std::min(2, rd_i(p, q, "fam", 2))));
    rd_s(p, q, "pnm",  out.partner_name, sizeof(out.partner_name));
    rd_s(p, q, "ptag", out.partner_tag,  sizeof(out.partner_tag));
    rd_s(p, q, "snm",  out.son_name,     sizeof(out.son_name));
    rd_s(p, q, "stag", out.son_tag,      sizeof(out.son_tag));
    if (!out.partner_tag[0]) snprintf(out.partner_tag, sizeof(out.partner_tag), "partner");
    if (!out.son_tag[0])     snprintf(out.son_tag,     sizeof(out.son_tag),     "son");
    out.son_birth_year        = static_cast<int16_t>(rd_i(p, q, "sby", 2010));
    out.son_birth_doy         = static_cast<int16_t>(rd_i(p, q, "sbd", 120));
    out.son_graduated         = (rd_i(p, q, "sgrad", 0) != 0);
    out.son_person_uid        = rd_i(p, q, "suid",  0);
    out.son_club_uid          = rd_i(p, q, "scuid", 0);
    out.son_rolled_pa         = static_cast<int16_t>(rd_i(p, q, "spa", 0));
    out.son_pa_tier           = static_cast<uint8_t>(std::max(0, std::min(3, rd_i(p, q, "stier", 0))));
    out.son_fav_linked        = (rd_i(p, q, "sfav", 0) != 0);
    out.son_career_phase      = static_cast<uint8_t>(std::max(0, std::min(3, rd_i(p, q, "sph", out.son_graduated ? 1 : 0))));
    out.son_retired_year      = static_cast<int16_t>(rd_i(p, q, "sry", 0));
    out.lifestyle_tier        = static_cast<uint8_t>(std::max(0, std::min(3, rd_i(p, q, "ltier", 1))));
    out.home_nation_uid       = rd_i(p, q, "hnat", 0);
    out.current_nation_uid    = rd_i(p, q, "cnat", 0);
    out.last_reloc_abs_day    = rd_i(p, q, "rday", 0);
    out.family_adaptation_100 = std::max(0, std::min(100, rd_i(p, q, "adap", 88)));
    out.stress_100            = std::max(0, std::min(100, rd_i(p, q, "str", 18)));
    out.charity_active        = (rd_i(p, q, "char", 0) != 0);
    out.network_100           = std::max(0, std::min(100, rd_i(p, q, "net", 26)));
    out.last_month_key        = rd_i(p, q, "mk", 0);
}

// -----------------------------------------------------------------------------
// 6. PERSONAL SCREEN: PARTNER, SON, LIFESTYLE
// -----------------------------------------------------------------------------
static inline void pl2_paint_docked_screen(
    ID2D1RenderTarget* rt, ID2D1SolidColorBrush* br, DofD2DTextCache& tx,
    const DofThemePalette& /*pal*/, float fw, float fh, bool ru, double mrate, const char* msym,
    const wchar_t* game_base_dir, uint8_t career_mode) {
    FmUi u = fmui_begin_docked(rt, br, tx, fw, fh, ru);
    const auto& st = g_pl2.state;
    pl2_ensure_portrait_slot(g_pl2.partner_portrait, rt, game_base_dir, st.partner_tag, 0, st.partner_name);
    pl2_ensure_portrait_slot(g_pl2.son_portrait, rt, game_base_dir, st.son_tag, st.son_person_uid, st.son_name);

    const D2D1_RECT_F none = fmui_rc(0.f, 0.f, 0.f, 0.f);
    g_pl2.rc_edit_partner = g_pl2.rc_edit_son = g_pl2.rc_edit_save = g_pl2.rc_edit_cancel = none;
    g_pl2.rc_open_son_profile = g_pl2.rc_refresh_portraits = g_pl2.rc_charity_btn = g_pl2.rc_rest_btn = none;
    char v[128], m[32];
    auto money = [&](int64_t g, uint32_t fl) -> const char* { fmui_money(g, mrate, msym, fl, ru, m, sizeof(m)); return m; };

    snprintf(v, sizeof(v), "%s - %s", g_pl2.manager_name[0] ? g_pl2.manager_name : (ru ? "Менеджер" : "Manager"), ru ? "Личная жизнь" : "Personal");
    D2D1_RECT_F c = fmui_screen(u, v);
    fmui_back(u, &g_pl2.rc_close);
    const float bot = c.bottom - FMUI_STATUS_H;
    const float mid = c.left + floorf((c.right - c.left) * 0.5f), rx = mid + 4.f;
    static constexpr float PW = 96.f, PH = 120.f;                                // portrait size, six rows
    const char* edit = ru ? "Изменить" : "Edit";
    const char* save = ru ? "Сохранить" : "Save";
    const float ew = fmui_button_width(u, save) + 4.f;

    // A picture is looked up by name; the file name is shown while the name is being edited or as a hint.
    auto name_row = [&](float x0, float x1, float y, uint8_t field, const char* name, const char* tag, D2D1_RECT_F& hit, const D2D1_RECT_F& pic, char* tip, size_t cap) {
        const bool on = g_pl2.edit_field == field;
        fmui_row_bg(u, x0, x1, y, false, false, 25.f);
        hit = fmui_rc(x1 - ew, y + 1.f, x1, y + 24.f);
        fmui_button(u, hit, on ? save : edit);
        if (on) {
            char b[72]; snprintf(b, sizeof(b), "%s_", g_pl2.edit_buf);
            fmui_edit(u, fmui_rc(x0 + 2.f, y + 1.f, x1 - ew - 4.f, y + 24.f), b, true, false);
        } else {
            fmui_cell(u, x0, x0 + 70.f, y, ru ? "Имя" : "Name", u.c->text, FA_L, FX_NONE, 1.f, 25.f);
            fmui_cell(u, x0 + 70.f, x1 - ew - 4.f, y, name, u.c->value, FA_R, FX_DATA, 1.f, 25.f);
        }
        snprintf(tip, cap, ru ? "Фотография: graphics\\pictures\\personal\\%s.png" : "Picture: graphics\\pictures\\personal\\%s.png", tag);
        if (fmui_hot(u, pic)) u.tip = tip;
        return y + 25.f;
    };
    // While a name is edited the row under it offers to load the picture again.
    auto picture_row = [&](float x0, float x1, float y) {
        fmui_row_bg(u, x0, x1, y);
        const char* t = ru ? "Загрузить фотографии заново" : "Reload Pictures";
        float w = fmui_text_width(u, t, FF_12) + 16.f;
        g_pl2.rc_refresh_portraits = fmui_rc(x0, y, x0 + w, y + 19.f);
        fmui_flat(u, g_pl2.rc_refresh_portraits, t, false);
        return y + FMUI_ROW;
    };

    // Partner
    static char s_tip_p[120], s_tip_s[120];
    float y = fmui_heading(u, c.left, mid, c.top, ru ? "Семья" : "Family");
    const char* fam[3] = { ru ? "Без пары" : "Single", ru ? "С партнёром" : "Partner", ru ? "С семьёй" : "Family" };
    const float cw = floorf((mid - c.left) / 3.f);
    fmui_row_bg(u, c.left, mid, y, false, false, 25.f);
    for (int f = 0; f < 3; ++f) {
        g_pl2.rc_fam_btn[f] = fmui_rc(c.left + 6.f + f * cw, y, c.left + (f + 1) * cw - 2.f, y + 24.f);
        fmui_choice(u, g_pl2.rc_fam_btn[f], fam[f], st.family_status == f, true, FF_13);
    }
    y += 25.f;
    if (st.family_status == 0u) {
        fmui_row_bg(u, c.left, mid, y);
        fmui_cell(u, c.left, mid, y, ru ? "Легко переезжать в другие страны." : "Moving abroad is easy.", u.c->text);
        y += FMUI_ROW;
    } else {
        const D2D1_RECT_F pic = fmui_rc(c.left, y, c.left + PW, y + PH);
        fmui_picture(u, pic, g_pl2.partner_portrait.bmp);
        const float x0 = c.left + PW + 4.f;
        float yy = name_row(x0, mid, y, 1u, st.partner_name[0] ? st.partner_name : "Claire", st.partner_tag[0] ? st.partner_tag : "partner", g_pl2.rc_edit_partner, pic, s_tip_p, sizeof(s_tip_p));
        if (g_pl2.edit_field == 1u) yy = picture_row(x0, mid, yy);
        yy = fmui_prop(u, x0, mid, yy, ru ? "Клуб" : "Club", g_pl2.club_name[0] ? g_pl2.club_name : "-");
        const int ad = st.family_adaptation_100;
        yy = fmui_prop(u, x0, mid, yy, ru ? "Жизнь на новом месте" : "Life Here", ad >= 75 ? (ru ? "Семья чувствует себя как дома" : "The family feels at home") : (ru ? "Семья ещё привыкает" : "The family is still settling in"), ad >= 75 ? u.c->value : u.c->warn);
        fmui_fill_rows(u, x0, mid, yy, y + PH);
        y += PH;
    }
    const float y_left = y;

    // Son
    y = fmui_heading(u, rx, c.right, c.top, ru ? "Сын" : "Son");
    const int son_age = pl2_compute_son_age_pure(st, g_pl2.cur_year > 0 ? g_pl2.cur_year : static_cast<int16_t>(era_start_year()), g_pl2.cur_doy);
    if (st.family_status < 2u) {
        fmui_none(u, rx, c.right, y, ru ? "Нет" : "None");
        y += FMUI_ROW;
    } else {
        const D2D1_RECT_F pic = fmui_rc(rx, y, rx + PW, y + PH);
        fmui_picture(u, pic, g_pl2.son_portrait.bmp);
        const float x0 = rx + PW + 4.f;
        const auto& sl = g_pl2.son_live;
        float yy = name_row(x0, c.right, y, 2u, sl.bound ? sl.display_name : (st.son_name[0] ? st.son_name : "Lucas"), st.son_tag[0] ? st.son_tag : "son", g_pl2.rc_edit_son, pic, s_tip_s, sizeof(s_tip_s));
        if (g_pl2.edit_field == 2u) yy = picture_row(x0, c.right, yy);
        snprintf(v, sizeof(v), "%d", sl.bound ? sl.age : son_age);
        yy = fmui_prop(u, x0, c.right, yy, ru ? "Возраст" : "Age", v);
        const char* proj = ru ? "Прогноз академии" : "Academy Projection";
        if (st.son_graduated && st.son_person_uid > 0) {
            const uint8_t ph = sl.bound ? sl.career_phase : st.son_career_phase;
            if (ph == 3u) {
                snprintf(v, sizeof(v), ru ? "Завершена в %d году" : "Ended in %d", static_cast<int>(st.son_retired_year > 0 ? st.son_retired_year : g_pl2.cur_year));
                yy = fmui_prop(u, x0, c.right, yy, ru ? "Карьера" : "Career", v);
                yy = fmui_prop(u, x0, c.right, yy, ru ? "Уровень игрока" : "Level Reached", pl2_son_tier_label(st.son_pa_tier, ru));
            } else {
                yy = fmui_prop(u, x0, c.right, yy, ru ? "Клуб" : "Club", sl.club_name[0] ? sl.club_name : (ph == 2u ? (ru ? "Без клуба" : "Unattached") : g_pl2.club_name));
                if (ph == 2u) yy = fmui_prop(u, x0, c.right, yy, ru ? "Работа" : "Job", ru ? "Тренерский штаб" : "Coaching staff");
                else          yy = fmui_prop(u, x0, c.right, yy, ru ? "Позиция" : "Position", sl.pos_tag[0] ? fmui_pos(sl.pos_tag, ru) : "-");
                yy = fmui_prop(u, x0, c.right, yy, ph == 2u ? (ru ? "Уровень игрока" : "Level Reached") : proj, pl2_son_tier_label(st.son_pa_tier, ru));
                const char* b = ru ? "Открыть профиль" : "Open Profile";
                float bw = fmui_button_width(u, b) + 16.f;
                g_pl2.rc_open_son_profile = fmui_rc(c.right - bw, y + PH + 4.f, c.right, y + PH + 27.f);
                fmui_button(u, g_pl2.rc_open_son_profile, b);
            }
        } else {
            const int rem = std::max(0, 15 - son_age);
            yy = fmui_prop(u, x0, c.right, yy, ru ? "Занятие" : "Occupation", ru ? "Учится в школе" : "At school");
            if (rem > 0) snprintf(v, sizeof(v), ru ? "Через %d г." : "In %d years", rem);
            else snprintf(v, sizeof(v), "%s", ru ? "В этом году" : "This year");
            if (rem == 1 && !ru) snprintf(v, sizeof(v), "In 1 year");
            yy = fmui_prop(u, x0, c.right, yy, ru ? "Набор в академию" : "Academy Intake", v);
            yy = fmui_prop(u, x0, c.right, yy, proj, ru ? "Пока неизвестен" : "Not known yet");
        }
        fmui_fill_rows(u, x0, c.right, yy, y + PH);
        y += PH + (g_pl2.rc_open_son_profile.right > 0.f ? 30.f : 0.f);
    }
    y = (y > y_left ? y : y_left) + FMUI_GAP;

    // Lifestyle and personal budget (strictly single-source calibrated raw GBP from EcoBalCfg — zero double scaling!)
    const char* life[4] = { ru ? "Скромный" : "Modest", ru ? "Комфортный" : "Comfortable", ru ? "Премиум" : "Premium", ru ? "Люкс" : "Lavish" };
    float yl = fmui_heading(u, c.left, mid, y, ru ? "Образ жизни" : "Lifestyle");
    for (int i = 0; i < 4; ++i) {
        const D2D1_RECT_F r = fmui_rc(c.left, yl, mid, yl + FMUI_ROW);
        g_pl2.rc_life_btn[i] = r;
        const bool sel = st.lifestyle_tier == i;
        fmui_row_bg(u, c.left, mid, yl, sel, fmui_hot(u, r));
        fmui_choice(u, fmui_rc(c.left + 6.f, yl, c.left + 200.f, yl + 19.f), life[i], sel, true, FF_13);
        fmui_cell(u, c.left + 204.f, mid, yl, money(EcoBalCfg::LIFE_BURN_MONTHLY_GBP[i], FM_MONTH), sel ? u.c->value : u.c->text, FA_R);
        yl += FMUI_ROW;
    }
    fmui_row_bg(u, c.left, mid, yl, false, false, 25.f);
    g_pl2.rc_charity_btn = fmui_rc(c.left + 6.f, yl, c.left + 260.f, yl + 24.f);
    fmui_choice(u, g_pl2.rc_charity_btn, ru ? "Помогать городу" : "Support a Local Charity", st.charity_active, false, FF_13);
    fmui_cell(u, c.left + 264.f, mid, yl, money(EcoBalCfg::LIFE_CHARITY_MONTHLY_GBP, FM_MONTH), st.charity_active ? u.c->value : u.c->text, FA_R, FX_NONE, 1.f, 25.f);
    yl += 25.f;
    fmui_fill_rows(u, c.left, mid, yl, bot);

    float yr = fmui_heading(u, rx, c.right, y, ru ? "Бюджет и самочувствие" : "Budget & Wellbeing");
    const int64_t mo_burn = EcoBalCfg::LIFE_BURN_MONTHLY_GBP[st.lifestyle_tier % 4u] + (st.charity_active ? EcoBalCfg::LIFE_CHARITY_MONTHLY_GBP : 0LL);
    const int64_t mo_gross = (static_cast<int64_t>(g_pl2.manager_weekly_wage_gbp) * 52LL) / 12LL;
    const int tax_pct = owner_progressive_tax_pct_pure(g_pl2.manager_weekly_wage_gbp);
    const int64_t mo_net = (mo_gross * (100 - tax_pct)) / 100LL;
    const bool fine = (career_mode == 2u) ? (g_pl2.owner_personal_cash_gbp >= mo_burn * 12LL) : (mo_net >= mo_burn);
    yr = fmui_prop(u, rx, c.right, yr, ru ? "Личные средства" : "Personal Cash", money(g_pl2.owner_personal_cash_gbp, FM_SHORT));
    if (career_mode != 2u) {
        yr = fmui_prop(u, rx, c.right, yr, ru ? "Зарплата (чистыми)" : "Net Salary", money(mo_net, FM_MONTH));
    }
    yr = fmui_prop(u, rx, c.right, yr, ru ? "Расходы" : "Living Costs", money(mo_burn, FM_MONTH), fine ? u.c->value : u.c->alert);
    yr = fmui_prop(u, rx, c.right, yr, ru ? "Баланс бюджета" : "Budget Status", fine ? (ru ? "В плюсе" : "Surplus") : (ru ? "Расходы больше доходов" : "Costs exceed income"), fine ? u.c->value : u.c->alert);
    snprintf(v, sizeof(v), "%d%%", st.family_adaptation_100);
    yr = fmui_prop_bar(u, rx, c.right, yr, ru ? "Семья на новом месте" : "Family Settled In", v, st.family_adaptation_100 / 100.f, st.family_adaptation_100 < 50 ? u.c->warn : u.c->bar, 0.42f, 48.f);
    snprintf(v, sizeof(v), "%d%%", st.stress_100);
    yr = fmui_prop_bar(u, rx, c.right, yr, ru ? "Стресс" : "Stress", v, st.stress_100 / 100.f, st.stress_100 >= 65 ? u.c->alert : u.c->warn, 0.42f, 48.f);
    snprintf(v, sizeof(v), "%d%%", st.network_100);
    yr = fmui_prop_bar(u, rx, c.right, yr, ru ? "Связи в футболе" : "Contacts in Football", v, st.network_100 / 100.f, 0xFFFFFFFFu, 0.42f, 48.f);
    const char* b = ru ? "Отдых с семьёй" : "Family Holiday";
    float bw = fmui_button_width(u, b) + 16.f;
    g_pl2.rc_rest_btn = fmui_rc(c.right - bw, yr + 4.f, c.right, yr + 27.f);
    fmui_button(u, g_pl2.rc_rest_btn, b);
    if (fmui_hot(u, g_pl2.rc_rest_btn)) u.tip = ru ? "Снижает стресс и помогает семье обжиться" : "Reduces stress and helps the family settle in";
    fmui_fill_rows(u, rx, c.right, yr + 32.f, bot);

    fmui_status(u, ru ? g_pl2.status_ru : g_pl2.status_en);
    fmui_end(u);
}
