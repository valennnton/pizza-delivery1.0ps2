/* Movimiento del jugador: caminar con rejilla + gravedad + salto. C puro (se prueba en PC con tests/host_jump.c). */
#ifndef PZ_PLAYER_H
#define PZ_PLAYER_H
#include "pz_grid.h"
typedef struct { float x, y, z;       /* y = altura de los PIES */
                 float vy;            /* velocidad vertical (m/s) */
                 int grounded; } pz_player;
typedef struct { float gravity, jump_h, max_fall; } pz_phys;
#define PZ_PHYS_DEFAULT { 10.0f, 1.0f, 20.0f }   /* valores tipicos de CharacterMotor de Unity */
/* devuelve 1 si el punto esta bloqueado por una caja solida (bloqueos de la historia) */
typedef int (*pz_block_fn)(void *user, float x, float feet_y, float z);
void pz_player_spawn(pz_player *p, const pz_grid *g, float x, float z);
/* dx,dz = desplazamiento horizontal de este cuadro; jump = 1 en el cuadro en que se pulsa saltar */
void pz_player_update(pz_player *p, const pz_grid *g, const pz_phys *ph, float dx, float dz, int jump, float dt, pz_block_fn blk, void *user);
#endif
