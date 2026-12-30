// =============================================================================
// Unit test support: draws every added screen with sample data (no game needed),
// checks that no text is clipped, nothing overlaps and nothing leaves the panel,
// and writes the pictures for a look by eye.
//   Screens x pages x RU / EN x 1920x1080, 1600x900, 1366x768, 1280x720.
// Clean-Room (CC0 1.0).
// =============================================================================
#pragma once

struct UiShotTarget {
    IWICImagingFactory* wic; ID2D1Factory* d2d; IDWriteFactory* dw;
    IWICBitmap* bmp; ID2D1RenderTarget* rt; ID2D1SolidColorBrush* br;
    DofD2DTextCache tx;
    UINT w, h;

    bool open() {
        HMODULE hOle = LoadLibraryA("ole32.dll"), hD2D = LoadLibraryA("d2d1.dll"), hDW = LoadLibraryA("dwrite.dll");
        using CoInitFn   = HRESULT (WINAPI*)(LPVOID, DWORD);
        using CoCreateFn = HRESULT (WINAPI*)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID*);
        using D2DFn      = HRESULT (WINAPI*)(D2D1_FACTORY_TYPE, REFIID, const D2D1_FACTORY_OPTIONS*, void**);
        using DWFn       = HRESULT (WINAPI*)(DWRITE_FACTORY_TYPE, REFIID, IUnknown**);
        auto ci = hOle ? reinterpret_cast<CoInitFn>(GetProcAddress(hOle, "CoInitializeEx")) : nullptr;
        auto cc = hOle ? reinterpret_cast<CoCreateFn>(GetProcAddress(hOle, "CoCreateInstance")) : nullptr;
        auto cd = hD2D ? reinterpret_cast<D2DFn>(GetProcAddress(hD2D, "D2D1CreateFactory")) : nullptr;
        auto cw = hDW ? reinterpret_cast<DWFn>(GetProcAddress(hDW, "DWriteCreateFactory")) : nullptr;
        if (!ci || !cc || !cd || !cw) return false;
        ci(nullptr, COINIT_APARTMENTTHREADED);
        return SUCCEEDED(cc(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, __uuidof(IWICImagingFactory), reinterpret_cast<void**>(&wic))) && wic &&
               SUCCEEDED(cd(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory), nullptr, reinterpret_cast<void**>(&d2d))) && d2d &&
               SUCCEEDED(cw(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(&dw))) && dw;
    }
    bool size(UINT nw, UINT nh) {
        if (rt && w == nw && h == nh) return true;
        tx.ui.release_target();
        if (br) { br->Release(); br = nullptr; } if (rt) { rt->Release(); rt = nullptr; } if (bmp) { bmp->Release(); bmp = nullptr; }
        w = nw; h = nh;
        D2D1_RENDER_TARGET_PROPERTIES p = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
        return SUCCEEDED(wic->CreateBitmap(w, h, GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnDemand, &bmp)) && bmp &&
               SUCCEEDED(d2d->CreateWicBitmapRenderTarget(bmp, &p, &rt)) && rt &&
               SUCCEEDED(rt->CreateSolidColorBrush(D2D1::ColorF(1.f, 1.f, 1.f, 1.f), &br)) && br && tx.ensure(dw);
    }
    void close() {
        tx.release();
        IUnknown* all[] = { br, rt, bmp, dw, d2d, wic };
        for (IUnknown* p : all) if (p) p->Release();
        br = nullptr; rt = nullptr; bmp = nullptr; dw = nullptr; d2d = nullptr; wic = nullptr;
    }
};

// A match of the sample club after 78 minutes, on the pitch of the main menu picture
static void ui_shot_mock_match(MatchAnalyticsState& st, HD2DTickSnapshot& s) {
    match_analytics_reset_state(st);
    wcscpy(st.home_name, L"Heracles Almelo"); wcscpy(st.away_name, L"Feyenoord");
    st.cur_minute = 78; st.score_home = 2; st.score_away = 1;
    st.home_kit_argb = s.kits[0].primary_argb; st.away_kit_argb = s.kits[2].primary_argb;
    st.world_wid = MENU_PITCH_WID; st.world_len = MENU_PITCH_LEN;
    st.user_team_valid = 1u; st.user_team_side = 0u; st.pass_net_side = 0u; st.heatmap_mode = ANA_HM_HOME_ALL;
    st.native_poss_pct[0] = 54.f; st.native_poss_pct[1] = 46.f; st.show_sidebar = 1u;
    static const wchar_t* const kName[22] = { L"Brouwer", L"Mirani", L"Wieckhoff", L"Hornkamp", L"Bultman", L"De Keersmaecker", L"Bruns", L"Hrustic", L"Engels", L"Podgoreanu", L"Limbombe",
                                              L"Wellenreuther", L"Nieuwkoop", L"Beelen", L"Hancko", L"Smal", L"Hwang", L"Timber", L"Milambo", L"Stengs", L"Gimenez", L"Paixao" };
    for (int i = 0; i < 22; ++i) {
        wchar_t num[6]; swprintf(num, 6, L"%d", i % 11 + 1);
        const int k = ana_find_or_add_player(st, 7000 + i, i < 11 ? 0u : 1u, i % 11 == 0 ? 1u : 0u, num, kName[i]);
        AnaPlayerTrack& p = st.players[k];
        p.on_pitch_now = 1u; p.pos_samples = 100u; p.sum_wx = s.players[i].x * 100.0; p.sum_wy = s.players[i].y * 100.0;
        p.passes_completed = 14u + static_cast<uint32_t>((i * 7) % 31); p.touches = p.passes_completed + 9u; p.stamina_pct = 92.f - static_cast<float>((i * 5) % 34);
        p.yellow_cards = i == 5 ? 1u : 0u;
        s.players[i].person_id = 7000 + i;
        const int row = static_cast<int>(s.players[i].x / MENU_PITCH_WID * (ANA_HEAT_ROWS - 1)), col = static_cast<int>(s.players[i].y / MENU_PITCH_LEN * (ANA_HEAT_COLS - 1));
        for (int dr = -2; dr <= 2; ++dr) for (int dc = -3; dc <= 3; ++dc)
            if (row + dr >= 0 && row + dr < ANA_HEAT_ROWS && col + dc >= 0 && col + dc < ANA_HEAT_COLS) p.heat[0][row + dr][col + dc] = static_cast<uint16_t>(24 - 5 * abs(dr) - 3 * abs(dc) > 0 ? 24 - 5 * abs(dr) - 3 * abs(dc) : 0);
    }
    for (int a = 0; a < 11; ++a) for (int b = 0; b < 11; ++b) if (a != b) st.pass_matrix[a][b] = static_cast<uint16_t>((a * 5 + b * 3) % 8 + (abs(a - b) < 3 ? 2 : 0));
    static const struct { int m; uint8_t side, out; float x, y, xg; } kShot[14] = {
        { 6, 0, ANA_SHOT_MISS, 300.f, 930.f, 0.07f }, { 13, 1, ANA_SHOT_SAVE, 430.f, 130.f, 0.11f }, { 19, 0, ANA_SHOT_GOAL, 390.f, 1010.f, 0.41f }, { 24, 0, ANA_SHOT_SAVE, 470.f, 960.f, 0.16f },
        { 31, 1, ANA_SHOT_MISS, 250.f, 210.f, 0.04f }, { 38, 1, ANA_SHOT_GOAL, 360.f, 95.f, 0.33f }, { 44, 0, ANA_SHOT_MISS, 520.f, 900.f, 0.05f }, { 52, 0, ANA_SHOT_SAVE, 340.f, 985.f, 0.22f },
        { 57, 1, ANA_SHOT_SAVE, 480.f, 165.f, 0.09f }, { 61, 0, ANA_SHOT_GOAL, 410.f, 1035.f, 0.52f }, { 66, 0, ANA_SHOT_MISS, 215.f, 890.f, 0.03f }, { 70, 1, ANA_SHOT_MISS, 395.f, 240.f, 0.06f },
        { 73, 0, ANA_SHOT_SAVE, 445.f, 940.f, 0.12f }, { 77, 1, ANA_SHOT_SAVE, 330.f, 118.f, 0.24f } };
    for (const auto& k : kShot) {
        AnaShotEvent& e = st.shots[st.shot_count++];
        e = {}; e.minute = static_cast<int16_t>(k.m); e.team_side = k.side; e.outcome = k.out; e.raw_wx = k.x; e.raw_wy = k.y; e.xg = k.xg;
        st.xg_total[k.side] += k.xg;
    }
    for (int m = 0; m <= 78; ++m) { st.mom_home[m] = 2.6f + 2.4f * sinf(m * 0.21f); st.mom_away[m] = 2.3f + 2.2f * sinf(m * 0.17f + 2.f); }
    st.final_third_touches[0] = 118u; st.final_third_touches[1] = 87u;
    st.ppda_opp_passes[0] = 96u; st.ppda_def_actions[0] = 11u; st.ppda_opp_passes[1] = 121u; st.ppda_def_actions[1] = 9u;
    st.prog_passes[0] = 41u; st.prog_passes[1] = 33u;
    st.tactical.valid[0] = st.tactical.valid[1] = 1u;
    st.tactical.def_wy[0] = 300.f; st.tactical.mid_wy[0] = 480.f; st.tactical.att_wy[0] = 680.f; st.tactical.compactness_m[0] = 34.7f;
    st.tactical.def_wy[1] = 880.f; st.tactical.mid_wy[1] = 700.f; st.tactical.att_wy[1] = 540.f; st.tactical.compactness_m[1] = 31.1f;
    static const wchar_t* const kClub[10] = { L"PSV", L"Ajax", L"Utrecht", L"Feyenoord", L"AZ", L"Twente", L"Go Ahead Eagles", L"Heracles Almelo", L"Heerenveen", L"NEC" };
    st.standings.valid = 1u; st.standings.row_count = 10;
    for (int i = 0; i < 10; ++i) {
        AnaStandingsRow& r = st.standings.rows[i];
        wcscpy(r.name, kClub[i]); r.pts = static_cast<int16_t>(34 - i * 3); r.gf = static_cast<int16_t>(40 - i * 3); r.ga = static_cast<int16_t>(12 + i * 2);
        r.is_away = i == 3; r.is_home = i == 7; r.zone = i < 3 ? ANA_ZONE_TOP8 : (i < 8 ? ANA_ZONE_PLAYOFF : ANA_ZONE_RELEG);
    }
}

