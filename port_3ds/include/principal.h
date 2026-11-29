#pragma once

#include "game.h"
#include "nav.h"

namespace bb {

class Items;
class Sweep;
class Bully;
class Doors;

// Principal of the Thing (PrincipalScript.cs + AudioQueueScript.cs) y las
// partes de PlayerScript que le sirven: culpa "faculty" (FacultyTrigger) y
// "escape" (salir del despacho con la puerta bloqueada).
// Se activa con el modo spoop. Deambula por los 29 puntos; si ve al jugador
// con culpa durante 0.5 s se enfada, le persigue y le dice que regla rompio;
// al tocarle le lleva al despacho y bloquea la puerta 15/30/45/60/99 s. Si
// ve al Bully con culpa va a por el y, al tocarle, el Bully se va.
class Principal {
public:
	void Init();
	// Despues de game.Update(). doors: officeDoor (detencion y escape).
	void Update(float dt, Game& game, const Items& items, const Sweep& sweep,
	            Bully& bully, Doors& doors, bool playerCollider);

	bool  Present() const { return m_present; }
	float X() const { return m_x; }
	float Z() const { return m_z; }
	// DetentionTextScript: segundos que quedan de detencion (0 = ninguna).
	float DetentionTime(const Doors& doors) const;

private:
	void Wander(Game& game);
	void TargetPlayer(Game& game);
	void CorrectPlayer(const Game& game);
	void SetDestination(Game& game, float x, float z);
	void Queue(int clip);                  // AudioQueueScript.QueueAudio
	bool Sees(const Game& game, float tx, float tz) const;

	bool  m_present;
	float m_x, m_z;
	float m_dirX, m_dirZ;
	float m_velMag;
	bool  m_stopped;           // agent.isStopped (tras la detencion)
	bool  m_seesRuleBreak;
	float m_timeSeenRuleBreak;
	bool  m_angry;
	bool  m_inOffice;
	bool  m_bullySeen;
	bool  m_touchingBully;     // para OnTriggerExit del Bully
	float m_coolDown;
	int   m_detentions;
	float m_fixedAccum;
	float m_retarget;
	float m_destX, m_destZ;
	bool  m_wasInBsoda;
	NavPath m_path;
	int   m_officeDoor;        // indice en kDoorEntries

	// PlayerScript: dentro del Office Trigger (OnTriggerExit -> "escape").
	bool  m_playerInOffice;

	// AudioQueueScript (audioDevice: lineal 25..410) y quietAudioDevice
	// (silbato: logaritmico 20..150).
	static const int kQueueMax = 16;
	int      m_queue[kQueueMax];
	int      m_queued;
	unsigned m_voice;
	unsigned m_quiet;
};

} // namespace bb
