/* AUTOGENERADO por tools/convert_scene.py (level4). Objetos de la historia = grupos de mallas que se encienden/apagan. */
#ifndef LEVEL4_OBJECTS_H
#define LEVEL4_OBJECTS_H
#define LEVEL4_NOBJ 18      /* = OBJ_COUNT de story.h (mismo orden que ObjId) */
#define LEVEL4_NGROUPS 0
/* ObjId -> grupo de mallas (0 = ese objeto no tiene malla visible en esta escena) */
static const unsigned char level4_obj_group[LEVEL4_NOBJ] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
/* estado inicial de cada grupo (1 = visible al empezar) */
static const unsigned char level4_group_on[1] = { 0 };
/* 1 = objeto que lleva el jugador (coordenadas de camara) */
static const unsigned char level4_group_viewmodel[1] = { 0 };
static const char *const level4_group_name[1] = { "" };
/* caja de cada grupo: minx,miny,minz,maxx,maxy,maxz (mundo; en la mano: espacio de camara) */
static const float level4_group_bbox[1][6] = { {0,0,0,0,0,0} };
#endif
