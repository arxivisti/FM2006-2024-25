// =============================================================================
// Module 45: Native Modern Wide v3.2 drawing kit shared by every added screen
// =============================================================================
// Clean-Room (CC0 1.0). Draws panels, tables, buttons, tabs, bars and stars with
// the player's own skin files (graphics tiles + settings/colours.xml), so an
// added screen uses the same pixels, colours and type as the screens around it.
//
//   * No skin art is embedded here: tiles are read from the installed skin and,
//     when a file is missing, replaced with plain fills of the same tone.
//   * Row height 20 px, header strip 30 px, buttons 23 px, Segoe UI 12 / 13.33 / 16 with
//     whole-pixel letter steps, greyscale text and the skin's soft shadow. All values
//     measured on the native Home screen.
//   * One brush, one set of text formats and one tile set per render target.
//     Everything is released together with the target (0 GDI / USER growth).
//   * Audit mode (unit tests only) records clipped and overlapping text.
// =============================================================================
#pragma once

#include <windows.h>
#include <d2d1.h>
#include <dwrite_2.h>
#include <wincodec.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>

// -----------------------------------------------------------------------------
// 1. Skin files: tiles, backdrop and colours
// -----------------------------------------------------------------------------
enum FmUiTile : uint8_t {
    FT_PAPER_TL, FT_PAPER_TM, FT_PAPER_TR, FT_PAPER_ML, FT_PAPER_MR, FT_PAPER_BL, FT_PAPER_BM, FT_PAPER_BR,
    FT_BTN_L, FT_BTN_M, FT_BTN_R, FT_BTNO_L, FT_BTNO_M, FT_BTNO_R, FT_BTND_L, FT_BTND_M, FT_BTND_R,
    FT_EMBO_L, FT_EMBO_M, FT_EMBO_R,
    FT_TREE_M, FT_TREE_B, FT_TREEO_L, FT_TREEO_M, FT_TREEO_R, FT_TREE_EXPAND, FT_TREE_COLLAPSE,
    FT_ACT_TOP, FT_ACT_MID, FT_ACT_BOT, FT_ACT_OVER,
    FT_BACK, FT_BACKO,
    FT_SEL_LEFT, FT_SEL_LEFTO, FT_SEL_RIGHT, FT_SEL_RIGHTO, FT_SEL_L, FT_SEL_M,
    FT_SLD_L, FT_SLD_M, FT_SLD_R, FT_SLD_THUMB, FT_SLD_THUMBO,
    FT_EDIT_L, FT_EDIT_M, FT_EDIT_R,
    FT_RADIO_ON, FT_RADIO_OFF, FT_RADIO_OVER, FT_CHECK_ON, FT_CHECK_OFF, FT_CHECK_OVER,
    FT_STAR, FT_HINT_M,
    FT_BACKDROP,
    FT_COUNT
};

static const wchar_t* const kFmUiTilePath[FT_COUNT] = {
    L"boxes\\titled\\paper_top_left.png", L"boxes\\titled\\paper_top_middle.png", L"boxes\\titled\\paper_top_right.png",
    L"boxes\\titled\\paper_middle_left.png", L"boxes\\titled\\paper_middle_right.png",
    L"boxes\\titled\\paper_bottom_left.png", L"boxes\\titled\\paper_bottom_middle.png", L"boxes\\titled\\paper_bottom_right.png",
    L"button\\button_left.png", L"button\\button_middle.png", L"button\\button_right.png",
    L"button\\button_over_left.png", L"button\\button_over_middle.png", L"button\\button_over_right.png",
    L"button\\button_disabled_left.png", L"button\\button_disabled_middle.png", L"button\\button_disabled_right.png",
    L"button\\embedded\\button_over_left.png", L"button\\embedded\\button_over_middle.png", L"button\\embedded\\button_over_right.png",
    L"navigation\\tree_middle.png", L"navigation\\tree_bottom.png", L"tree_menu\\item_over_left.png", L"tree_menu\\item_over_middle.png", L"tree_menu\\item_over_right.png",
    L"tree_menu\\expand.png", L"tree_menu\\collapse.png",
    L"actions\\box_top.png", L"actions\\box_middle.png", L"actions\\box_bottom.png", L"actions\\item_over.png",
    L"navigation\\back.png", L"navigation\\back_over.png",
    L"selection\\left.png", L"selection\\left_over.png", L"selection\\right.png", L"selection\\right_over.png",
    L"selection\\button_left.png", L"selection\\button_middle.png",
    L"slider\\horizontal\\body_left.png", L"slider\\horizontal\\body_middle.png", L"slider\\horizontal\\body_right.png",
    L"slider\\horizontal\\thumb.png", L"slider\\horizontal\\thumb_over.png",
    L"edit_box\\frame_left.png", L"edit_box\\frame_middle.png", L"edit_box\\frame_right.png",
    L"radio\\on.png", L"radio\\off.png", L"radio\\off_over.png",
    L"checkbox\\on.png", L"checkbox\\off.png", L"checkbox\\off_over.png",
    L"stars\\1star.png", L"hints\\hint_middle_middle.png",
    L"backgrounds\\default.jpg",
};

struct FmUiColours {
    bool     loaded;
    uint32_t text, menu, title, value, hint, link;        // colours.xml
    uint32_t good, low, top, info, bar, bar_bg;           // fm colours.xml
    uint32_t bad, warn, alert;                            // red4 / orange / red4
};

static FmUiColours g_fmui_col = {};

// Colours and letter widths are shared by the game's own thread and the one that draws matches: the first to come fills
// the table, the other one waits for it.
struct FmUiOnce {
    volatile LONG state;                                  // 0 empty, 1 being filled, 2 ready
    bool enter() {
        for (;;) {
            const LONG s = InterlockedCompareExchange(&state, 1, 0);
            if (s != 1) return s == 0;
            Sleep(0);
        }
    }
    void done() { InterlockedExchange(&state, 2); }
};

// Directory that holds "data\skins\..." (the game folder, i.e. next to this DLL).
static void fmui_base_dir_w(wchar_t* out, size_t cap) {
    out[0] = L'\0';
    DWORD n = GetEnvironmentVariableW(L"FM2006_UI_ASSET_DIR", out, static_cast<DWORD>(cap));   // unit-test previews
    if (n > 0 && n < cap) return;
    out[0] = L'\0';
    HMODULE hm = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(&fmui_base_dir_w), &hm) || !hm) return;
    n = GetModuleFileNameW(hm, out, static_cast<DWORD>(cap));
    if (n == 0 || n >= cap) { out[0] = L'\0'; return; }
    wchar_t* sl = wcsrchr(out, L'\\');
    if (sl) *sl = L'\0';
}

static bool fmui_exists_w(const wchar_t* p) {
    DWORD a = GetFileAttributesW(p);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

// The active skin overrides the base graphics folder, exactly like the game's own lookup.
static bool fmui_resolve_tile_w(const wchar_t* base, const wchar_t* rel, wchar_t* out, size_t cap) {
    static const wchar_t* const kRoots[2] = {
        L"data\\skins\\fm2006_modern_wide\\graphics", L"data\\graphics"
    };
    for (int i = 0; i < 2; ++i) {
        _snwprintf(out, cap - 1, L"%ls\\%ls\\%ls", base, kRoots[i], rel);
        out[cap - 1] = L'\0';
        if (fmui_exists_w(out)) return true;
    }
    return false;
}

static bool fmui_xml_colour(const char* xml, const char* name, uint32_t* out) {
    char key[64];
    snprintf(key, sizeof(key), "name=\"%s\"", name);
    const char* p = strstr(xml, key);
    if (!p) return false;
    const char* e = strchr(p, '>');
    if (!e) return false;
    static const char* const kCh[3] = { "red=\"", "green=\"", "blue=\"" };
    uint32_t v = 0u;
    for (int i = 0; i < 3; ++i) {
        const char* q = strstr(p, kCh[i]);
        if (!q || q > e) return false;
        v = (v << 8) | (static_cast<uint32_t>(strtoul(q + strlen(kCh[i]), nullptr, 0)) & 0xFFu);
    }
    *out = v;
    return true;
}

static char* fmui_read_file_w(const wchar_t* path) {
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return nullptr;
    DWORD sz = GetFileSize(h, nullptr), rd = 0;
    char* buf = (sz != INVALID_FILE_SIZE && sz > 0 && sz < 262144u)
              ? static_cast<char*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sz + 1u)) : nullptr;
    if (buf && (!ReadFile(h, buf, sz, &rd, nullptr) || rd != sz)) { HeapFree(GetProcessHeap(), 0, buf); buf = nullptr; }
    CloseHandle(h);
    return buf;
}

