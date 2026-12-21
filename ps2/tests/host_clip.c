/* Comprueba que ningun vertice proyectado se sale de la banda de guarda (la GS rompe los poligonos mas alla de +-2048 px).
 * gcc -O2 -Isrc tests/host_clip.c src/pz_world.c -lm -o host_clip && ./host_clip generated/level1_world.bin */
#include "pz_world.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
static float maxabs_x, maxabs_y; static long ntris, nbad;
static void tri(void *u, const float *a, const float *b, const float *c, uint32_t rgb)
{
    (void)u; (void)rgb; const float *P[3] = {a, b, c}; ntris++;
    for (int k = 0; k < 3; k++) {
        float dx = fabsf(P[k][0] - 256.0f), dy = fabsf(P[k][1] - 224.0f);
        if (dx > maxabs_x) maxabs_x = dx; if (dy > maxabs_y) maxabs_y = dy;
        if (dx > 1792.0f || dy > 1792.0f || P[k][2] < 0 || P[k][2] > 16777215.0f) nbad++;
    }
}
int main(int argc, char **argv)
{
    FILE *f = fopen(argc > 1 ? argv[1] : "generated/level1_world.bin", "rb"); if (!f) { perror("open"); return 1; }
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); void *blob = aligned_alloc(128, (n + 127) & ~127L); if (fread(blob, 1, n, f) != (size_t)n) return 1; fclose(f);
    pz_world w; if (pz_world_load(&w, blob, n)) return 1;
    for (int mode = 0; mode < 2; mode++) {   /* mode 0: sin banda de guarda (como antes); 1: con banda */
        maxabs_x = maxabs_y = 0; ntris = nbad = 0; srand(7);
        for (int i = 0; i < 400; i++) {
            /* camaras al azar pegadas a la casa / cerco / suelo */
            pz_cam cam = { 75 + rand() % 3000 / 100.0f, 0.3f + rand() % 300 / 100.0f, 70 + rand() % 3500 / 100.0f, (rand() % 628) / 100.0f, ((rand() % 100) - 50) / 100.0f };
            pz_view v = { .width = 512, .height = 448, .fov_deg = 75.0f, .znear = 0.3f, .zfar = 120.0f, .tri_budget = 100000, .cull_sign = 1, .fog = 0,
                          .zscale = 16777215.0f, .guard = mode ? 2.5f : 1e6f, .outdoors = 0, .min_px = 0.0f, .cur_batch = NULL };
            pz_draw_world(&w, &cam, &v, tri, NULL, NULL);
        }
        printf("%s: %ld triangulos en 400 vistas | mayor desvio desde el centro: x=%.0f px, y=%.0f px | vertices fuera del rango de la GS: %ld\n",
               mode ? "CON banda de guarda " : "SIN banda de guarda ", ntris, maxabs_x, maxabs_y, nbad);
        if (mode == 1 && nbad) { puts("FALLO"); return 1; }
    }
    puts("RESULTADO: todo ok"); return 0;
}