static void ui_shot_mock_dof() {
    auto& s = g_dof_state;
    s = {};
    snprintf(s.club_name, sizeof(s.club_name), "Heracles Almelo");
    s.club_uid = 1037; s.season_year = 2025; s.active_event_idx = -1;
    s.board_pressure = 42; s.coach_trust = 61; s.dressing_room = 70; s.board_confidence = 68; s.fan_confidence = 38;
    s.matches_played = 14; snprintf(s.form_last10, sizeof(s.form_last10), "WWDLWDWLLW"); s.form_len = 10;
    s.season_buys_gbp = 1830000; s.season_sales_gbp = 940000; s.balance_gbp = 2140000; s.rem_transfer_budget_gbp = 615000;
    s.wage_budget_gbp = 74500; s.current_wages_gbp = 78200; s.squad_count = 27; s.squad_avg_age = 24.6f;
    auto& c = s.coach;
    c.present = true; c.person_uid = 501; snprintf(c.name, sizeof(c.name), "Hendrie Krüzen-van der Meulen");
    c.preferred_formation = 18; c.dna.form_pref = 18; c.dna.form_second = 4; c.dna.form_attacking = 26; c.dna.form_defensive = 27;
    c.dna.attacking = 16; c.dna.pressing = 14; c.dna.tempo = 12; c.dna.width = 9; c.dna.squad_rotation = 7; c.dna.youngsters = 17; c.dna.discipline = 5;
    c.dna.pd_loyalty = 13; c.dna.pd_ambition = 18; c.dna.pd_temperament = 11; c.dna.training_hardness = 15; c.dna.best_training_half_stars = 7;
    s.last_digest.valid = true; s.last_digest.user_goals = 2; s.last_digest.opp_goals = 1; s.last_digest.hc_subs_made = 3;
    // Journal lines the way this and earlier versions store them; the screen shows them in plain words
    static const char* const kJ[5][3] = {
        { "match_ft_13", "Матч #13 (W 2-1)", "Замен ГТ: 3 | Проекты: 23'/7' | Щит: 0 | Совет +2 / ГТ +0" },
        { "star_sale_conflict", "Продажа лидера основы: Леандро Баккер", "Позиция не закрыта — Доверие ГТ -6 (конфликт)" },
        { "coach_big_club_poach", "Предложить улучшенный контракт и поддержку", "Тренер +10, Раздевалка +4, Зарплатный фонд -3%" },
        { "fans_protest", "Meet the supporters", "Fans +9, Board -4, Transfer Budget +5%, Player Temp -1" },
        { "match_ft_14", "Match 0-0", "Draw, substitutions: 2" } };
    s.journal_count = 5;
    for (int i = 0; i < 5; ++i) {
        snprintf(s.journal[i].event_id, sizeof(s.journal[i].event_id), "%s", kJ[i][0]);
        snprintf(s.journal[i].choice_label, sizeof(s.journal[i].choice_label), "%s", kJ[i][1]);
        snprintf(s.journal[i].outcome_line, sizeof(s.journal[i].outcome_line), "%s", kJ[i][2]);
    }
    static const char* const kN[8] = { "Emil Hansson", "Marko Vejinović", "Bryan Limbombe Ekango", "Jan Zamburek", "Sava-Arangel Čestić", "Anas Ouahim", "Mario Engels", "Jizz Hornkamp" };
    s.transfer_count = 6;
    for (int i = 0; i < 6; ++i) {
        auto& t = s.transfers[i];
        snprintf(t.player_name, sizeof(t.player_name), "%s", kN[i]);
        t.is_sale = i % 3 == 2; t.fee_gbp = 120000 + i * 265000; t.value_at_deal_gbp = 150000 + i * 210000; t.current_value_gbp = 90000 + i * 330000;
        t.minutes_played = 240 + i * 317; t.avg_rating = 6.4f + i * 0.21f; t.grade = static_cast<uint8_t>(i % 5);
    }
    s.projects[0].active = true; s.projects[0].person_uid = 900; snprintf(s.projects[0].name, 64, "%s", "Stijn Bultman"); s.projects[0].age = 19; s.projects[0].minutes_played = 612; s.projects[0].ignored_streak = 4;
    static const char* const kTag[3] = { "AM L/R", "D L/R/C", "DM" };
    s.wishlist_count = 3;
    for (int i = 0; i < 3; ++i) {
        auto& q = s.wishlist[i];
        q.active = true; q.fulfilled = i == 2; q.urgency = static_cast<uint8_t>(3 - i);
        snprintf(q.position_tag, sizeof(q.position_tag), "%s", kTag[i]);
        snprintf(q.description, sizeof(q.description), "%s", i ? "Reliable central defender" : "Quick wide forward");
        snprintf(q.description_ru, sizeof(q.description_ru), "%s", i ? "Надёжный центральный защитник" : "Быстрый крайний нападающий");
    }
    auto& r = g_dof_rt;
    r.last_toast[0] = '\0'; r.sack_confirm_until_ms = 0u;
    r.board_dossier = {}; r.board_dossier.has_chairman = true; snprintf(r.board_dossier.chairman_name, 80, "%s", "Hoshang Dadgar Bavandpour");
    r.board_dossier.business = 14; r.board_dossier.interference = 13; r.board_dossier.patience = 6; r.board_dossier.resources = 11; r.board_dossier.ambition = 15; r.board_dossier.loyalty = 12; r.board_dossier.controversy = 8;
    r.fin_summary = {}; r.fin_summary.valid_actual_cf = true; r.fin_summary.transfer_rev_pct = 65; r.fin_summary.wage_to_turnover_pct = 71.f;
    r.u23_cand_count = 6;
    for (int i = 0; i < 6; ++i) { r.u23_cands[i].person_uid = 900 + i; snprintf(r.u23_cands[i].name, 64, "%s", i ? kN[(i + 2) % 8] : "Stijn Bultman"); r.u23_cands[i].age = static_cast<uint8_t>(18 + i % 5); r.u23_cands[i].value_gbp = 60000 + i * 90000; }
    static const char* const kPos[6] = { "GK", "D", "DM", "M", "AM", "ST" };
    r.bosman_count = 8;
    for (int i = 0; i < 8; ++i) {
        auto& b = r.bosman[i];
        b = {};
        b.person_uid = 700 + i; snprintf(b.name, 64, "%s", kN[7 - i]); b.age = static_cast<uint8_t>(21 + i); snprintf(b.pos_tag, 16, "%s", kPos[i % 6]);
        b.weekly_wage_gbp = 1800 + i * 2350; b.days_left = static_cast<int16_t>(171 - i * 16); b.matches_wishlist = i == 1; b.pos_tier = static_cast<uint8_t>(i % 4);
        Dof2ScoutHiddenRaw h{}; h.injury_proneness_20 = i % 3 == 0 ? 18 : 6; h.important_matches_20 = i % 2 ? 17 : 8; h.consistency_20 = 10; h.dirtiness_20 = 6;
        b.scout_fog = dof2_evaluate_scout_fog_tags_pure(h, 16, 16, 700 + i);
    }
    r.loan_count = 3;
    for (int i = 0; i < 3; ++i) {
        auto& l = r.loans[i];
        l = {}; l.person_uid = 800 + i; snprintf(l.name, 64, "%s", kN[i + 3]); snprintf(l.loan_club, 64, "%s", i ? "FC Emmen" : "Helmond Sport"); l.apps = 9 - i * 3; l.minutes = 700 - i * 280; l.avg_rating = 6.9f; l.goals = i; l.assists = 2; l.low_minutes_alert = i == 2;
    }
    g_dof_hof = {}; g_dof_hof.seasons_completed = 2; g_dof_hof.total_net_profit_gbp = -430000; g_dof_hof.s_grade_signings = 3; g_dof_hof.decisions_logged = 11;
    auto& ev = g_dof_evdb.events[0];
    ev = {};
    snprintf(ev.title, sizeof(ev.title), "A big club wants your captain"); snprintf(ev.title_ru, sizeof(ev.title_ru), "Большой клуб хочет купить вашего капитана");
    snprintf(ev.body, sizeof(ev.body), "The offer is well above the player's value, but the head coach has asked you to keep him at least until the summer.");
    snprintf(ev.text_ru, sizeof(ev.text_ru), "Предложение заметно выше стоимости игрока, но главный тренер просит сохранить его хотя бы до лета.");
    ev.option_count = 3;
    static const char* const kO[3][4] = { { "Accept the offer", "The board is happy, the coach is not.", "Принять предложение", "Совет доволен, тренер нет." }, { "Ask for more money", "The talks may break down.", "Попросить больше денег", "Переговоры могут сорваться." }, { "Refuse", "The coach thanks you.", "Отказать", "Тренер благодарен." } };
    for (int i = 0; i < 3; ++i) { auto& o = ev.options[i]; snprintf(o.label, sizeof(o.label), "%s", kO[i][0]); snprintf(o.summary, sizeof(o.summary), "%s", kO[i][1]); snprintf(o.label_ru, sizeof(o.label_ru), "%s", kO[i][2]); snprintf(o.outcome_ru, sizeof(o.outcome_ru), "%s", kO[i][3]); }
    g_dof_evdb.count = 1;
}