// The same colour files the game parses, so all three themes match by themselves.
static const FmUiColours& fmui_colours() {
    FmUiColours& c = g_fmui_col;
    static FmUiOnce once = {};
    if (!once.enter()) return c;
    c = { true, 0xE4ECF4u, 0xDCE6F0u, 0xFFFFFFu, 0xFFDC4Bu, 0xF5F8FCu, 0xD2ECFFu,
          0x55E891u, 0x7D8A98u, 0xFFD430u, 0x82D4FFu, 0x3872A8u, 0x223242u, 0xFF3232u, 0xFF9900u, 0xFF3232u };
    wchar_t base[MAX_PATH] = {}, path[MAX_PATH] = {};
    fmui_base_dir_w(base, MAX_PATH);
    if (!base[0]) { once.done(); return c; }
    _snwprintf(path, MAX_PATH - 1, L"%ls\\data\\skins\\fm2006_modern_wide\\settings\\colours.xml", base);
    if (char* x = fmui_read_file_w(path)) {
        fmui_xml_colour(x, "text", &c.text);        fmui_xml_colour(x, "menu", &c.menu);
        fmui_xml_colour(x, "title", &c.title);      fmui_xml_colour(x, "selection", &c.value);
        fmui_xml_colour(x, "hint", &c.hint);        fmui_xml_colour(x, "hyperlink", &c.link);
        fmui_xml_colour(x, "red4", &c.bad);         fmui_xml_colour(x, "orange", &c.warn);
        fmui_xml_colour(x, "red4", &c.alert);
        HeapFree(GetProcessHeap(), 0, x);
    }
    _snwprintf(path, MAX_PATH - 1, L"%ls\\data\\skins\\fm2006_modern_wide\\settings\\fm colours.xml", base);
    if (char* x = fmui_read_file_w(path)) {
        fmui_xml_colour(x, "good attribute", &c.good);       fmui_xml_colour(x, "low attribute", &c.low);
        fmui_xml_colour(x, "excellent attribute", &c.top);   fmui_xml_colour(x, "profile extra text", &c.info);
        fmui_xml_colour(x, "bar value", &c.bar);             fmui_xml_colour(x, "bar filler", &c.bar_bg);
        HeapFree(GetProcessHeap(), 0, x);
    }
    once.done();
    return c;
}

// -----------------------------------------------------------------------------
// 2. Per-target resources (tiles, text formats, cached outlines)
// -----------------------------------------------------------------------------
static constexpr int FMUI_MAX_GEO = 64;
enum FmUiGeo : uint8_t {                        // cached outlines of the scenes
    FG_BUST, FG_SHIRT, FG_SLEEVES, FG_COLLAR, FG_SCARF, FG_BAG, FG_HOODIE, FG_HOOD, FG_SHIELD,
    FG_BODY, FG_LINES, FG_KIT_LINES, FG_SHORTS, FG_SOCKS, FG_BOOTS,
    FG_ZONE0,                                   // + 8 body areas
    FG_MAP0  = FG_ZONE0 + 8,                    // + 9 world regions and the grid
    FG_EURO0 = FG_MAP0 + 10,                    // the same for the Europe sheet
    FG_END   = FG_EURO0 + 10
};
static_assert(FG_END <= FMUI_MAX_GEO, "outline slots");

// The game places every letter on a whole pixel: the step is the font's own advance at a whole size (12, 13 or 16 px),
// while DirectWrite lets fractions add up. `step` holds the game's advance, `add` what DirectWrite is short of it.
// Table text is also stretched until its small letters are 7 px high: 14 px letters on the width of 13.
static constexpr float FMUI_PX[3]   = { 12.0f, 14.0f, 16.0f };
static constexpr float FMUI_STEP[3] = { 12.0f, 13.0f, 16.0f };
static constexpr float FMUI_WIDE[3] = { 1.0f, 13.0f / 14.0f, 1.0f };
static constexpr int   FMUI_SLOTS   = 0x530 + 0x100 + 1;             // Latin, Greek, Cyrillic; punctuation and currency; the numero sign

static inline int fmui_slot(wchar_t c) {
    if (c < 0x530) return static_cast<int>(c);
    if (c >= 0x2000 && c < 0x2100) return 0x530 + static_cast<int>(c - 0x2000);
    return c == 0x2116 ? FMUI_SLOTS - 1 : -1;
}

struct FmUiSteps {
    bool    ready;
    uint8_t step[3][FMUI_SLOTS];                 // 0: not in the font
    float   add[3][FMUI_SLOTS];
};

static const FmUiSteps& fmui_steps(IDWriteFactory* dw) {
    static FmUiSteps t = {};
    static FmUiOnce once = {};
    if (!dw || !once.enter()) return t;
    IDWriteFontCollection* fc = nullptr; IDWriteFontFamily* ff = nullptr; IDWriteFont* fo = nullptr; IDWriteFontFace* fa = nullptr;
    UINT32 ix = 0; BOOL found = FALSE;
    if (SUCCEEDED(dw->GetSystemFontCollection(&fc, FALSE)) && fc && SUCCEEDED(fc->FindFamilyName(L"Segoe UI", &ix, &found)) && found &&
        SUCCEEDED(fc->GetFontFamily(ix, &ff)) && ff &&
        SUCCEEDED(ff->GetFirstMatchingFont(DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, DWRITE_FONT_STYLE_NORMAL, &fo)) && fo &&
        SUCCEEDED(fo->CreateFontFace(&fa)) && fa) {
        DWRITE_FONT_METRICS fm{};
        fa->GetMetrics(&fm);
        for (int s0 = 0; s0 < FMUI_SLOTS && fm.designUnitsPerEm; s0 += 128) {
            UINT32 cp[128]; UINT16 gi[128] = {}; DWRITE_GLYPH_METRICS gm[128] = {};
            const int n = std::min(128, FMUI_SLOTS - s0);
            for (int i = 0; i < n; ++i) { const int s = s0 + i; cp[i] = static_cast<UINT32>(s < 0x530 ? s : (s < FMUI_SLOTS - 1 ? 0x2000 + s - 0x530 : 0x2116)); }
            if (FAILED(fa->GetGlyphIndices(cp, static_cast<UINT32>(n), gi)) || FAILED(fa->GetDesignGlyphMetrics(gi, static_cast<UINT32>(n), gm, FALSE))) continue;
            for (int i = 0; i < n; ++i) for (int k = 0; k < 3 && gi[i] && cp[i] >= 0x20u; ++k) {
                const float em = static_cast<float>(gm[i].advanceWidth) / static_cast<float>(fm.designUnitsPerEm), whole = floorf(em * FMUI_STEP[k] + 0.5f);
                t.step[k][s0 + i] = static_cast<uint8_t>(whole);
                t.add[k][s0 + i]  = whole / FMUI_WIDE[k] - em * FMUI_PX[k];
            }
            t.ready = true;
        }
    }
    IUnknown* all[] = { fa, fo, ff, fc };
    for (IUnknown* p : all) if (p) p->Release();
    once.done();
    return t;
}

// Set lines are kept between pictures: a screen shows the same words again and again.
struct FmUiLine { uint64_t key; IDWriteTextLayout* l; DWRITE_TEXT_METRICS m; };
static constexpr int FMUI_LINES = 512;

struct FmUiRes {
    ID2D1RenderTarget*   owner;                 // not a reference, only used to detect a new target
    bool                 tiles_tried;
    bool                 no_backdrop;           // panels over the match have no use for the game's background
    ID2D1Bitmap*         tile[FT_COUNT];
    ID2D1PathGeometry*   geo[FMUI_MAX_GEO];     // scene outlines, slot numbers are owned by the scenes
    IDWriteFactory*      dw;                    // not a reference
    IDWriteTextFormat*   f12; IDWriteTextFormat* f13; IDWriteTextFormat* f16;
    IDWriteTextFormat*   f12w; IDWriteTextFormat* f13w;
    IDWriteInlineObject* dots12; IDWriteInlineObject* dots13; IDWriteInlineObject* dots16;
    IDWriteRenderingParams* params;             // table text, fitted to the pixel grid
    IDWriteRenderingParams* soft;               // small and large text, not fitted
    IDWriteTypography*   plain;                 // no ligatures or kerning
    FmUiLine             line[FMUI_LINES];

