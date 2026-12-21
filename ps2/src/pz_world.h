/* Cargador del formato PZW1 (generado por tools/convert_scene.py) + dibujado por callback.
 * C puro: compila igual en PC (tests/host_render.c) y en PS2 (ps2_main.c). */
#ifndef PZ_WORLD_H
#define PZ_WORLD_H
#include <stdint.h>
#include <stddef.h>

typedef struct { int16_t x, y, z, u, v; } pz_vert;
typedef struct { uint16_t w, h; uint32_t off; } pz_tex;
typedef struct { int16_t tex; uint16_t pad; uint32_t firstVert, vertCount, firstIdx, idxCount, color; } pz_batch;
typedef struct { float cx, cy, cz, radius; uint8_t r, g, b; } pz_binfo;

typedef struct {
    float scale;
    uint32_t nTex, nBatch, nVerts, nIdx;
    const pz_tex *tex;
    const pz_batch *batch;
    const pz_vert *verts;
    const uint16_t *idx;
    const uint8_t *texdata;
    pz_binfo *info;          /* calculado al cargar: esfera envolvente + color medio por lote */
} pz_world;

typedef struct { float x, y, z, yaw, pitch; } pz_cam;

typedef struct { int batches_seen, batches_drawn, tris_drawn, tris_clipped, tris_backface; } pz_stats;

/* tri callback: a,b,c = {sx, sy, depth(1/z escalado 0..65535)}; rgb = 0xRRGGBB */
typedef void (*pz_tri_fn)(void *user, const float *a, const float *b, const float *c, uint32_t rgb);

typedef struct {
    int width, height;       /* viewport */
    float fov_deg;           /* campo de vision horizontal */
    float znear, zfar;
    int tri_budget;          /* maximo de triangulos por cuadro */
    int cull_sign;           /* +1/-1: cual orientacion de pantalla es "cara frontal" */
    int fog;                 /* 1 = oscurecer con la distancia */
    float zscale;            /* profundidad = zscale * znear / z  (65535 para Z de 16 bits, 16777215 para 24 bits) */
    float guard;             /* banda de guarda: se recorta a +-guard * mitad de pantalla (la GS solo soporta +-2048 px) */
    int outdoors;            /* 1 = la camara esta afuera: no se dibujan los lotes marcados "invisibles desde afuera" */
    float min_px;            /* no dibujar lotes cuyo radio proyectado sea menor a esto (en pixeles) */
    int *cur_batch;          /* (opcional, para herramientas) recibe el indice del lote que se esta dibujando */
    const unsigned char *group_on;   /* visibilidad de cada grupo de objetos de la historia (indice = id de grupo); NULL = todos visibles */
    const float *group_dy;   /* desplazamiento vertical por grupo (p.ej. el cuerpo que cae); NULL = ninguno */
    const float *group_yaw;  /* giro (radianes, alrededor de Y) por grupo, p.ej. la puerta; NULL = ninguno */
    const float *group_pivot;/* pivote (x,z) de cada grupo, 2 floats por grupo; solo se usa con group_yaw */
    float dim;               /* 0 = normal; 0..1 = oscurece todo (luz cortada: 0.7 = 70% mas oscuro) */
    float fog_far;           /* distancia a la que la niebla oscurece del todo; 0 = usar zfar */
} pz_view;

/* pz_batch.pad: bit 0 = nunca se ve desde afuera; bit 1 = pegado a la camara (vertices en coordenadas de camara);
 * bits 8..15 = grupo de objeto de la historia (0 = escenario fijo). */
#define PZ_BATCH_VIEWMODEL 2
#define PZ_BATCH_GROUP(pad) ((pad) >> 8)
#define PZ_BATCH_HIDDEN_OUTDOORS 1   /* bit 0 de pz_batch.pad: nunca se ve desde afuera (calculado por tests/host_vis.c) */

/* devuelve 0 si ok. 'info' se reserva con malloc. */
int  pz_world_load(pz_world *w, const void *blob, size_t size);
void pz_world_free(pz_world *w);
void pz_draw_world(const pz_world *w, const pz_cam *cam, const pz_view *v, pz_tri_fn fn, void *user, pz_stats *st);

#endif
