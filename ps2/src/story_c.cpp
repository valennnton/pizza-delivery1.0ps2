/* story_c.cpp - Anfitrion (StoryHost) para la PS2 + puente C.
 * Efectos con consecuencia real hoy: encender/apagar los grupos de mallas de la historia (pizza, vela, cuerpos, tele...),
 * oscurecer la casa al cortarse la luz, la caida del cuerpo de Mia, los bloqueos de la puerta y de la escalera y el
 * cambio de escena. Los sonidos todavia solo se anuncian por consola. */
#include "story.h"
#include "story_c.h"
#include "level1_objects.h"
#include <stdio.h>
#include <string.h>
#include <new>      /* solo para 'placement new' (no usa biblioteca) */

using namespace pz;

typedef char objcount_matches_generated_header[(LEVEL1_NOBJ == OBJ_COUNT) ? 1 : -1];   /* si falla: regenerar con tools/convert_scene.py */

static const char *const OBJ_NAME[OBJ_COUNT] = {
    "PIZZA_ON_HAND", "PIZZA_BOX", "PIZZA_OPENED", "CANDLE_WITH_PLAYER", "CANDLE_ON_TABLE", "ELECTRICITY", "CORPSE_OF_MIA",
    "MIA_CORPSE", "CORPSE_OF_MAN", "BLOCK1", "MAIN_DOOR", "TV_NOISE", "CELL_PHONE", "MIA_BODY", "LURKER", "JEEP",
    "PIZZA_PIECES", "OPEN_PIZZA" };
static const char *const SND_NAME[] = {
    "PIZZA_PLACE", "SHOT", "CANDLE", "DING_DONG", "DOOR_OPEN", "KNOCK", "DOOR_SHOT", "CELL_RING", "VIBRATION", "DOOR_CLOSE",
    "PHONE_RING", "BUILD_UP", "PSYCHO", "BASS", "CELL_ANSWER", "BODY_FALL", "TURN_AROUND" };

/* ---- estado visual (lo lee el dibujado cada cuadro) ---- */
enum { NG = LEVEL1_NGROUPS + 1 };
static unsigned char g_group_on[NG];
static float g_group_dy[NG], g_group_vy[NG];
static unsigned char g_falling[NG];
static float g_dim = 0.0f, g_fog_far = 0.0f;
static float g_group_yaw[NG], g_group_pivot[NG * 2];
/* puerta principal: animacion DoorOpen/DoorClose (claves de level1_objects.h); g_door_clip: 0 = quieta, 1 = abriendo, 2 = cerrando */
static int g_door_clip = 0; static float g_door_t = 0.0f; static bool g_door_cube_done = false;

/* h_setActive: la historia enciende/apaga un objeto. Cada objeto de la historia es un GRUPO de mallas del nivel
 * (tabla level1_obj_group). Casos especiales: ELECTRICITY son las luces (oscurece/aclara toda la escena) y BLOCK1 es la caja
 * solida 'upstairBlocker' que tapa la escalera. */
static void h_setActive(void *, int obj, int on)
{
    printf("[historia] objeto %s -> %s\n", OBJ_NAME[obj], on ? "ENCENDIDO" : "apagado");
    int g = level1_obj_group[obj];
    if (g) g_group_on[g] = (unsigned char)(on ? 1 : 0);
    if (obj == OBJ_ELECTRICITY) { g_dim = on ? 0.0f : 0.65f; g_fog_far = on ? 0.0f : 40.0f; }
    if (obj == OBJ_BLOCK1) ps2_set_solid("upstairBlocker", on);
}
/* h_play / h_stop: sonidos (todavia sin audio: solo se anuncian). */
static void h_play(void *, int snd, int loop) { printf("[historia] sonido %s%s\n", SND_NAME[snd], loop ? " (en bucle)" : ""); }
static void h_stop(void *, int snd) { printf("[historia] detener sonido %s\n", SND_NAME[snd]); }
/* h_playAnimation: la puerta principal. Arranca la animacion (la hoja gira 60 grados en 2 s). La caja 'Cube' es hija de la hoja: gira
 * con ella, asi que deja de bloquear cuando ya se abrio lo suficiente y vuelve a bloquear al cerrarse (ver door_update). */
static void h_playAnimation(void *, int obj, const char *clip)
{
    printf("[historia] animacion %s de %s\n", clip, OBJ_NAME[obj]);
    if (obj == OBJ_MAIN_DOOR) { g_door_clip = (clip[4] == 'C') ? 2 : 1; g_door_t = 0.0f; g_door_cube_done = false; }
}
/* h_setGravity: Rigidbody.useGravity. Con gravedad activada el grupo empieza a caer (el cuerpo de Mia). */
static void h_setGravity(void *, int obj, int on)
{
    printf("[historia] gravedad de %s -> %s\n", OBJ_NAME[obj], on ? "si" : "no");
    int g = level1_obj_group[obj];
    if (g && on) { g_falling[g] = 1; g_group_vy[g] = 0.0f; }
}
/* h_setVortex: efecto de torbellino de la camara (VortexEffect.angle). Se omite en la PS2 por ahora. */
static void h_setVortex(void *, float angle) { printf("[historia] torbellino angulo=%g (efecto omitido)\n", (double)angle); }
static void h_loadLevel(void *, const char *name) { printf("[historia] CARGAR ESCENA %s\n", name); ps2_request_level(name); }