    void release_target() {
        for (int i = 0; i < FT_COUNT; ++i)      if (tile[i]) { tile[i]->Release(); tile[i] = nullptr; }
        for (int i = 0; i < FMUI_MAX_GEO; ++i)  if (geo[i])  { geo[i]->Release();  geo[i]  = nullptr; }
        tiles_tried = false; owner = nullptr;
    }
    void release() {
        release_target();
        IUnknown* all[] = { dots12, dots13, dots16, f12, f13, f16, f12w, f13w, params, soft, plain };
        for (IUnknown* p : all) if (p) p->Release();
        for (FmUiLine& s : line) { if (s.l) s.l->Release(); s = {}; }
        dots12 = dots13 = dots16 = nullptr; f12 = f13 = f16 = f12w = f13w = nullptr; params = soft = nullptr; plain = nullptr; dw = nullptr;
    }
    bool ensure_text(IDWriteFactory* fac) {
        if (!fac) return false;
        if (dw == fac && f12 && f13 && f16 && f12w && f13w) return true;
        dw = fac;
        auto mk = [&](float px, bool wrap, IDWriteTextFormat** out, IDWriteInlineObject** dots) {
            if (*out) return;
            if (FAILED(dw->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL,
                                            DWRITE_FONT_STRETCH_NORMAL, px, L"", out)) || !*out) return;
            (*out)->SetWordWrapping(wrap ? DWRITE_WORD_WRAPPING_WRAP : DWRITE_WORD_WRAPPING_NO_WRAP);
            (*out)->SetParagraphAlignment(wrap ? DWRITE_PARAGRAPH_ALIGNMENT_NEAR : DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            if (dots && SUCCEEDED(dw->CreateEllipsisTrimmingSign(*out, dots)) && *dots) {
                DWRITE_TRIMMING t{ DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 };
                (*out)->SetTrimming(&t, *dots);
            }
        };
        mk(FMUI_PX[0], false, &f12,  &dots12);
        mk(FMUI_PX[1], false, &f13,  &dots13);
        mk(FMUI_PX[2], false, &f16,  &dots16);
        mk(FMUI_PX[0], true,  &f12w, nullptr);
        mk(FMUI_PX[1], true,  &f13w, nullptr);
        // Line height and base line measured on the native rows and panel titles
        IDWriteTextFormat* row[2] = { f13, f13w };
        for (IDWriteTextFormat* f : row) if (f) f->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, 17.73f, 14.39f);
        if (f16) f16->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, 20.75f, 16.83f);
        if (!params) {
            static const IID kFactory2 = { 0x0439fc60, 0xca44, 0x4994, { 0x8d, 0xee, 0x3a, 0x9a, 0xf7, 0xb7, 0x32, 0xec } };
            IDWriteFactory2* dw2 = nullptr;
            if (SUCCEEDED(dw->QueryInterface(kFactory2, reinterpret_cast<void**>(&dw2))) && dw2) {
                IDWriteRenderingParams2* fit = nullptr; IDWriteRenderingParams2* free_ = nullptr;
                dw2->CreateCustomRenderingParams(1.0f, 0.0f, 0.0f, 0.0f, DWRITE_PIXEL_GEOMETRY_FLAT, DWRITE_RENDERING_MODE_NATURAL_SYMMETRIC, DWRITE_GRID_FIT_MODE_ENABLED, &fit);
                dw2->CreateCustomRenderingParams(1.0f, 0.0f, 0.0f, 0.0f, DWRITE_PIXEL_GEOMETRY_FLAT, DWRITE_RENDERING_MODE_NATURAL_SYMMETRIC, DWRITE_GRID_FIT_MODE_DISABLED, &free_);
                params = fit; soft = free_;
                dw2->Release();
            }
            if (!params) dw->CreateCustomRenderingParams(1.0f, 0.0f, 0.0f, DWRITE_PIXEL_GEOMETRY_FLAT, DWRITE_RENDERING_MODE_CLEARTYPE_NATURAL_SYMMETRIC, &params);
        }
        if (!plain && SUCCEEDED(dw->CreateTypography(&plain)) && plain) {
            static const DWRITE_FONT_FEATURE_TAG kOff[4] = { DWRITE_FONT_FEATURE_TAG_STANDARD_LIGATURES, DWRITE_FONT_FEATURE_TAG_CONTEXTUAL_LIGATURES,
                                                             DWRITE_FONT_FEATURE_TAG_CONTEXTUAL_ALTERNATES, DWRITE_FONT_FEATURE_TAG_KERNING };
            for (DWRITE_FONT_FEATURE_TAG tag : kOff) plain->AddFontFeature(DWRITE_FONT_FEATURE{ tag, 0u });
        }
        return f12 && f13 && f16 && f12w && f13w;
    }
};

// Decodes a PNG / JPG to premultiplied BGRA. `shrink` divides both sides (used for the soft backdrop).
static uint32_t* fmui_decode_w(const wchar_t* path, UINT shrink, UINT* out_w, UINT* out_h) {
    HMODULE ole = GetModuleHandleA("ole32.dll");
    if (!ole) ole = LoadLibraryA("ole32.dll");
    if (!ole) return nullptr;
    using CoInitFn   = HRESULT (WINAPI*)(LPVOID, DWORD);
    using CoCreateFn = HRESULT (WINAPI*)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID*);
    auto p_init   = reinterpret_cast<CoInitFn>(GetProcAddress(ole, "CoInitializeEx"));
    auto p_create = reinterpret_cast<CoCreateFn>(GetProcAddress(ole, "CoCreateInstance"));
    if (!p_create) return nullptr;
    if (p_init) p_init(nullptr, COINIT_APARTMENTTHREADED);

    static const CLSID kClsid = { 0xcacaf262, 0x9370, 0x4615, { 0xa1, 0x3b, 0x9f, 0x55, 0x39, 0xda, 0x4c, 0x0a } };
    static const IID   kIid   = { 0xec5ec8a9, 0xc395, 0x4314, { 0x9c, 0x77, 0x54, 0xd7, 0xa9, 0x35, 0xff, 0x70 } };
    static const GUID  kPbgra = { 0x6fddc324, 0x4e03, 0x4bfe, { 0xb1, 0x85, 0x3d, 0x77, 0x76, 0x8d, 0xc9, 0x10 } };

    IWICImagingFactory* wic = nullptr;
    if (FAILED(p_create(kClsid, nullptr, CLSCTX_INPROC_SERVER, kIid, reinterpret_cast<void**>(&wic))) || !wic) return nullptr;
    IWICBitmapDecoder* dec = nullptr; IWICBitmapFrameDecode* frm = nullptr;
    IWICFormatConverter* conv = nullptr; IWICBitmapScaler* scl = nullptr;
    uint32_t* px = nullptr;
    UINT w = 0, h = 0;
    if (SUCCEEDED(wic->CreateDecoderFromFilename(path, nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &dec)) && dec &&
        SUCCEEDED(dec->GetFrame(0, &frm)) && frm && SUCCEEDED(wic->CreateFormatConverter(&conv)) && conv &&
        SUCCEEDED(conv->Initialize(frm, kPbgra, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom))) {
        IWICBitmapSource* src = conv;
        conv->GetSize(&w, &h);
        if (shrink > 1u && SUCCEEDED(wic->CreateBitmapScaler(&scl)) && scl &&
            SUCCEEDED(scl->Initialize(conv, w / shrink, h / shrink, WICBitmapInterpolationModeFant))) {
            src = scl; w /= shrink; h /= shrink;
        }
        if (w > 0 && h > 0 && w <= 4096u && h <= 4096u) {
            px = static_cast<uint32_t*>(HeapAlloc(GetProcessHeap(), 0, w * h * 4u));
            if (px && FAILED(src->CopyPixels(nullptr, w * 4u, w * h * 4u, reinterpret_cast<BYTE*>(px)))) {
                HeapFree(GetProcessHeap(), 0, px); px = nullptr;
            }
        }
    }
    if (scl)  scl->Release();
    if (conv) conv->Release();
    if (frm)  frm->Release();
    if (dec)  dec->Release();
    wic->Release();
    *out_w = w; *out_h = h;
    return px;
}

static ID2D1Bitmap* fmui_make_bitmap(ID2D1RenderTarget* rt, const uint32_t* px, UINT w, UINT h) {
    ID2D1Bitmap* b = nullptr;
    D2D1_BITMAP_PROPERTIES bp{};
    bp.pixelFormat.format = DXGI_FORMAT_B8G8R8A8_UNORM;
    bp.pixelFormat.alphaMode = D2D1_ALPHA_MODE_PREMULTIPLIED;
    D2D1_SIZE_U sz{ w, h };
    rt->CreateBitmap(sz, px, w * 4u, &bp, &b);
    return b;
}

static ID2D1Bitmap* fmui_load_bitmap_w(ID2D1RenderTarget* rt, const wchar_t* path) {
    UINT w = 0, h = 0;
    uint32_t* px = fmui_decode_w(path, 1u, &w, &h);
    if (!px) return nullptr;
    ID2D1Bitmap* b = fmui_make_bitmap(rt, px, w, h);
    HeapFree(GetProcessHeap(), 0, px);
    return b;
}

static void fmui_ensure_tiles(FmUiRes& r, ID2D1RenderTarget* rt) {
    if (r.owner != rt) { r.release_target(); r.owner = rt; }
    if (r.tiles_tried) return;
    r.tiles_tried = true;
    wchar_t base[MAX_PATH] = {}, path[MAX_PATH] = {};
    fmui_base_dir_w(base, MAX_PATH);
    if (!base[0]) return;
    for (int i = 0; i < FT_COUNT; ++i) {
        if (i == FT_BACKDROP && r.no_backdrop) continue;
        if (!fmui_resolve_tile_w(base, kFmUiTilePath[i], path, MAX_PATH)) continue;
        if (i != FT_BACKDROP) { r.tile[i] = fmui_load_bitmap_w(rt, path); continue; }
        // The backdrop is a very soft gradient: a quarter-size copy differs by 0.3 levels.
        UINT w = 0, h = 0;
        uint32_t* px = fmui_decode_w(path, 4u, &w, &h);
        if (!px) continue;
        for (UINT k = 0; k < w * h; ++k) {
            uint32_t v = px[k], o = 0xFF000000u;
            for (int s = 0; s < 24; s += 8) {               // the game dims the picture (bgop) before drawing it
                int c = static_cast<int>((v >> s) & 0xFFu);
                c = (c * 5 + 3) / 6 - 3;
                o |= static_cast<uint32_t>(c < 0 ? 0 : c) << s;
            }
            px[k] = o;
        }
        r.tile[i] = fmui_make_bitmap(rt, px, w, h);
        HeapFree(GetProcessHeap(), 0, px);
    }
}

// -----------------------------------------------------------------------------
// 3. Drawing context, audit and text
// -----------------------------------------------------------------------------
enum FmUiFont  : uint8_t { FF_12, FF_13, FF_16, FF_12W, FF_13W };
enum FmUiAlign : uint8_t { FA_L, FA_C, FA_R };
enum FmUiTextFlags : uint32_t {
    FX_NONE = 0u,
    FX_DATA = 1u,        // player / club names from the database: may end in "..."
    FX_FLAT = 2u,        // no shadow
};

