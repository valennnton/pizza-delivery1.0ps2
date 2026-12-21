#include "pz_solids.h"
#include "pz_grid.h"      /* PZ_RADIUS */
#include <string.h>
void pz_solids_init(pz_solids *s, const pz_obb *boxes, const char *const *names, unsigned char *on, int n)
{
    s->boxes = boxes; s->names = names; s->on = on; s->n = n;
    for (int i = 0; i < n; i++) on[i] = (strstr(names[i], "Zombie") || strstr(names[i], "Mia")) ? 0 : 1;
}
int pz_solids_set(pz_solids *s, const char *name, int on)
{
    int found = 0;
    for (int i = 0; i < s->n; i++) if (!s->boxes[i].trigger && strcmp(s->names[i], name) == 0) { s->on[i] = on ? 1 : 0; found++; }
    return found;
}
int pz_solids_block(const pz_solids *s, float x, float feet_y, float z)
{
    float p[3] = { x, feet_y + 1.0f, z };
    for (int i = 0; i < s->n; i++) if (s->on[i] && !s->boxes[i].trigger && pz_obb_contains(&s->boxes[i], p, PZ_RADIUS)) return 1;
    return 0;
}