static StoryHost g_host = { 0, h_setActive, h_play, h_stop, h_playAnimation, h_setGravity, h_setVortex, h_loadLevel };
/* La historia vive en memoria estatica y se construye a mano (sin constructores globales: no dependemos del arranque de C++). */
static char g_storage[sizeof(Story)] __attribute__((aligned(16)));
static Story *g_story = 0;

/* door_update: avanza la animacion de la puerta: interpola entre claves (tiempo, angulo) y gira el grupo. */
static void door_update(float dt)
{
    if (!g_door_clip || LEVEL1_DOOR_GROUP == 0) return;
    const float (*K)[2] = (g_door_clip == 1) ? level1_door_open : level1_door_close;
    g_door_t += dt;
    float t = g_door_t, last = K[LEVEL1_DOOR_NKEYS - 1][0], ang;
    if (t >= last) { ang = K[LEVEL1_DOOR_NKEYS - 1][1]; }
    else { int i = 0; while (i + 1 < LEVEL1_DOOR_NKEYS - 1 && t >= K[i + 1][0]) i++; float u = (t - K[i][0]) / (K[i + 1][0] - K[i][0]); ang = K[i][1] + (K[i + 1][1] - K[i][1]) * u; }
    g_group_yaw[LEVEL1_DOOR_GROUP] = ang;
    float mag = ang < 0 ? -ang : ang;
    if (!g_door_cube_done) {
        if (g_door_clip == 1 && mag > 0.7f) { ps2_set_solid("Cube", 0); g_door_cube_done = true; }   /* abierta lo bastante: se puede pasar */
        if (g_door_clip == 2 && mag < 0.7f) { ps2_set_solid("Cube", 1); g_door_cube_done = true; }   /* casi cerrada: vuelve a bloquear */
    }
    if (t >= last) g_door_clip = 0;
}

/* fall_update: caida de los cuerpos con gravedad (g = 9.81 m/s2): baja el grupo hasta que su base toca el piso que hay debajo. */
static void fall_update(float dt)
{
    for (int g = 1; g < NG; g++) {
        if (!g_falling[g]) continue;
        const float *bb = level1_group_bbox[g];
        g_group_vy[g] += 9.81f * dt;
        g_group_dy[g] -= g_group_vy[g] * dt;
        float cx = (bb[0] + bb[3]) * 0.5f, cz = (bb[2] + bb[5]) * 0.5f, fy;
        if (ps2_floor_height(cx, cz, bb[4] + g_group_dy[g], &fy) && bb[1] + g_group_dy[g] <= fy) {
            g_group_dy[g] = fy - bb[1]; g_falling[g] = 0;
            printf("[historia] el grupo '%s' termino de caer (y base = %.2f)\n", level1_group_name[g], (double)fy);
        }
    }
}

extern "C" {
void story_init(void)
{
    g_story = new (g_storage) Story();
    memcpy(g_group_on, level1_group_on, sizeof g_group_on);
    memset(g_group_dy, 0, sizeof g_group_dy); memset(g_group_vy, 0, sizeof g_group_vy); memset(g_falling, 0, sizeof g_falling);
    g_dim = 0.0f; g_fog_far = 0.0f; g_door_clip = 0;
    memset(g_group_yaw, 0, sizeof g_group_yaw); memset(g_group_pivot, 0, sizeof g_group_pivot);
    if (LEVEL1_DOOR_GROUP) { g_group_pivot[LEVEL1_DOOR_GROUP * 2] = level1_door_pivot[0]; g_group_pivot[LEVEL1_DOOR_GROUP * 2 + 1] = level1_door_pivot[1]; }
    g_story->Start(&g_host);
}
void story_update(float dt)                         { if (g_story) g_story->Update(dt); door_update(dt); fall_update(dt); }
void story_trigger_enter(int script, int who)       { if (g_story) g_story->OnTriggerEnter(script, who); }
void story_trigger_exit(int script, int who)        { if (g_story) g_story->OnTriggerExit(script, who); }
void story_escape(void)                             { if (g_story) g_story->OnEscapePressed(); }
const char *story_subtitle(void)                    { return g_story ? g_story->Subtitle() : ""; }
const unsigned char *story_group_on(void)           { return g_group_on; }
const float *story_group_dy(void)                   { return g_group_dy; }
const float *story_group_yaw(void)                  { return g_group_yaw; }
const float *story_group_pivot(void)                { return g_group_pivot; }
float story_dim(void)                               { return g_dim; }
float story_fog_far(void)                           { return g_fog_far; }
}