static void ui_shot_mock_owner() {
    g_o2 = {};
    o2_init_default_state_for_club_pure(g_o2.state, 1037, "Heracles Almelo", 12400000LL, false);
    auto& s = g_o2.state;
    s.lbo_debt_gbp = 1850000; s.lbo_missed_quarters = 1; s.ffp_penalty_risk = 24; s.annual_injected_gbp = 300000;
    static const char* const kClub[6] = { "Borussia Mönchengladbach", "FC Volendam", "Racing Club de Strasbourg", "Wycombe Wanderers", "Ferencvárosi TC", "SK Sturm Graz" };
    s.feeder_count = 1; s.feeders[0] = { true, 2001, {}, 3100, 85000, 0, 2025 }; snprintf(s.feeders[0].partner_name, 64, "Almere City FC");
    for (int i = 0; i < 5; ++i) o2_record_deal_pure(s, 3000 + i, kClub[i], static_cast<uint8_t>(1 + i % 4), static_cast<uint8_t>(i == 1 ? 51 : 100), 2300000 + i * 4100000LL, (i % 2 ? -1 : 1) * 730000LL * i, static_cast<int16_t>(2021 + i));
    auto& k = g_o2.cockpit;
    k.valid = k.finance_valid = true; k.club_uid = 1037; snprintf(k.club_name, sizeof(k.club_name), "Heracles Almelo");
    k.club_rep = 5400; k.stadium_cap = 12080; k.squad_value_gbp = 9300000; k.balance_gbp = -1330000; k.rem_tb_gbp = 615000; k.rev_pct = 65; k.wage_budget_gbp = 74500; k.cur_wages_gbp = 78200;
    for (int p = 0; p < 4; ++p) {
        auto& q = k.periods[p];
        for (int i = 0; i < 11; ++i) { q.inc[i] = (i % 4 == 3) ? 0 : (34000 + i * 71300) * (p < 2 ? 1 : 9); q.total_inc += q.inc[i]; }
        for (int i = 0; i < 12; ++i) { q.exp[i] = (i % 5 == 2) ? 0 : (41000 + i * 66100) * (p < 2 ? 1 : 10); q.total_exp += q.exp[i]; }
        q.net = q.total_inc - q.total_exp;
    }
    k.club_loan = { true, 3200000, 100, 2009, 1 };
    k.sponsor_count = 5;
    for (int i = 0; i < 5; ++i) { k.sponsors[i] = { i, 260000 + i * 90000, static_cast<uint16_t>(i < 3 ? 180 : 0), static_cast<uint16_t>(2026 + i), static_cast<uint8_t>(i < 3 ? 0 : 1) }; k.total_sponsor_annual_gbp += k.sponsors[i].annual_amt_gbp; }
    k.club_valuation_gbp = 12400000; k.campus_opex_monthly_gbp = 18200; k.forecast_12m_balance_gbp = -2210000; k.wage_to_turnover_pct = 71.f; k.ffp_risk_level = 1; k.board_conf_100 = 70; k.fan_conf_100 = 38;
    k.cur_year = 2025; k.cur_month = 9; k.cur_day = 14;
    g_o2.pnl_period = 2;
    g_o2.feeder_cand_count = 6; g_o2.market_count = 6;
    for (int i = 0; i < 6; ++i) {
        auto& f = g_o2.feeder_cands[i]; f.club_uid = 2100 + i; snprintf(f.club_name, 64, "%s", kClub[5 - i]); f.club_rep = static_cast<int16_t>(1800 + i * 510); f.annual_fee_gbp = 45000 + i * 15000; f.already_partner = i == 2;
        auto& m = g_o2.market[i]; m.club_uid = 2200 + i; snprintf(m.club_name, 64, "%s", kClub[i]); m.club_rep = static_cast<int16_t>(2400 + i * 1310); m.balance_gbp = i % 2 ? -5390000 : 2310000 + i * 100000; m.stadium_cap = 4200 + i * 9700; m.valuation_gbp = 2700000LL + i * 13900000LL; m.tier = 2;
    }
}

static void ui_shot_mock_campus(int capacity) {
    g_c2 = {};
    auto& s = g_c2.snap;
    s.valid = s.is_player_club = s.has_stadium = s.finance_valid = true;
    s.club_uid = 1037; snprintf(s.club_name, sizeof(s.club_name), "Heracles Almelo"); snprintf(s.stadium_name, sizeof(s.stadium_name), "Erve Asito");
    s.year_founded = 1903; s.pro_status = 1; s.club_rep = 5400; s.capacity = s.seating = capacity; s.seating -= capacity / 9; s.expansion_cap = capacity + capacity / 2; s.att_avg = capacity * 9 / 10;
    s.pitch_len = 105; s.pitch_wid = 68; s.pitch_cond = 84; s.stadium_cond = 71; s.has_roof = capacity > 40000; s.has_heating = true;
    s.training_lv = capacity > 40000 ? 19 : 11; s.youth_lv = capacity > 40000 ? 17 : 9; s.has_academy = capacity > 40000; s.medical_lv = capacity > 40000 ? 5 : 2; s.scouting_lv = capacity > 40000 ? 5 : 3;
    s.coach_count = 7; s.team_count = 3; s.physio_count = 4; s.scout_count = 5; s.coach_limit_bonus = 2; s.physio_limit_bonus = 1; s.scout_limit_bonus = 2; s.jade_relief_pct = 8; s.avg_squad_cond_pct = 91.f;
    s.balance_gbp = 5140000; s.board_conf_100 = 70; s.chair_resources = 12; s.chair_patience = 11; s.chair_business = 13; s.cur_abs_day = 2025 * 365 + 258; s.cur_year = 2025; s.cur_month = 9; s.cur_day = 15;
    s.club_primary_rgb = capacity > 40000 ? 0xA3202Eu : 0x1E1E22u; s.club_secondary_rgb = 0xFFFFFFu; s.monthly_opex_gbp = 18200;
    s.active_build_count = 1;
    auto& b = s.builds[0];
    b.active = true; b.zone_id = C2Z_TRAINING; b.project_type = C2P_UPGRADE_TRAINING; b.target_level = 12; b.start_abs_day = s.cur_abs_day - 63; b.end_abs_day = s.cur_abs_day + 87;
    campus2_fill_build_labels_pure(b);
    if (capacity != 12080) {                                   // a second site: a narrow lot, or the stadium itself
        s.active_build_count = 2;
        auto& d = s.builds[1];
        d = b; d.end_abs_day = s.cur_abs_day + 20;
        d.zone_id = capacity > 40000 ? C2Z_STADIUM : C2Z_MEDICAL;
        d.project_type = capacity > 40000 ? C2P_EXPAND_STANDS : C2P_UPGRADE_MEDICAL;
        campus2_fill_build_labels_pure(d);
    }
}

