#pragma once

// Generado por tools/export_billboards.py desde School.unity. NO EDITAR A MANO.

// Pickups (PickupScript): el sprite flota como los cuadernos.
struct PickupDef {
	float x, y, z;
	float halfW, halfH;
	int   tex;          // subtextura de billboards.t3x
	int   item;         // ITEM_* (indice de itemNames/itemTextures)
	float radius;       // CapsuleCollider trigger
	bool  active;       // activo al empezar
	bool  reward;       // gc.quarter: aparece tras el 1er cuaderno sin fallos
	bool  randomSpawn;  // QuarterSpawnScript: posicion aleatoria al empezar
};

static const int kPickups_count = 16;
static const PickupDef kPickups[16] = {
	{ -81.000f, 4.000f, 47.000f, 0.640f, 0.640f, 31, 1, 1.50f, true, false, false }, // Pickup_EnergyFlavoredZestyBar
	{ -59.000f, 4.000f, 256.000f, 0.640f, 0.640f, 31, 1, 1.50f, true, false, false }, // Pickup_EnergyFlavoredZestyBar
	{ 75.000f, 4.000f, 93.000f, 0.640f, 0.640f, 57, 2, 1.50f, true, false, false }, // Pickup_YellowDoorLock
	{ 87.000f, 4.000f, 244.000f, 0.640f, 0.640f, 44, 3, 1.50f, true, false, false }, // Pickup_Key
	{ -29.000f, 4.000f, 283.000f, 0.640f, 0.640f, 26, 4, 1.50f, true, false, false }, // Pickup_BSODA
	{ -70.000f, 4.000f, 150.000f, 0.640f, 0.640f, 51, 5, 1.50f, true, false, false }, // Pickup_Quarter
	{ -37.000f, 4.000f, 182.000f, 0.640f, 0.640f, 51, 5, 1.50f, true, false, true }, // Pickup_Quarter
	{ 6.000f, 4.000f, 12.000f, 0.640f, 0.640f, 51, 5, 1.50f, false, true, false }, // Pickup_Quarter
	{ -9.930f, 4.000f, 88.500f, 0.640f, 0.640f, 53, 6, 1.50f, true, false, false }, // Pickup_Tape
	{ -37.000f, 4.000f, 174.000f, 0.640f, 0.640f, 24, 7, 1.50f, true, false, false }, // Pickup_AlarmClock
	{ 87.000f, 4.000f, 228.000f, 0.640f, 0.640f, 56, 8, 1.50f, true, false, false }, // Pickup_WD-3D
	{ 88.000f, 4.000f, 32.000f, 0.640f, 0.640f, 56, 8, 1.50f, true, false, false }, // Pickup_WD-3D
	{ -21.000f, 4.000f, 206.000f, 0.640f, 0.640f, 52, 9, 1.50f, true, false, false }, // Pickup_SafetyScissors
	{ 34.000f, 4.000f, 101.000f, 0.640f, 0.640f, 52, 9, 1.50f, true, false, false }, // Pickup_SafetyScissors
	{ 56.000f, 4.000f, 178.000f, 0.640f, 0.640f, 52, 9, 1.50f, true, false, false }, // Pickup_SafetyScissors
	{ -128.000f, 4.000f, 271.000f, 0.640f, 0.640f, 25, 10, 1.50f, true, false, false }, // Pickup_BigBoots
};

// AILocationSelectorScript.newLocation (Y del suelo).
static const int kWanderPoints_count = 29;
static const float kWanderPoints[29][2] = {
	{ 5.000f, 5.000f },
	{ -105.000f, 5.000f },
	{ -105.000f, 345.000f },
	{ 115.000f, 335.000f },
	{ 115.000f, 5.000f },
	{ 65.000f, 15.000f },
	{ 65.000f, 135.000f },
	{ 45.000f, 135.000f },
	{ -5.000f, 135.000f },
	{ -35.000f, 135.000f },
	{ -105.000f, 145.000f },
	{ -95.000f, 245.000f },
	{ -55.000f, 245.000f },
	{ -40.000f, 195.000f },
	{ 35.000f, 235.000f },
	{ 115.000f, 185.000f },
	{ 75.000f, 165.000f },
	{ 75.000f, 235.000f },
	{ 75.000f, 305.000f },
	{ 10.000f, 295.000f },
	{ -80.000f, 295.000f },
	{ -135.000f, 275.000f },
	{ -65.000f, 165.000f },
	{ -75.000f, 45.000f },
	{ -25.000f, 95.000f },
	{ -25.000f, 30.000f },
	{ 35.000f, 30.000f },
	{ 35.000f, 105.000f },
	{ -35.000f, 220.000f },
};

