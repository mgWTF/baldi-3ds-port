#pragma once

#include "constants.h"

// Datos extraidos de School.unity (ver NAVEGACION_Y_GEOMETRIA.md).
// IDs de nodo = indice en AILocationSelectorScript.newLocation[29].
// 0..15 = pasillos, 16..28 = habitaciones.

namespace bb {

struct Waypoint {
	float x, z;
	bool room;
};

struct NavEdgeSeed {
	unsigned char a, b;
};

struct DoorDef {
	float x, z;       // centro en XZ (y=5 en la escena, se ignora para navegacion)
	float sx, sz;     // escala del collider
	float openingDistance;
};

struct SpawnDef {
	const char* name;
	float x, y, z;
};

static const Waypoint kWaypoints[29] = {
	{   5.0f,   5.0f, false }, //  0 AI_WanderPoint (0)
	{-105.0f,   5.0f, false }, //  1
	{-105.0f, 345.0f, false }, //  2
	{ 115.0f, 335.0f, false }, //  3
	{ 115.0f,   5.0f, false }, //  4
	{  65.0f,  15.0f, false }, //  5
	{  65.0f, 135.0f, false }, //  6
	{  45.0f, 135.0f, false }, //  7
	{  -5.0f, 135.0f, false }, //  8
	{ -35.0f, 135.0f, false }, //  9
	{-105.0f, 145.0f, false }, // 10
	{ -95.0f, 245.0f, false }, // 11
	{ -55.0f, 245.0f, false }, // 12
	{ -40.0f, 195.0f, false }, // 13
	{  35.0f, 235.0f, false }, // 14
	{ 115.0f, 185.0f, false }, // 15
	{  75.0f, 165.0f, true  }, // 16 AI_WanderPoint_Room (0)
	{  75.0f, 235.0f, true  }, // 17
	{  75.0f, 305.0f, true  }, // 18
	{  10.0f, 295.0f, true  }, // 19
	{ -80.0f, 295.0f, true  }, // 20
	{-135.0f, 275.0f, true  }, // 21
	{ -65.0f, 165.0f, true  }, // 22
	{ -75.0f,  45.0f, true  }, // 23
	{ -25.0f,  95.0f, true  }, // 24
	{ -25.0f,  30.0f, true  }, // 25
	{  35.0f,  30.0f, true  }, // 26
	{  35.0f, 105.0f, true  }, // 27
	{ -35.0f, 220.0f, true  }  // 28
};

// Grafo provisional: conexiones deducidas de la alineacion de los pasillos y de
// los rectangulos __AIPath_* conocidos. Se refinara con la exportacion completa
// de los 137 rectangulos caminables.
static const NavEdgeSeed kNavEdges[] = {
	{1,10},{10,2},{4,15},{15,3},{5,6},{16,17},{17,18},
	{25,24},{26,27},{9,28},{22,12},{1,0},{0,4},{9,8},
	{8,7},{7,6},{11,12},{14,17},{20,19},{25,26},
	{13,28},{21,20},{23,24},{16,22},{18,19},{5,26},
	{23,1},{7,14},{6,16},{11,2},{12,28},{18,3}
};
static const int kNavEdgeCount = (int)(sizeof(kNavEdges) / sizeof(kNavEdges[0]));

// 15 DoorScript en _DoorOut, todos con openingDistance = 15.
static const DoorDef kDoors[15] = {
	{ -22.5f, 130.0f, 5.0f, 1.0f, 15.0f },
	{ -72.5f,   0.0f, 5.0f, 1.0f, 15.0f },
	{  67.5f,  30.0f, 5.0f, 1.0f, 15.0f },
	{   7.5f,  30.0f, 5.0f, 1.0f, 15.0f },
	{  37.5f, 160.0f, 5.0f, 1.0f, 15.0f },
	{-112.5f,  40.0f, 5.0f, 1.0f, 15.0f },
	{  27.5f, 130.0f, 5.0f, 1.0f, 15.0f },
	{ 117.5f, 300.0f, 5.0f, 1.0f, 15.0f },
	{   7.5f,  20.0f, 5.0f, 1.0f, 15.0f },
	{-102.5f, 270.0f, 5.0f, 1.0f, 15.0f },
	{  37.5f, 230.0f, 5.0f, 1.0f, 15.0f },
	{ 117.5f, 160.0f, 5.0f, 1.0f, 15.0f },
	{-102.5f, 160.0f, 5.0f, 1.0f, 15.0f },
	{ -22.5f, 240.0f, 5.0f, 1.0f, 15.0f },
	{ 117.5f,  90.0f, 5.0f, 1.0f, 15.0f }
};

static const SpawnDef kSpawns[8] = {
	{ "Player",            5.0f, 4.0f,       -5.0f },
	{ "Baldi",             5.0f, 1.617255f, 125.0f },
	{ "Principal",        10.0f, 2.017255f, 170.0f },
	{ "GottaSweep",       80.0f, 2.017255f,  35.0f },
	{ "Playtime",       -105.0f, 2.017255f, 143.3f },
	{ "ArtsAndCrafters",  -5.0f, 2.017255f, 300.0f },
	{ "FirstPrize",      -65.0f, 2.017255f, 195.0f },
	{ "TestEnemy",      -105.0f, 2.017255f,   6.0f }
};

} // namespace bb
