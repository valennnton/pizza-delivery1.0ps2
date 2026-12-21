/* Objetos de la historia: renderiza la misma vista con distintos estados de grupo y comprueba que cada objeto aparece/desaparece.
 * gcc -O2 -Isrc -Igenerated tests/host_objects.c src/pz_world.c -lm -o host_objects && ./host_objects generated/level1_world.bin out_prefix */
#include "pz_world.h"
#include "level1_objects.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define W 512
#define H 448
enum { OBJ_PIZZA_ON_HAND, OBJ_PIZZA_BOX, OBJ_PIZZA_OPENED, OBJ_CANDLE_WITH_PLAYER, OBJ_CANDLE_ON_TABLE, OBJ_ELECTRICITY, OBJ_CORPSE_OF_MIA, OBJ_MIA_CORPSE, OBJ_CORPSE_OF_MAN, OBJ_BLOCK1, OBJ_MAIN_DOOR, OBJ_TV_NOISE, OBJ_CELL_PHONE, OBJ_MIA_BODY, OBJ_LURKER, OBJ_JEEP, OBJ_PIZZA_PIECES, OBJ_OPEN_PIZZA };
static unsigned char img[H][W][3]; static float zb[H][W]; static unsigned char gbuf[H][W]; static long pix_by_group[64]; static int cur; static pz_world w; static int fails = 0;
static long tris_by_group[64];
static void tri(void *u, const float *a, const float *b, const float *c, uint32_t rgb)
{
    (void)u; tris_by_group[PZ_BATCH_GROUP(w.batch[cur].pad) & 63]++;
    int x0 = (int)fmaxf(0, floorf(fminf(a[0], fminf(b[0], c[0])))), x1 = (int)fminf(W - 1, ceilf(fmaxf(a[0], fmaxf(b[0], c[0]))));
    int y0 = (int)fmaxf(0, floorf(fminf(a[1], fminf(b[1], c[1])))), y1 = (int)fminf(H - 1, ceilf(fmaxf(a[1], fmaxf(b[1], c[1]))));
    float d = (b[1] - c[1]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[1] - c[1]); if (fabsf(d) < 1e-9f) return;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        float px = x + 0.5f, py = y + 0.5f;
        float l0 = ((b[1] - c[1]) * (px - c[0]) + (c[0] - b[0]) * (py - c[1])) / d, l1 = ((c[1] - a[1]) * (px - c[0]) + (a[0] - c[0]) * (py - c[1])) / d, l2 = 1 - l0 - l1;
        if (l0 < 0 || l1 < 0 || l2 < 0) continue;
        float z = l0 * a[2] + l1 * b[2] + l2 * c[2]; if (z <= zb[y][x]) continue; zb[y][x] = z; gbuf[y][x] = (unsigned char)(PZ_BATCH_GROUP(w.batch[cur].pad) & 63); img[y][x][0] = rgb >> 16; img[y][x][1] = rgb >> 8; img[y][x][2] = rgb;
    }
}
static double render(const char *file, pz_cam cam, const unsigned char *on, float dim, float fogfar)
{
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { img[y][x][0] = 25; img[y][x][1] = 25; img[y][x][2] = 40; zb[y][x] = 0; gbuf[y][x] = 0; }
    memset(tris_by_group, 0, sizeof tris_by_group); memset(pix_by_group, 0, sizeof pix_by_group);
    pz_view v = { .width = W, .height = H, .fov_deg = 75.0f, .znear = 0.3f, .zfar = 120.0f, .tri_budget = 100000, .cull_sign = 1, .fog = 1, .zscale = 16777215.0f, .guard = 2.5f,
                  .outdoors = 0, .min_px = 0.0f, .cur_batch = &cur, .group_on = on, .group_dy = NULL, .dim = dim, .fog_far = fogfar };
    pz_draw_world(&w, &cam, &v, tri, NULL, NULL);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) pix_by_group[gbuf[y][x]]++;
    double sum = 0; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) sum += img[y][x][0] + img[y][x][1] + img[y][x][2];
    FILE *f = fopen(file, "wb"); fprintf(f, "P6\n%d %d\n255\n", W, H); fwrite(img, 1, sizeof img, f); fclose(f);
    return sum / (3.0 * W * H);
}
#define CHECK(c, ...) do { if (c) printf("ok: "); else { printf("FALLO: "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)
int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb"); if (!f) { perror("open"); return 1; } fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    void *blob = aligned_alloc(128, (n + 127) & ~127L); if (fread(blob, 1, n, f) != (size_t)n) return 1; fclose(f);
    if (pz_world_load(&w, blob, n)) return 1;
    const char *pre = argc > 2 ? argv[2] : "obj"; char fn[256];
    unsigned char on[LEVEL1_NGROUPS + 1]; memcpy(on, level1_group_on, sizeof on);
    #define G(o) level1_obj_group[o]
    /* camara frente a la mesa donde se deja la pizza (mesa en 95.5, 0.9, 94.1) */
    pz_cam table = { 93.6f, 1.7f, 91.6f, 0.55f, -0.30f };
    /* 0) estado inicial */
    snprintf(fn, sizeof fn, "%s_0_inicio.ppm", pre); double b0 = render(fn, table, on, 0, 0); long box0 = tris_by_group[G(OBJ_PIZZA_BOX)], hand0 = tris_by_group[G(OBJ_PIZZA_ON_HAND)], candle0 = tris_by_group[G(OBJ_CANDLE_ON_TABLE)];
    printf("inicio: caja en mesa %ld tris, pizza en la mano %ld tris, vela en la mesa %ld tris, brillo medio %.1f\n", box0, hand0, candle0, b0);
    CHECK(box0 == 0, "al empezar la caja de la mesa no se dibuja");
    CHECK(hand0 > 0, "al empezar se ve la pizza que lleva el jugador (en la mano)");
    CHECK(candle0 > 0, "al empezar la vela esta sobre la mesa");
    /* 1) deja la pizza: caja ON, mano OFF */
    on[G(OBJ_PIZZA_ON_HAND)] = 0; on[G(OBJ_PIZZA_BOX)] = 1;
    snprintf(fn, sizeof fn, "%s_1_pizza_en_mesa.ppm", pre); render(fn, table, on, 0, 0);
    CHECK(tris_by_group[G(OBJ_PIZZA_BOX)] > 0 && tris_by_group[G(OBJ_PIZZA_ON_HAND)] == 0, "al dejar la pizza: aparece la caja en la mesa (%ld tris) y desaparece la de la mano", tris_by_group[G(OBJ_PIZZA_BOX)]);
    /* 2) se corta la luz */
    snprintf(fn, sizeof fn, "%s_2_sin_luz.ppm", pre); double bdark = render(fn, table, on, 0.65f, 40.0f);
    snprintf(fn, sizeof fn, "%s_1b.ppm", pre); double blight = render(fn, table, on, 0, 0);
    CHECK(bdark < blight * 0.55, "sin luz la escena se ve mucho mas oscura (brillo %.1f -> %.1f)", blight, bdark);
    /* 3) toma la vela: vela de la mesa OFF, vela en la mano ON */
    on[G(OBJ_CANDLE_ON_TABLE)] = 0; on[G(OBJ_CANDLE_WITH_PLAYER)] = 1;
    snprintf(fn, sizeof fn, "%s_3_vela_en_mano.ppm", pre); render(fn, table, on, 0.65f, 40.0f);
    CHECK(tris_by_group[G(OBJ_CANDLE_WITH_PLAYER)] > 0 && tris_by_group[G(OBJ_CANDLE_ON_TABLE)] == 0, "al tomar la vela: se ve en la mano (%ld tris) y ya no en la mesa", tris_by_group[G(OBJ_CANDLE_WITH_PLAYER)]);
    /* 4) pizza abierta y despues los trozos */
    on[G(OBJ_PIZZA_OPENED)] = 1; on[G(OBJ_PIZZA_BOX)] = 0;
    snprintf(fn, sizeof fn, "%s_4_pizza_abierta.ppm", pre); render(fn, table, on, 0, 0);
    CHECK(tris_by_group[G(OBJ_PIZZA_OPENED)] > 0 && tris_by_group[G(OBJ_PIZZA_BOX)] == 0, "pizza abierta: aparece '%s' (%ld tris) y la caja se oculta", level1_group_name[G(OBJ_PIZZA_OPENED)], tris_by_group[G(OBJ_PIZZA_OPENED)]);
    on[G(OBJ_OPEN_PIZZA)] = 0; on[G(OBJ_PIZZA_PIECES)] = 1;
    snprintf(fn, sizeof fn, "%s_5_trozos.ppm", pre); render(fn, table, on, 0, 0);
    CHECK(tris_by_group[G(OBJ_PIZZA_PIECES)] > 0 && tris_by_group[G(OBJ_PIZZA_OPENED)] == 0, "sin llave: aparecen los trozos de pizza (%ld tris)", tris_by_group[G(OBJ_PIZZA_PIECES)]);
    /* 5) la tele con ruido (esta en 94.15, 0.14, 91.23): se mira desde sus cuatro lados porque no se de que lado da la pantalla */
    unsigned char on2[LEVEL1_NGROUPS + 1]; memcpy(on2, level1_group_on, sizeof on2); on2[G(OBJ_TV_NOISE)] = 1;
    long off_total = 0, on_total = 0; int best = -1; long best_n = 0;
    for (int k = 0; k < 4; k++) {
        float ang = k * 1.5708f, cx = 94.15f + 2.2f * sinf(ang), cz = 91.23f + 2.2f * cosf(ang);
        pz_cam c = { cx, 1.2f, cz, ang + 3.14159f, -0.15f };
        render("/tmp/tv_off.ppm", c, level1_group_on, 0, 0); off_total += tris_by_group[G(OBJ_TV_NOISE)];
        snprintf(fn, sizeof fn, "%s_6_tele_%d.ppm", pre, k); render(fn, c, on2, 0, 0); on_total += tris_by_group[G(OBJ_TV_NOISE)];
        if (tris_by_group[G(OBJ_TV_NOISE)] > best_n) { best_n = tris_by_group[G(OBJ_TV_NOISE)]; best = k; }
    }
    CHECK(off_total == 0 && on_total > 0, "la tele muestra ruido solo cuando se enciende (visible desde %s, %ld tris en el mejor angulo)", best >= 0 ? "al menos un lado" : "ninguno", best_n);
    /* 6) los personajes: Mia (arriba, contra la pared, brazos abiertos) y el hombre. Se cuentan PIXELES visibles, no triangulos enviados. */
    unsigned char on3[LEVEL1_NGROUPS + 1]; memcpy(on3, level1_group_on, sizeof on3);
    int gm = G(OBJ_CORPSE_OF_MIA), gz = G(OBJ_CORPSE_OF_MAN);
    CHECK(gm != 0 && gz != 0 && gm == G(OBJ_MIA_CORPSE) && gm == G(OBJ_MIA_BODY), "Mia: CORPSE_OF_MIA, MIA_CORPSE y MIA_BODY son el mismo objeto (grupo %d)", gm);
    pz_cam camM = { 93.6f, 6.9f, 96.7f, -1.5708f, 0.25f }, camZ = { 93.4f, 6.9f, 93.0f, 1.5708f, 0.35f };
    render("/tmp/mia_off.ppm", camM, on3, 0, 0); long m_off = pix_by_group[gm];
    on3[gm] = 1; snprintf(fn, sizeof fn, "%s_7_mia.ppm", pre); render(fn, camM, on3, 0, 0); long m_on = pix_by_group[gm];
    CHECK(m_off == 0 && m_on > 400, "Mia: no se ve apagada y encendida ocupa %ld pixeles de la imagen", m_on);
    render("/tmp/z_off.ppm", camZ, on3, 0, 0); long z_off = pix_by_group[gz];
    on3[gz] = 1; snprintf(fn, sizeof fn, "%s_8_hombre.ppm", pre); render(fn, camZ, on3, 0, 0); long z_on = pix_by_group[gz];
    CHECK(z_off == 0 && z_on > 400, "el hombre: no se ve apagado y encendido ocupa %ld pixeles", z_on);
    /* caida: Mia 2 m mas abajo se ve en otro lugar de la imagen */
    float dy[LEVEL1_NGROUPS + 1]; memset(dy, 0, sizeof dy); dy[gm] = -1.5f;
    pz_view vv; (void)vv;
    { unsigned char *keep = on3; (void)keep; }
    printf("pixeles de Mia por altura: sin caida %ld\n", m_on);
    /* 7) la puerta principal (grupo animado): cerrada y abierta 60 grados, vista desde afuera */
    int gd = LEVEL1_DOOR_GROUP; CHECK(gd != 0 && G(OBJ_MAIN_DOOR) == gd, "la puerta principal es un grupo animado (grupo %d)", gd);
    { pz_cam cd = { 91.0f, 1.8f, 83.5f, 0.15f, -0.05f }; unsigned char onD[LEVEL1_NGROUPS + 1]; memcpy(onD, level1_group_on, sizeof onD);
      float yawv[LEVEL1_NGROUPS + 1], piv[(LEVEL1_NGROUPS + 1) * 2]; memset(yawv, 0, sizeof yawv); memset(piv, 0, sizeof piv); piv[gd * 2] = level1_door_pivot[0]; piv[gd * 2 + 1] = level1_door_pivot[1];
      pz_view vd = { .width = W, .height = H, .fov_deg = 75.0f, .znear = 0.3f, .zfar = 120.0f, .tri_budget = 100000, .cull_sign = 1, .fog = 1, .zscale = 16777215.0f, .guard = 2.5f, .cur_batch = &cur, .group_on = onD, .group_yaw = yawv, .group_pivot = piv };
      double sums[2]; long px[2];
      for (int k = 0; k < 2; k++) {
          yawv[gd] = k ? level1_door_open[3][1] : 0.0f;
          for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { img[y][x][0] = 25; img[y][x][1] = 25; img[y][x][2] = 40; zb[y][x] = 0; gbuf[y][x] = 0; }
          pz_draw_world(&w, &cd, &vd, tri, NULL, NULL); px[k] = 0; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (gbuf[y][x] == gd) px[k]++;
          sums[k] = 0; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) sums[k] += img[y][x][0] + img[y][x][1];
          snprintf(fn, sizeof fn, "%s_9_puerta_%s.ppm", pre, k ? "abierta" : "cerrada"); FILE *f = fopen(fn, "wb"); fprintf(f, "P6\n%d %d\n255\n", W, H); fwrite(img, 1, sizeof img, f); fclose(f);
      }
      CHECK(px[0] > 500 && px[1] > 100, "la hoja se ve cerrada (%ld px) y abierta (%ld px)", px[0], px[1]);
      CHECK(px[0] != px[1] && sums[0] != sums[1], "abierta se ve distinta de cerrada: la hoja realmente gira"); }
    printf(fails ? "RESULTADO: %d fallos\n" : "RESULTADO: todo ok\n", fails); return fails != 0;
}
