/* Texto en pantalla con la tipografia de pixeles (generated/font_ui.h). C puro; dibuja con rectangulos. */
#ifndef PZ_TEXT_H
#define PZ_TEXT_H
#include <stdint.h>
typedef void (*pz_rect_fn)(void *user, float x0, float y0, float x1, float y1, uint32_t rgb);
/* Dibuja un subtitulo: texto centrado en x_center, cortado en lineas por palabras para caber en max_width px,
 * con la ULTIMA linea terminando en y_bottom, sobre un recuadro oscuro. 'scale' agranda cada pixel de la fuente.
 * Devuelve la cantidad de lineas dibujadas (0 si el texto esta vacio). */
int pz_text_subtitle(const char *text, float x_center, float y_bottom, float max_width, int scale,
                     uint32_t text_rgb, uint32_t bar_rgb, pz_rect_fn fn, void *user);
#endif