// Maquinas expendedoras: AABB XZ del BoxCollider (lo que golpea el raycast).
struct VendingDef {
	float x, z;                    // transform.position
	float minX, maxX, minZ, maxZ;
	int   item;                    // 4 = BSODA, 1 = Zesty Bar
};

static const int kVending_count = 3;
static const VendingDef kVending[3] = {
	{ -68.000f, 131.000f, -70.000f, -66.000f, 130.000f, 132.000f, 4 }, // BSODAMachine
	{ -11.000f, 339.000f, -13.000f, -9.000f, 338.000f, 340.000f, 4 }, // BSODAMachine
	{ 60.000f, 211.000f, 58.000f, 62.000f, 210.000f, 212.000f, 1 }, // ZestyMachine
};

// Aparatos con TapePlayerScript: la cinta (radiocasete) o la moneda
// (telefono) los activan -> Baldi no oye nada durante 30 s.
struct DeviceDef {
	float x, z;              // transform (centro de la capsula)
	float sx, sy, sz;        // centro del sprite
	float halfW, halfH;      // sprite abierto
	float closedHalfW, closedHalfH;
	int   texOpen, texClosed;
	float radius;
	int   usedBy;            // ITEM_* que lo activa
};

static const int kDevices_count = 2;
static const DeviceDef kDevices[2] = {
	{ -105.000f, 355.000f, -105.000f, 5.000f, 355.000f, 1.860f, 5.120f, 2.560f, 2.560f, 48, 54, 1.50f, 5 }, // PayPhone
	{ 11.000f, 181.650f, 11.000f, 4.330f, 181.650f, 1.280f, 1.280f, 1.280f, 1.280f, 55, 54, 1.50f, 6 }, // TapePlayer
};

// BSODA_Spray.prefab: trigger esferico r=5, speed 20, 30 s, sprite escala 10.
static const int   kSprayTex = 27;
static const float kSprayHalf = 3.200f;
static const float kSprayRadius = 5.0f;
static const float kSpraySpeed = 20.0f;
// AlarmClockDrop.prefab: Billboard, sprite 128 px a escala 10.
static const int   kAlarmTex = 23;
static const float kAlarmHalf = 6.400f;

// Its a Bully: BullySprite (Billboard, 256 px a escala 4, centrado en
// wanderTarget + 5 en Y), trigger BoxCollider 10x10x10 y BullyBlocker
// (BoxCollider 0.9 a escala 9, solido: corta el paso al jugador).
static const int   kBullyTex = 28;
static const float kBullyHalf = 5.120f;
static const float kBullyY = 5.0f;
static const float kBullyTriggerHalf = 5.0f;
static const float kBullyBlockerHalf = 4.050f;