struct FmUi {
    ID2D1RenderTarget*    rt;
    ID2D1SolidColorBrush* br;
    FmUiRes*              res;
    const FmUiColours*    c;
    float w, h;                       // surface size in game pixels
    float win_x, win_y, win_w, win_h; // where the surface sits inside the game window (for the backdrop)
    float hx, hy;                     // pointer in the same units
    bool  hover;
    bool  ru;
    int   layer;                      // audit layer: labels over a scene or a hint are checked separately
    IDWriteRenderingParams* mode;     // text mode the target is in
    const char* tip;                  // hint requested by the element under the pointer
};

// Pointer position of the docked surface that is being drawn (set by its window procedure).
struct FmUiPointer { float x, y; bool on; };
static FmUiPointer g_fmui_pointer = {};

struct FmUiAuditRec { D2D1_RECT_F ink; int layer; char text[72]; };
static constexpr int FMUI_AUDIT_MAX = 700;
struct FmUiAudit {
    bool on;
    int  n, hits, overflow, overlap, outside, hit_overlap, wording;
    FmUiAuditRec rec[FMUI_AUDIT_MAX];
    FmUiAuditRec hit[FMUI_AUDIT_MAX];
    char detail[2048];
};
static FmUiAudit* g_fmui_audit = nullptr;        // allocated by the unit test only

#ifndef FMUI_SHADOW_A
#define FMUI_SHADOW_A 0.13f                      // strength of one of the two steps of the text shadow, matched to the native text
#endif

static inline D2D1_RECT_F fmui_rc(float l, float t, float r, float b) { D2D1_RECT_F x{ l, t, r, b }; return x; }
static inline D2D1_POINT_2F fmui_pt(float x, float y) { D2D1_POINT_2F p{ x, y }; return p; }
static inline D2D1_COLOR_F fmui_rgb(uint32_t rgb, float a = 1.0f) {
    D2D1_COLOR_F c{ ((rgb >> 16) & 0xFFu) / 255.f, ((rgb >> 8) & 0xFFu) / 255.f, (rgb & 0xFFu) / 255.f, a };
    return c;
}
static inline bool fmui_in(const D2D1_RECT_F& r, float x, float y) { return x >= r.left && x < r.right && y >= r.top && y < r.bottom; }
static inline bool fmui_hot(const FmUi& u, const D2D1_RECT_F& r) { return u.hover && fmui_in(r, u.hx, u.hy); }

// Wording that does not belong on a Football Manager screen: shouted words, separators of status lines, office
// and developer talk. Names from the database are only checked for the phrases.
static bool fmui_odd_wording(const char* s, bool name) {
    static const char* const kPhrase[] = {
        " | ", "//", "{", "}", ".json", "JSON", "sidecar", "(live", "(Live", "Live Engine", "read-only", "What-If", "Indexed", " ms", "Fog", "FOG", "AI-", "ИИ",
        "CAPEX", "OPEX", "KPI", "P&L", "EBITDA", "LBO", "Cockpit", "Studio 2", " 2.0", "v0.", "0x", "HC ", "ГТ ", "ГТ:", "ФОТ", "кэш", "движк", "хаб", "Hub"
    };
    for (const char* p : kPhrase) if (strstr(s, p)) return true;
    int run = 0;
    for (const uint8_t* p = reinterpret_cast<const uint8_t*>(s); !name && *p; ++p) {
        if (*p >= 'A' && *p <= 'Z') ++run;
        else if (*p == 0xD0u && p[1] >= 0x90u && p[1] <= 0xAFu) { ++run; ++p; }
        else run = 0;
        if (run >= 5) return true;                              // UEFA is fine, a shouted heading is not
    }
    return false;
}

static void fmui_audit_note(FmUiAudit& a, const char* what, const char* t1, const char* t2) {
    size_t n = strlen(a.detail);
    if (n + 170u < sizeof(a.detail)) snprintf(a.detail + n, sizeof(a.detail) - n, "%s: \"%s\"%s%s%s\n", what, t1, t2 ? " / \"" : "", t2 ? t2 : "", t2 ? "\"" : "");
}

static void fmui_fill(FmUi& u, const D2D1_RECT_F& r, uint32_t rgb, float a = 1.0f) {
    D2D1_COLOR_F c = fmui_rgb(rgb, a);
    u.br->SetColor(&c);
    u.rt->FillRectangle(&r, u.br);
}

static void fmui_tile(FmUi& u, FmUiTile t, const D2D1_RECT_F& dst, float opacity = 1.0f, const D2D1_RECT_F* src = nullptr) {
    ID2D1Bitmap* b = u.res->tile[t];
    if (b) u.rt->DrawBitmap(b, &dst, opacity, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR, src);
}

static IDWriteTextFormat* fmui_format(const FmUi& u, FmUiFont f) {
    switch (f) {
        case FF_12:  return u.res->f12;
        case FF_16:  return u.res->f16;
        case FF_12W: return u.res->f12w;
        case FF_13W: return u.res->f13w;
        default:     return u.res->f13;
    }
}

static inline int fmui_size(FmUiFont f) { return (f == FF_12 || f == FF_12W) ? 0 : (f == FF_16 ? 2 : 1); }

// Layout with the game's whole-pixel letter steps. Its widths are in units of FMUI_WIDE.
static IDWriteTextLayout* fmui_layout(const FmUi& u, const wchar_t* w, UINT32 n, FmUiFont f, float bw, float bh) {
    IDWriteTextLayout* l = nullptr;
    IDWriteTextFormat* fmt = fmui_format(u, f);
    if (!fmt || FAILED(u.res->dw->CreateTextLayout(w, n, fmt, bw / FMUI_WIDE[fmui_size(f)], bh, &l)) || !l) return nullptr;
    static const IID kLayout1 = { 0x9064d822, 0x80a7, 0x465c, { 0xa9, 0x86, 0xdf, 0x65, 0xf7, 0x8b, 0x8f, 0xeb } };
    const FmUiSteps& t = fmui_steps(u.res->dw);
    IDWriteTextLayout1* l1 = nullptr;
    if (t.ready && SUCCEEDED(l->QueryInterface(kLayout1, reinterpret_cast<void**>(&l1))) && l1) {
        const float* add = t.add[fmui_size(f)];
        auto of = [&](UINT32 i) { const int s = fmui_slot(w[i]); return s < 0 ? 0.f : add[s]; };
        for (UINT32 i = 0, e = 0; i < n; i = e) {
            const float a = of(i);
            for (e = i + 1; e < n && of(e) == a; ++e) {}
            if (a != 0.f) l1->SetCharacterSpacing(0.f, a, 0.f, DWRITE_TEXT_RANGE{ i, e - i });
        }
        if (u.res->plain) l->SetTypography(u.res->plain, DWRITE_TEXT_RANGE{ 0u, n });
        l1->Release();
    }
    return l;
}

static float fmui_text_width(const FmUi& u, const char* s, FmUiFont f = FF_13) {
    wchar_t w[512] = {};
    int n = s ? MultiByteToWideChar(CP_UTF8, 0, s, -1, w, 511) : 0;
    if (n <= 1 || !u.res->dw) return 0.f;
    const FmUiSteps& t = fmui_steps(u.res->dw);
    int sum = 0, i = 0;
    for (; t.ready && i < n - 1; ++i) {
        const int k = fmui_slot(w[i]), st = k < 0 ? 0 : t.step[fmui_size(f)][k];
        if (!st) break;
        sum += st;
    }
    if (t.ready && i == n - 1) return static_cast<float>(sum);
    IDWriteTextLayout* l = fmui_layout(u, w, static_cast<UINT32>(n - 1), f, 4000.f, 40.f);   // letters from another font
    float r = 0.f;
    if (l) {
        DWRITE_TEXT_METRICS m{};
        if (SUCCEEDED(l->GetMetrics(&m))) r = m.widthIncludingTrailingWhitespace * FMUI_WIDE[fmui_size(f)];
        l->Release();
    }
    return r;
}

