/* AUTOGENERADO por tools/convert_scene.py (level1). Objetos de la historia = grupos de mallas que se encienden/apagan. */
#ifndef LEVEL1_OBJECTS_H
#define LEVEL1_OBJECTS_H
#define LEVEL1_NOBJ 18      /* = OBJ_COUNT de story.h (mismo orden que ObjId) */
#define LEVEL1_NGROUPS 15
/* ObjId -> grupo de mallas (0 = ese objeto no tiene malla visible en esta escena) */
static const unsigned char level1_obj_group[LEVEL1_NOBJ] = { 1, 2, 3, 4, 5, 6, 7, 7, 8, 9, 15, 10, 11, 7, 12, 13, 14, 3 };
/* estado inicial de cada grupo (1 = visible al empezar) */
static const unsigned char level1_group_on[16] = { 0, 1, 0, 0, 0, 1, 1, 0, 0, 1, 0, 1, 0, 0, 0, 1 };
/* 1 = objeto que lleva el jugador (coordenadas de camara) */
static const unsigned char level1_group_viewmodel[16] = { 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
static const char *const level1_group_name[16] = { "", "pizzabox", "pizzabox", "pizzaOnPlate", "candleWithPlayer", "Candle", "Electricity", "MiaStuckOnWall", "Zombie@t-pose_6", "upstairBlocker", "TVNoise", "CellPhone", "Lurker", "Jeep", "PiecesOfPizza", "Mesh1" };
/* caja de cada grupo: minx,miny,minz,maxx,maxy,maxz (mundo; en la mano: espacio de camara) */
static const float level1_group_bbox[16][6] = { {0,0,0,0,0,0}, {-0.031f,-0.543f,0.194f,0.351f,-0.137f,0.426f}, {95.288f,0.869f,93.920f,95.742f,0.899f,94.375f}, {95.272f,0.869f,93.908f,95.753f,0.912f,94.389f}, {0.085f,-0.579f,0.543f,0.220f,-0.276f,0.673f}, {95.660f,0.872f,94.527f,95.795f,1.175f,94.657f}, {93.648f,1.121f,91.559f,95.233f,1.956f,91.807f}, {90.282f,6.973f,95.830f,90.624f,8.755f,97.545f}, {96.204f,7.759f,92.148f,96.643f,9.560f,93.941f}, {0,0,0,0,0,0}, {93.648f,1.121f,91.556f,95.234f,1.956f,91.804f}, {94.232f,5.340f,98.085f,94.339f,5.356f,98.196f}, {78.821f,-0.045f,87.683f,82.044f,4.431f,90.782f}, {97.163f,-0.095f,12.603f,102.815f,3.911f,23.171f}, {92.798f,0.221f,93.413f,95.719f,0.249f,95.708f}, {89.061f,0.087f,89.742f,90.951f,4.045f,90.418f} };
/* puerta principal: grupo animado (giro alrededor de Y por el pivote); claves = (tiempo s, angulo rad relativo a la puerta cerrada) */
#define LEVEL1_DOOR_GROUP 15
static const float level1_door_pivot[2] = { 89.1213f, 89.7417f };
#define LEVEL1_DOOR_NKEYS 4
static const float level1_door_open[4][2] = { {0.0000f,0.0000f}, {0.8333f,-0.4464f}, {1.6667f,-0.8928f}, {2.0000f,-1.0714f} };
static const float level1_door_close[4][2] = { {0.0000f,-1.0714f}, {0.8333f,-0.6250f}, {1.6667f,-0.1786f}, {2.0000f,0.0000f} };
#endif
