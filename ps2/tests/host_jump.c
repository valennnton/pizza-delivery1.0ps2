/* gcc -O2 -Isrc -Igenerated tests/host_jump.c src/pz_player.c src/pz_grid.c -lm -o host_jump && ./host_jump generated/level1_grid.bin */
#include "pz_player.h"
#include "level1_spawn.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
static int fails = 0;
#define CHECK(c, ...) do { if (c) printf("ok: "); else { printf("FALLO: "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)
int main(int argc, char **argv)
{
    FILE *f = fopen(argc > 1 ? argv[1] : "generated/level1_grid.bin", "rb"); if (!f) { perror("open"); return 1; }
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); void *b = malloc(n); if (fread(b, 1, n, f) != (size_t)n) return 1; fclose(f);
    pz_grid G; if (pz_grid_load(&G, b, n)) return 1; pz_phys ph = PZ_PHYS_DEFAULT; const float dt = 1.0f / 30.0f;
    /* 1) salto en el punto de inicio */
    pz_player p; pz_player_spawn(&p, &G, L1_SPAWN_X, L1_SPAWN_Z); float y0 = p.y, top = y0; int frames = 0, air = 0;
    pz_player_update(&p, &G, &ph, 0, 0, 1, dt, NULL, NULL);
    for (int i = 0; i < 90; i++) { pz_player_update(&p, &G, &ph, 0, 0, 0, dt, NULL, NULL); if (p.y > top) top = p.y; frames++; if (!p.grounded) air++; if (p.grounded && i > 3) break; }
    CHECK(top - y0 > 0.85f && top - y0 < 1.15f, "el salto sube %.2f m (objetivo 1.0 m)", top - y0);
    CHECK(p.grounded && fabsf(p.y - y0) < 0.01f, "vuelve al piso tras %d cuadros (%.2f s en el aire)", frames, air * dt);
    /* 2) no se puede saltar en el aire (doble salto) */
    pz_player_spawn(&p, &G, L1_SPAWN_X, L1_SPAWN_Z); pz_player_update(&p, &G, &ph, 0, 0, 1, dt, NULL, NULL); float top2 = p.y;
    for (int i = 0; i < 90; i++) { pz_player_update(&p, &G, &ph, 0, 0, 1, dt, NULL, NULL); if (p.y > top2) top2 = p.y; if (p.grounded && i > 3) break; }
    CHECK(top2 - y0 < 1.15f, "no hay doble salto en el aire (maximo %.2f m manteniendo el boton)", top2 - y0);
    /* 3) subir la rampa de la escalera caminando a 4 m/s: no debe contar como caida */
    pz_player_spawn(&p, &G, 79.6f, 97.3f); float sy = p.y; int airborne_frames = 0, steps = 0;
    for (int i = 0; i < 120; i++) { pz_player_update(&p, &G, &ph, 4.0f * dt, 0, 0, dt, NULL, NULL); steps++; if (!p.grounded) airborne_frames++; }
    printf("   (inicio y=%.2f en x=79.6; tras %d cuadros: x=%.2f y=%.2f)\n", sy, steps, p.x, p.y);
    CHECK(p.y > 3.5f, "subiendo por la rampa llega arriba (y=%.2f)", p.y);
    CHECK(airborne_frames <= 2, "subir la rampa no cuenta como caer (%d cuadros en el aire)", airborne_frames);
    /* 4) bajar la rampa */
    int air_down = 0; float top_y = p.y;
    for (int i = 0; i < 160; i++) { pz_player_update(&p, &G, &ph, -4.0f * dt, 0, 0, dt, NULL, NULL); if (!p.grounded) air_down++; }
    CHECK(p.y < top_y - 3.0f, "bajando vuelve al piso de abajo (y=%.2f)", p.y);
    CHECK(air_down <= 6, "bajar la rampa no se siente como caida libre (%d cuadros en el aire)", air_down);
    printf(fails ? "RESULTADO: %d fallos\n" : "RESULTADO: todo ok\n", fails); return fails != 0;
}