static void ui_shot_mock_others() {
    g_m2 = {};
    auto& c = g_m2.ctx;
    c.valid = c.finance_valid = true; c.club_uid = 1037; snprintf(c.club_name, 64, "Heracles Almelo"); c.club_rep = 5400; c.att_avg = 11200; c.balance_gbp = 2140000; c.native_merch_yr_gbp = 420000; c.top_star_ca = 128;
    c.top_star_uid = 600; snprintf(c.top_star_name, sizeof(c.top_star_name), "Emil Hansson");
    c.has_rival = true; c.rival_club_uid = 1018; c.rival_rating = 95u; snprintf(c.rival_name, sizeof(c.rival_name), "FC Twente");
    c.has_nickname = true; snprintf(c.club_nickname, sizeof(c.club_nickname), "Heraclieden");
    c.stadium_owned = false; snprintf(c.stadium_name, 64, "Erve Asito"); c.cur_year = 2025; c.fan_conf_100 = 60; c.prim_rgb = 0x1E1E22u; c.sec_rgb = 0xF4F6F8u; c.acc_rgb = 0xD9B352u;
    Merch2ClubRecord* r = m2_find_or_create_club_pure(g_m2.store, 1037, true);
    static const char* const kT[3] = { "Домашняя футболка", "Club Backpack", "Серия к дерби с «FC Twente»" };
    r->line_count = 3;
    for (int i = 0; i < 3; ++i) r->lines[i] = { true, static_cast<uint8_t>(i * 2), 1, 1, {}, 4000, 3600 - i * 900, 90 - i * 22, 42000, 31000 - i * 26000, 5.2f - i, 2025, 10, 22, 73000 - i * 26000, 738900, 739050, 738990, 5.2f - i, true, false };
    for (int i = 0; i < 3; ++i) snprintf(r->lines[i].title, 64, "%s", kT[i]);
    r->deals[0] = { true, 0, 0, "Nordic Energy Group", 480000, 0, 2024, 2027, 2025, false };
    m2_record_ledger_pure(*r, 738960, -42000, 0u, "Home Shirt");
    m2_record_ledger_pure(*r, 738974,  28500, 1u, "Home Shirt");
    m2_record_ledger_pure(*r, 738980, 145000, 3u, "Nordic Energy Group");
    c.native_sponsor_mask = static_cast<uint8_t>(1u << SP2_SLOT_MAIN_KIT);
    g_m2.sel_run = 1; g_m2.sel_price = 1;

    g_pl2 = {};
    pl2_init_default_state_pure(g_pl2.state, 2025, 784);
    snprintf(g_pl2.manager_name, sizeof(g_pl2.manager_name), "Alexander Winterbottom"); snprintf(g_pl2.club_name, sizeof(g_pl2.club_name), "Heracles Almelo");
    g_pl2.cur_year = 2025; g_pl2.cur_doy = 258; g_pl2.manager_weekly_wage_gbp = 2600; g_pl2.owner_personal_cash_gbp = 2730000; g_pl2.state.stress_100 = 47;

    g_tm2 = {};
    g_tm2.manual_zone_filter = -1;
    auto& s = g_tm2.snap;
    s.valid = true; s.club_uid = 1037; s.training_lv = 11; s.medical_lv = 2; s.jade_relief_pct = 8; s.physio_count = 4; s.best_physio_skill = 13; s.avg_cond_pct = 91.f; s.avg_fit_pct = 78.f; s.squad_count = 27; s.squad_fatigue_band = 1; s.high_risk_count = 3; s.club_primary_rgb = 0x1E1E22u;
    snprintf(s.club_name, sizeof(s.club_name), "Heracles Almelo");
    s.has_live_schedules = true; s.schedule_count = 8;
    static const uint8_t kS[TM2_CAT_COUNT] = { 14, 13, 3, 16, 12, 11, 17, 21, 7 };
    for (int i = 0; i < 6; ++i) { s.schedules[i].type = static_cast<uint8_t>(i); s.schedules[i].schedule_id = static_cast<uint16_t>(10 + i); tm2_builtin_sched_name(static_cast<uint8_t>(i), s.schedules[i].name_ru, 48, s.schedules[i].name_en, 48); memcpy(s.schedules[i].sliders, kS, TM2_CAT_COUNT); }
    s.schedules[6].type = 6u; s.schedules[6].schedule_id = 101u; s.schedules[6].is_custom = true; s.schedules[6].assigned_players = 20;
    snprintf(s.schedules[6].name_ru, 48, "All PT"); snprintf(s.schedules[6].name_en, 48, "All PT"); memcpy(s.schedules[6].sliders, kS, TM2_CAT_COUNT);
    s.schedules[7].type = 6u; s.schedules[7].schedule_id = 102u; s.schedules[7].is_custom = true; s.schedules[7].assigned_players = 3;
    snprintf(s.schedules[7].name_ru, 48, "GK Custom"); snprintf(s.schedules[7].name_en, 48, "GK Custom"); memcpy(s.schedules[7].sliders, kS, TM2_CAT_COUNT);
    for (int k = 0; k < TM2_CAT_COUNT; ++k) s.cats[k] = { static_cast<uint8_t>(4 + k % 6), static_cast<uint8_t>(k == 2 ? 0 : 2), static_cast<uint8_t>(k % 3) };
    static const char* const kC[5] = { "René Kolmschot", "Emiel ten Donkelaar", "Paul Bosvelt", "Harry Decheiver", "Marcel van der Westen" };
    s.coach_count = 5;
    for (int i = 0; i < 5; ++i) { snprintf(s.coaches[i].name, 64, "%s", kC[i]); s.coaches[i].best_half_stars = static_cast<uint8_t>(9 - i); s.coaches[i].best_cat = static_cast<uint8_t>((i * 4) % 9); s.coaches[i].assigned_count = 3; }
    static const char* const kP[8] = { "Emil Hansson", "Marko Vejinović", "Bryan Limbombe Ekango", "Jan Zamburek", "Sava-Arangel Čestić", "Anas Ouahim", "Mario Engels", "Jizz Hornkamp" };
    static const char* const kI[4] = { "Torn hamstring", "Damaged cruciate ligaments", "Twisted ankle", "Virus" };
    static const Tm2BodyZone kZ[4] = { TM2_Z_THIGH, TM2_Z_KNEE, TM2_Z_ANKLE, TM2_Z_TORSO };
    static const char* const kPos[6] = { "GK", "DEF", "DM", "MID", "AM", "ST" };
    s.club_inj_count = 4; s.world_inj_count = 6; s.risk_count = 8;
    for (int i = 0; i < 6; ++i) {
        Tm2InjuredPlayer q{};
        q.person_uid = 600 + i; snprintf(q.player_name, 64, "%s", kP[i]); snprintf(q.pos_tag, 12, "%s", kPos[i]); snprintf(q.diagnosis, 80, "%s", kI[i % 4]); q.body_zone = kZ[i % 4]; q.is_systemic = i % 4 == 3;
        q.severity = (i % 4 == 1) ? TM2_SEV_SEVERE : (i % 4 == 0 ? TM2_SEV_MEDIUM : TM2_SEV_MINOR); q.days_left_min = static_cast<int16_t>(4 + i * 9); q.days_left_max = static_cast<int16_t>(9 + i * 13); q.ret_year = 2025; q.ret_month = 10; q.ret_day = static_cast<uint8_t>(4 + i * 3); q.cond_pct = 71.f - i; q.fit_pct = 58.f;
        snprintf(q.club_name, 56, "%s", "Heracles Almelo");
        if (i < 4) s.club_inj[i] = q;
        snprintf(q.club_name, 56, "%s", i % 2 ? "Borussia Mönchengladbach" : "FC Volendam");
        s.world_inj[i] = q;
    }
    for (int i = 0; i < 8; ++i) {
        Tm2RiskInput in{}; in.cond_10k = static_cast<int16_t>(7200 + i * 330); in.fit_10k = static_cast<int16_t>(6100 + i * 420); in.jadedness = static_cast<int16_t>(420 - i * 70); in.inj_prone_raw = static_cast<uint8_t>(90 - i * 9); in.best_physio_skill = 16; in.workload_pct = 70; in.person_uid = 610 + i;
        Tm2RiskOutput o = tm2_evaluate_player_injury_risk_pure(in);
        auto& q = s.risk_list[i];
        q.person_uid = 610 + i; snprintf(q.player_name, 64, "%s", kP[7 - i]); snprintf(q.pos_tag, 12, "%s", kPos[i % 6]); q.cond_pct = in.cond_10k * 0.01f; q.fit_pct = in.fit_10k * 0.01f; q.fatigue_band = o.fatigue_band; q.risk_level = o.level; q.likely_zone = o.likely_zone;
        snprintf(q.reason_ru, 88, "%s", o.reason_ru); snprintf(q.reason_en, 88, "%s", o.reason_en);
    }

    static Sc2IndexRow rows[40];
    memset(rows, 0, sizeof(rows));
    g_sc2 = {};
    g_sc2.query.region_filter = -1;
    for (int i = 0; i < 40; ++i) {
        auto& q = rows[i];
        q.person_uid = 100 + i * 7; q.age = static_cast<uint8_t>(17 + i % 15); q.primary_pos = static_cast<uint8_t>(1 + i % 8); q.pos_mask = static_cast<uint16_t>((1u << q.primary_pos) | (1u << (1 + (i + 3) % 8)));
        q.ca = static_cast<int16_t>(92 + (i * 13) % 55); q.pa = static_cast<int16_t>(q.ca + 20); q.value_gbp = 45000 + (i * 733333) % 8000000; q.asking_gbp = q.value_gbp * (i % 3 ? 5 : 3) / 4; q.wage_gbp = 900 + i * 410; q.ct_exp_year = static_cast<int16_t>(2026 + i % 4); q.ct_months_left = static_cast<int16_t>(4 + i % 30);
        q.role_tier = static_cast<uint8_t>(i % 4); q.region_id = static_cast<uint8_t>(i % 9); q.is_free_agent = i % 11 == 5; q.is_loaned = i % 13 == 4; q.h_ip = static_cast<uint8_t>(i % 21); q.h_imp = static_cast<uint8_t>((i * 5) % 21); q.h_cons = static_cast<uint8_t>((i * 3) % 21); q.h_vers = static_cast<uint8_t>((i * 7) % 21);
        snprintf(q.name, 42, "%s", kP[i % 8]); snprintf(q.club_name, 34, "%s", q.is_free_agent ? "-" : (i % 2 ? "Borussia Mönchengladbach" : "Real Sociedad"));
        g_sc2.filtered_indices[i] = i;
    }
    g_sc2.rows = rows; g_sc2.index_valid = true; g_sc2.index_count = 40; g_sc2.filtered_count = 40;
    g_sc2.finance_valid = true; g_sc2.rem_transfer_budget_gbp = 615000; g_sc2.best_juda = 15; g_sc2.best_judp = 15; g_sc2.squad_avg_ca = 104; g_sc2.native_scout_count = 5; g_sc2.campus_scout_lv = 3;
    g_sc2.nation_count = 3;
    g_sc2.nations[0] = { 776, SC2_REG_SEUR, 400, "Italy" };
    g_sc2.nations[1] = { 784, SC2_REG_WEUR, 320, "Holland" };
    g_sc2.nations[2] = { 796, SC2_REG_SEUR, 380, "Spain" };
    g_sc2.query.realistic_only = true;
    snprintf(g_sc2.club_name, sizeof(g_sc2.club_name), "Heracles Almelo");
    for (int i = 0; i < 9; ++i) g_sc2.region_totals[i] = 900 + i * 1370;
    sc2_compute_region_access_pure(SC2_REG_WEUR, 3u, nullptr, 0, g_sc2.region_access);
}

