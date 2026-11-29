#pragma once

#include "game.h"

namespace bb {

// Colision 2D contra los muros de la escuela. Usa los AABB generados en
// collision_data.h desde los quads "Wall" de School.unity.
class Walls {
public:
	// oldX/oldZ se usan para decidir de que lado del muro salir si el jugador
	// ya estaba dentro del area expandida (teletransporte, por ejemplo).
	static void ResolveCollision(Game& game, float oldX, float oldZ);
	// true si el segmento XZ (x0,z0)-(x1,z1) cruza algun muro solido. Los
	// muros tapan los raycast del original (cuadernos, items, maquinas).
	static bool SegmentBlocked(float x0, float z0, float x1, float z1);

	// Salidas (EntranceScript): desplazamiento en Y de cada una (0 = subida,
	// -10 = bajada con Lower()). Decide que muros de kEntranceBoxes tapan.
	static void  SetEntranceOffset(int entrance, float offset);
	static float EntranceOffset(int entrance);

	// Nivel del final secreto (Secret.unity): sus muros (secret_collision.h)
	// en lugar de los del colegio, y la barrera de su puerta mientras este
	// cerrada.
	static void SetSecretLevel(bool secret);
	static void SetSecretDoorClosed(bool closed);
};

} // namespace bb
