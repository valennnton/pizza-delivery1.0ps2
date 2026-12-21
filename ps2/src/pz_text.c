#include "pz_text.h"
#include "font_ui.h"
#include <string.h>

#define MAX_LINES 8
#define MAX_COLS 96

/* draw_glyph: dibuja un caracter ASCII uniendo los pixeles encendidos de cada fila en rectangulos horizontales. */
static void draw_glyph(char ch, float x, float y, int scale, uint32_t rgb, pz_rect_fn fn, void *user)
{
    if (ch < 32 || ch > 126) return;
    const unsigned char *g = font_ui[ch - 32];
    for (int row = 0; row < FONT_UI_H; row++) {
        int bits = g[row], col = 0;
        while (col < FONT_UI_W) {
            if (!(bits >> (FONT_UI_W - 1 - col) & 1)) { col++; continue; }
            int start = col;
            while (col < FONT_UI_W && (bits >> (FONT_UI_W - 1 - col) & 1)) col++;
            fn(user, x + start * scale, y + row * scale, x + col * scale, y + (row + 1) * scale, rgb);
        }
    }
}

int pz_text_subtitle(const char *text, float x_center, float y_bottom, float max_width, int scale,
                     uint32_t text_rgb, uint32_t bar_rgb, pz_rect_fn fn, void *user)
{
    if (!text || !text[0]) return 0;
    int cw = FONT_UI_W * scale, lh = (FONT_UI_H + 2) * scale;
    int maxcols = (int)(max_width / cw); if (maxcols > MAX_COLS - 1) maxcols = MAX_COLS - 1; if (maxcols < 8) maxcols = 8;
    /* corte de lineas por palabras */
    char lines[MAX_LINES][MAX_COLS]; int len[MAX_LINES], n = 0;
    const char *p = text;
    while (*p && n < MAX_LINES) {
        while (*p == ' ') p++;
        if (!*p) break;
        int l = 0; const char *wstart = p, *last_break = 0; int last_len = 0;
        while (p[l] && l < maxcols) { if (p[l] == ' ') { last_break = p + l; last_len = l; } l++; }
        int take;
        if (!p[l]) take = l;                         /* queda todo en esta linea */
        else if (p[l] == ' ') take = l;              /* justo termina una palabra */
        else if (last_break) take = last_len;        /* cortar en el ultimo espacio */
        else take = l;                               /* palabra mas larga que la linea: se parte */
        memcpy(lines[n], wstart, take); lines[n][take] = 0; len[n] = take; n++;
        p = wstart + take;
    }
    /* recuadro oscuro */
    int maxlen = 0; for (int i = 0; i < n; i++) if (len[i] > maxlen) maxlen = len[i];
    float pad = 4.0f * scale, w = maxlen * cw + 2 * pad, h = n * lh + 2 * pad;
    float x0 = x_center - w * 0.5f, y1 = y_bottom + pad, y0 = y1 - h;
    fn(user, x0, y0, x0 + w, y1, bar_rgb);
    /* texto, cada linea centrada */
    for (int i = 0; i < n; i++) {
        float lx = x_center - (len[i] * cw) * 0.5f, ly = y0 + pad + i * lh;
        for (int k = 0; k < len[i]; k++) draw_glyph(lines[i][k], lx + k * cw, ly, scale, text_rgb, fn, user);
    }
    return n;
}
