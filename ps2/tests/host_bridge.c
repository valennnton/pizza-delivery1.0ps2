/* Prueba del puente C <-> C++ y de los bloqueos de la historia (puerta 'Cube', escalera 'upstairBlocker'), con los datos reales de level1.
 * g++ -std=gnu++11 -c src/story.cpp -Isrc -o story.o && g++ -std=gnu++11 -c src/story_c.cpp -Isrc -o story_c.o
 * gcc -Isrc -Igenerated tests/host_bridge.c src/pz_solids.c -c ... y enlazar con g++ */
#include "story_c.h"
#include "pz_solids.h"
#include "pz_grid.h"
#include "level1_colliders.h"
#include "level1_objects.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
static unsigned char on[LEVEL1_NBOXES]; static pz_solids S; static int fails = 0, last_level_requests = 0; static char last_level[32];
void ps2_set_solid(const char *name, int v) { pz_solids_set(&S, name, v); }
int ps2_floor_height(float x, float z, float y, float *fy) { (void)x; (void)z; (void)y; *fy = 4.9f; return 1; }   /* piso de arriba a 4.9 m */
void ps2_request_level(const char *name) { strncpy(last_level, name, 31); last_level_requests++; }
#define CHECK(c, msg) do { if (c) printf("ok: %s\n", msg); else { printf("FALLO: %s\n", msg); fails++; } } while (0)
static void advance(float s) { for (float t = 0; t < s; t += 0.05f) story_update(0.05f); }
int main(void)
{
    pz_solids_init(&S, level1_boxes, level1_names, on, LEVEL1_NBOXES);
    story_init();
    /* puntos de prueba: justo sobre la lamina de la puerta ('Cube') y en la base de la escalera ('upstairBlocker') */
    float door[3] = { 90.06f, 0.2f, 89.98f }, stair[3] = { 88.10f, 0.2f, 91.13f };
    CHECK(pz_solids_block(&S, door[0], door[1], door[2]), "al empezar la puerta esta cerrada (bloquea)");
    CHECK(pz_solids_block(&S, stair[0], stair[1], stair[2]), "al empezar la escalera esta bloqueada");
    { int zi = -1, mi = -1; for (int i = 0; i < LEVEL1_NBOXES; i++) { if (strstr(level1_names[i], "Zombie")) zi = i; if (strstr(level1_names[i], "MiaStuck")) mi = i; }
      CHECK(zi >= 0 && mi >= 0 && on[zi] == 0 && on[mi] == 0, "las cajas de personajes (Zombie, MiaStuckOnWall) empiezan apagadas"); }
    CHECK(pz_solids_set(&S, "NoExiste", 1) == 0, "un nombre inexistente no rompe nada");

    int script_door = PZ_SCRIPT_DOOROPENCLOSE, script_lobby = PZ_SCRIPT_LOBBYTRIGGER, script_table = PZ_SCRIPT_PLACEPIZZA;
    story_trigger_enter(script_door, 0); advance(13.3f);                       /* el dialogo dura 13 s y ahi arranca la animacion */
    CHECK(pz_solids_block(&S, door[0], door[1], door[2]) && fabsf(story_group_yaw()[LEVEL1_DOOR_GROUP]) < 0.7f, "recien arranca DoorOpen: la hoja casi no giro y la puerta todavia bloquea");
    advance(1.5f);
    CHECK(!pz_solids_block(&S, door[0], door[1], door[2]), "a mitad de la apertura la hoja ya giro > 0.7 rad y deja libre el paso");
    advance(1.0f);
    CHECK(fabsf(story_group_yaw()[LEVEL1_DOOR_GROUP] - (-1.0714f)) < 0.02f, "la puerta termina abierta 60 grados (-1.071 rad)");
    story_trigger_enter(script_lobby, 0); advance(2.5f);
    CHECK(pz_solids_block(&S, door[0], door[1], door[2]) && fabsf(story_group_yaw()[LEVEL1_DOOR_GROUP]) < 0.05f, "al entrar al vestibulo la puerta se cierra detras (DoorClose, 2 s) y bloquea");
    CHECK(strcmp(story_subtitle(), "(Better place the pizza on the table)") == 0, "subtitulo disponible desde C: recordatorio de la pizza");
    story_trigger_enter(script_table, 0); advance(30.5f);          /* dejar la pizza y vivir el horror */
    CHECK(pz_solids_block(&S, stair[0], stair[1], stair[2]), "con la luz cortada la escalera sigue bloqueada hasta tomar la vela");
    story_trigger_enter(script_table, 0);                            /* tomar la vela */
    CHECK(!pz_solids_block(&S, stair[0], stair[1], stair[2]), "al tomar la vela se libera la escalera");
    CHECK(pz_solids_block(&S, door[0], door[1], door[2]), "y la puerta principal sigue cerrada");
    /* --- el cuerpo de Mia: aparece con el disparo y cae al agarrar el celular --- */
    { int gm = level1_obj_group[6];     /* ObjId 6 = CORPSE_OF_MIA */
      { char m[120]; snprintf(m, sizeof m, "Mia aparece colgada de la pared tras el disparo (grupo %d visible)", gm); CHECK(gm != 0 && story_group_on()[gm] == 1, m); }
      CHECK(story_group_dy()[gm] == 0.0f, "y todavia no cayo (desplazamiento 0)");
      story_trigger_enter(PZ_SCRIPT_ROOMTRIGGER, 0); advance(11.5f);        /* ve la pizza abierta */
      story_trigger_enter(PZ_SCRIPT_LOBBYTRIGGER, 0); advance(5.2f);        /* suena el celular */
      story_trigger_enter(PZ_SCRIPT_ATTENDCELL, 0); advance(0.5f);          /* agarra el celular: se activa la gravedad de Mia */
      float d1 = story_group_dy()[gm]; { char m[120]; snprintf(m, sizeof m, "al agarrar el celular Mia empieza a caer (a los 0.5 s lleva %.2f m)", d1); CHECK(d1 < 0.0f && d1 > -2.0f, m); }
      advance(2.0f);
      float d2 = story_group_dy()[gm], expect = 4.9f - level1_group_bbox[gm][1];
      { char m[140]; snprintf(m, sizeof m, "y se detiene al tocar el piso: cayo %.2f m (esperado %.2f m)", -d2, -expect); CHECK(fabsf(d2 - expect) < 0.01f, m); }
      float d3 = d2; advance(2.0f); CHECK(story_group_dy()[gm] == d3, "una vez en el piso no sigue cayendo");
      printf("   (Mia: base en y=%.2f, cae hasta el piso en y=4.90)\n", level1_group_bbox[gm][1]); }
    story_trigger_enter(PZ_SCRIPT_ATTENDPHONE, 0);                   /* sin telefono sonando: no debe pasar nada */
    advance(1.0f); CHECK(last_level_requests == 0, "el telefono no hace nada antes de sonar");
    story_escape(); CHECK(last_level_requests == 1 && strcmp(last_level, "Menu") == 0, "Esc pide cargar 'Menu' a traves del puente");
    printf(fails ? "RESULTADO: %d fallos\n" : "RESULTADO: todo ok\n", fails); return fails != 0;
}
