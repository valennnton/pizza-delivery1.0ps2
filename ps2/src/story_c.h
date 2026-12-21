/* story_c.h - Puente C <-> C++ entre el motor (ps2_main.c) y la historia (story.cpp). */
#ifndef PZ_STORY_C_H
#define PZ_STORY_C_H
#ifdef __cplusplus
extern "C" {
#endif

/* ---- lo que ofrece la historia al motor ---- */
void story_init(void);                              /* MainScript.Start */
void story_update(float dt);                        /* avanza las secuencias 'dt' segundos reales */
void story_trigger_enter(int script, int who);      /* who: 0 = jugador, 1 = enemigo */
void story_trigger_exit(int script, int who);
void story_escape(void);                            /* escape.Update */
const char *story_subtitle(void);                   /* texto del subtitulo ("" = ninguno) */

/* ---- estado visual que la historia le deja al dibujado ---- */
const unsigned char *story_group_on(void);          /* visibilidad de cada grupo de mallas (pz_view.group_on) */
const float *story_group_dy(void);                  /* desplazamiento vertical por grupo (pz_view.group_dy) */
const float *story_group_yaw(void);                 /* giro por grupo (pz_view.group_yaw): la puerta */
const float *story_group_pivot(void);               /* pivote por grupo (pz_view.group_pivot) */
float story_dim(void);                              /* oscuridad (pz_view.dim): sube al cortarse la luz */
float story_fog_far(void);                          /* distancia de niebla (pz_view.fog_far); 0 = normal */

/* ---- lo que el motor (ps2_main.c) debe implementar para la historia ---- */
void ps2_set_solid(const char *name, int on);       /* enciende/apaga una caja solida por su nombre (puerta, escalera...) */
void ps2_request_level(const char *name);           /* Application.LoadLevel("Scene2") */
int ps2_floor_height(float x, float z, float y, float *floor_y);   /* piso mas alto por debajo de y en (x,z); 1 si hay */

#ifdef __cplusplus
}
#endif
#endif
