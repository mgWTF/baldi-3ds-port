#pragma once

#include "game.h"
#include "nav.h"

namespace bb {

// Gotta Sweep (SweepScript.cs). Se activa con el modo spoop. Cada 120..180 s
// sale de su armario, recorre pasillos al azar a 50 u/s y vuelve a casa. Su
// trigger (r 6) arrastra al jugador (PlayerScript.sweeping) y a Baldi y al
// calcetin (BsodaEffectScript).
class Sweep {
public:
	void Init();
	// Antes de game.Update(): empuja a Baldi (game.inBsoda) y al jugador.
	// Otros NPC (calcetin, Playtime, 1st Prize), para el "gotta sweep" al
	// tocarles: cada uno aplica su propio arrastre (BsodaEffectScript).
	struct NpcTouch { bool active; float x, z, radius; };
	void Update(float dt, Game& game, const NpcTouch* npcs, int npcCount, bool playerCollider);

	bool  Present() const { return m_present; }   // gameObject activo
	float X() const { return m_x; }
	float Z() const { return m_z; }
	float VX() const { return m_vx; }             // agent.velocity
	float VZ() const { return m_vz; }

private:
	void Wander(Game& game);
	void SetDestination(Game& game, float x, float z);
	void Say(int clip);

	bool  m_present;
	bool  m_active;
	int   m_wanders;
	float m_waitTime;
	float m_coolDown;
	float m_x, m_z;
	float m_vx, m_vz;
	float m_fixedAccum;
	unsigned m_touching;   // bit 0 jugador, 1 Baldi, 2.. otros NPC (OnTriggerEnter)
	unsigned m_voice;
	NavPath m_path;
};

} // namespace bb
