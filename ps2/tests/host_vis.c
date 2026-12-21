/* Visibilidad precalculada (estilo PVS): marca los lotes que NUNCA se ven desde afuera de la casa.
 * Camina por todo el exterior alcanzable (rejilla), a +1.9 m, mirando en 8 direcciones y 2 inclinaciones, y anota con un
 * buffer de identificadores que lotes aparecen. Los que no aparecen en ninguna vista se marcan (bit 0 de pad) en el .bin.
 * gcc -O2 -Isrc -Igenerated tests/host_vis.c src/pz_world.c src/pz_grid.c -lm -o host_vis
 * ./host_vis generated/level1_world.bin generated/level1_grid.bin generated/level1_world_vis.bin generated/level1_vis.h */
#include "pz_world.h"
#include "pz_grid.h"
#include "level1_colliders.h"
#include "level1_spawn.h"
#include "level1_objects.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define W 256
#define H 224
static int idbuf[H][W]; static float zbuf[H][W]; static int cur;
static unsigned char *seen;
static void tri(void *u, const float *a, const float *b, const float *c, uint32_t rgb)
{
    (void)u; (void)rgb;
    int x0 = (int)fmaxf(0, floorf(fminf(a[0], fminf(b[0], c[0])))), x1 = (int)fminf(W - 1, ceilf(fmaxf(a[0], fmaxf(b[0], c[0]))));
    int y0 = (int)fmaxf(0, floorf(fminf(a[1], fminf(b[1], c[1])))), y1 = (int)fminf(H - 1, ceilf(fmaxf(a[1], fmaxf(b[1], c[1]))));
    float d = (b[1] - c[1]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[1] - c[1]); if (fabsf(d) < 1e-9f) return;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        float px = x + 0.5f, py = y + 0.5f;
        float l0 = ((b[1] - c[1]) * (px - c[0]) + (c[0] - b[0]) * (py - c[1])) / d, l1 = ((c[1] - a[1]) * (px - c[0]) + (a[0] - c[0]) * (py - c[1])) / d, l2 = 1 - l0 - l1;
        if (l0 < 0 || l1 < 0 || l2 < 0) continue;
        float z = l0 * a[2] + l1 * b[2] + l2 * c[2]; if (z <= zbuf[y][x]) continue; zbuf[y][x] = z; idbuf[y][x] = cur;
    }
}
static pz_grid G;
static int cell_of(float x, float z) { return (int)floorf((z - G.oz) / G.cs) * G.nx + (int)floorf((x - G.ox) / G.cs); }
static void *slurp(const char *f, long *n) { FILE *h = fopen(f, "rb"); if (!h) { perror(f); exit(1); } fseek(h, 0, SEEK_END); *n = ftell(h); fseek(h, 0, SEEK_SET); void *b = aligned_alloc(128, (*n + 127) & ~127L); if (fread(b, 1, *n, h) != (size_t)*n) exit(1); fclose(h); return b; }
int main(int argc, char **argv)
{
    if (argc < 5) { fprintf(stderr, "uso: %s world.bin grid.bin out_world.bin out_vis.h\n", argv[0]); return 1; }
    long nw, ng; unsigned char *wb = slurp(argv[1], &nw), *gb = slurp(argv[2], &ng);
    pz_world w; if (pz_world_load(&w, wb, nw)) return 1; if (pz_grid_load(&G, gb, ng)) return 1;
    seen = calloc(w.nBatch, 1);
    /* exterior alcanzable: BFS desde el inicio bloqueando la zona de la puerta principal (para no entrar a la casa) */
    int doorbox = -1; for (int i = 0; i < LEVEL1_NBOXES; i++) if (level1_boxes[i].script == PZ_SCRIPT_DOOROPENCLOSE) doorbox = i;
    if (doorbox < 0) { fprintf(stderr, "no encontre la caja de la puerta\n"); return 1; }
    int N = G.nx * G.nz, *q = malloc(sizeof(int) * N * PZ_GRID_NL), qh = 0, qt = 0; unsigned char *vis = calloc(N * PZ_GRID_NL, 1);
    float y0 = 0; pz_grid_floor(&G, L1_SPAWN_X, L1_SPAWN_Z, 0.5f, &y0); int sc = cell_of(L1_SPAWN_X, L1_SPAWN_Z), sl = 0;
    for (int l = 0; l < PZ_GRID_NL; l++) if (G.cells[sc].h[l] != 0x7FFF && fabsf(G.cells[sc].h[l] / 32.0f - y0) < 0.02f) sl = l;
    q[qt++] = sc * PZ_GRID_NL + sl; vis[q[0]] = 1;
    while (qh < qt) {
        int n = q[qh++], c = n / PZ_GRID_NL, l = n % PZ_GRID_NL, ci = c % G.nx, cj = c / G.nx; float h = G.cells[c].h[l] / 32.0f;
        for (int dj = -1; dj <= 1; dj++) for (int di = -1; di <= 1; di++) {
            if (!di && !dj) continue; int ni = ci + di, nj = cj + dj; if (ni < 0 || nj < 0 || ni >= G.nx || nj >= G.nz) continue; int nc = nj * G.nx + ni;
            for (int nl = 0; nl < PZ_GRID_NL; nl++) {
                const pz_gcell *C = &G.cells[nc]; float hh = C->h[nl] / 32.0f; if (C->h[nl] == 0x7FFF || (C->flags >> nl & 1) || fabsf(hh - h) > PZ_STEP) continue;
                float wx = G.ox + (ni + 0.5f) * G.cs, wz = G.oz + (nj + 0.5f) * G.cs, fy; if (!pz_grid_can_stand(&G, wx, wz, hh, &fy) || fabsf(fy - hh) > 0.02f) continue;
                float p[3] = {wx, hh + 1.0f, wz}; if (pz_obb_contains(&level1_boxes[doorbox], p, 0.6f)) continue;     /* no cruzar la puerta */
                int id = nc * PZ_GRID_NL + nl; if (vis[id]) continue; vis[id] = 1; q[qt++] = id;
            }
        }
    }
    /* caja de la casa: envolvente de las zonas de evento del interior (telefono, mesa, vestibulo, estante...) + 3.5 m */
    float bx0 = 1e9f, bx1 = -1e9f, bz0 = 1e9f, bz1 = -1e9f; int nin = 0;
    for (int i = 0; i < LEVEL1_NBOXES; i++) { const pz_obb *B = &level1_boxes[i]; if (!B->trigger || B->c[2] < 80.0f || B->c[2] > 110.0f) continue;
        float ex = fabsf(B->ax[0]) * B->h[0] + fabsf(B->ax[3]) * B->h[1] + fabsf(B->ax[6]) * B->h[2], ez = fabsf(B->ax[2]) * B->h[0] + fabsf(B->ax[5]) * B->h[1] + fabsf(B->ax[8]) * B->h[2];
        if (B->c[0] - ex < bx0) bx0 = B->c[0] - ex; if (B->c[0] + ex > bx1) bx1 = B->c[0] + ex; if (B->c[2] - ez < bz0) bz0 = B->c[2] - ez; if (B->c[2] + ez > bz1) bz1 = B->c[2] + ez; nin++; }
    bx0 -= 3.5f; bx1 += 3.5f; bz0 -= 3.5f; bz1 += 3.5f; const float by0 = -1.0f, by1 = 12.0f;
    printf("caja de la casa (%d zonas de evento + 3.5 m): x %.1f..%.1f  z %.1f..%.1f\n", nin, bx0, bx1, bz0, bz1);
    /* posiciones de muestreo: cada 4 m, solo cerca de la casa (<= 60 m), solo a nivel del suelo */
    int npos = 0, nrend = 0; int step = (int)(4.0f / G.cs);
    pz_view v = { .width = W, .height = H, .fov_deg = 75.0f, .znear = 0.3f, .zfar = 120.0f, .tri_budget = 1000000, .cull_sign = 1, .fog = 0, .zscale = 16777215.0f, .guard = 2.5f, .outdoors = 0, .min_px = 0.0f, .cur_batch = &cur, .group_on = level1_group_on, .group_dy = NULL, .dim = 0.0f, .fog_far = 0.0f };
    for (int j = 0; j < G.nz; j += step) for (int i = 0; i < G.nx; i += step) {
        int c = j * G.nx + i; float wx = G.ox + (i + 0.5f) * G.cs, wz = G.oz + (j + 0.5f) * G.cs;
        for (int l = 0; l < PZ_GRID_NL; l++) {
            if (!vis[c * PZ_GRID_NL + l]) continue; float h = G.cells[c].h[l] / 32.0f; if (h > 1.0f) continue;
            npos++;
            for (int yaw = 0; yaw < 8; yaw++) for (int pi = 0; pi < 2; pi++) {
                pz_cam cam = { wx, h + 1.9f, wz, yaw * 0.785398f, pi ? 0.35f : -0.1f };
                for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { idbuf[y][x] = -1; zbuf[y][x] = 0; }
                pz_draw_world(&w, &cam, &v, tri, NULL, NULL); nrend++;
                for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (idbuf[y][x] >= 0) seen[idbuf[y][x]] = 1;
            }
            break;
        }
    }
    int nh = 0; int *cand = malloc(4 * w.nBatch);
    for (uint32_t b = 0; b < w.nBatch; b++) if (!seen[b] && !PZ_BATCH_GROUP(w.batch[b].pad)) cand[nh++] = b;   /* los objetos de la historia nunca se ocultan */
    int hidden = 0; long hidden_tris = 0, total_tris = 0;
    for (uint32_t b = 0; b < w.nBatch; b++) total_tris += w.batch[b].idxCount / 3;
    for (int k = 0; k < nh; k++) { int b = cand[k]; const pz_binfo *I = &w.info[b];
        if (I->cx < bx0 || I->cx > bx1 || I->cy < by0 || I->cy > by1 || I->cz < bz0 || I->cz > bz1) continue;   /* fuera de la caja de la casa: se deja siempre visible */
        /* parchear pad (uint16 en +2 del lote) */
        unsigned char *p = wb + 24 + 8 * w.nTex + 24 * b + 2; p[0] |= PZ_BATCH_HIDDEN_OUTDOORS; hidden++; hidden_tris += w.batch[b].idxCount / 3; }
    printf("posiciones exteriores %d, vistas renderizadas %d\n", npos, nrend);
    printf("lotes: %u | vistos desde afuera: %u | candidatos a ocultar: %d | ocultos (dentro de la casa): %d  = %ld de %ld triangulos (%.0f%%)\n",
           w.nBatch, (unsigned)(w.nBatch - nh), nh, hidden, hidden_tris, total_tris, 100.0 * hidden_tris / total_tris);
    FILE *o = fopen(argv[3], "wb"); fwrite(wb, 1, nw, o); fclose(o);
    FILE *hh = fopen(argv[4], "w");
    fprintf(hh, "/* AUTOGENERADO por tests/host_vis.c: caja de la casa de level1. Con la camara fuera de esta caja no se dibujan los lotes marcados. */\n#ifndef LEVEL1_VIS_H\n#define LEVEL1_VIS_H\n#define L1_HOUSE_MIN_X %.1ff\n#define L1_HOUSE_MAX_X %.1ff\n#define L1_HOUSE_MIN_Y %.1ff\n#define L1_HOUSE_MAX_Y %.1ff\n#define L1_HOUSE_MIN_Z %.1ff\n#define L1_HOUSE_MAX_Z %.1ff\n#endif\n", bx0, bx1, by0, by1, bz0, bz1);
    fclose(hh); return 0;
}
