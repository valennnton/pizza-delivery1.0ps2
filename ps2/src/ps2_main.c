/* Pizza Delivery PS2 - paso 2: carga level1_world.bin y lo recorre en primera persona.
 *   Stick izq = mover | Stick der = mirar | Arriba/Abajo = +/- triangulos por cuadro | Start = reiniciar | Select = caminar <-> volar | X = saltar
 * ESTADO: sin compilar en PS2 (la logica de mundo/camara SI esta probada en PC: tests/host_render.c).
 * Si GitHub Actions marca errores de API de gsKit/PS2SDK, pegarlos y se corrigen. */
#include <kernel.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <iopcontrol.h>
#include <sbv_patches.h>
#include <libpad.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <gsToolkit.h>
#include "pz_world.h"
#include "pz_grid.h"
#include "pz_player.h"
#include "level1_colliders.h"
#include "level1_spawn.h"
#include "level1_vis.h"
#include "story_c.h"
#include "pz_text.h"
#include "pz_solids.h"
#include <string.h>

extern unsigned char sio2_start[], sio2_end[];
extern unsigned char pad_start[],  pad_end[];
extern unsigned char audsrv_start[], audsrv_end[];
extern unsigned char world_start[], world_end[];
extern unsigned char grid_start[], grid_end[];

#define SCREEN_W 512
#define SCREEN_H 448

static char padbuf[256] __attribute__((aligned(64)));
static GSGLOBAL *gs;

static void init_iop(void)
{
    SifInitRpc(0);
    SifIopReset("", 0);
    while (!SifIopSync()) {}
    SifInitRpc(0);
    sbv_patch_enable_lmb();
    sbv_patch_disable_prefix_check();
    SifExecModuleBuffer(sio2_start, sio2_end - sio2_start, 0, NULL, NULL);
    SifExecModuleBuffer(pad_start,  pad_end  - pad_start,  0, NULL, NULL);
    (void)audsrv_start; (void)audsrv_end;   /* audio: paso posterior */
}

static void init_gs(void)
{
    /* pool grande: cada triangulo gouraud 3D ocupa ~112 bytes de lista GIF */
    gs = gsKit_init_global_custom(2 * 1024 * 1024, 16 * 1024);
    gs->Mode = GS_MODE_NTSC;
    gs->Interlace = GS_INTERLACED;
    gs->Field = GS_FIELD;
    gs->Width = SCREEN_W;
    gs->Height = SCREEN_H;
    gs->PSM = GS_PSM_CT16;
    gs->PSMZ = GS_PSMZ_24;   /* Z de 24 bits: el de 16 bits no distingue superficies a >30 m */
    gs->DoubleBuffering = GS_SETTING_ON;
    gs->ZBuffering = GS_SETTING_ON;
    dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STS_UNSPEC,
                D_CTRL_STD_OFF, D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);
    dmaKit_chan_init(DMA_CHANNEL_GIF);
    gsKit_init_screen(gs);
    gsKit_set_test(gs, GS_ZTEST_ON);
    gsKit_mode_switch(gs, GS_ONESHOT);
}

