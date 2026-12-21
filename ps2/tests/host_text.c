/* gcc -O2 -Isrc -Igenerated tests/host_text.c src/pz_text.c -o host_text && ./host_text out.ppm */
#include "pz_text.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#define W 512
#define H 448
static unsigned char img[H][W][3]; static int nrect, offscreen;
static void rect(void *u, float x0, float y0, float x1, float y1, uint32_t rgb)
{
    (void)u; nrect++;
    if (x0 < 0 || y0 < 0 || x1 > W || y1 > H) offscreen++;
    for (int y = (int)fmaxf(0, y0); y < (int)fminf(H, y1); y++) for (int x = (int)fmaxf(0, x0); x < (int)fminf(W, x1); x++) { img[y][x][0] = rgb >> 16; img[y][x][1] = rgb >> 8; img[y][x][2] = rgb; }
}
int main(int argc, char **argv)
{
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { img[y][x][0] = 40 + y / 12; img[y][x][1] = 60 + y / 14; img[y][x][2] = 30; }   /* fondo de ejemplo */
    const char *longest = "LISTEN TO ME YOU ASS!!!! I WANT TO GET THE FUCK OUT OF HERE AND I DON'T KNOW WHAT'S GOING ON";
    int fails = 0;
    nrect = 0; int n1 = pz_text_subtitle("(Better place the pizza on the table)", W / 2, H - 70, W - 40, 2, 0xFFFFFF, 0x000000, rect, NULL);
    printf("subtitulo corto: %d linea(s), %d rectangulos\n", n1, nrect); if (n1 != 1) fails++;
    nrect = 0; offscreen = 0; int n2 = pz_text_subtitle(longest, W / 2, H - 20, W - 40, 2, 0xFFFFFF, 0x000000, rect, NULL);
    printf("subtitulo mas largo del juego (%d caracteres): %d lineas, %d rectangulos, fuera de pantalla: %d\n", (int)strlen(longest), n2, nrect, offscreen);
    if (n2 < 2 || n2 > 4 || offscreen) fails++;
    int n3 = pz_text_subtitle("", W / 2, H - 20, W - 40, 2, 0xFFFFFF, 0x000000, rect, NULL); if (n3 != 0) fails++;
    FILE *f = fopen(argc > 1 ? argv[1] : "text.ppm", "wb"); fprintf(f, "P6\n%d %d\n255\n", W, H); fwrite(img, 1, sizeof img, f); fclose(f);
    printf(fails ? "RESULTADO: %d fallos\n" : "RESULTADO: todo ok\n", fails); return fails != 0;
}