// Returns the drawn height (useful for wrapped notes).
static float fmui_text(FmUi& u, const char* s, D2D1_RECT_F rc, FmUiFont f, uint32_t rgb,
                       FmUiAlign al = FA_L, float alpha = 1.0f, uint32_t flags = FX_NONE) {
    if (!s || !s[0] || !u.res->dw) return 0.f;
    const float bw = rc.right - rc.left, bh = rc.bottom - rc.top;
    if (bw < 1.f) return 0.f;
    uint64_t key = 1469598103934665603ull;                                     // FNV-1a over the text and everything that shapes it
    auto mix = [&key](uint32_t v) { key = (key ^ v) * 1099511628211ull; };
    for (const char* p = s; *p; ++p) mix(static_cast<uint8_t>(*p));
    mix(0x100u + static_cast<uint32_t>(f)); mix(0x200u + static_cast<uint32_t>(al)); mix(static_cast<uint32_t>(bw * 8.f)); mix(static_cast<uint32_t>(bh * 8.f));
    const float wide = FMUI_WIDE[fmui_size(f)];
    FmUiLine& line = u.res->line[(key ^ (key >> 32)) % FMUI_LINES];
    if (!line.l || line.key != key) {
        wchar_t w[1024] = {};
        const int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, w, 1023);
        IDWriteTextLayout* made = n > 1 ? fmui_layout(u, w, static_cast<UINT32>(n - 1), f, bw, bh) : nullptr;
        if (!made) return 0.f;
        made->SetTextAlignment(al == FA_C ? DWRITE_TEXT_ALIGNMENT_CENTER : (al == FA_R ? DWRITE_TEXT_ALIGNMENT_TRAILING : DWRITE_TEXT_ALIGNMENT_LEADING));
        if (line.l) line.l->Release();
        line = {};
        line.key = key; line.l = made;
        made->GetMetrics(&line.m);
        line.m.left *= wide; line.m.width *= wide;
    }
    IDWriteTextLayout* const l = line.l;
    const DWRITE_TEXT_METRICS& m = line.m;
    bool wrap = (f == FF_12W || f == FF_13W);

    if (g_fmui_audit && g_fmui_audit->on) {
        FmUiAudit& a = *g_fmui_audit;
        bool over = wrap ? (m.height > bh + 0.5f) : (fmui_text_width(u, s, f) > bw + 0.75f);
        if (over && !(flags & FX_DATA)) { a.overflow++; fmui_audit_note(a, "clipped", s, nullptr); }
        if (fmui_odd_wording(s, (flags & FX_DATA) != 0)) { a.wording++; fmui_audit_note(a, "wording", s, nullptr); }
        D2D1_RECT_F ink = fmui_rc(rc.left + m.left, rc.top + m.top + 3.f, rc.left + m.left + m.width, rc.top + m.top + m.height - 3.f);
        if (ink.left < -0.5f || ink.top < -3.f || ink.right > u.w + 0.5f || ink.bottom > u.h + 0.5f) { a.outside++; fmui_audit_note(a, "outside", s, nullptr); }
        if (a.n < FMUI_AUDIT_MAX) {
            a.rec[a.n].ink = ink; a.rec[a.n].layer = u.layer;
            snprintf(a.rec[a.n].text, sizeof(a.rec[a.n].text), "%.70s", s);
            a.n++;
        }
    }

    D2D1_DRAW_TEXT_OPTIONS opt = wrap ? D2D1_DRAW_TEXT_OPTIONS_CLIP : D2D1_DRAW_TEXT_OPTIONS_NONE;
    // First letter on a whole pixel too, whatever the alignment
    const float x = rc.left + (floorf(rc.left + m.left + 0.5f) - (rc.left + m.left)), y = rc.top;
    IDWriteRenderingParams* mode = (fmui_size(f) == 1 || !u.res->soft) ? u.res->params : u.res->soft;
    if (mode && mode != u.mode) { u.rt->SetTextRenderingParams(mode); u.mode = mode; }
    D2D1_MATRIX_3X2_F keep;
    u.rt->GetTransform(&keep);
    auto at = [&](float dx) {                                                  // the letters keep the width of the game's font
        D2D1_MATRIX_3X2_F k = keep;
        const float px = x + dx, py = y + dx;
        k._11 = wide * keep._11; k._12 = wide * keep._12;
        k._31 = px * keep._11 + py * keep._21 + keep._31;
        k._32 = px * keep._12 + py * keep._22 + keep._32;
        u.rt->SetTransform(&k);
        u.rt->DrawTextLayout(fmui_pt(0.f, 0.f), l, u.br, opt);
    };
    if (!(flags & FX_FLAT)) {                                                  // soft shadow, two pixels down and to the right
        D2D1_COLOR_F sh = fmui_rgb(0x000000u, FMUI_SHADOW_A * alpha);
        u.br->SetColor(&sh);
        at(1.f); at(2.f);
    }
    D2D1_COLOR_F c = fmui_rgb(rgb, alpha);
    u.br->SetColor(&c);
    at(0.f);
    u.rt->SetTransform(&keep);
    return m.height;
}

// Registers a clickable area (audit only checks that areas do not overlap).
static void fmui_hit(FmUi& u, const D2D1_RECT_F& r, const char* what) {
    if (!g_fmui_audit || !g_fmui_audit->on || g_fmui_audit->hits >= FMUI_AUDIT_MAX) return;
    FmUiAuditRec& h = g_fmui_audit->hit[g_fmui_audit->hits++];
    h.ink = r; h.layer = u.layer;
    snprintf(h.text, sizeof(h.text), "%.70s", what ? what : "");
}

static void fmui_audit_begin() {
    if (g_fmui_audit && g_fmui_audit->on) { g_fmui_audit->n = 0; g_fmui_audit->hits = 0; }
}
static void fmui_audit_end() {
    if (!g_fmui_audit || !g_fmui_audit->on) return;
    FmUiAudit& a = *g_fmui_audit;
    auto cross = [](const D2D1_RECT_F& p, const D2D1_RECT_F& q, float tol) {
        return (p.left + tol < q.right && q.left + tol < p.right && p.top + tol < q.bottom && q.top + tol < p.bottom);
    };
    for (int i = 0; i < a.n; ++i)
        for (int j = i + 1; j < a.n; ++j)
            if (a.rec[i].layer == a.rec[j].layer && cross(a.rec[i].ink, a.rec[j].ink, 1.0f)) {
                a.overlap++; fmui_audit_note(a, "overlap", a.rec[i].text, a.rec[j].text);
            }
    for (int i = 0; i < a.hits; ++i)
        for (int j = i + 1; j < a.hits; ++j)
            if (a.hit[i].layer == a.hit[j].layer && cross(a.hit[i].ink, a.hit[j].ink, 1.0f)) {
                a.hit_overlap++; fmui_audit_note(a, "hit overlap", a.hit[i].text, a.hit[j].text);
            }
}

// -----------------------------------------------------------------------------
// 4. Panel, sections, rows
// -----------------------------------------------------------------------------
static constexpr float FMUI_ROW   = 20.f;    // 19 px body + 1 px line
static constexpr float FMUI_HEAD  = 30.f;    // panel header strip
static constexpr float FMUI_GAP   = 5.f;     // space between two groups
static constexpr float FMUI_BTN_H = 23.f;

// `owner` is the target the skin tiles belong to when `rt` is only an off-screen picture made from it.
static FmUi fmui_begin(ID2D1RenderTarget* rt, ID2D1SolidColorBrush* br, FmUiRes& res, float w, float h, bool ru,
                       float win_x, float win_y, float win_w, float win_h, ID2D1RenderTarget* owner = nullptr) {
    FmUi u{};
    fmui_ensure_tiles(res, owner ? owner : rt);
    u.rt = rt; u.br = br; u.res = &res; u.c = &fmui_colours();
    u.w = w; u.h = h; u.ru = ru;
    u.win_x = win_x; u.win_y = win_y; u.win_w = win_w; u.win_h = win_h;
    u.hx = g_fmui_pointer.x; u.hy = g_fmui_pointer.y; u.hover = g_fmui_pointer.on;
    rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);   // the game never uses ClearType
    if (res.params) { rt->SetTextRenderingParams(res.params); u.mode = res.params; }
    fmui_audit_begin();
    return u;
}

// The part of the game backdrop that lies behind this surface.
static void fmui_backdrop(FmUi& u) {
    D2D1_RECT_F all = fmui_rc(0.f, 0.f, u.w, u.h);
    ID2D1Bitmap* b = u.res->tile[FT_BACKDROP];
    if (!b || u.win_w < 1.f || u.win_h < 1.f) { fmui_fill(u, all, 0x16222Fu); return; }
    D2D1_SIZE_F bs = b->GetSize();
    float kx = bs.width / u.win_w, ky = bs.height / u.win_h;
    D2D1_RECT_F src = fmui_rc(u.win_x * kx, u.win_y * ky, (u.win_x + u.w) * kx, (u.win_y + u.h) * ky);
    u.rt->DrawBitmap(b, &all, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, &src);
}

// Native "titled box": header strip with the gold title and a thin frame. Returns the content rectangle.
static D2D1_RECT_F fmui_panel(FmUi& u, const D2D1_RECT_F& r, const char* title) {
    if (u.res->tile[FT_PAPER_TM]) {
        fmui_tile(u, FT_PAPER_TL, fmui_rc(r.left, r.top, r.left + 12.f, r.top + 30.f));
        fmui_tile(u, FT_PAPER_TM, fmui_rc(r.left + 12.f, r.top, r.right - 12.f, r.top + 30.f));
        fmui_tile(u, FT_PAPER_TR, fmui_rc(r.right - 12.f, r.top, r.right, r.top + 30.f));
        fmui_tile(u, FT_PAPER_ML, fmui_rc(r.left, r.top + 30.f, r.left + 12.f, r.bottom - 12.f));
        fmui_tile(u, FT_PAPER_MR, fmui_rc(r.right - 12.f, r.top + 30.f, r.right, r.bottom - 12.f));
        fmui_tile(u, FT_PAPER_BL, fmui_rc(r.left, r.bottom - 12.f, r.left + 12.f, r.bottom));
        fmui_tile(u, FT_PAPER_BM, fmui_rc(r.left + 12.f, r.bottom - 12.f, r.right - 12.f, r.bottom));
        fmui_tile(u, FT_PAPER_BR, fmui_rc(r.right - 12.f, r.bottom - 12.f, r.right, r.bottom));
    } else {
        fmui_fill(u, fmui_rc(r.left, r.top, r.right, r.top + 29.f), 0x213040u);
        fmui_fill(u, fmui_rc(r.left, r.top + 29.f, r.left + 4.f, r.bottom), 0x1C2938u);
        fmui_fill(u, fmui_rc(r.right - 4.f, r.top + 29.f, r.right, r.bottom), 0x1C2938u);
        fmui_fill(u, fmui_rc(r.left + 4.f, r.bottom - 4.f, r.right - 4.f, r.bottom), 0x1C2938u);
    }
    if (title && title[0]) fmui_text(u, title, fmui_rc(r.left + 12.f, r.top, r.right - 60.f, r.top + 30.f), FF_16, u.c->value);
    return fmui_rc(r.left + 8.f, r.top + 32.f, r.right - 8.f, r.bottom - 8.f);
}

