#include "walls.h"

#include "collision_data.h"
#include "secret_collision.h"
#include "secret_geometry.h"

#include <cmath>

namespace bb {

namespace {

// Interseccion de un segmento 2D (XZ) con un AABB: los muros del original
// tapan el raycast, asi que no se puede coger un cuaderno a traves de ellos.
bool SegmentHitsBox(float x0, float z0, float x1, float z1, const WallBox& b)
{
	float tmin = 0.0f, tmax = 1.0f;
	const float d[2] = { x1 - x0, z1 - z0 };
	const float o[2] = { x0, z0 };
	const float lo[2] = { b.minX - 0.05f, b.minZ - 0.05f };
	const float hi[2] = { b.maxX + 0.05f, b.maxZ + 0.05f };
	for (int a = 0; a < 2; ++a) {
		if (std::fabs(d[a]) < 1e-6f) {
			if (o[a] < lo[a] || o[a] > hi[a]) return false;
		} else {
			float t1 = (lo[a] - o[a]) / d[a];
			float t2 = (hi[a] - o[a]) / d[a];
			if (t1 > t2) { const float t = t1; t1 = t2; t2 = t; }
			if (t1 > tmin) tmin = t1;
			if (t2 < tmax) tmax = t2;
			if (tmin > tmax) return false;
		}
	}
	return true;
}

float s_entranceOffset[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

// Nivel activo: el colegio (School.unity) o el del final secreto.
bool s_secret = false;
bool s_secretDoorClosed = true;

// Muro de una salida que ahora tapa el paso: su centro, desplazado con la
// salida, queda a la altura del jugador (entre el suelo y el techo).
bool EntranceSolid(const EntranceBox& e)
{
	const float y = e.y + s_entranceOffset[e.entrance];
	return y > 0.0f && y < 10.0f;
}

WallBox ToBox(const EntranceBox& e)
{
	WallBox b;
	b.minX = e.minX; b.maxX = e.maxX; b.minZ = e.minZ; b.maxZ = e.maxZ;
	return b;
}

WallBox SecretDoorBox()
{
	WallBox b;
	b.minX = kSecretDoorBox[0]; b.maxX = kSecretDoorBox[1];
	b.minZ = kSecretDoorBox[2]; b.maxZ = kSecretDoorBox[3];
	return b;
}

// Todas las cajas solidas del nivel activo: muros, props, salidas (colegio)
// o la puerta cerrada (nivel secreto). false cuando no quedan mas.
bool NextBox(int& group, int& i, WallBox& out)
{
	for (;;) {
		if (!s_secret) {
			if (group == 0) { if (i < kWallBoxes_count) { out = kWallBoxes[i++]; return true; } group = 1; i = 0; }
			if (group == 1) { if (i < kPropBoxes_count) { out = kPropBoxes[i++]; return true; } group = 2; i = 0; }
			if (group == 2) {
				while (i < kEntranceBoxes_count) {
					const EntranceBox& e = kEntranceBoxes[i++];
					if (EntranceSolid(e)) { out = ToBox(e); return true; }
				}
				return false;
			}
		} else {
			if (group == 0) { if (i < kSecretWallBoxes_count) { out = kSecretWallBoxes[i++]; return true; } group = 1; i = 0; }
			if (group == 1) {
				if (i == 0 && s_secretDoorClosed) { ++i; out = SecretDoorBox(); return true; }
				return false;
			}
		}
		return false;
	}
}

} // namespace

void Walls::SetEntranceOffset(int entrance, float offset)
{
	if (entrance >= 0 && entrance < 4) s_entranceOffset[entrance] = offset;
}

float Walls::EntranceOffset(int entrance)
{
	return (entrance >= 0 && entrance < 4) ? s_entranceOffset[entrance] : 0.0f;
}

void Walls::SetSecretLevel(bool secret)
{
	s_secret = secret;
	s_secretDoorClosed = true;
}

void Walls::SetSecretDoorClosed(bool closed)
{
	s_secretDoorClosed = closed;
}

bool Walls::SegmentBlocked(float x0, float z0, float x1, float z1)
{
	int group = 0, i = 0;
	WallBox b;
	while (NextBox(group, i, b)) {
		if (!s_secret && group == 1) continue;   // los muebles no tapan la vista
		if (SegmentHitsBox(x0, z0, x1, z1, b)) return true;
	}
	return false;
}

void Walls::ResolveCollision(Game& game, float oldX, float oldZ)
{
	const float pad = PLAYER_COLLISION_RADIUS + WALL_COLLISION_HALF_THICK;

	// Dos pasadas para resolver esquinas donde dos cajas se empujan entre si.
	for (int pass = 0; pass < 2; ++pass) {
		int group = 0, i = 0;
		WallBox b;
		while (NextBox(group, i, b)) {
			const float minX = b.minX - pad;
			const float maxX = b.maxX + pad;
			const float minZ = b.minZ - pad;
			const float maxZ = b.maxZ + pad;

			if (game.px <= minX || game.px >= maxX ||
			    game.pz <= minZ || game.pz >= maxZ)
				continue;

			const float dLeft  = game.px - minX;
			const float dRight = maxX - game.px;
			const float dBack  = game.pz - minZ;
			const float dFront = maxZ - game.pz;

			int face = 0;               // 0=minX, 1=maxX, 2=minZ, 3=maxZ
			float pen = dLeft;
			if (dRight < pen) { face = 1; pen = dRight; }
			if (dBack  < pen) { face = 2; pen = dBack;  }
			if (dFront < pen) { face = 3; pen = dFront; }

			// En empates, elegir el lado por el que vino el jugador.
			const float cx = (minX + maxX) * 0.5f;
			const float cz = (minZ + maxZ) * 0.5f;
			if (face == 0 || face == 1) {
				if (std::fabs(dLeft - dRight) < 0.05f)
					face = (oldX < cx) ? 0 : 1;
			} else {
				if (std::fabs(dBack - dFront) < 0.05f)
					face = (oldZ < cz) ? 2 : 3;
			}

			switch (face) {
			case 0: game.px = minX; break;
			case 1: game.px = maxX; break;
			case 2: game.pz = minZ; break;
			default: game.pz = maxZ; break;
			}
		}
	}
}

} // namespace bb
