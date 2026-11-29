#pragma once

#include "game.h"
#include "nav.h"

namespace bb {

class Items;
class Sweep;

// Arts and Crafters (CraftersScript.cs + CraftersTriggerScript.cs).
// Se activa con el modo spoop. Los 8 CraftersTrigger le mandan a un destino
// cuando el jugador entra en una zona y a otro (huyendo, visible 3 s) cuando
// sale. Solo se deja ver lejos del jugador. Con 7 cuadernos, si el jugador
// le mira (y le ve), se enfada en 1 s: persigue acelerando y al tocarle
// manda al jugador y a Baldi a sus WarpPoint y desaparece para siempre.
class Crafters {
public:
	void Init();
	// camYaw: para renderer.isVisible (el sprite dentro del campo de vision).
	void Update(float dt, Game& game, const Items& items, const Sweep& sweep,
	            float camYaw, bool playerCollider);

	bool  Active() const { return m_active; }        // gameObject activo
	bool  SpriteVisible() const { return m_active && m_spriteOn; }
	bool  Angry() const { return m_angry; }
	float X() const { return m_x; }
	float Z() const { return m_z; }

private:
	void GiveLocation(Game& game, float x, float z, bool flee);
	void SetDestination(Game& game, float x, float z);
	bool InCameraView(const Game& game, float camYaw) const;

	bool  m_started;
	bool  m_active;
	bool  m_spriteOn;
	bool  m_angry;
	bool  m_gettingAngry;
	float m_anger;
	float m_forceShowTime;
	float m_speed;
	float m_x, m_z;
	float m_destX, m_destZ;    // agent.destination
	float m_retarget;          // limita los A* persiguiendo al jugador
	float m_fixedAccum;
	bool  m_wasInBsoda;
	float m_dirX, m_dirZ;      // transform.forward (direccion de avance)
	unsigned m_triggerInside;  // bit por CraftersTrigger con el jugador dentro
	unsigned m_voice;
	NavPath m_path;
};

} // namespace bb