// Whole docked surface: backdrop plus the main panel at the exact native position (2 px in from the surface).
static D2D1_RECT_F fmui_screen(FmUi& u, const char* title) {
    fmui_backdrop(u);
    return fmui_panel(u, fmui_rc(2.f, 0.f, u.w, u.h), title);
}

// Row body and line, as in every native table.
static void fmui_row_bg(FmUi& u, float x0, float x1, float y, bool selected = false, bool hot = false, float h = FMUI_ROW) {
    D2D1_RECT_F body = fmui_rc(x0, y, x1, y + h - 1.f), line = fmui_rc(x0, y + h - 1.f, x1, y + h);
    fmui_fill(u, body, 0x000000u, 26.f / 255.f);
    if (selected || hot) fmui_fill(u, fmui_rc(x0, y, x1, y + h), 0x3A78B8u, selected ? 59.f / 255.f : 32.f / 255.f);
    fmui_fill(u, line, 0xFFFFFFu, selected ? 51.f / 255.f : 26.f / 255.f);
}

// Section heading (or a table heading row). Returns the y of the first row under it.
static float fmui_heading(FmUi& u, float x0, float x1, float y, const char* text, float alpha = 1.f) {
    fmui_fill(u, fmui_rc(x0, y, x1, y + 19.f), 0x000000u, 26.f / 255.f);
    fmui_fill(u, fmui_rc(x0, y, x1, y + 19.f), 0x1B2735u, 0.5f);
    fmui_fill(u, fmui_rc(x0, y + 19.f, x1, y + 20.f), 0x293A4Eu, 0.5f);
    if (text && text[0]) fmui_text(u, text, fmui_rc(x0 + 4.f, y + 1.f, x1 - 4.f, y + 21.f), FF_13, u.c->text, FA_L, alpha);
    return y + 20.f;
}

// Heading row of a table: one label per column. align: 'l', 'r', 'c' or ' ' for an empty heading.
static float fmui_columns(FmUi& u, const float* cx, const char* const* label, const char* align, int n, float y, bool strip = true) {
    if (strip) fmui_heading(u, cx[0], cx[n], y, nullptr);
    for (int i = 0; i < n; ++i)
        if (align[i] != ' ') fmui_text(u, label[i], fmui_rc(cx[i] + 4.f, y + 1.f, cx[i + 1] - 4.f, y + 21.f), FF_13, u.c->text,
                                       align[i] == 'r' ? FA_R : (align[i] == 'c' ? FA_C : FA_L));
    return y + 20.f;
}

static void fmui_cell(FmUi& u, float x0, float x1, float y, const char* s, uint32_t rgb,
                      FmUiAlign al = FA_L, uint32_t flags = FX_NONE, float alpha = 1.0f, float h = FMUI_ROW) {
    fmui_text(u, s, fmui_rc(x0 + 4.f, y - 1.f, x1 - 4.f, y + h - 2.f), FF_13, rgb, al, alpha, flags);
}

// "Label .......... value" row; values are right-aligned unless a split position is given.
static float fmui_prop(FmUi& u, float x0, float x1, float y, const char* label, const char* value,
                       uint32_t value_rgb = 0xFFFFFFFFu, float split = 0.f, uint32_t flags = FX_DATA) {
    fmui_row_bg(u, x0, x1, y);
    uint32_t vc = (value_rgb == 0xFFFFFFFFu) ? u.c->value : value_rgb;
    if (split > 0.f) {
        float xs = x0 + floorf((x1 - x0) * split);
        fmui_cell(u, x0, xs, y, label, u.c->text);
        fmui_cell(u, xs, x1, y, value, vc, FA_L, flags);
    } else {
        float lw = fmui_text_width(u, label) + 10.f;
        fmui_cell(u, x0, x0 + lw + 2.f, y, label, u.c->text);
        fmui_cell(u, x0 + lw + 4.f, x1, y, value, vc, FA_R, flags);
    }
    return y + FMUI_ROW;
}

// Native tables keep drawing empty rows down to the bottom of their area.
static float fmui_fill_rows(FmUi& u, float x0, float x1, float y, float y_end) {
    while (y + FMUI_ROW <= y_end + 0.5f) { fmui_row_bg(u, x0, x1, y); y += FMUI_ROW; }
    return y;
}

static void fmui_none(FmUi& u, float x0, float x1, float y, const char* s) {
    fmui_row_bg(u, x0, x1, y);
    fmui_cell(u, x0, x1, y, s, u.c->text, FA_L, FX_NONE, 0.45f);
}

// -----------------------------------------------------------------------------
// 5. Controls
// -----------------------------------------------------------------------------
static bool fmui_button(FmUi& u, const D2D1_RECT_F& area, const char* label, bool enabled = true, uint32_t rgb = 0xFFFFFFFFu) {
    float cy = floorf((area.top + area.bottom - FMUI_BTN_H) * 0.5f + 0.5f);
    D2D1_RECT_F r = fmui_rc(area.left, cy, area.right, cy + FMUI_BTN_H);
    bool hot = enabled && fmui_hot(u, r);
    FmUiTile l = hot ? FT_BTNO_L : (enabled ? FT_BTN_L : FT_BTND_L);
    if (u.res->tile[l]) {
        fmui_tile(u, l, fmui_rc(r.left, r.top, r.left + 10.f, r.bottom));
        fmui_tile(u, static_cast<FmUiTile>(l + 1), fmui_rc(r.left + 10.f, r.top, r.right - 12.f, r.bottom));
        fmui_tile(u, static_cast<FmUiTile>(l + 2), fmui_rc(r.right - 12.f, r.top, r.right, r.bottom));
    } else {
        fmui_fill(u, fmui_rc(r.left, r.top, r.right, r.bottom - 3.f), hot ? 0x354D69u : 0x1D2A39u, enabled ? 1.f : 0.5f);
    }
    uint32_t c = (rgb != 0xFFFFFFFFu) ? rgb : (hot ? u.c->value : u.c->menu);
    fmui_text(u, label, fmui_rc(r.left + 8.f, r.top, r.right - 8.f, r.bottom - 3.f), FF_12, c, FA_C, enabled ? 1.f : 0.45f);
    if (enabled) fmui_hit(u, r, label);
    return hot;
}
static float fmui_button_width(const FmUi& u, const char* label) { return floorf(fmui_text_width(u, label, FF_12) + 26.f); }

// Flat text control for the header strip ("View", "Show Filters"): gold when active, tile only under the pointer.
static void fmui_flat(FmUi& u, const D2D1_RECT_F& r, const char* label, bool active) {
    bool hot = fmui_hot(u, r) && !active;
    if (hot && u.res->tile[FT_EMBO_M]) {
        float t = floorf((r.top + r.bottom - FMUI_BTN_H) * 0.5f + 0.5f);
        fmui_tile(u, FT_EMBO_L, fmui_rc(r.left, t, r.left + 10.f, t + 23.f));
        fmui_tile(u, FT_EMBO_M, fmui_rc(r.left + 10.f, t, r.right - 12.f, t + 23.f));
        fmui_tile(u, FT_EMBO_R, fmui_rc(r.right - 12.f, t, r.right, t + 23.f));
    }
    fmui_text(u, label, fmui_rc(r.left + 6.f, r.top, r.right - 6.f, r.bottom), FF_12, (active || hot) ? u.c->value : u.c->menu, FA_C);
    fmui_hit(u, r, label);
}

// Return arrow at the right end of the header strip (the skin's own Back icon, kept quiet).
static void fmui_back(FmUi& u, D2D1_RECT_F* out) {
    D2D1_RECT_F r = fmui_rc(u.w - 36.f, 0.f, u.w - 6.f, 30.f);
    bool hot = fmui_hot(u, r);
    if (u.res->tile[FT_BACK]) fmui_tile(u, hot ? FT_BACKO : FT_BACK, r, hot ? 1.f : 0.6f);
    else fmui_text(u, "<", r, FF_16, hot ? u.c->value : u.c->menu, FA_C, 0.7f);
    fmui_hit(u, r, "back");
    if (out) *out = r;
}

// View switch in the header strip, right-aligned next to the return arrow.
static void fmui_tabs(FmUi& u, const char* const* labels, int n, int active, D2D1_RECT_F* out) {
    float x = u.w - 44.f;
    for (int i = n - 1; i >= 0; --i) {
        float w = floorf(fmui_text_width(u, labels[i], FF_12) + 20.f);
        out[i] = fmui_rc(x - w, 3.f, x, 27.f);
        fmui_flat(u, out[i], labels[i], i == active);
        x -= w + 2.f;
    }
}

static void fmui_bar(FmUi& u, const D2D1_RECT_F& r, float frac, uint32_t rgb = 0xFFFFFFFFu) {
    if (frac < 0.f) frac = 0.f;
    if (frac > 1.f) frac = 1.f;
    fmui_fill(u, r, u.c->bar_bg);
    if (frac > 0.f) fmui_fill(u, fmui_rc(r.left, r.top, r.left + floorf((r.right - r.left) * frac + 0.5f), r.bottom), rgb == 0xFFFFFFFFu ? u.c->bar : rgb);
}

