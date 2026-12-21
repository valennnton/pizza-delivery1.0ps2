#include "pz_player.h"
#include <math.h>
void pz_player_spawn(pz_player *p, const pz_grid *g, float x, float z)
{
    p->x = x; p->z = z; p->y = 0.0f; p->vy = 0.0f; p->grounded = 1;
    pz_grid_floor(g, x, z, 0.5f, &p->y);
}
void pz_player_update(pz_player *p, const pz_grid *g, const pz_phys *ph, float dx, float dz, int jump, float dt, pz_block_fn blk, void *user)
{
    /* 1) horizontal: rejilla (paredes, escalones, rampas) y luego cajas solidas, con deslizamiento */
    if (dx != 0.0f || dz != 0.0f) {
        const float tries[3][2] = { {dx, dz}, {dx, 0.0f}, {0.0f, dz} };
        for (int k = 0; k < 3; k++) {
            if (k > 0 && tries[k][0] == 0.0f && tries[k][1] == 0.0f) continue;
            float x = p->x, z = p->z, fy = p->y;
            if (!pz_grid_move(g, &x, &fy, &z, tries[k][0], tries[k][1])) continue;
            if (blk && blk(user, x, p->y, z)) continue;
            p->x = x; p->z = z; break;
        }
    }
    /* 2) vertical */
    float ground = p->y; int has = pz_grid_floor(g, p->x, p->z, p->y, &ground);
    if (!has) ground = p->y - 100.0f;                                   /* sin piso debajo: cae */
    /* apoyado: seguir el piso (sube escalones/rampas y baja escalones de hasta PZ_STEP); en el aire: solo aterriza al tocar el piso */
    int on_ground = p->grounded ? (p->y - ground <= PZ_STEP + 0.001f) : (p->vy <= 0.0f && p->y <= ground + 0.001f);
    if (on_ground && p->vy <= 0.0f) {
        p->y = ground; p->vy = 0.0f; p->grounded = 1;
        if (jump) { p->vy = sqrtf(2.0f * ph->gravity * ph->jump_h); p->grounded = 0; }
    } else {
        p->grounded = 0;
        p->y += p->vy * dt; p->vy -= ph->gravity * dt;
        if (p->vy < -ph->max_fall) p->vy = -ph->max_fall;
        if (p->vy <= 0.0f && p->y <= ground) { p->y = ground; p->vy = 0.0f; p->grounded = 1; }
    }
}
