// =============================================================================
// Module 38: Skin v3.2 Theme Manager ([Skin] theme=midnight|emerald|obsidian_crimson)
// =============================================================================
// Clean-Room (CC0 1.0). Zero heavy asset duplication: swaps only the lightweight
// settings/colours.xml & settings/fm colours.xml palette files from
// settings/themes/<theme>_*.theme BEFORE FM 2006 parses the active skin, and syncs
// fm2006_modern_wide.xml `vers` ("3.2" / "3.2.1" / "3.2.2") so FM 2006's skin
// cache automatically refreshes on theme switches without manual cache deletion.
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

enum SkinThemeId : int {
    SKIN_THEME_MIDNIGHT         = 0, // Default: Modern Wide Dark Slate
    SKIN_THEME_EMERALD          = 1, // Pitch Emerald (classic FM deep green)
    SKIN_THEME_OBSIDIAN_CRIMSON = 2, // Graphite + Muted Crimson
};

static SkinThemeId g_skin_theme_id = SKIN_THEME_MIDNIGHT;
static char        g_skin_theme_name[32] = "midnight";

static inline SkinThemeId skin_theme_parse_name(const char* name) {
    if (!name || !name[0]) return SKIN_THEME_MIDNIGHT;
    if (_stricmp(name, "emerald") == 0 || _stricmp(name, "pitch_emerald") == 0) {
        return SKIN_THEME_EMERALD;
    }
    if (_stricmp(name, "obsidian_crimson") == 0 || _stricmp(name, "crimson") == 0 ||
        _stricmp(name, "obsidian") == 0) {
        return SKIN_THEME_OBSIDIAN_CRIMSON;
    }
    return SKIN_THEME_MIDNIGHT;
}

static inline const char* skin_theme_canonical_name(SkinThemeId id) {
    switch (id) {
        case SKIN_THEME_EMERALD:          return "emerald";
        case SKIN_THEME_OBSIDIAN_CRIMSON: return "obsidian_crimson";
        default:                          return "midnight";
    }
}

static inline const char* skin_theme_vers_tag(SkinThemeId id) {
    switch (id) {
        case SKIN_THEME_EMERALD:          return "3.2.1";
        case SKIN_THEME_OBSIDIAN_CRIMSON: return "3.2.2";
        default:                          return "3.2";
    }
}

static inline SkinThemeId skin_theme_get_active_id() {
    return g_skin_theme_id;
}

static bool skin_copy_if_different(const char* src_path, const char* dst_path) {
    HANDLE hs = CreateFileA(src_path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hs == INVALID_HANDLE_VALUE) return false;
    DWORD ssz = GetFileSize(hs, nullptr);
    if (ssz == INVALID_FILE_SIZE || ssz == 0 || ssz > 262144u) {
        CloseHandle(hs);
        return false;
    }
    uint8_t* sbuf = reinterpret_cast<uint8_t*>(HeapAlloc(GetProcessHeap(), 0, ssz));
    if (!sbuf) { CloseHandle(hs); return false; }
    DWORD rd = 0;
    bool ok_r = (ReadFile(hs, sbuf, ssz, &rd, nullptr) && rd == ssz);
    CloseHandle(hs);
    if (!ok_r) { HeapFree(GetProcessHeap(), 0, sbuf); return false; }

    bool same = false;
    HANDLE hd = CreateFileA(dst_path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hd != INVALID_HANDLE_VALUE) {
        DWORD dsz = GetFileSize(hd, nullptr);
        if (dsz == ssz) {
            uint8_t* dbuf = reinterpret_cast<uint8_t*>(HeapAlloc(GetProcessHeap(), 0, dsz));
            if (dbuf) {
                DWORD drd = 0;
                if (ReadFile(hd, dbuf, dsz, &drd, nullptr) && drd == dsz && memcmp(sbuf, dbuf, ssz) == 0) {
                    same = true;
                }
                HeapFree(GetProcessHeap(), 0, dbuf);
            }
        }
        CloseHandle(hd);
    }

    bool wrote = true;
    if (!same) {
        HANDLE hw = CreateFileA(dst_path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hw != INVALID_HANDLE_VALUE) {
            DWORD wr = 0;
            wrote = (WriteFile(hw, sbuf, ssz, &wr, nullptr) && wr == ssz);
            CloseHandle(hw);
        } else {
            wrote = false;
        }
    }
    HeapFree(GetProcessHeap(), 0, sbuf);
    return wrote;
}

static bool skin_sync_vers_tag(const char* skin_xml_path, const char* target_vers) {
    HANDLE h = CreateFileA(skin_xml_path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD sz = GetFileSize(h, nullptr);
    if (sz == INVALID_FILE_SIZE || sz < 64 || sz > 65536u) { CloseHandle(h); return false; }
    char* buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, sz + 64u));
    if (!buf) { CloseHandle(h); return false; }
    DWORD rd = 0;
    bool ok = (ReadFile(h, buf, sz, &rd, nullptr) && rd == sz);
    CloseHandle(h);
    if (!ok) { HeapFree(GetProcessHeap(), 0, buf); return false; }
    buf[sz] = '\0';

    const char* key = "<string id=\"vers\" value=\"";
    char* p = strstr(buf, key);
    if (!p) { HeapFree(GetProcessHeap(), 0, buf); return false; }
    char* vstart = p + strlen(key);
    char* vend = strchr(vstart, '"');
    if (!vend || (vend - vstart) > 16) { HeapFree(GetProcessHeap(), 0, buf); return false; }

    size_t cur_len = static_cast<size_t>(vend - vstart);
    size_t tgt_len = strlen(target_vers);
    if (cur_len == tgt_len && memcmp(vstart, target_vers, tgt_len) == 0) {
        HeapFree(GetProcessHeap(), 0, buf);
        return true; // Already matches!
    }

    size_t new_sz = static_cast<size_t>(vstart - buf) + tgt_len + strlen(vend);
    char* out = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, new_sz + 1u));
    if (!out) { HeapFree(GetProcessHeap(), 0, buf); return false; }
    size_t prefix_len = static_cast<size_t>(vstart - buf);
    memcpy(out, buf, prefix_len);
    memcpy(out + prefix_len, target_vers, tgt_len);
    memcpy(out + prefix_len + tgt_len, vend, strlen(vend));

    HANDLE hw = CreateFileA(skin_xml_path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    bool wrote = false;
    if (hw != INVALID_HANDLE_VALUE) {
        DWORD wr = 0;
        wrote = (WriteFile(hw, out, static_cast<DWORD>(new_sz), &wr, nullptr) && wr == static_cast<DWORD>(new_sz));
        CloseHandle(hw);
    }
    HeapFree(GetProcessHeap(), 0, out);
    HeapFree(GetProcessHeap(), 0, buf);
    return wrote;
}

