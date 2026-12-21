/* Prueba en PC de la historia completa: g++ -std=gnu++11 -Isrc -Igenerated tests/host_story.cpp src/story.cpp src/enemy.cpp -lm -o host_story
 * Simula una partida: entra a cada zona en el orden de la historia y avanza el reloj. Verifica efectos y tiempos. */
#include "story.h"
#include "enemy.h"
extern "C" {
#include "level1_colliders.h"
}
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <string>
#include <vector>
using namespace pz;

static std::vector<std::string> g_log; static double g_t = 0; static std::string g_levels; static float g_vortex = -1;
static const char *OBJN[] = {"PIZZA_ON_HAND","PIZZA_BOX","PIZZA_OPENED","CANDLE_WITH_PLAYER","CANDLE_ON_TABLE","ELECTRICITY","CORPSE_OF_MIA","MIA_CORPSE","CORPSE_OF_MAN","BLOCK1","MAIN_DOOR","TV_NOISE","CELL_PHONE","MIA_BODY","LURKER","JEEP","PIZZA_PIECES","OPEN_PIZZA"};
static const char *SNDN[] = {"PIZZA_PLACE","SHOT","CANDLE","DING_DONG","DOOR_OPEN","KNOCK","DOOR_SHOT","CELL_RING","VIBRATION","DOOR_CLOSE","PHONE_RING","BUILD_UP","PSYCHO","BASS","CELL_ANSWER","BODY_FALL","TURN_AROUND"};
static void ev(const char *fmt, const char *a = "", const char *b = "") { char buf[256]; snprintf(buf, sizeof buf, fmt, a, b); char line[300]; snprintf(line, sizeof line, "%6.1f s  %s", g_t, buf); g_log.push_back(line); }
static void h_active(void *, int o, int on) { ev("objeto %s -> %s", OBJN[o], on ? "ENCENDIDO" : "apagado"); }
static void h_play(void *, int s, int loop) { ev(loop ? "sonido %s (en bucle)%s" : "sonido %s%s", SNDN[s], ""); }
static void h_stop(void *, int s) { ev("detener sonido %s%s", SNDN[s], ""); }
static void h_anim(void *, int o, const char *c) { ev("animacion %s de %s", c, OBJN[o]); }
static void h_grav(void *, int o, int on) { ev("gravedad de %s -> %s", OBJN[o], on ? "si" : "no"); }
static void h_vortex(void *, float a) { g_vortex = a; char b[32]; snprintf(b, sizeof b, "%g", a); ev("efecto torbellino angulo=%s%s", b, ""); }
static void h_load(void *, const char *n) { ev("CARGAR ESCENA %s%s", n, ""); g_levels += n; g_levels += " "; }
static StoryHost host = { 0, h_active, h_play, h_stop, h_anim, h_grav, h_vortex, h_load };

static Story S; static int fails = 0;
static std::string lastSub;
static void advance(double sec) { for (double t = 0; t < sec - 1e-9; t += 0.05) { S.Update(0.05f); g_t += 0.05; if (lastSub != S.Subtitle()) { lastSub = S.Subtitle(); if (!lastSub.empty()) ev("SUBTITULO: %s%s", lastSub.c_str()); else ev("(subtitulo borrado)%s%s"); } } }
static void enter(int sc, int who = WHO_PLAYER) { S.OnTriggerEnter(sc, who); if (lastSub != S.Subtitle()) { lastSub = S.Subtitle(); if (!lastSub.empty()) ev("SUBTITULO: %s%s", lastSub.c_str()); else ev("(subtitulo borrado)%s%s"); } }
#define CHECK(c, msg) do { if (c) printf("ok: %s\n", msg); else { printf("FALLO: %s\n", msg); fails++; } } while (0)
static size_t mark() { return g_log.size(); }
static bool since(size_t m, const char *needle) { for (size_t i = m; i < g_log.size(); i++) if (g_log[i].find(needle) != std::string::npos) return true; return false; }

