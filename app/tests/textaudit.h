/* SPDX-License-Identifier: MPL-2.0 */
/* The simulator's check of the screen's text (tests/text.txt: expect textaudit 0): included twice by app.c, first the
 * recorder round cv_text, then the audit itself. Never in the firmware (PLAT_HOST only) */
#ifdef TA_RECORD
#include <stdio.h>
#include <string.h>
/* the simulator's text check (expect textaudit 0): every string drawn noted, with the box of its lit pixels */
typedef struct { int x0, y0, x1, y1; char s[64]; } TaBox;
static TaBox ta_b[64]; static int ta_n = -1, ta_cut;
static int32_t ta_text(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    if (ta_n >= 0 && ta_n < 64 && s[0]) {
        TaBox b = { 999, 999, -999, -999, "" }; int32_t gx0 = x;
        for (const char *q = s; *q; q++) {
            uint32_t gi = glyph(f, (uint8_t)*q), w = f->bw[gi], bpr = (w + 1u) / 2u, rows = f->h, left = 0, top = 0;
            const uint8_t *gd = f->data + f->off[gi];
#ifdef FONT_TRIM
            left = gd[0]; top = gd[1]; rows = gd[2]; gd += 3;
#endif
            for (uint32_t gy = 0; gy < rows; gy++) for (uint32_t gx = 0; gx < w; gx++) {
                uint32_t a = gd[gy * bpr + gx / 2u]; a = gx & 1u ? a & 15u : a >> 4;
                if (a < 4u) continue;
                int px = (int)(gx0 - f->pad) + (int)(left + gx), py = (int)y + (int)(top + gy);
                if (px < b.x0) b.x0 = px;
                if (px > b.x1) b.x1 = px;
                if (py < b.y0) b.y0 = py;
                if (py > b.y1) b.y1 = py;
            }
            gx0 += f->adv[gi];
        }
        int k = 0; for (; s[k] && k < 63; k++) b.s[k] = s[k];
        b.s[k] = 0;
        if (b.x1 >= b.x0) ta_b[ta_n++] = b;
    }
    return cv_text(x, y, f, s, c);
}
static void ta_whole(const char *full, const char *shown)   /* (a value with letters missing) */
{
    if (ta_n >= 0 && strcmp(full, shown)) { printf("text: %s cut to %s\n", full, shown); ta_cut++; }
}
#else
static int ta_bad;
static void ta_check(const char *what, int x0, int y0, int x1, int y1)   /* two strings touching, or one past its frame */
{
    static char seen[400][100]; static int ns;
    for (int i = 0; i < ta_n; i++) for (int j = i; j < ta_n; j++) {
        const TaBox *a = &ta_b[i], *b = &ta_b[j]; char m[160];
        if (i == j) {
            if (a->x0 >= x0 && a->x1 <= x1 && a->y0 >= y0 && a->y1 <= y1) continue;
            snprintf(m, sizeof m, "%s: \"%s\" past the edge (%d..%d, %d..%d)", what, a->s, a->x0, a->x1, a->y0, a->y1);
        } else {
            if (a->x1 + 2 < b->x0 || b->x1 + 2 < a->x0 || a->y1 < b->y0 || b->y1 < a->y0) continue;
            snprintf(m, sizeof m, "%s: \"%s\" and \"%s\" touch", what, a->s, b->s);
        }
        m[99] = 0; int s = 0;
        for (int q = 0; q < ns; q++) s |= !strcmp(seen[q], m);
        if (s || ns >= 400) continue;
        strcpy(seen[ns++], m); printf("text: %s\n", m); ta_bad++;
    }
}
static void ta_panel(int pg)
{
    char w[60]; snprintf(w, sizeof w, "%s", PAGE_NAME[pg]);
    cv_begin(240, 60, C_BLACK); ta_n = 0; draw_panel_rows(0); ta_check(w, 0, 0, 239, PANEL_H - 1); ta_n = -1;
}
static void ta_pop(const char *w)
{
    cv_begin(240, 60, C_BLACK); ta_n = 0; draw_popup(); ta_check(w, 5, -200, 234, 400); ta_n = -1;
}
static int text_audit(void)                      /* every page, every knob, every value: resting and as it's turned; then the
                                                  * header, the list and the pop-ups at their longest */
{
    settings_t keep = set; int pg0 = ui.page, sel0 = ui.sel, lk0 = ui.last_knob; uint32_t ka0 = ui.knob_at;
    ta_bad = ta_cut = 0;
    for (int pg = 1; pg < NPAGES; pg++) for (int part = 0; part < (page_has_part(pg) ? NPARTS : 1); part++) {
        ui.page = (uint8_t)pg; ui.sel = part;
        for (int k = 0; k < 4; k++) for (int v = 0; v < 256; v++) {
            const Knob *kn = knob_of(pg, k);
            if (kn->kind == K_NONE || kn->kind >= K_BTDEV) continue;
            if (kn->kind == K_PCT || kn->kind == K_SEND || kn->kind == K_TONE || kn->kind == K_PAN || kn->kind == K_DECAY || kn->kind == K_ULVL) { if (v > 100) continue; }
            if (kn->kind == K_PITCH && ((int8_t)v < -24 || (int8_t)v > 24)) continue;
            if (kn->kind == K_TEMPO && v > 160) continue;
            if (kn->kind == K_LEN && (v < MINLEN || v > MAXLEN)) continue;
            if (kn->kind == K_LCH && v > 12) continue;
            if (kn->kind == K_BITS && (v < 1 || v > 12)) continue;
            if ((kn->kind == K_CH && v > 15) || (kn->kind == K_BT && v > 6)) continue;
            uint8_t *p = knob_ptr(pg, k), was = *p; *p = (uint8_t)v;
            { float fr = knob_frac(pg, k); static const Knob *told;   /* (its bar inside its well, for every value there is) */
              int top = kn->kind == K_CT ? NUM_CT : kn->kind == K_DT ? NUM_DT : kn->kind == K_RT ? NUM_RT : kn->kind == K_PT ? NUM_PT : kn->kind == K_GENRE ? NUM_GENRES : kn->kind == K_CRT ? NUM_CRT
                  : kn->kind == K_SCALE ? NUM_SCALES : kn->kind == K_GEN ? NUM_GENS : kn->kind == K_DTIME ? NUM_DTIMES : kn->kind == K_REVTO ? NPARTS + 1 : kn->kind == K_PCT ? 101 : 0;
              if (v < top && (fr < 0.0f || fr > 1.0f) && told != kn) { told = kn; printf("text: %s's bar past its end\n", kn->name); ta_bad++; } }
            ui.knob_at = 0; ta_panel(pg);
            ui.last_knob = k; ui.knob_at = plat_ms() | 1u; ta_panel(pg);
            *p = was;
        }
    }
    ui.page = (uint8_t)pg0;
    for (uint32_t s = 0; s < 4000; s++) {        /* (the names: the header with a star, REC's pop-up, the list) */
        char nm[40]; groove_name(s * 2654435761u + s, nm);
        cv_begin(240, 60, C_BLACK); ta_n = 0;
        pop("NEW GROOVE, NEXT LOOP", nm, C_TXT); draw_popup(); ta_check("POP-UP", 5, -200, 234, 400);
        ta_n = 0; text_cat(nm, "*"); cv_text(4, 2, &FONT_B, nm, C_TXT); ta_check("HEADER", 0, 0, BEAT_X - 3, 239); ta_n = -1;
    }
    for (int e = 0; e < NUM_ENGINES; e++) for (int gn = 0; gn < NUM_GENS; gn++) {
        set.cur.p[0].engine = (uint8_t)e; set.cur.p[0].gen = (uint8_t)gn; select_part(0); ta_pop("POP-UP PART");
    }
    static const char *const T[] = { "BACK TO, NEXT LOOP", "FORWARD, NEXT LOOP", "SAME KEY, NEXT LOOP", "HELD TO THE LOOP'S END", "RANDOM, TO THE LOOP'S END" };
    for (int i = 0; i < 5; i++) for (int q = 1; q < NUM_PU; q++) { pop(T[i], PU_NAME[q], C_TXT); ta_pop("POP-UP"); }
    pop("NOT SAVED", "UNTIL POWER OFF", C_RED); ta_pop("POP-UP"); pop("NO GROOVES", "SAVE ONE FIRST", C_SUB); ta_pop("POP-UP");
    pop("BT MIDI", "NO DEVICE FOUND", C_TXT); ta_pop("POP-UP"); pop("HISTORY", "THE LATEST", C_TXT); ta_pop("POP-UP");
    for (int i = 0; i < NUM_RT * NUM_DT * NUM_PT * NUM_CT; i++) {
        pop("NEW EFFECTS", "NEXT LOOP", C_TXT); int q = i;
        pop_types(q % NUM_RT, (q / NUM_RT) % NUM_DT, (q / NUM_RT / NUM_DT) % NUM_PT, q / NUM_RT / NUM_DT / NUM_PT); ta_pop("POP-UP EFFECTS");
    }
    for (int i = 0; i < 65 * 4; i++) { Groove g = set.cur; for (int p = 0; p < NPARTS; p++) g.p[p].engine = (uint8_t)((i * (p + 1) + 7 * p) % NUM_ENGINES); pop("NEW SOUNDS", "NEXT LOOP", C_TXT); pop_engines(&g); ta_pop("POP-UP SOUNDS"); }
    set = keep; ui.sel = sel0; ui.last_knob = lk0; ui.knob_at = ka0; ui.pop_until = 0;
    return ta_bad + ta_cut;
}
#endif
