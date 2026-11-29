#pragma once

#include "billboard_data.h"
#include "game.h"
#include "mathgame.h"

namespace bb {

// Reproduccion de NotebookScript.cs + PickupAnimationScript.cs.
class Notebooks {
public:
	void Init();

	// Una vez por frame (Time.frameCount de la animacion de flotar).
	void Tick() { ++m_frame; }

	// Modo endless: reaparece 120 s despues de recogerlo, pero el tiempo
	// solo corre mientras el jugador esta a mas de 60 unidades.
	void Update(float dt, const Game& game);

	// Interact (A): raycast desde el centro de la pantalla. Si golpea un
	// cuaderno (CapsuleCollider trigger) sin un muro delante y esta a menos
	// de openingDistance, lo recoge y abre el You Can Think Pad.
	bool TryCollect(Game& game, MathGame& math);

	bool Up(int i) const { return m_up[i]; }
	// localPosition.y del sprite: sin(frameCount en grados) / 2 + 1.
	float SpriteLift() const;

private:
	bool  m_up[kNotebooks_count];
	float m_respawn[kNotebooks_count];
	unsigned int m_frame;
};

} // namespace bb