/* callback de dibujo: un triangulo ya proyectado a pantalla */
static void draw_tri(void *user, const float *a, const float *b, const float *c, uint32_t rgb)
{
    (void)user;
    u64 col = GS_SETREG_RGBAQ((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255, 0x80, 0x00);
    gsKit_prim_triangle_gouraud_3d(gs,
        a[0], a[1], (int)a[2],
        b[0], b[1], (int)b[2],
        c[0], c[1], (int)c[2],
        col, col, col);
}

/* draw_rect: un rectangulo de color liso (lo usa el texto de los subtitulos); z maximo = siempre encima del mundo */
static void draw_rect(void *user, float x0, float y0, float x1, float y1, uint32_t rgb)
{
    (void)user;
    gsKit_prim_sprite(gs, x0, y0, x1, y1, 16777215, GS_SETREG_RGBAQ((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255, 0x80, 0x00));
}

static float dead(int v)   /* stick 0..255 -> -1..1 con zona muerta */
{
    float f = ((int)v - 128) / 128.0f;
    if (f > -0.2f && f < 0.2f) return 0.0f;
    return f;
}

static unsigned char solid_on[LEVEL1_NBOXES];     /* cajas solidas activas (la historia las enciende/apaga) */
static pz_solids solids;
static int solid_block(void *user, float x, float feet_y, float z) { (void)user; return pz_solids_block(&solids, x, feet_y, z); }

/* frame_dt: segundos reales que duro el cuadro anterior. Usa el registro Count del CPU (CP0, 294.912 MHz en la EE).
 * Asi los dialogos y esperas de la historia duran lo mismo aunque los FPS bajen. Limitado a [1/120 s, 0.1 s]. */
static float frame_dt(void)
{
#ifdef _EE
    static unsigned int last = 0; static int have = 0; unsigned int c;
    __asm__ __volatile__("mfc0 %0, $9" : "=r"(c));
    unsigned int d = c - last; last = c;
    if (!have) { have = 1; return 1.0f / 30.0f; }
    float dt = (float)d / 294912000.0f;
    if (dt < 1.0f / 120.0f) dt = 1.0f / 120.0f;
    if (dt > 0.1f) dt = 0.1f;
    return dt;
#else
    return 1.0f / 30.0f;
#endif
}

/* ps2_set_solid: la historia enciende/apaga cajas solidas por nombre (p.ej. la puerta 'Cube' o 'upstairBlocker'). */
void ps2_set_solid(const char *name, int on)
{
    int n = pz_solids_set(&solids, name, on);
    printf("PIZZA: solido '%s' -> %s (%d caja%s)\n", name, on ? "activo" : "libre", n, n == 1 ? "" : "s");
}
/* ps2_floor_height: la historia pregunta por el piso (la caida del cuerpo de Mia) */
static const pz_grid *g_grid_ptr = 0;
int ps2_floor_height(float x, float z, float y, float *floor_y) { return g_grid_ptr ? pz_grid_floor(g_grid_ptr, x, z, y, floor_y) : 0; }

/* ps2_request_level: la historia pide cambiar de escena. Por ahora solo hay level1 en el ELF: se anuncia. */
void ps2_request_level(const char *name) { printf("PIZZA: se pidio cargar '%s' (todavia no esta en el ELF)\n", name); }

int main(void)
{
    init_iop();
    padInit(0);
    padPortOpen(0, 0, padbuf);
    while (padGetState(0, 0) != PAD_STATE_STABLE) {}
    padSetMainMode(0, 0, PAD_MMODE_DUALSHOCK, PAD_MMODE_LOCK);   /* activa sticks analogicos */

    init_gs();

    pz_world world;
    int r = pz_world_load(&world, world_start, (size_t)(world_end - world_start));
    printf("PIZZA: pz_world_load = %d (%u lotes, %u vertices)\n", r, world.nBatch, world.nVerts);

    pz_grid grid;
    r = pz_grid_load(&grid, grid_start, (size_t)(grid_end - grid_start));
    printf("PIZZA: pz_grid_load = %d (%dx%d celdas de %.2f m)\n", r, grid.nx, grid.nz, grid.cs);

    pz_cam cam = { L1_SPAWN_X, L1_SPAWN_Y, L1_SPAWN_Z, L1_SPAWN_YAW, 0.0f };
    pz_view view = { .width = SCREEN_W, .height = SCREEN_H, .fov_deg = 75.0f, .znear = 0.3f, .zfar = 120.0f, .tri_budget = 6000, .cull_sign = 1, .fog = 1,
                     .zscale = 16777215.0f, .guard = 2.5f, .outdoors = 1, .min_px = 1.0f, .cur_batch = NULL };
    float dt = 1.0f / 30.0f;                    /* segundos del cuadro (se mide cada cuadro con frame_dt) */
    const float EYE_H = 1.9f;                   /* altura de ojos sobre el piso (capsula de 2.0 m, camara a +0.91 del centro) */
    g_grid_ptr = &grid;
    pz_player pl; pz_phys phys = PZ_PHYS_DEFAULT;      /* jugador: pies, velocidad vertical, gravedad y salto (pz_player.c) */
    pz_player_spawn(&pl, &grid, cam.x, cam.z);
    cam.y = pl.y + EYE_H;
    int walk = 1;
    static unsigned char trig_in[LEVEL1_NBOXES];   /* 1 = el jugador esta tocando ese trigger */
    pz_solids_init(&solids, level1_boxes, level1_names, solid_on, LEVEL1_NBOXES);   /* las cajas de personajes (Zombie, Mia) aun no existen: no bloquean */
    story_init();                                /* MainScript.Start: banderas de la historia en falso */
    static char last_sub[160];                   /* ultimo subtitulo anunciado */
    unsigned prev_btn = 0; int frame = 0;
    struct padButtonStatus pad;

    for (;;) {
        dt = frame_dt();
        if (padGetState(0, 0) == PAD_STATE_STABLE && padRead(0, 0, &pad)) {
            float mx = dead(pad.ljoy_h), mz = -dead(pad.ljoy_v);
            float lx = dead(pad.rjoy_h), ly = -dead(pad.rjoy_v);
            cam.yaw   += lx * 2.0f * dt;
            cam.pitch += ly * 1.5f * dt;
            if (cam.pitch > 1.2f) cam.pitch = 1.2f;
            if (cam.pitch < -1.2f) cam.pitch = -1.2f;
            float speed = 4.0f * dt;
            float sy = sinf(cam.yaw), cy = cosf(cam.yaw);
            float dx = (sy * mz + cy * mx) * speed;    /* adelante = (sin yaw, cos yaw) en el plano XZ */
            float dz = (cy * mz - sy * mx) * speed;
            unsigned btn = 0xffff ^ pad.btns, pressed = btn & ~prev_btn; prev_btn = btn;
            if (!walk) { cam.x += dx; cam.z += dz; }
            else {
                pz_player_update(&pl, &grid, &phys, dx, dz, (pressed & PAD_CROSS) != 0, dt, solid_block, NULL);   /* X = saltar */
                cam.x = pl.x; cam.z = pl.z;
                cam.y += ((pl.y + EYE_H) - cam.y) * (pl.grounded ? 0.35f : 0.8f);   /* suaviza escalones; sigue rapido el salto */
            }
            if (pressed & PAD_UP)   { view.tri_budget += 1000; printf("PIZZA: presupuesto %d\n", view.tri_budget); }
            if (pressed & PAD_DOWN) { view.tri_budget -= 1000; if (view.tri_budget < 1000) view.tri_budget = 1000; printf("PIZZA: presupuesto %d\n", view.tri_budget); }
            if (pressed & PAD_SELECT) { walk = !walk; printf("PIZZA: modo %s\n", walk ? "caminar" : "volar"); if (walk) { pl.x = cam.x; pl.z = cam.z; pl.vy = 0; pl.grounded = 1; pl.y = cam.y - EYE_H; pz_grid_floor(&grid, pl.x, pl.z, pl.y + 0.5f, &pl.y); } }
            if (pressed & PAD_START) { pz_player_spawn(&pl, &grid, L1_SPAWN_X, L1_SPAWN_Z); cam.x = pl.x; cam.z = pl.z; cam.yaw = L1_SPAWN_YAW; cam.pitch = 0; cam.y = pl.y + EYE_H; }
        }
        /* triggers: se avisa a la historia al ENTRAR y al SALIR de cada zona (como OnTriggerEnter/OnTriggerExit) */
        { float p[3] = { cam.x, (walk ? pl.y : cam.y - EYE_H) + 1.0f, cam.z };
          for (int i = 0; i < LEVEL1_NBOXES; i++) {
              if (!level1_boxes[i].trigger) continue;
              int in = pz_obb_contains(&level1_boxes[i], p, PZ_TRIGGER_PAD);
              if (in && !trig_in[i]) { printf("PIZZA: entro al trigger %d '%s' (script %d)\n", i, level1_names[i], level1_boxes[i].script); story_trigger_enter(level1_boxes[i].script, 0); }
              if (!in && trig_in[i]) story_trigger_exit(level1_boxes[i].script, 0);
              trig_in[i] = (unsigned char)in;
          } }
        story_update(dt);                           /* avanza dialogos, esperas y secuencias */
        { const char *sub = story_subtitle();       /* subtitulo (tambien por consola, util en PCSX2) */
          if (strcmp(sub, last_sub) != 0) { strncpy(last_sub, sub, sizeof last_sub - 1); last_sub[sizeof last_sub - 1] = 0; if (sub[0]) printf("SUBTITULO: %s\n", sub); } }

        view.group_on = story_group_on(); view.group_dy = story_group_dy(); view.group_yaw = story_group_yaw(); view.group_pivot = story_group_pivot(); view.dim = story_dim(); view.fog_far = story_fog_far();
        view.outdoors = !(cam.x >= L1_HOUSE_MIN_X && cam.x <= L1_HOUSE_MAX_X && cam.y >= L1_HOUSE_MIN_Y && cam.y <= L1_HOUSE_MAX_Y && cam.z >= L1_HOUSE_MIN_Z && cam.z <= L1_HOUSE_MAX_Z);
        gsKit_clear(gs, GS_SETREG_RGBAQ(0x0A, 0x0A, 0x14, 0x80, 0x00));
        pz_stats st;
        pz_draw_world(&world, &cam, &view, draw_tri, NULL, &st);
        pz_text_subtitle(story_subtitle(), SCREEN_W / 2, SCREEN_H - 44, SCREEN_W - 56, 2, 0xFFFFFF, 0x000000, draw_rect, NULL);   /* subtitulo de la historia */
        gsKit_queue_exec(gs);
        gsKit_sync_flip(gs);

        if ((++frame % 120) == 0)
            printf("PIZZA: pos %.1f %.1f %.1f | lotes %d/%d | tris %d (recortados %d, traseras %d)\n",
                   cam.x, cam.y, cam.z, st.batches_drawn, st.batches_seen, st.tris_drawn, st.tris_clipped, st.tris_backface);
    }
    return 0;
}
