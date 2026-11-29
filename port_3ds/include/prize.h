#pragma once

#include "game.h"
#include "nav.h"

namespace bb {

class Items;
class Sweep;

// 1st Prize (FirstPrizeScript.cs + FirstPrizeSpriteScript.cs). Se activa con
// el modo spoop. Su NavMeshAgent acelera solo 10 u/s^2 y el script corta el
// motor (speed 0) mientras gira hacia el siguiente punto de la ruta a 15
// grados/s, asi que derrapa y se pasa de largo. Deambula a 5 u/s; si ve al
// jugador va a por el a 100 u/s. Si le alcanza a mas de 5 u/s le "abraza":
// el jugador queda pegado 3 unidades delante de el. Las tijeras le hacen
// girar sobre si mismo 15 s.
class Prize {
public:
	void Init();
	// Despues de game.Update().
	void Update(float dt, Game& game, const Items& items, const Sweep& sweep, bool playerCollider);

	// GameControllerScript.UseItem (tijeras): el rayo del centro de la camara
	// toca su BoxCollider antes que un muro.
	bool RayHit(const Game& game) const;
	void GoCrazy() { m_crazyTime = 15.0f; }

	bool  Present() const { return m_present; }
	float X() const { return m_x; }
	float Z() const { return m_z; }
	// FirstPrizeSpriteScript: sprite segun la posicion de la camara.
	int   Texture(float camX, float camZ) const;

private:
	void Wander(Game& game);
	void TargetPlayer(Game& game);
	void SetDestination(Game& game, float x, float z);
	void Say(int clip);
	bool Talking() const;
	void Move(float dt, Game& game);       // NavMeshAgent
	void Integrate(float dt, Game& game);  // pos += velocity * dt sin salir del NavMesh
	bool PlayerInBox(const Game& game) const;

	bool  m_present;
	float m_x, m_z;
	float m_yaw;               // transform.eulerAngles.y (grados)
	float m_vx, m_vz;          // agent.velocity
	float m_speed;             // agent.speed
	float m_currentSpeed;
	float m_coolDown;
	float m_autoBrakeCool;
	bool  m_autoBraking;
	float m_crazyTime;
	bool  m_playerSeen;
	bool  m_hugAnnounced;
	bool  m_touching;          // OnTriggerEnter / Exit del jugador
	float m_hugFailsave;       // PlayerScript.sweepingFailsave
	float m_fixedAccum;
	float m_retarget;
	float m_repath;
	float m_destX, m_destZ;    // agent.destination
	NavPath m_path;

	static const int kVoices = 4;
	unsigned m_voices[kVoices];
	unsigned m_motor;          // motorAudio (1PR_Motor en bucle, pitch = v + 1)
};

} // namespace bb
