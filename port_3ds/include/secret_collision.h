#pragma once

// Generado por tools/export_geometry.py desde School.unity. NO EDITAR A MANO.
// 35 muros solidos en planta (AABB XZ, grosor 0 en el original).
// 0 cajas de props: taquillas, mesas, sillas y expendedoras.

#ifndef BB_WALLBOX_DEFINED
#define BB_WALLBOX_DEFINED
struct WallBox {
	float minX, maxX, minZ, maxZ;
};
#endif

static const int kSecretWallBoxes_count = 35;
static const WallBox kSecretWallBoxes[kSecretWallBoxes_count] = {
	{ -0.000f, 0.000f, 50.000f, 60.000f },
	{ 20.000f, 30.000f, 180.000f, 180.000f },
	{ -0.000f, 0.000f, 100.000f, 110.000f },
	{ 30.000f, 30.000f, 170.000f, 180.000f },
	{ -0.000f, 10.000f, 50.000f, 50.000f },
	{ -10.000f, -10.000f, 170.000f, 180.000f },
	{ 10.000f, 10.000f, 100.000f, 110.000f },
	{ -10.000f, -10.000f, 160.000f, 170.000f },
	{ 30.000f, 30.000f, 130.000f, 140.000f },
	{ 10.000f, 10.000f, 110.000f, 120.000f },
	{ 10.000f, 10.000f, 90.000f, 100.000f },
	{ 30.000f, 30.000f, 150.000f, 160.000f },
	{ 10.000f, 10.000f, 50.000f, 60.000f },
	{ -10.000f, -10.000f, 140.000f, 150.000f },
	{ 20.000f, 30.000f, 130.000f, 130.000f },
	{ 0.000f, 10.000f, 180.000f, 180.000f },
	{ 30.000f, 30.000f, 140.000f, 150.000f },
	{ -10.000f, -10.000f, 130.000f, 140.000f },
	{ -10.000f, -10.000f, 150.000f, 160.000f },
	{ 10.000f, 10.000f, 60.000f, 70.000f },
	{ -0.000f, 0.000f, 60.000f, 70.000f },
	{ -0.000f, 0.000f, 70.000f, 80.000f },
	{ -0.000f, 0.000f, 120.000f, 130.000f },
	{ 10.000f, 10.000f, 80.000f, 90.000f },
	{ 10.000f, 10.000f, 120.000f, 130.000f },
	{ -10.000f, 0.000f, 180.000f, 180.000f },
	{ 5.000f, 10.000f, 130.000f, 130.000f },
	{ -0.000f, 0.000f, 80.000f, 90.000f },
	{ -0.000f, 0.000f, 90.000f, 100.000f },
	{ 5.000f, 10.000f, 130.000f, 130.000f },
	{ -0.000f, 0.000f, 110.000f, 120.000f },
	{ -10.000f, 0.000f, 130.000f, 130.000f },
	{ 30.000f, 30.000f, 160.000f, 170.000f },
	{ 10.000f, 10.000f, 70.000f, 80.000f },
	{ 10.000f, 20.000f, 130.000f, 130.000f },
};

static const int kSecretPropBoxes_count = 0;
static const WallBox kSecretPropBoxes[kSecretPropBoxes_count] = {
};

#ifndef BB_ENTRANCEBOX_DEFINED
#define BB_ENTRANCEBOX_DEFINED
struct EntranceBox {
	float minX, maxX, minZ, maxZ;
	float y;          // centro Y con la salida subida
	int   entrance;   // entrance_0..3 (South, West, North, East)
};
#endif

static const int kSecretEntranceBoxes_count = 0;
static const EntranceBox kSecretEntranceBoxes[1] = {
};

// NearExitTriggerScript (AABB en planta y centro Y con la salida subida).
#ifndef BB_NEAREXIT_DEFINED
#define BB_NEAREXIT_DEFINED
struct NearExitDef { int entrance; float minX, maxX, minZ, maxZ, y; };
#endif
static const int kSecretNearExits_count = 0;
static const NearExitDef kSecretNearExits[1] = {
};

// ExitTriggerScript: con 7 cuadernos, Results (o Secret si se fallaron los 7).
static const int kSecretExitTriggers_count = 0;
static const NearExitDef kSecretExitTriggers[1] = {
};
