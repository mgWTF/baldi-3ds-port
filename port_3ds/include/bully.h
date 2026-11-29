#pragma once

#include "game.h"

namespace bb {

// 'Its a Bully' (BullyScript.cs). Se activa con el modo spoop; cada 60..120 s
// aparece quieto en un pasillo y bloquea el paso. Si le tocas te quita un
// item al azar y se va; sin items no te deja pasar.
class Bully {
public:
	void Init();                       // estado inicial (objeto desactivado)
	// Update + FixedUpdate + OnTriggerEnter. playerCollider = false mientras el
	// teletransportador desactiva el collider del jugador (no hay trigger).
	void Update(float dt, Game& game, bool playerCollider);
	// BullyBlocker: caja solida que el jugador no puede atravesar.
	void ResolveCollision(Game& game) const;

	bool  Active() const { return m_active; }
	float X() const { return m_x; }
	float Z() const { return m_z; }
	float Guilt() const { return m_guilt; }   // "bullying" (Principal of the Thing)
	void  Reset();                     // BullyScript.Reset() (tambien el director)

private:
	void Activate(Game& game);
	void Say(int clip);

	bool  m_started;       // Start() ya ejecutado (bully.SetActive(true))
	bool  m_active;
	bool  m_spoken;
	bool  m_playerInside;  // para OnTriggerEnter
	float m_waitTime;
	float m_activeTime;
	float m_guilt;
	float m_x, m_z;
	unsigned m_voice;
};

} // namespace bb
