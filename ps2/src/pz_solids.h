/* Cajas solidas "dinamicas" (bloqueos de la historia: puerta, escalera...). C puro. */
#ifndef PZ_SOLIDS_H
#define PZ_SOLIDS_H
#include "pz_collide.h"
typedef struct { const pz_obb *boxes; const char *const *names; unsigned char *on; int n; } pz_solids;
/* todas activas, salvo las cajas de personajes (nombres con "Zombie" o "Mia"), que aun no existen en el mundo */
void pz_solids_init(pz_solids *s, const pz_obb *boxes, const char *const *names, unsigned char *on, int n);
/* enciende/apaga las cajas solidas con ese nombre; devuelve cuantas encontro */
int pz_solids_set(pz_solids *s, const char *name, int on);
/* 1 si un jugador (radio PZ_RADIUS, cuerpo a feet_y+1) en (x,z) choca con alguna caja solida activa */
int pz_solids_block(const pz_solids *s, float x, float feet_y, float z);
#endif