// out_m: 0 = pictures, 1 = clipped, 2 = overlapping, 3 = outside, 4 = overlapping hit areas, 5 = files written
extern "C" __declspec(dllexport) int __cdecl fm2006_test_v055_native_ui_layout_audit(const wchar_t* out_dir, double* out_m) {
    static const int kSize[4][2] = { { 1920, 1080 }, { 1600, 900 }, { 1366, 768 }, { 1280, 720 } };
    const DofConfig sv_cfg = g_dof_cfg; const EcoConfig sv_eco = g_eco_cfg;
    static DofSaveState sv_state; sv_state = g_dof_state;
    const DofCareerHallOfFame sv_hof = g_dof_hof; const DofEventDef sv_ev = g_dof_evdb.events[0]; const int sv_evn = g_dof_evdb.count;
    static Owner2Runtime sv_o2; sv_o2 = g_o2; static Campus2Runtime sv_c2; sv_c2 = g_c2; static Merch2Runtime sv_m2; sv_m2 = g_m2; static Pl2Runtime sv_pl; sv_pl = g_pl2; static Tm2Runtime sv_tm; sv_tm = g_tm2; static Sc2Runtime sv_sc; sv_sc = g_sc2;

    UiShotTarget t{};
    auto* audit = static_cast<FmUiAudit*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(FmUiAudit)));
    if (!audit || !t.open()) return 1;
    if (out_dir && out_dir[0]) CreateDirectoryW(out_dir, nullptr);
    char only[32] = {};                                          // "1280x720" limits a run to one size
    GetEnvironmentVariableA("FM2006_UI_AUDIT_SIZE", only, sizeof(only));
    g_fmui_audit = audit; audit->on = true;
    g_dof_cfg.career_mode = DOF_CAREER_DOF; g_dof_cfg.active = true; g_dof_cfg.club_profile = DOF_PROFILE_YOUTH_PROJECT;

    int shots = 0, files = 0;
    char report[4096] = {};
    const DofThemePalette pal = dof_palette_for_skin_theme(SKIN_THEME_MIDNIGHT);
    for (int si = 0; si < 4; ++si) {
        const int lw = kSize[si][0], lh = kSize[si][1];
        char tag[32]; snprintf(tag, sizeof(tag), "%dx%d", lw, lh);
        if (only[0] && strcmp(only, tag) != 0) continue;
        const DofDockedLayout L = dof_compute_docked_layout_pure(lw, lh, false);
        const float fw = static_cast<float>(L.hub_w), fh = static_cast<float>(L.hub_h);
        for (int lang = 0; lang < 2; ++lang) {
            const bool ru = lang == 0;
            auto shot = [&](const char* name, UINT w, UINT h, auto&& draw) {
                if (!t.size(w, h)) return;
                const int o0 = audit->overflow, v0 = audit->overlap, x0 = audit->outside, h0 = audit->hit_overlap, w0 = audit->wording;
                audit->detail[0] = '\0';
                t.rt->BeginDraw();
                t.rt->Clear(D2D1::ColorF(0.09f, 0.13f, 0.18f, 1.f));
                draw();
                if (FAILED(t.rt->EndDraw())) { audit->outside++; return; }
                ++shots;
                if (audit->overflow != o0 || audit->overlap != v0 || audit->outside != x0 || audit->hit_overlap != h0 || audit->wording != w0) {
                    size_t n = strlen(report);
                    snprintf(report + n, sizeof(report) - n, "[%s %s %s]\n%.900s", name, ru ? "RU" : "EN", tag, audit->detail);
                }
                if (out_dir && out_dir[0]) {
                    wchar_t p[MAX_PATH];
                    _snwprintf(p, MAX_PATH - 1, L"%ls\\%hs_%ls_%hs.png", out_dir, name, ru ? L"ru" : L"en", tag); p[MAX_PATH - 1] = L'\0';
                    if (ecogfx_save_wic_bitmap_png(t.wic, t.bmp, p)) ++files;
                }
            };
            const UINT W = static_cast<UINT>(L.hub_w), H = static_cast<UINT>(L.hub_h);
            const char* sym = "€";

            ui_shot_mock_dof(); ui_shot_mock_owner();
            g_dof_cfg.career_mode = DOF_CAREER_DOF;
            static const char* const kD[4] = { "dof_overview", "dof_finances", "dof_projects", "dof_recruitment" };
            for (int p = 0; p < 5; ++p) {
                g_dof_state.active_event_idx = p == 4 ? 0 : -1;
                g_dof_rt.active_tab.store(static_cast<uint8_t>(p & 3), std::memory_order_release);
                snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast), "%s", ru ? "Совет директоров выделил дополнительные деньги на трансферы." : "The board has made more money available for transfers.");
                shot(p == 4 ? "dof_news" : kD[p], W, H, [&] { FmUi u = fmui_begin_docked(t.rt, t.br, t.tx, fw, fh, ru); dof_paint_hub(u); fmui_end(u); });
            }
            g_dof_state.active_event_idx = -1; g_dof_state.coach.present = false; g_dof_state.sacking_penalty_matches = 4; g_dof_state.board_shield_matches = 6;
            g_dof_rt.active_tab.store(0u, std::memory_order_release);
            shot("dof_vacant", W, H, [&] { FmUi u = fmui_begin_docked(t.rt, t.br, t.tx, fw, fh, ru); dof_paint_hub(u); fmui_end(u); });

            static const char* const kO[4] = { "owner_overview", "owner_finances", "owner_budgets", "owner_market" };
            for (int p = 0; p < 5; ++p) {
                g_o2.active_tab = static_cast<uint8_t>(p == 4 ? 0 : p);
                if (p == 4) { g_o2.state.owns_club = false; g_o2.state.egm_ousted = true; }
                snprintf(g_o2.last_msg_ru, sizeof(g_o2.last_msg_ru), "Деньги переведены на счёт клуба."); snprintf(g_o2.last_msg_en, sizeof(g_o2.last_msg_en), "The money has been paid into the club's account.");
                shot(p == 4 ? "owner_no_club" : kO[p], W, H, [&] { o2_paint_docked_owner_hub(t.rt, t.br, t.tx, pal, fw, fh, ru, 4.06, sym, "Hendrie Krüzen", p != 4, 3.5f); });
            }

            static const int kCap[3] = { 3400, 12080, 74000 };
            for (int p = 0; p < CAMPUS2_ZONE_COUNT + 3; ++p) {
                ui_shot_mock_campus(p < 7 ? 12080 : kCap[p - 7]);
                g_c2.selected_zone = static_cast<uint8_t>(p < 7 ? p : 0);
                if (p == 8) { g_c2.snap.is_readonly_foreign = true; g_c2.snap.is_player_club = false; }
                char n[32]; if (p < 7) snprintf(n, sizeof(n), "campus_zone%d", p); else snprintf(n, sizeof(n), "campus_cap%d%s", kCap[p - 7], p == 8 ? "_foreign" : "");
                shot(n, W, H, [&] { campus2_paint_docked_screen(t.rt, t.d2d, t.br, t.tx, pal, fw, fh, ru, 4.06, sym, static_cast<uint8_t>(p % 2)); });
            }

            ui_shot_mock_others();
            for (int k = 0; k < MERCH2_CAT_COUNT; ++k) {
                g_m2.sel_cat = static_cast<uint8_t>(k); g_m2.sel_run = static_cast<uint8_t>(k % 3); g_m2.sel_price = static_cast<uint8_t>((k + 1) % 3);
                char n[32]; snprintf(n, sizeof(n), "merch_cat%d", k);
                shot(n, W, H, [&] { m2_paint_docked_screen(t.rt, t.br, t.tx, pal, fw, fh, ru, 4.06, sym, L"", 1u); });
            }
            g_m2.sub_tab = 1u;
            for (int k = 0; k < SPON2_SLOT_COUNT; ++k) {
                g_m2.sel_spon_slot = static_cast<uint8_t>(k);
                char n[32]; snprintf(n, sizeof(n), "sponsors_slot%d", k);
                shot(n, W, H, [&] { m2_paint_docked_screen(t.rt, t.br, t.tx, pal, fw, fh, ru, 4.06, sym, L"", static_cast<uint8_t>(k % 2)); });
            }

            for (int p = 0; p < 4; ++p) {
                g_pl2.edit_field = p == 1 ? 1u : 0u; snprintf(g_pl2.edit_buf, sizeof(g_pl2.edit_buf), "Claire");
                g_pl2.state.family_status = p == 3 ? 0u : 2u;
                if (p == 2) {
                    g_pl2.state.son_graduated = true; g_pl2.state.son_person_uid = 8800; g_pl2.state.son_pa_tier = 2; g_pl2.state.son_career_phase = 1;
                    g_pl2.son_live = {}; g_pl2.son_live.bound = true; g_pl2.son_live.career_phase = 1; g_pl2.son_live.age = 17; snprintf(g_pl2.son_live.display_name, 72, "Lucas Winterbottom"); snprintf(g_pl2.son_live.club_name, 64, "Heracles Almelo"); snprintf(g_pl2.son_live.pos_tag, 16, "MID");
                }
                static const char* const kN[4] = { "personal", "personal_edit", "personal_son", "personal_single" };
                shot(kN[p], W, H, [&] { pl2_paint_docked_screen(t.rt, t.br, t.tx, pal, fw, fh, ru, 4.06, sym, L"", static_cast<uint8_t>(p == 2 ? 2 : 1)); });
            }

            for (int p = 0; p < 6; ++p) {
                g_tm2.sub_tab = p < 2 ? 0u : 1u; g_tm2.whatif_active = p == 1; memcpy(g_tm2.whatif_sliders, g_tm2.snap.schedules[0].sliders, TM2_CAT_COUNT); g_tm2.whatif_sliders[1] = 24;
                g_tm2.med_list_mode = p == 3 ? 1u : 0u; g_tm2.sel_inj_idx = p == 2 ? 1 : 0; g_tm2.manual_zone_filter = p == 4 ? TM2_Z_ARM : -1;
                if (p == 5) g_tm2.snap.club_inj_count = 0;
                static const char* const kN[6] = { "training", "training_preview", "medical", "medical_risk", "medical_area", "medical_none" };
                shot(kN[p], W, H, [&] { tm2_paint_docked_screen(t.rt, t.d2d, t.br, t.tx, pal, fw, fh, ru); });
            }

            for (int p = 0; p < 4; ++p) {
                g_sc2.query.region_filter = static_cast<int8_t>(p == 1 ? SC2_REG_SAM : (p == 2 ? SC2_REG_UKIR : -1)); g_sc2.selected_hit_idx = p * 2 + 1; g_sc2.filtered_count = p == 3 ? 0 : 40;
                g_sc2.sort_col = static_cast<uint8_t>(p == 0 ? SC2_SORT_AGE : (p == 1 ? SC2_SORT_VALUE : (p == 2 ? SC2_SORT_ABILITY : SC2_SORT_CONTRACT)));
                g_sc2.sort_asc = (p == 0 || p == 3);
                sc2_compute_region_access_pure(SC2_REG_WEUR, static_cast<uint8_t>(p == 1 ? 5 : 3), nullptr, 0, g_sc2.region_access);
                static const char* const kN[4] = { "scouting", "scouting_region", "scouting_europe", "scouting_empty" };
                shot(kN[p], W, H, [&] { sc2_paint_docked_screen(t.rt, t.d2d, t.br, t.tx, pal, fw, fh, ru, 4.06, sym, static_cast<uint8_t>(p == 1 ? 1 : 0)); });
            }
            g_sc2.rows = nullptr;

            // Main menu card for the three roles, sidebar section with everything on
            for (int m = 0; m < 3; ++m) {
                g_dof_cfg.career_mode = static_cast<uint8_t>(m);
                g_eco_cfg.campus_enabled = m == 1; g_eco_cfg.scouting_enabled = m == 1; g_eco_cfg.merch_enabled = g_eco_cfg.personal_life_enabled = g_eco_cfg.train_med_enabled = false;
                const MainMenuStackLayout q = menu_ui_compute_layout_pure(lw, lh);
                static const char* const kN[3] = { "menu_manager", "menu_dof", "menu_owner" };
                shot(kN[m], static_cast<UINT>(q.mode_w), static_cast<UINT>(q.mode_h), [&] {
                    FmUi u = fmui_begin(t.rt, t.br, t.tx.ui, static_cast<float>(q.mode_w), static_cast<float>(q.mode_h), ru, static_cast<float>(q.mode_x), static_cast<float>(q.mode_y), static_cast<float>(lw), static_cast<float>(lh));
                    dof_paint_menu_card(u); fmui_end(u);
                });
            }
            // Match analytics over a match picture of the usual size, and the picture saved after the match
            {
                static MenuStadium ms; ms = {};
                static MatchAnalyticsRenderer ren; ren = {};
                static MatchAnalyticsState st;
                const auto lang0 = g_dof_cfg.lang_mode;
                g_dof_cfg.lang_mode = ru ? DOF_LANG_RU : DOF_LANG_EN;
                const bool on0 = g_ana_cfg.enabled; g_ana_cfg.enabled = true;
                const UINT mw = static_cast<UINT>(lw * 72 / 100), mh = static_cast<UINT>(lh - 262);
                static const char* const kN[4] = { "analytics", "analytics_shots", "analytics_heat", "analytics_passes" };
                ID2D1RenderTarget* rt = nullptr;
                D2D1_RENDER_TARGET_PROPERTIES p = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96.f, 96.f);
                bool ok = t.size(mw, mh) && ms.r.init_factories() && SUCCEEDED(ms.r.d2d_factory->CreateWicBitmapRenderTarget(t.bmp, &p, &rt)) && rt;
                if (ok) { ms.r.rt = reinterpret_cast<ID2D1HwndRenderTarget*>(rt); ms.r.rt_w = mw; ms.r.rt_h = mh; ok = menu_stadium_make_brushes(ms.r); }
                for (int v = 0; ok && v < 4; ++v) {
                    HD2DRenderer& r = ms.r;
                    menu_stadium_ground(ms.s, mw, mh); menu_stadium_play(ms, 3.1, 0.016f);
                    ui_shot_mock_match(st, ms.s);
                    st.user_team_valid = 1u;
                    st.active_view = static_cast<uint8_t>(v); st.show_live_table = (v == 0 || v == 2) ? 1u : 0u; st.show_tactical = v == 0 ? 1u : 0u;
                    st.heat_version = 1u;
                    if (v == 0) st.var_offside = { 1u, 1u, 0u, 1u, 880.f, 891.f, 420.f, 380.f, 101, 1u };
                    float pl, pt, pr, pb;
                    hd2d_world_to_local(0.0, 0.0, ms.s.geom, &pl, &pt); hd2d_world_to_local(MENU_PITCH_WID, MENU_PITCH_LEN, ms.s.geom, &pr, &pb);
                    r.ensure_static_bg_bitmap(ms.s, pl, pt, pr, pb);
                    const int o0 = audit->overflow, v0 = audit->overlap, x0 = audit->outside, w0 = audit->wording;
                    audit->detail[0] = '\0';
                    r.rt->BeginDraw();
                    const D2D1_RECT_F full = d2d_rc(0.f, 0.f, static_cast<float>(mw), static_cast<float>(mh));
                    if (r.static_bg_bmp) r.rt->DrawBitmap(r.static_bg_bmp, &full, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR, nullptr);
                    ren.draw_pitch_under_layer(r.d2d_factory, r.dw_factory, r.rt, r.brush_solid, st, ms.s.geom, pl, pt, pr, pb, 10.0);
                    if (v != 3) menu_stadium_draw(ms, 0.016f);
                    ren.draw_hud_and_overlays(r.d2d_factory, r.dw_factory, r.rt, r.brush_solid, st, ms.s.geom, mw, mh, 0, 1.0);
                    ok = SUCCEEDED(r.rt->EndDraw(nullptr, nullptr)) && st.btn_save_valid != 0u;
                    ++shots;
                    if (audit->overflow != o0 || audit->overlap != v0 || audit->outside != x0 || audit->wording != w0) {
                        size_t n = strlen(report);
                        snprintf(report + n, sizeof(report) - n, "[%s %s %s]\n%.900s", kN[v], ru ? "RU" : "EN", tag, audit->detail);
                    }
                    if (out_dir && out_dir[0]) {
                        wchar_t f[MAX_PATH]; _snwprintf(f, MAX_PATH - 1, L"%ls\\%hs_%ls_%hs.png", out_dir, kN[v], ru ? L"ru" : L"en", tag); f[MAX_PATH - 1] = L'\0';
                        if (ecogfx_save_wic_bitmap_png(t.wic, t.bmp, f)) ++files;
                    }
                }
                if (ok && out_dir && out_dir[0] && lh == 1080) {
                    wchar_t f[MAX_PATH], j[MAX_PATH];
                    _snwprintf(f, MAX_PATH - 1, L"%ls\\analytics_report_%ls.png", out_dir, ru ? L"ru" : L"en"); f[MAX_PATH - 1] = L'\0';
                    _snwprintf(j, MAX_PATH - 1, L"%ls\\analytics_report_%ls.json", out_dir, ru ? L"ru" : L"en"); j[MAX_PATH - 1] = L'\0';
                    st.cur_minute = 90;
                    if (ana_export_match_report_files(st, f, j, ms.r.d2d_factory, ms.r.dw_factory)) { ++files; ++shots; } else ok = false;
                }
                if (!ok) audit->outside++;
                ren.release_all();
                menu_stadium_release_all(ms.r);
                g_ana_cfg.enabled = on0; g_dof_cfg.lang_mode = lang0;
            }
            // The pitch above the card: same width, drawn by the match renderer into its own target
            if (!ru) {
                static MenuStadium ms; ms = {};
                const MainMenuStackLayout q = menu_ui_compute_layout_pure(lw, lh);
                ID2D1RenderTarget* rt = nullptr;
                D2D1_RENDER_TARGET_PROPERTIES p = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96.f, 96.f);
                bool ok = t.size(static_cast<UINT>(q.hero_w), static_cast<UINT>(q.hero_h)) && ms.r.init_factories() &&
                          SUCCEEDED(ms.r.d2d_factory->CreateWicBitmapRenderTarget(t.bmp, &p, &rt)) && rt;
                if (ok) {
                    ms.r.rt = reinterpret_cast<ID2D1HwndRenderTarget*>(rt); ms.r.rt_w = static_cast<uint32_t>(q.hero_w); ms.r.rt_h = static_cast<uint32_t>(q.hero_h);
                    ok = menu_stadium_make_brushes(ms.r) && SUCCEEDED(menu_stadium_frame(ms, 3.1, 0.016f)) && SUCCEEDED(menu_stadium_frame(ms, 3.2, 0.1f)) && ms.r.static_cache_rebuilds == 1u;
                }
                if (!ok) audit->outside++; else ++shots;
                if (ok && out_dir && out_dir[0]) {
                    wchar_t f[MAX_PATH]; _snwprintf(f, MAX_PATH - 1, L"%ls\\menu_pitch_en_%hs.png", out_dir, tag); f[MAX_PATH - 1] = L'\0';
                    if (ecogfx_save_wic_bitmap_png(t.wic, t.bmp, f)) ++files;
                }
                menu_stadium_release_all(ms.r);
            }
            g_dof_cfg.career_mode = DOF_CAREER_DOF;
            g_eco_cfg.campus_enabled = g_eco_cfg.scouting_enabled = g_eco_cfg.merch_enabled = g_eco_cfg.personal_life_enabled = g_eco_cfg.train_med_enabled = true;
            g_dof_state.coach.present = true;
            // Added sidebar rows: under a short list with the coach's box, folded under a scrolling list, opened, and in a longer frame
            for (int k = 0; k < 4; ++k) {
                static const char* const kN[4] = { "sidebar", "sidebar_folded", "sidebar_opened", "sidebar_longer" };
                const int end = lh - 176;                                                   // where the rail picture ends on a club screen
                const FmRect box = { 12, 135, 156, end - 35 - 135 }, list = { 12, 135, 156, k == 0 ? 200 : (k == 3 ? box.h - 114 : 600) };
                g_dof_rt.nav = dof_nav_place_pure(list, box, end - 6, 6, k == 2);
                g_dof_rt.nav_guard_y = k == 0 ? lh - DOF_NAV_ACT_BOTTOM - DOF_NAV_ACT_H : 0;
                const DofNavPlace& p = g_dof_rt.nav;
                const int x = p.grown ? 4 : (k == 0 ? DOF_NAV_X - DOF_NAV_ACT_SIDE : DOF_NAV_X);
                const int w = p.grown ? 170 : (k == 0 ? DOF_NAV_W + 2 * DOF_NAV_ACT_SIDE : DOF_NAV_W);
                const int h = k == 0 ? lh - DOF_NAV_ACT_BOTTOM - p.y : (p.grown ? end - p.y : p.h);
                shot(kN[k], static_cast<UINT>(w), static_cast<UINT>(h), [&] {
                    FmUi u = fmui_begin(t.rt, t.br, t.tx.ui, static_cast<float>(w), static_cast<float>(h), ru, static_cast<float>(x), static_cast<float>(p.y), static_cast<float>(lw), static_cast<float>(lh));
                    dof_paint_sidebar(u); fmui_end(u);
                });
            }
            g_dof_rt.nav = {}; g_dof_rt.nav_guard_y = 0;
        }
    }

    if (out_dir && out_dir[0]) {
        wchar_t p[MAX_PATH]; _snwprintf(p, MAX_PATH - 1, L"%ls\\audit%hs%hs.txt", out_dir, only[0] ? "_" : "", only); p[MAX_PATH - 1] = L'\0';
        HANDLE h = CreateFileW(p, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE) { DWORD wr = 0; WriteFile(h, report, static_cast<DWORD>(strlen(report)), &wr, nullptr); CloseHandle(h); }
    }
    const int bad = audit->overflow + audit->overlap + audit->outside + audit->hit_overlap + audit->wording;
    if (out_m) { out_m[0] = shots; out_m[1] = audit->overflow; out_m[2] = audit->overlap; out_m[3] = audit->outside; out_m[4] = audit->hit_overlap; out_m[5] = files; out_m[6] = audit->wording; }
    g_fmui_audit = nullptr;
    HeapFree(GetProcessHeap(), 0, audit);
    for (auto& s : g_m2.cat_png) s.release();
    g_pl2.partner_portrait.release(); g_pl2.son_portrait.release();
    t.close();
    g_dof_cfg = sv_cfg; g_eco_cfg = sv_eco; g_dof_state = sv_state; g_dof_hof = sv_hof; g_dof_evdb.events[0] = sv_ev; g_dof_evdb.count = sv_evn;
    g_o2 = sv_o2; g_c2 = sv_c2; g_m2 = sv_m2; g_pl2 = sv_pl; g_tm2 = sv_tm; g_sc2 = sv_sc;
    return (shots == 0) ? 2 : (bad ? 3 : 0);
}