// The game merges every .xml file below the skin folder. Palettes stored as .xml were therefore all loaded at once
// and the last one in the alphabet won, whatever theme was chosen. They are kept as .theme files; an older skin
// folder is converted in place, and the changed folder date makes the skin cache rebuild.
static void skin_hide_palettes_from_game(const char* skin_dir) {
    static const char* const kThemes[3] = { "midnight", "emerald", "obsidian_crimson" };
    static const char* const kParts[2]  = { "colours", "fm_colours" };
    for (int t = 0; t < 3; ++t) for (int p = 0; p < 2; ++p) {
        char from[MAX_PATH] = {}, to[MAX_PATH] = {};
        _snprintf(from, MAX_PATH - 1, "%s\\settings\\themes\\%s_%s.xml",   skin_dir, kThemes[t], kParts[p]);
        _snprintf(to,   MAX_PATH - 1, "%s\\settings\\themes\\%s_%s.theme", skin_dir, kThemes[t], kParts[p]);
        if (GetFileAttributesA(from) != INVALID_FILE_ATTRIBUTES) MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING);
    }
}

static void skin_palette_path(char* out, const char* skin_dir, const char* theme, const char* part) {
    _snprintf(out, MAX_PATH - 1, "%s\\settings\\themes\\%s_%s.theme", skin_dir, theme, part);
    if (GetFileAttributesA(out) == INVALID_FILE_ATTRIBUTES)          // a folder that could not be converted
        _snprintf(out, MAX_PATH - 1, "%s\\settings\\themes\\%s_%s.xml", skin_dir, theme, part);
}

// Applies selected theme cleanly inside `skin_dir` (works in both live game AND unit tests!)
static bool skin_apply_theme_in_dir(const char* skin_dir, const char* theme_name) {
    if (!skin_dir || !skin_dir[0]) return false;
    SkinThemeId id = skin_theme_parse_name(theme_name);
    const char* canon = skin_theme_canonical_name(id);
    const char* vers  = skin_theme_vers_tag(id);

    char src1[MAX_PATH] = {}, dst1[MAX_PATH], src2[MAX_PATH] = {}, dst2[MAX_PATH], xmlp[MAX_PATH];
    skin_hide_palettes_from_game(skin_dir);
    skin_palette_path(src1, skin_dir, canon, "colours");
    _snprintf(dst1, MAX_PATH, "%s\\settings\\colours.xml", skin_dir);
    skin_palette_path(src2, skin_dir, canon, "fm_colours");
    _snprintf(dst2, MAX_PATH, "%s\\settings\\fm colours.xml", skin_dir);
    _snprintf(xmlp, MAX_PATH, "%s\\fm2006_modern_wide.xml", skin_dir);

    bool ok1 = skin_copy_if_different(src1, dst1);
    bool ok2 = skin_copy_if_different(src2, dst2);
    bool ok3 = skin_sync_vers_tag(xmlp, vers);
    if (ok1 && ok2) {
        g_skin_theme_id = id;
        strncpy(g_skin_theme_name, canon, sizeof(g_skin_theme_name) - 1);
        g_skin_theme_name[sizeof(g_skin_theme_name) - 1] = '\0';
    }
    return ok1 && ok2 && ok3;
}

static void init_skin_theme_v32() {
    char ini_path[MAX_PATH] = {};
    char base_dir[MAX_PATH] = {};
    HMODULE hm = nullptr;
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCSTR>(&init_skin_theme_v32), &hm) || !hm) {
        return;
    }
    DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
    if (n == 0 || n >= MAX_PATH - 48) return;
    char* slash = strrchr(ini_path, '\\');
    if (!slash) return;
    size_t dir_len = static_cast<size_t>(slash - ini_path);
    memcpy(base_dir, ini_path, dir_len);
    base_dir[dir_len] = '\0';
    strcpy(slash + 1, "fm2006_speedup.ini");

    char tbuf[32] = {};
    GetPrivateProfileStringA("Skin", "theme", "midnight", tbuf, sizeof(tbuf), ini_path);
    char skin_dir[MAX_PATH] = {};
    _snprintf(skin_dir, MAX_PATH, "%s\\data\\skins\\fm2006_modern_wide", base_dir);
    bool applied = skin_apply_theme_in_dir(skin_dir, tbuf);
    log_newgame_diag("SkinTheme v3.2 (Module 38): theme='%s' (id=%d vers=%s applied=%d)",
                     g_skin_theme_name, static_cast<int>(g_skin_theme_id),
                     skin_theme_vers_tag(g_skin_theme_id), applied ? 1 : 0);
}