int main()
{
    /* los ids de script deben coincidir con los que genera convert_colliders.py */
    CHECK(PZ_SCRIPT_DOOROPENCLOSE == SCRIPT_DOOROPENCLOSE && PZ_SCRIPT_UPSTAIRMESSAGE == SCRIPT_UPSTAIRMESSAGE && PZ_SCRIPT_SEEENEMY == SCRIPT_SEEENEMY && PZ_SCRIPT_PLACEPIZZA == SCRIPT_PLACEPIZZA &&
          PZ_SCRIPT_LOBBYTRIGGER == SCRIPT_LOBBYTRIGGER && PZ_SCRIPT_CUPBOARDSEARCH == SCRIPT_CUPBOARDSEARCH && PZ_SCRIPT_ATTENDPHONE == SCRIPT_ATTENDPHONE &&
          PZ_SCRIPT_ITSFROMUPSTAIRSMESSAGE == SCRIPT_ITSFROMUPSTAIRSMESSAGE && PZ_SCRIPT_ATTENDCELL == SCRIPT_ATTENDCELL && PZ_SCRIPT_ROOMTRIGGER == SCRIPT_ROOMTRIGGER,
          "los identificadores de script de story.h coinciden con level1_colliders.h");
    S.Start(&host);
    CHECK(!S.doorShut && !S.pizzaKept && !S.callEnded && S.Subtitle()[0] == 0, "al empezar todas las banderas estan en falso y no hay subtitulo");

    /* --- cosas que NO deben pasar antes de tiempo --- */
    size_t m = mark();
    enter(SCRIPT_PLACEPIZZA); enter(SCRIPT_CUPBOARDSEARCH); enter(SCRIPT_ATTENDCELL); enter(SCRIPT_ATTENDPHONE); enter(SCRIPT_ROOMTRIGGER + 0, WHO_ENEMY);
    CHECK(mark() == m && !S.pizzaKept, "mesa, estante, celular y telefono no hacen nada antes de su momento");
    enter(SCRIPT_UPSTAIRMESSAGE); advance(2.5);
    CHECK(since(m, "I shouldn't sneak in!") && S.Subtitle()[0] == 0, "la escalera: '(I shouldn't sneak in!)' 2 s y se borra (todavia hay luz)");

    /* --- 1) puerta principal: timbre y dialogo de entrada --- */
    puts("\n== puerta principal"); g_t = 0; m = mark();
    enter(SCRIPT_DOOROPENCLOSE); advance(4.9);
    CHECK(since(m, "DING_DONG") && S.Subtitle()[0] == 0, "suena el timbre y los primeros 5 s no hay dialogo");
    advance(0.2); CHECK(strcmp(S.Subtitle(), ">Who is it?") == 0, "a los 5 s: '>Who is it?'");
    advance(2.0); CHECK(strcmp(S.Subtitle(), "Pizza delivery!") == 0, "a los 7 s: 'Pizza delivery!'");
    advance(2.0); CHECK(strncmp(S.Subtitle(), ">Oh! Could you please wait inside?", 34) == 0, "a los 9 s: el hombre pide esperar adentro");
    advance(4.2); CHECK(since(m, "animacion DoorOpen de MAIN_DOOR") && since(m, "sonido DOOR_OPEN"), "a los 13 s la puerta se abre (animacion y sonido)");
    size_t m2 = mark(); enter(SCRIPT_DOOROPENCLOSE); CHECK(mark() == m2, "el timbre solo suena una vez");

    /* --- 2) vestibulo: se cierra la puerta --- */
    puts("\n== vestibulo"); m = mark();
    enter(SCRIPT_LOBBYTRIGGER); CHECK(S.doorShut && since(m, "animacion DoorClose") && strcmp(S.Subtitle(), "(Better place the pizza on the table)") == 0, "se cierra la puerta y recuerda dejar la pizza");
    advance(2.1); CHECK(since(m, "sonido DOOR_CLOSE"), "2 s despues suena la puerta al cerrarse");

    /* --- 3) la mesa: la pizza y el horror --- */
    puts("\n== mesa de la pizza"); g_t = 0; m = mark();
    enter(SCRIPT_PLACEPIZZA);
    CHECK(S.pizzaKept && since(m, "PIZZA_ON_HAND -> apagado") && since(m, "PIZZA_BOX -> ENCENDIDO") && since(m, "PIZZA_PLACE"), "deja la pizza: caja encendida y sonido");
    advance(9.9); CHECK(!S.currentGone, "antes de 10 s todavia hay luz");
    advance(0.2); CHECK(S.currentGone && since(m, "ELECTRICITY -> apagado"), "a los 10 s se corta la luz");
    advance(10.0); CHECK(since(m, "CORPSE_OF_MIA -> ENCENDIDO") && since(m, "sonido SHOT"), "a los 20 s aparece el cuerpo de Mia y suena el disparo");
    advance(5.0); CHECK(S.shotsHeared && strcmp(S.Subtitle(), "Mam! Is everything OK up there!?") == 0, "a los 25 s una voz grita 'Mam!...'");
    advance(5.1); CHECK(S.Subtitle()[0] == 0, "a los 30 s se borra el subtitulo");
    enter(SCRIPT_UPSTAIRMESSAGE); CHECK(strcmp(S.Subtitle(), "") == 0, "sin luz, la escalera ya no avisa 'I shouldn't sneak in'");
    m = mark(); enter(SCRIPT_DOOROPENCLOSE); CHECK(strcmp(S.Subtitle(), "(Its too dark...)") == 0, "en la puerta: '(Its too dark...)' hasta tomar la vela");
    m = mark(); enter(SCRIPT_PLACEPIZZA);
    CHECK(S.candleTaken && since(m, "CANDLE_WITH_PLAYER -> ENCENDIDO") && since(m, "BLOCK1 -> apagado") && since(m, "sonido CANDLE"), "segunda vez en la mesa: toma la vela y se quita el bloqueo de la escalera");

    /* --- 4) arriba: la pizza abierta --- */
    puts("\n== habitacion de arriba"); m = mark();
    enter(SCRIPT_ROOMTRIGGER);
    CHECK(S.corpseSeen && since(m, "PIZZA_OPENED -> ENCENDIDO") && since(m, "BUILD_UP"), "ve la pizza abierta y suena la tension");
    advance(4.1); CHECK(strncmp(S.Subtitle(), "HOLY... I GOTTA GET", 19) == 0, "a los 4 s grita 'HOLY...'");
    advance(7.1); CHECK(S.Subtitle()[0] == 0, "a los 11 s se borra");

    /* --- 5) vestibulo otra vez: suena el celular --- */
    puts("\n== el celular"); m = mark();
    enter(SCRIPT_LOBBYTRIGGER); CHECK(S.pizzaOpenedSeen && strncmp(S.Subtitle(), "(THE... PIZZA", 13) == 0, "en el vestibulo: '(THE... PIZZA...!???)'");
    advance(5.1); CHECK(since(m, "CELL_RING (en bucle)") && since(m, "VIBRATION (en bucle)"), "a los 5 s suenan en bucle el tono y la vibracion");
    m = mark(); enter(SCRIPT_ITSFROMUPSTAIRSMESSAGE); advance(3.1); CHECK(since(m, "Its from upstairs") && S.Subtitle()[0] == 0, "'(Its from upstairs!)' 3 s");
    g_t = 0; m = mark(); enter(SCRIPT_ATTENDCELL);
    CHECK(S.mobileTaken && since(m, "detener sonido CELL_RING") && since(m, "MIA_BODY -> si") && since(m, "CELL_PHONE -> apagado"), "toma el celular: se detiene el tono y cae");
    advance(5.1); CHECK(since(m, "CELL_ANSWER") && strcmp(S.Subtitle(), ">Hello?... Annie?...") == 0, "a los 5 s contesta la llamada");
    advance(33.0); CHECK(!S.callEnded, "la llamada dura ~38 s");
    advance(2.2); CHECK(S.callEnded && since(m, "JEEP -> ENCENDIDO"), "al terminar: aparece el 'jeep' y callEnded");

    /* --- 6) la puerta: la charla --- */
    puts("\n== charla en la puerta"); g_t = 0; m = mark();
    enter(SCRIPT_DOOROPENCLOSE);
    CHECK(S.conversationStarted && since(m, "MIA_CORPSE -> apagado") && since(m, "KNOCK") && strcmp(S.Subtitle(), ">Who is this?") == 0, "golpean la puerta y empieza la charla");
    CHECK(!S.conversationOver, "todavia no termino");
    advance(38.9); CHECK(S.conversationOver && strncmp(S.Subtitle(), ">OK. There will be a key upstairs", 33) == 0, "al final dice que hay una llave arriba (conversationOver)");
    advance(7.1); CHECK(S.Subtitle()[0] == 0, "y el subtitulo se borra");

    /* --- 7) el estante --- */
    puts("\n== el estante"); g_t = 0; m = mark();
    enter(SCRIPT_CUPBOARDSEARCH);
    CHECK(S.keySearched && since(m, "JEEP -> apagado") && since(m, "PIZZA_PIECES -> ENCENDIDO") && since(m, "OPEN_PIZZA -> apagado"), "busca la llave: aparecen los trozos de pizza");
    advance(5.1); CHECK(strcmp(S.Subtitle(), "(There is no key in here!)") == 0, "'(There is no key in here!)'");
    advance(7.1);

    /* --- 8) mas disparos --- */
    puts("\n== no hay llave"); g_t = 0; m = mark();
    enter(SCRIPT_DOOROPENCLOSE); CHECK(S.moreShots && strcmp(S.Subtitle(), "Hey! There is no key there!?") == 0, "el hombre grita que no hay llave");
    advance(16.9); CHECK(!since(m, "CORPSE_OF_MAN"), "antes de 17 s no pasa nada mas");
    advance(0.3); CHECK(since(m, "CORPSE_OF_MAN -> ENCENDIDO") && since(m, "DOOR_SHOT"), "a los 17 s: disparo y aparece su cuerpo");
    m = mark(); enter(SCRIPT_ROOMTRIGGER); CHECK(S.guyCorpseSeen && since(m, "PSYCHO"), "arriba: ve el cuerpo del hombre y suena lo psicotico");

    /* --- 9) la tele y el telefono --- */
    puts("\n== tele y telefono"); g_t = 0; m = mark();
    enter(SCRIPT_LOBBYTRIGGER); CHECK(S.tvOn && since(m, "TV_NOISE -> ENCENDIDO"), "en el vestibulo se enciende la tele con ruido");
    advance(14.9); CHECK(!S.telephoneRang, "antes de 15 s no suena el telefono");
    advance(0.3); CHECK(S.telephoneRang && since(m, "PHONE_RING"), "a los 15 s suena el telefono");
    g_t = 0; m = mark(); enter(SCRIPT_ATTENDPHONE);
    CHECK(S.telephoneUsed && since(m, "TV_NOISE -> apagado") && since(m, "detener sonido PHONE_RING") && since(m, "TURN_AROUND") && strcmp(S.Subtitle(), "TURN AROUND...") == 0, "atiende el telefono: 'TURN AROUND...'");
    advance(3.1); CHECK(since(m, "LURKER -> ENCENDIDO"), "a los 3 s aparece el enemigo");
    CHECK(g_levels.empty(), "todavia no cambio de escena");
    advance(2.1); CHECK(g_levels == "Scene2 ", "a los 5 s se carga Scene2 (la persecucion)");
    CHECK(!S.Busy(), "al terminar no queda ninguna secuencia en marcha");

    /* --- 10) persecucion y final --- */
    puts("\n== persecucion y final");
    enter(SCRIPT_SEEENEMY, WHO_ENEMY); CHECK(g_vortex == 220.0f, "el enemigo entra en vista: torbellino 220");
    S.OnTriggerExit(SCRIPT_SEEENEMY, WHO_ENEMY); CHECK(g_vortex == 0.0f, "sale de vista: torbellino 0");
    g_vortex = -1; enter(SCRIPT_SEEENEMY, WHO_PLAYER); CHECK(g_vortex == -1, "el jugador no activa el torbellino");
    enter(SCRIPT_PIZZAPILE); CHECK(g_levels == "Scene2 Scene3 ", "la pila de pizzas carga Scene3 (el final)");
    S.OnEscapePressed(); CHECK(g_levels == "Scene2 Scene3 Menu ", "Esc/Start+Select carga el menu");
    S.StartLoadScene(); advance(3.9); CHECK(g_levels == "Scene2 Scene3 Menu ", "pantalla de carga: a los 4 s todavia espera"); advance(0.3); CHECK(g_levels == "Scene2 Scene3 Menu Scene1 ", "pantalla de carga: carga Scene1");
    S.StartLoadMenu(); advance(5.9); CHECK(g_levels == "Scene2 Scene3 Menu Scene1 ", "pantalla final: espera 6 s"); advance(0.3); CHECK(g_levels == "Scene2 Scene3 Menu Scene1 Menu ", "pantalla final: vuelve al menu");

    /* --- IA del enemigo --- */
    puts("\n== enemigo (enemyFollow)");
    Vec3 player = {0, 0, 0}; Enemy e; Vec3 p0 = {10, 0, 0}, f0 = {0, 0, 1}; e.Awake(p0, f0); e.Start(&player);
    float d0 = 10, minfwd = 2;
    for (int i = 0; i < 600; i++) { e.Update(1.0f / 30.0f); float dx = e.position.x, dz = e.position.z; float d = sqrtf(dx * dx + dz * dz); if (d < d0) d0 = d; (void)minfwd; }
    CHECK(d0 < 0.5f, "el enemigo (a 10 m) alcanza al jugador quieto en menos de 20 s");
    Enemy e2; Vec3 q0 = {0, 0, 30}, g0 = {0, 0, -1};   /* mirando hacia el jugador */ e2.Awake(q0, g0); Vec3 pl2 = {0, 0, 0}; e2.Start(&pl2);
    for (int i = 0; i < 30; i++) e2.Update(1.0f / 30.0f);
    CHECK(fabsf(e2.position.z - (30 - 3.0f)) < 0.05f, "avanza a 3 m/s hacia el jugador (en 1 s recorre 3 m)");
    float len = sqrtf(e2.forward.x * e2.forward.x + e2.forward.y * e2.forward.y + e2.forward.z * e2.forward.z); CHECK(fabsf(len - 1.0f) < 1e-3f, "su direccion se mantiene unitaria");
    Enemy e3; Vec3 r0 = {0, 0, 0}, h0 = {0, 0, 1}; e3.Awake(r0, h0); Vec3 pl3 = {0, 0, -20}; e3.Start(&pl3);      /* jugador justo detras */
    for (int i = 0; i < 60; i++) e3.Update(1.0f / 30.0f);
    CHECK(e3.position.z < 1.5f && e3.forward.z < 0.0f, "si el jugador queda detras, gira (no se queda trabado) y lo persigue");

    FILE *f = fopen("story_timeline.txt", "w"); if (f) { fputs("Linea de tiempo de la prueba (segundos desde el inicio de cada tramo)\n\n", f); for (auto &s : g_log) fprintf(f, "%s\n", s.c_str()); fclose(f); }
    printf(fails ? "\nRESULTADO: %d fallos\n" : "\nRESULTADO: todo ok\n", fails); return fails != 0;
}