// Row with a percentage bar between the label and the value.
static float fmui_prop_bar(FmUi& u, float x0, float x1, float y, const char* label, const char* value, float frac,
                           uint32_t bar_rgb = 0xFFFFFFFFu, float split = 0.44f, float value_w = 64.f) {
    fmui_row_bg(u, x0, x1, y);
    float xs = x0 + floorf((x1 - x0) * split);
    fmui_cell(u, x0, xs, y, label, u.c->text);
    fmui_bar(u, fmui_rc(xs + 4.f, y + 6.f, x1 - value_w - 8.f, y + 13.f), frac, bar_rgb);
    fmui_cell(u, x1 - value_w, x1, y, value, u.c->value, FA_R);
    return y + FMUI_ROW;
}

// The skin's star, one per full point, half a star for .5
static void fmui_stars(FmUi& u, float x, float cy, int half_stars) {
    static constexpr float kStep = 13.f;
    if (half_stars < 0) half_stars = 0;
    if (half_stars > 10) half_stars = 10;
    for (int i = 0; i * 2 < half_stars; ++i) {
        float part = (half_stars - i * 2 >= 2) ? 14.f : 7.f;
        D2D1_RECT_F d = fmui_rc(x + i * kStep, cy - 7.f, x + i * kStep + part, cy + 8.f);
        D2D1_RECT_F s = fmui_rc(4.f, 3.f, 4.f + part, 18.f);
        if (u.res->tile[FT_STAR]) fmui_tile(u, FT_STAR, d, 1.f, &s);
        else fmui_fill(u, fmui_rc(d.left + 2.f, cy - 4.f, d.left + 2.f + part * 0.7f, cy + 4.f), u.c->value);
    }
}
static float fmui_stars_width(int half_stars) { return ((half_stars + 1) / 2) * 13.f + 2.f; }

static void fmui_choice(FmUi& u, const D2D1_RECT_F& r, const char* label, bool on, bool radio, FmUiFont f = FF_12, bool enabled = true) {
    const bool hot = enabled && fmui_hot(u, r);
    FmUiTile t = radio ? (on ? FT_RADIO_ON : (hot ? FT_RADIO_OVER : FT_RADIO_OFF)) : (on ? FT_CHECK_ON : (hot ? FT_CHECK_OVER : FT_CHECK_OFF));
    float y = floorf((r.top + r.bottom) * 0.5f - 7.f + 0.5f);
    D2D1_RECT_F ic = fmui_rc(r.left, y, r.left + 14.f, y + 14.f);
    if (u.res->tile[t]) fmui_tile(u, t, ic, enabled ? 1.f : 0.45f);
    else { fmui_fill(u, ic, 0x223242u); if (on) fmui_fill(u, fmui_rc(ic.left + 4.f, ic.top + 4.f, ic.right - 4.f, ic.bottom - 4.f), u.c->value); }
    fmui_text(u, label, fmui_rc(r.left + 20.f, r.top, r.right, r.bottom), f, (on || hot) ? u.c->value : u.c->menu, FA_L, enabled ? 1.f : 0.4f);
    if (enabled) fmui_hit(u, r, label);
}

static void fmui_slider(FmUi& u, float x0, float x1, float cy, float frac, bool hot) {
    if (frac < 0.f) frac = 0.f;
    if (frac > 1.f) frac = 1.f;
    float t = floorf(cy - 8.f + 0.5f);
    if (u.res->tile[FT_SLD_M]) {
        fmui_tile(u, FT_SLD_L, fmui_rc(x0, t, x0 + 9.f, t + 16.f));
        fmui_tile(u, FT_SLD_M, fmui_rc(x0 + 9.f, t, x1 - 9.f, t + 16.f));
        fmui_tile(u, FT_SLD_R, fmui_rc(x1 - 9.f, t, x1, t + 16.f));
    } else fmui_fill(u, fmui_rc(x0, cy - 5.f, x1, cy + 5.f), u.c->bar_bg);
    float tx = floorf(x0 + 1.f + (x1 - x0 - 12.f) * frac + 0.5f);
    fmui_fill(u, fmui_rc(x0 + 3.f, t + 6.f, tx + 1.f, t + 11.f), u.c->bar);
    if (u.res->tile[FT_SLD_THUMB]) fmui_tile(u, hot ? FT_SLD_THUMBO : FT_SLD_THUMB, fmui_rc(tx, t, tx + 10.f, t + 16.f));
    else fmui_fill(u, fmui_rc(tx, t, tx + 10.f, t + 16.f), 0x2F4257u);
}

static void fmui_edit(FmUi& u, const D2D1_RECT_F& r, const char* text, bool active, bool placeholder) {
    if (u.res->tile[FT_EDIT_M]) {
        fmui_tile(u, FT_EDIT_L, fmui_rc(r.left, r.top, r.left + 5.f, r.top + 23.f));
        fmui_tile(u, FT_EDIT_M, fmui_rc(r.left + 5.f, r.top, r.right - 5.f, r.top + 23.f));
        fmui_tile(u, FT_EDIT_R, fmui_rc(r.right - 5.f, r.top, r.right, r.top + 23.f));
    } else fmui_fill(u, r, 0x141E2Au);
    fmui_text(u, text, fmui_rc(r.left + 6.f, r.top, r.right - 6.f, r.top + 22.f), FF_12, active ? u.c->value : u.c->text, FA_L, placeholder ? 0.45f : 1.f, FX_DATA);
    fmui_hit(u, r, "edit");
}

// "< value >" cycle control used by the game for lists of options.
static void fmui_cycle(FmUi& u, const D2D1_RECT_F& r, const char* value) {
    float t = r.top, e = r.right;
    bool hot = fmui_hot(u, r);
    if (u.res->tile[FT_SEL_M]) {
        fmui_tile(u, FT_SEL_L, fmui_rc(r.left, t, r.left + 12.f, t + 23.f));
        fmui_tile(u, FT_SEL_M, fmui_rc(r.left + 12.f, t, e - 45.f, t + 23.f));
        fmui_tile(u, hot ? FT_SEL_LEFTO : FT_SEL_LEFT, fmui_rc(e - 45.f, t, e - 25.f, t + 23.f));
        fmui_tile(u, hot ? FT_SEL_RIGHTO : FT_SEL_RIGHT, fmui_rc(e - 25.f, t, e, t + 23.f));
    } else fmui_fill(u, fmui_rc(r.left, t, e, t + 20.f), 0x1D2A39u);
    fmui_text(u, value, fmui_rc(r.left + 10.f, t, e - 48.f, t + 20.f), FF_12, u.c->menu, FA_L, 1.f, FX_DATA);
    fmui_hit(u, r, value);
}

static void fmui_line(FmUi& u, float x0, float y0, float x1, float y1, uint32_t rgb, float a, float w = 1.0f) {
    D2D1_COLOR_F c = fmui_rgb(rgb, a);
    u.br->SetColor(&c);
    u.rt->DrawLine(fmui_pt(x0, y0), fmui_pt(x1, y1), u.br, w);
}

// Small hint next to the pointer, drawn last.
static void fmui_hint(FmUi& u) {
    if (!u.tip || !u.tip[0] || !u.hover) return;
    float w = fmui_text_width(u, u.tip, FF_12) + 12.f;
    if (w > u.w - 20.f) w = u.w - 20.f;
    float x = u.hx + 12.f, y = u.hy + 18.f;
    if (x + w > u.w - 6.f) x = u.w - 6.f - w;
    if (x < 4.f) x = 4.f;
    if (y + 20.f > u.h - 4.f) y = u.hy - 24.f;
    fmui_fill(u, fmui_rc(x - 1.f, y - 1.f, x + w + 1.f, y + 20.f), 0x3A5068u);
    fmui_fill(u, fmui_rc(x, y, x + w, y + 19.f), 0x141E2Au);
    int keep = u.layer; u.layer = 90;
    fmui_text(u, u.tip, fmui_rc(x + 6.f, y, x + w - 5.f, y + 19.f), FF_12, u.c->hint, FA_L, 1.f, FX_DATA);
    u.layer = keep;
}

// Playing position in the notation of the game's own lists.
static const char* fmui_pos(const char* tag, bool ru) {
    static const struct { const char* t; const char* en; const char* r; } k[] = {
        { "GK", "GK", "ВР" }, { "DEF", "D", "З" }, { "D", "D", "З" }, { "DM", "DM", "ОП" }, { "MID", "M", "П" }, { "M", "M", "П" }, { "AM", "AM", "АП" },
        { "ST", "F", "Н" }, { "WB/DC", "WB, D", "ЛЗ, З" }, { "D L/R/C", "D RLC", "З ЛПЦ" }, { "MC", "M C", "П Ц" }, { "AM L/R", "AM RL", "АП ЛП" },
        { "AMC", "AM C", "АП Ц" }, { "AM L/R/C", "AM RLC", "АП ЛПЦ" }
    };
    for (const auto& e : k) if (tag && strcmp(tag, e.t) == 0) return ru ? e.r : e.en;
    return tag ? tag : "";
}

// One-line reply to the last click, on the bottom edge of the panel.
static constexpr float FMUI_STATUS_H = 22.f;
static void fmui_status(FmUi& u, const char* msg) {
    if (msg && msg[0]) fmui_text(u, msg, fmui_rc(14.f, u.h - 27.f, u.w - 14.f, u.h - 7.f), FF_12, u.c->text, FA_L, 0.85f, FX_DATA);
}