// Twenty rounds through every screen. The drawing target is thrown away and created again each round, as the
// game does when a screen is closed and another one is opened. Nothing may be left behind.
// out_m: 0 = rounds, 1 = GDI, 2 = USER, 3 = kernel handles, 4 = private memory growth in KB
extern "C" __declspec(dllexport) int __cdecl fm2006_test_v055_native_ui_20_screen_switches(double* out_m) {
    const DofConfig sv_cfg = g_dof_cfg;
    static DofSaveState sv_state; sv_state = g_dof_state;
    const DofCareerHallOfFame sv_hof = g_dof_hof; const DofEventDef sv_ev = g_dof_evdb.events[0]; const int sv_evn = g_dof_evdb.count;
    static Owner2Runtime sv_o2; sv_o2 = g_o2; static Campus2Runtime sv_c2; sv_c2 = g_c2; static Merch2Runtime sv_m2; sv_m2 = g_m2; static Pl2Runtime sv_pl; sv_pl = g_pl2; static Tm2Runtime sv_tm; sv_tm = g_tm2; static Sc2Runtime sv_sc; sv_sc = g_sc2;
    UiShotTarget t{};
    if (!t.open()) return 1;
    ui_shot_mock_dof(); ui_shot_mock_owner(); ui_shot_mock_campus(12080); ui_shot_mock_others();
    g_dof_cfg.career_mode = DOF_CAREER_DOF;
    const DofThemePalette pal = dof_palette_for_skin_theme(SKIN_THEME_MIDNIGHT);
    using MemInfoFn = BOOL (WINAPI*)(HANDLE, void*, DWORD);
    struct MemCounters { DWORD cb, faults; SIZE_T peak_ws, ws, q1, q2, q3, q4, pagefile, peak_pagefile, priv; };
    auto mem = reinterpret_cast<MemInfoFn>(GetProcAddress(GetModuleHandleA("kernel32.dll"), "K32GetProcessMemoryInfo"));
    auto priv_kb = [&]() -> double { MemCounters c{}; c.cb = sizeof(c); return (mem && mem(GetCurrentProcess(), &c, sizeof(c))) ? c.priv / 1024.0 : 0.0; };

    DWORD g0 = 0, u0 = 0, h0 = 0, h1 = 0;
    double m0 = 0.0;
    bool ok = true;
    constexpr int kWarm = 4, kRounds = 20;
    for (int r = 0; r < kWarm + kRounds && ok; ++r) {
        if (r == kWarm) { g0 = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS); u0 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS); GetProcessHandleCount(GetCurrentProcess(), &h0); m0 = priv_kb(); }
        const UINT W = (r & 1) ? 1100u : 1186u, H = (r & 1) ? 556u : 604u;
        const float fw = static_cast<float>(W), fh = static_cast<float>(H);
        const bool ru = (r & 1) != 0;
        if (!t.size(W, H)) { ok = false; break; }
        for (int k = 0; k < 9 && ok; ++k) {
            const uint8_t page = static_cast<uint8_t>(r & 3);
            t.rt->BeginDraw();
            switch (k) {
                case 0: { g_dof_rt.active_tab.store(page, std::memory_order_release); FmUi u = fmui_begin_docked(t.rt, t.br, t.tx, fw, fh, ru); dof_paint_hub(u); fmui_end(u); } break;
                case 1: g_o2.active_tab = page; o2_paint_docked_owner_hub(t.rt, t.br, t.tx, pal, fw, fh, ru, 4.06, "€", "Hendrie Krüzen", true, 3.5f); break;
                case 2: g_c2.selected_zone = static_cast<uint8_t>(r % CAMPUS2_ZONE_COUNT); campus2_paint_docked_screen(t.rt, t.d2d, t.br, t.tx, pal, fw, fh, ru, 4.06, "€", 1u); break;
                case 3: case 4: g_m2.sub_tab = static_cast<uint8_t>(k - 3); g_m2.sel_cat = static_cast<uint8_t>(r % MERCH2_CAT_COUNT); m2_paint_docked_screen(t.rt, t.br, t.tx, pal, fw, fh, ru, 4.06, "€", L"", 1u); break;
                case 5: pl2_paint_docked_screen(t.rt, t.br, t.tx, pal, fw, fh, ru, 4.06, "€", L"", 1u); break;
                case 6: case 7: g_tm2.sub_tab = static_cast<uint8_t>(k - 6); g_tm2.med_list_mode = page & 1u; tm2_paint_docked_screen(t.rt, t.d2d, t.br, t.tx, pal, fw, fh, ru); break;
                default: g_sc2.query.region_filter = static_cast<int8_t>(r % 9); sc2_paint_docked_screen(t.rt, t.d2d, t.br, t.tx, pal, fw, fh, ru, 4.06, "€", 1u); break;
            }
            ok = SUCCEEDED(t.rt->EndDraw());
        }
    }
    const int dg = static_cast<int>(GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS)) - static_cast<int>(g0);
    const int du = static_cast<int>(GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS)) - static_cast<int>(u0);
    GetProcessHandleCount(GetCurrentProcess(), &h1);
    const int dh = static_cast<int>(h1) - static_cast<int>(h0);
    const double dm = priv_kb() - m0;
    for (auto& s : g_m2.cat_png) s.release();
    g_pl2.partner_portrait.release(); g_pl2.son_portrait.release();
    g_sc2.rows = nullptr;
    t.close();
    g_dof_cfg = sv_cfg; g_dof_state = sv_state; g_dof_hof = sv_hof; g_dof_evdb.events[0] = sv_ev; g_dof_evdb.count = sv_evn;
    g_o2 = sv_o2; g_c2 = sv_c2; g_m2 = sv_m2; g_pl2 = sv_pl; g_tm2 = sv_tm; g_sc2 = sv_sc;
    if (out_m) { out_m[0] = kRounds; out_m[1] = dg; out_m[2] = du; out_m[3] = dh; out_m[4] = dm; }
    if (!ok) return 2;
    // A handle lost once per round would show up as 20; the system's own drawing threads come and go by one or two
    return (dg != 0 || du != 0) ? 3 : (dh >= kRounds ? 4 : (dm > 6144.0 ? 5 : 0));
}