// Arts and Crafters (CraftersScript): NavMeshAgent speed 30, sprite
// normal / enfadado (Billboard) y los 8 CraftersTrigger (AABB XZ con el
// destino al entrar y el de huida al salir).
static const float kCraftersX = -5.000f, kCraftersZ = 300.000f;
static const float kCraftersSpeed = 30.0f;
static const float kCraftersSpriteY = 5.017f;
static const int   kCraftersTex = 29, kCraftersAngryTex = 30;
static const float kCraftersHalfW = 2.613f, kCraftersHalfH = 4.752f;
static const float kCraftersAngryHalfW = 2.665f, kCraftersAngryHalfH = 5.227f;
static const float kPlayerWarpX = 5.000f, kPlayerWarpZ = 80.000f;   // Player_WarpPoint
static const float kBaldiWarpX = 5.000f, kBaldiWarpZ = 125.000f;     // Baldi_WarpPoint
// Gotta Sweep (SweepScript): armario (origin), NavMeshAgent y trigger.
static const float kSweepX = 80.000f, kSweepZ = 35.000f;
static const float kSweepSpeed = 50.0f;
static const float kSweepRadius = 6.00f;   // CapsuleCollider trigger (escala incluida)
static const float kSweepSpriteY = 5.017f;
static const int   kSweepTex = 35;
static const float kSweepHalfW = 5.120f, kSweepHalfH = 5.120f;
// Playtime (PlaytimeScript): origen, trigger y sprite animado (Playtime.anim:
// clave k a los k/12 s, bucle de 0.5167 s; PlaytimeSad = disappointed).
static const float kPlaytimeX = -105.000f, kPlaytimeZ = 143.300f;
static const float kPlaytimeRadius = 2.00f;   // CapsuleCollider trigger (escala incluida)
static const float kPlaytimeSpriteY = 3.017f;
static const float kPlaytimeHalfW = 3.265f, kPlaytimeHalfH = 2.965f;
static const int   kPlaytimeFrames_count = 7;
static const int   kPlaytimeTex[7] = { 36, 37, 38, 39, 40, 41, 42 };
static const int   kPlaytimeSadTex = 43;
// 1st Prize (FirstPrizeScript): origen, NavMeshAgent (aceleracion), velocidades,
// giro (grados/s), trigger BoxCollider (medio lado, escala incluida) y los 16
// sprites de FirstPrizeSpriteScript (indice = angulo / 22.5).
static const float kPrizeX = -65.000f, kPrizeZ = 195.000f;
static const float kPrizeAccel = 10.0f, kPrizeTurnSpeed = 15.0f;
static const float kPrizeNormSpeed = 5.0f, kPrizeRunSpeed = 100.0f;
static const float kPrizeBoxHalf = 2.50f;
static const float kPrizeSpriteY = 3.617f;
static const float kPrizeHalfW = 5.120f, kPrizeHalfH = 5.120f;
// Principal of the Thing (PrincipalScript): origen, NavMeshAgent, trigger,
// sprite, despacho (Office Trigger), puerta del despacho y WarpPoint.
static const float kPrincipalX = 10.000f, kPrincipalZ = 170.000f;
static const float kPrincipalSpeed = 30.0f;
static const float kPrincipalRadius = 2.00f;   // CapsuleCollider trigger (escala incluida)
static const float kPrincipalSpriteY = 4.017f;
static const int   kPrincipalTex = 50;
static const float kPrincipalHalfW = 2.048f, kPrincipalHalfH = 4.096f;
static const float kOfficeBox[4] = { -7.500f, 27.500f, 142.500f, 187.500f };   // minX, maxX, minZ, maxZ
static const float kOfficeDoorX = 30.000f, kOfficeDoorZ = 162.500f;   // officeDoor (DoorScript)
static const float kPrincipalDetentionX = 10.000f, kPrincipalDetentionZ = 170.000f;
static const float kPlayerDetentionX = 10.000f, kPlayerDetentionZ = 160.000f;
// FacultyTriggerScript: estar dentro da culpa "faculty" (1 s).
static const int   kFacultyBoxes_count = 5;
static const float kFacultyBoxes[5][4] = {
	{ -99.000f, -31.000f, 141.000f, 189.000f },
	{ -99.000f, -51.000f, 11.000f, 79.000f },
	{ -49.000f, -1.000f, 61.000f, 129.000f },
	{ 41.000f, 109.000f, 211.000f, 259.000f },
	{ 71.000f, 109.000f, 61.000f, 119.000f },
};
static const int   kPrizeTex[16] = { 9, 10, 11, 12, 0, 6, 13, 14, 15, 1, 2, 3, 4, 5, 7, 8 };
struct CrafterTriggerDef {
	float minX, maxX, minZ, maxZ;
	float goX, goZ;        // goTarget (OnTriggerEnter)
	float fleeX, fleeZ;    // fleeTarget (OnTriggerExit, forceShowTime 3)
};
static const int kCrafterTriggers_count = 8;
static const CrafterTriggerDef kCrafterTriggers[8] = {
	{ 70.000f, 120.000f, 0.000f, 50.000f, 115.000f, 335.000f, -105.000f, 345.000f }, // CraftersTrigger
	{ 70.000f, 120.000f, 290.000f, 340.000f, 115.000f, 5.000f, -105.000f, 5.000f }, // CraftersTrigger (1)
	{ 30.000f, 60.000f, 290.000f, 340.000f, 45.000f, 135.000f, -105.000f, 145.000f }, // CraftersTrigger (2)
	{ 10.000f, 60.000f, 220.000f, 270.000f, -95.000f, 245.000f, -105.000f, 5.000f }, // CraftersTrigger (3)
	{ -110.000f, -60.000f, 0.000f, 50.000f, -105.000f, 345.000f, 115.000f, 335.000f }, // CraftersTrigger (4)
	{ -130.000f, -80.000f, 310.000f, 360.000f, -105.000f, 5.000f, 115.000f, 5.000f }, // CraftersTrigger (5)
	{ -110.000f, -60.000f, 110.000f, 160.000f, 65.000f, 135.000f, 115.000f, 335.000f }, // CraftersTrigger (6)
	{ 60.000f, 70.000f, 90.000f, 140.000f, -105.000f, 145.000f, -105.000f, 345.000f }, // CraftersTrigger (7)
};

// items_ui.t3x: icono de cada item (0 = Blank), marco ItemSlots y botas.
static const int kItemIcons_count = 12;
static const int kItemSlotsFrameTex = 12;
static const int kBootsUiTex = 13;
