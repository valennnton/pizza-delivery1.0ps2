/* AUTOGENERADO por tools/convert_scene.py (level2). Objetos de la historia = grupos de mallas que se encienden/apagan. */
#ifndef LEVEL2_OBJECTS_H
#define LEVEL2_OBJECTS_H
#define LEVEL2_NOBJ 18      /* = OBJ_COUNT de story.h (mismo orden que ObjId) */
#define LEVEL2_NGROUPS 0
/* ObjId -> grupo de mallas (0 = ese objeto no tiene malla visible en esta escena) */
static const unsigned char level2_obj_group[LEVEL2_NOBJ] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
/* estado inicial de cada grupo (1 = visible al empezar) */
static const unsigned char level2_group_on[1] = { 0 };
/* 1 = objeto que lleva el jugador (coordenadas de camara) */
static const unsigned char level2_group_viewmodel[1] = { 0 };
static const char *const level2_group_name[1] = { "" };
/* caja de cada grupo: minx,miny,minz,maxx,maxy,maxz (mundo; en la mano: espacio de camara) */
static const float level2_group_bbox[1][6] = { {0,0,0,0,0,0} };
#endif