// -----------------------------------------------------------------------------
// Added sidebar rows: they follow the game's own list, whatever is selected, hovered, opened or scrolled in it.
// -----------------------------------------------------------------------------
struct FakeWidgets {                                      // a widget tree of the same shape as the game's
    uint8_t  w[16][0x180];
    uint32_t list[16][4], kids[16][8];
    const uint8_t* slot;
    int n;
    uint8_t* add(uint8_t* parent, const char (&id)[5], uint32_t vt, uint32_t flags, FmRect r) {
        uint8_t* o = w[n];
        auto put = [&](uint32_t at, uint32_t v) { memcpy(o + at, &v, 4u); };
        list[n][0] = VA_FV_VT_LIST; list[n][1] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(kids[n]));
        put(0u, vt); put(FV_PARENT, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(parent))); put(FV_FLAGS, flags); put(FV_ID, fv_id(id));
        put(FV_KIDS, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(list[n])));
        const int16_t rc[4] = { static_cast<int16_t>(r.x), static_cast<int16_t>(r.y), static_cast<int16_t>(r.w), static_cast<int16_t>(r.h) };
        memcpy(o + FV_RECT, rc, sizeof(rc));
        if (parent) { uint32_t* l = list[(parent - w[0]) / 0x180]; kids[(parent - w[0]) / 0x180][l[2]++] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(o)); }
        ++n;
        return o;
    }
};