static void fmui_end(FmUi& u) {
    fmui_hint(u);
    fmui_audit_end();
    u.rt->SetTextRenderingParams(nullptr);
    u.rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_DEFAULT);
}

// -----------------------------------------------------------------------------
// 6. Outlines for the drawn scenes
// -----------------------------------------------------------------------------
// A path from commands M, L, C (absolute coordinates), Z closes a figure and E leaves it open.
static ID2D1PathGeometry* fmui_parse_path(ID2D1Factory* f, const char* d) {
    ID2D1PathGeometry* g = nullptr;
    ID2D1GeometrySink* s = nullptr;
    if (FAILED(f->CreatePathGeometry(&g)) || !g) return nullptr;
    if (FAILED(g->Open(&s)) || !s) { g->Release(); return nullptr; }
    s->SetFillMode(D2D1_FILL_MODE_WINDING);
    bool open = false;
    char cmd = 0;
    for (const char* p = d; *p;) {
        if (*p == ' ' || *p == ',') { ++p; continue; }
        if (strchr("MLCZE", *p)) cmd = *p++;
        if (cmd == 'Z' || cmd == 'E') {
            if (open) s->EndFigure(cmd == 'Z' ? D2D1_FIGURE_END_CLOSED : D2D1_FIGURE_END_OPEN);
            open = false;
            continue;
        }
        float v[6] = {};
        const int n = (cmd == 'C') ? 6 : 2;
        bool ok = true;
        for (int i = 0; i < n; ++i) {
            while (*p == ' ' || *p == ',') ++p;
            char* e = nullptr;
            v[i] = strtof(p, &e);
            if (e == p) { ok = false; break; }
            p = e;
        }
        if (!ok) break;
        if (cmd == 'M') {
            if (open) s->EndFigure(D2D1_FIGURE_END_CLOSED);
            s->BeginFigure(fmui_pt(v[0], v[1]), D2D1_FIGURE_BEGIN_FILLED);
            open = true; cmd = 'L';
        } else if (cmd == 'L') s->AddLine(fmui_pt(v[0], v[1]));
        else {
            D2D1_BEZIER_SEGMENT b{ fmui_pt(v[0], v[1]), fmui_pt(v[2], v[3]), fmui_pt(v[4], v[5]) };
            s->AddBezier(&b);
        }
    }
    if (open) s->EndFigure(D2D1_FIGURE_END_CLOSED);
    s->Close();
    s->Release();
    return g;
}

// Cached outline, parsed once per target.
static ID2D1PathGeometry* fmui_outline(FmUi& u, int slot, const char* d) {
    if (slot < 0 || slot >= FMUI_MAX_GEO) return nullptr;
    ID2D1PathGeometry*& g = u.res->geo[slot];
    if (g) return g;
    ID2D1Factory* f = nullptr;
    u.rt->GetFactory(&f);
    if (!f) return nullptr;
    g = fmui_parse_path(f, d);
    f->Release();
    return g;
}

// Cached part of a shape that lies inside another one.
static ID2D1PathGeometry* fmui_outline_in(FmUi& u, int slot, const char* d, ID2D1Geometry* inside) {
    if (slot < 0 || slot >= FMUI_MAX_GEO || !inside) return nullptr;
    ID2D1PathGeometry*& g = u.res->geo[slot];
    if (g) return g;
    ID2D1Factory* f = nullptr;
    u.rt->GetFactory(&f);
    if (!f) return nullptr;
    ID2D1PathGeometry* raw = fmui_parse_path(f, d);
    ID2D1GeometrySink* s = nullptr;
    if (raw && SUCCEEDED(f->CreatePathGeometry(&g)) && g && SUCCEEDED(g->Open(&s)) && s) {
        raw->CombineWithGeometry(inside, D2D1_COMBINE_MODE_INTERSECT, nullptr, 0.1f, s);
        s->Close();
        s->Release();
    }
    if (raw) raw->Release();
    f->Release();
    return g;
}

// Moves and scales everything drawn until fmui_pop (scenes use their own coordinates).
static D2D1_MATRIX_3X2_F fmui_push(FmUi& u, float ox, float oy, float k) {
    D2D1_MATRIX_3X2_F m{};
    u.rt->GetTransform(&m);
    D2D1_MATRIX_3X2_F t = m;
    t._11 = m._11 * k; t._12 = m._12 * k; t._21 = m._21 * k; t._22 = m._22 * k;
    t._31 = ox * m._11 + oy * m._21 + m._31;
    t._32 = ox * m._12 + oy * m._22 + m._32;
    u.rt->SetTransform(&t);
    return m;
}
static void fmui_pop(FmUi& u, const D2D1_MATRIX_3X2_F& keep) { u.rt->SetTransform(&keep); }

static void fmui_shape(FmUi& u, ID2D1Geometry* g, uint32_t rgb, float a) {
    if (!g) return;
    D2D1_COLOR_F c = fmui_rgb(rgb, a);
    u.br->SetColor(&c);
    u.rt->FillGeometry(g, u.br, nullptr);
}
static void fmui_contour(FmUi& u, ID2D1Geometry* g, uint32_t rgb, float a, float w) {
    if (!g) return;
    D2D1_COLOR_F c = fmui_rgb(rgb, a);
    u.br->SetColor(&c);
    u.rt->DrawGeometry(g, u.br, w, nullptr);
}

// Person picture, or a plain head-and-shoulders figure when there is no picture file.
static void fmui_picture(FmUi& u, const D2D1_RECT_F& r, ID2D1Bitmap* bmp) {
    fmui_fill(u, r, 0x000000u, 0.28f);
    if (bmp) {
        D2D1_SIZE_F s = bmp->GetSize();
        float k = std::min((r.right - r.left) / s.width, (r.bottom - r.top) / s.height);
        float w = s.width * k, h = s.height * k, x = (r.left + r.right - w) * 0.5f;
        D2D1_RECT_F d = fmui_rc(x, r.bottom - h, x + w, r.bottom);
        u.rt->DrawBitmap(bmp, &d, 1.f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, nullptr);
    } else {
        float k = std::min((r.right - r.left) / 100.f, (r.bottom - r.top) / 120.f);
        ID2D1PathGeometry* g = fmui_outline(u, FG_BUST, "M50,20 C62,20 69,29 69,42 C69,52 65,60 59,65 L59,72 C74,78 88,84 92,98 L94,120 L6,120 L8,98 "
                                                        "C12,84 26,78 41,72 L41,65 C35,60 31,52 31,42 C31,29 38,20 50,20 Z");
        D2D1_MATRIX_3X2_F keep = fmui_push(u, (r.left + r.right) * 0.5f - 50.f * k, r.bottom - 120.f * k, k);
        fmui_shape(u, g, 0x6E8297u, 0.55f);
        fmui_pop(u, keep);
    }
}

// -----------------------------------------------------------------------------
// 7. Money and dates in the game's own notation
// -----------------------------------------------------------------------------
enum FmUiMoney : uint32_t { FM_SHORT = 0u, FM_FULL = 1u, FM_LOSS = 2u, FM_WEEK = 4u, FM_MONTH = 8u, FM_YEAR = 16u, FM_SIGN = 32u };

static void fmui_trim_number(char* s) {
    char* dot = strchr(s, '.');
    if (!dot) return;
    char* e = s + strlen(s) - 1;
    while (e > dot && *e == '0') *e-- = '\0';
    if (e == dot) *e = '\0';
}

// "€8.72M", "€74.59K p/w", "(€5.39M)" for a loss, "€40,600" with FM_FULL.
static void fmui_money(int64_t gbp, double rate, const char* sym, uint32_t fl, bool ru, char* out, size_t cap) {
    double v = static_cast<double>(gbp) * (rate > 0.1 ? rate : 4.06);
    double a = fabs(v);
    const char* cs = (sym && sym[0]) ? sym : "€";
    char num[48];
    if (fl & FM_FULL) {
        char raw[32];
        snprintf(raw, sizeof(raw), "%.0f", a);
        size_t n = strlen(raw), o = 0;
        for (size_t i = 0; i < n && o + 2 < sizeof(num); ++i) {
            if (i && (n - i) % 3 == 0) num[o++] = ',';
            num[o++] = raw[i];
        }
        num[o] = '\0';
    } else if (a >= 999500.0) {
        snprintf(num, sizeof(num), a >= 99995000.0 ? "%.0f" : "%.2f", a / 1000000.0);
        if (strchr(num, '.')) fmui_trim_number(num);
        strcat(num, "M");
    } else if (a >= 1000.0) {
        snprintf(num, sizeof(num), a >= 99995.0 ? "%.0f" : "%.2f", a / 1000.0);
        if (strchr(num, '.')) fmui_trim_number(num);
        strcat(num, "K");
    } else {
        snprintf(num, sizeof(num), "%.0f", a);
    }
    const char* suf = (fl & FM_WEEK) ? (ru ? " в нед." : " p/w") : ((fl & FM_MONTH) ? (ru ? " в мес." : " p/m") : ((fl & FM_YEAR) ? (ru ? " в год" : " p/a") : ""));
    bool neg = v < -0.5;
    if (neg && (fl & FM_LOSS)) snprintf(out, cap, "(%s%s)%s", cs, num, suf);
    else snprintf(out, cap, "%s%s%s%s", neg ? "-" : ((fl & FM_SIGN) && v > 0.5 ? "+" : ""), cs, num, suf);
}