extern "C" __declspec(dllexport) int __cdecl fm2006_test_v055_sidebar_follows_native_list(double* out_m) {
    const LONG faults = g_total_veh_faults;
    // 1. Placement for every list length, scroll position and number of added rows at the four window sizes
    int checked = 0, folded = 0;
    static const int kH[4] = { 1080, 900, 768, 720 };
    for (int lh : kH) for (int club = 0; club < 2; ++club) {
        const FmRect frame = { 4, 100, 172, lh - (club ? 276 : 173) }, box = { 12, 135, 156, frame.h - 70 };
        const int box_end = box.y + box.h, limit = frame.y + frame.h - 6;
        for (int native = 1; native <= 45; ++native) for (int rows = 1; rows <= 7; ++rows) {
            const int h = native * 20, slack = h > box.h ? h - box.h : 0;
            for (int off = 0; off <= slack; off += 13) for (int open = 0; open < 2; ++open) {
                const FmRect list = { 12, 135 - off, 156, h };
                const int end = list.y + h < box_end ? list.y + h : box_end;
                const DofNavPlace p = dof_nav_place_pure(list, box, limit, rows, open != 0);
                ++checked;
                if (p.y + p.h > limit || p.y < box.y || p.grown != (p.y + p.h > box_end)) return 1;
                if (!p.grouped) {                                                         // all rows, right under the list
                    if (p.y != end || p.head < 3 || p.head > DOF_NAV_HEAD || p.h != p.head + rows * 20) return 2;
                } else if (!p.open) {                                                     // folded only when there is no room
                    ++folded;
                    if (end + 3 + rows * 20 <= limit || p.y < end || p.h != p.head + 20 || p.head < 3) return 3;
                } else if ((p.y - list.y) % 20 != 0 || p.h != DOF_NAV_HEAD + 20 + rows * 20) return 4;   // opened: starts between two native lines
                if (native > 10 && lh == 1080 && club && native <= 28 && p.grouped) return 5;          // Full HD shows everything with all branches open
            }
        }
    }
    // The club screen at 1280x720 with all branches closed: thirteen native lines and up to six added rows
    for (int rows = 5; rows <= 6; ++rows) if (dof_nav_place_pure({ 12, 135, 156, 260 }, { 12, 135, 156, 374 }, 538, rows, false).grouped) return 6;

    // 2. Reading the widget tree: list, frame, menus, dialog, progress panel, hidden sidebar
    static FakeWidgets f;
    f = {};
    const uint32_t kBox = 0x01160000u;
    uint8_t* root = f.add(nullptr, "root", kBox, 6u, { 0, 0, 1280, 720 });
    uint8_t* pnls = f.add(root, "pnls", kBox, 6u, { 0, 0, 1280, 720 });
    uint8_t* modl = f.add(root, "modl", kBox, 6u, { 0, 0, 1280, 720 });
    uint8_t* busy = f.add(root, "NULL", VA_FV_VT_BUSY, 4u, { 0, 0, 0, 0 });
    uint8_t* sect = f.add(pnls, "sect", kBox, 6u, { 4, 96, 172, 566 });
    uint8_t* scca = f.add(pnls, "scca", kBox, 6u, { 180, 101, 1096, 556 });
    uint8_t* scts = f.add(sect, "scts", kBox, 6u, { 4, 100, 172, 444 });
    f.add(sect, "acts", kBox, 6u, { 4, 543, 172, 115 });
    f.add(scts, "pict", kBox, 6u, { 4, 100, 172, 444 });
    uint8_t* sbox = f.add(scts, "NULL", kBox, 6u, { 12, 135, 156, 374 });
    f.add(sbox, "HBAR", kBox, 4u, { 0, 0, 3, 16 });
    uint8_t* mask = f.add(sbox, "MASK", kBox, 6u, { 12, 135, 156, 374 });
    uint8_t* tree = f.add(mask, "tree", kBox, 6u, { 12, 135, 156, 440 });
    uint8_t* scrn = f.add(scca, "scrn", kBox, 6u, { 180, 101, 1096, 556 });
    f.slot = scrn;
    const uint32_t ten = 10u; memcpy(scrn + 0x134u, &ten, 4u);
    const uintptr_t slot = reinterpret_cast<uintptr_t>(&f.slot);
    auto flag = [](uint8_t* o, uint32_t at, uint32_t v) { memcpy(o + at, &v, 4u); };
    FmView v;
    if (!fm_view_read(&v, slot) || v.screen != 10 || !v.rail || v.sheet || v.dialog || v.busy || v.pops) return 10;
    if (v.list.h != 440 || v.box.h != 374 || v.frame.h != 444 || v.acts.y != 543) return 11;
    flag(busy, FV_FLAGS, 6u);
    if (!fm_view_read(&v, slot) || !v.busy || !v.rail) return 12;
    flag(busy, FV_FLAGS, 4u); flag(scrn, 0x15Cu, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(busy)));      // the last pressed button: nothing is open
    if (!fm_view_read(&v, slot) || v.dialog || v.busy || v.sheet) return 13;
    uint8_t* sheet = f.add(modl, "NULL", kBox, 6u, { 0, 0, 1280, 720 });
    uint8_t* menu = f.add(sheet, "popr", VA_FV_VT_MENU, 6u, { 163, 480, 109, 167 });
    if (!fm_view_read(&v, slot) || !v.sheet || v.dialog || v.pops != 1 || v.pop[0].x != 163 || !v.rail) return 14;
    flag(menu, 0u, kBox);                                                                // the same place taken by a dialog
    if (!fm_view_read(&v, slot) || !v.sheet || !v.dialog) return 18;
    flag(sect, FV_FLAGS, 4u);
    if (!fm_view_read(&v, slot) || v.rail || v.side) return 15;
    flag(sect, FV_FLAGS, 6u); flag(tree, FV_ID, 0u);
    if (!fm_view_read(&v, slot) || v.rail || !v.side) return 16;                         // switched on, but not laid out yet
    flag(scrn, FV_PARENT, 0x00000010u);                                                   // broken link: no answer, no fault
    if (fm_view_read(&v, slot) || fm_view_read(&v, 0x10u)) return 17;

    // 3. The patch over the native active entry picks the selected row, not the one under the pointer
    static uint32_t px[200 * 300];
    static DofNavDim d;
    const uint32_t kPlainBg = 0xFF1F2C3Bu, kHotBg = 0xFF27415Du, kText = 0xFFC8D6EAu, kGold = 0xFFFFDC4Bu;
    for (int half = 0; half < 2; ++half) {
        auto put = [&](int x, int y, uint32_t c) { px[y * 200 + x] = half ? (0xFF000000u | ((c >> 1) & 0x7F7F7Fu)) : c; };
        for (int y = 0; y < 300; ++y) for (int x = 0; x < 200; ++x) {
            const int row = (y - 135) / 20, in = (y - 135) % 20;
            const bool hot = y >= 135 && row == 1, letter = y >= 135 && in >= 5 && in <= 14 && x >= 34 && x < 80 && (x & 1);
            put(x, y, letter ? ((row == 1 || row == 3) ? kGold : kText) : (hot ? kHotBg : kPlainBg));
        }
        FmView q = {};
        q.px = px; q.px_w = 200; q.px_h = 300; q.box = { 12, 135, 156, 160 }; q.list = { 12, 135, 156, 100 }; q.dialog = half != 0;
        if (!dof_nav_dim_build(q, d) || d.at.y != 135 + 3 * 20 || d.at.h != 20) return 20;
        const uint32_t got = d.px[0][10 * DOF_NAV_W + (35 - DOF_NAV_X)], want = half ? (0xFF000000u | ((kText >> 1) & 0x7F7F7Fu)) : kText;
        if (abs(dof_px_r(got) - dof_px_r(want)) > 2 || abs(dof_px_b(got) - dof_px_b(want)) > 2) return 21;
        q.list.y = 135 - 60;                                                              // scrolled away: no patch over another row
        if (dof_nav_dim_build(q, d) && d.at.y != 135) return 22;
    }
    if (g_total_veh_faults != faults) return 30;
    if (out_m) { out_m[0] = checked; out_m[1] = folded; out_m[2] = 8.0; }
    return 0;
}
