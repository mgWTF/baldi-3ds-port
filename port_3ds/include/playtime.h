#pragma once

#include "game.h"
#include "nav.h"

namespace bb {

class Items;
class Sweep;

// Playtime (PlaytimeScript.cs) y su minijuego (JumpRopeScript.cs + el salto
// de CameraScript). Se activa con el modo spoop: deambula por los pasillos a
// 15 u/s y, si ve al jugador (<= 80), le persigue a 20 u/s. Al tocarle
// empieza la comba: el jugador no puede moverse y debe saltar 5 veces. Si
// algo le mueve >= 1 unidad (Gotta Sweep, el calcetin...) la comba se corta
// sin mas; con las tijeras, Playtime se pone triste. Luego 15 s sin jugar.
class Playtime {
public:
	void Init();
	// Despues de game.Update(). jumpHeld: InputAction.Jump (A mantenido).
	void Update(float dt, Game& game, const Items& items, const Sweep& sweep,
	            bool playerCollider, bool jumpHeld);

	bool  Present() const { return m_present; }   // gameObject activo
	float X() const { return m_x; }
	float Z() const { return m_z; }
	int   Texture() const;                         // subtextura de billboards.t3x

	// Pantalla JumpRope y CameraScript.jumpHeight (solo con game.jumpRope).
	int   Jumps() const { return m_jumps; }
	int   RopeFrame() const;                       // indice en kRopeFrames, -1 = RopeIdle
	float JumpHeight() const { return m_jumpHeight; }

private:
	void Wander(Game& game);
	void TargetPlayer(Game& game);
	void Disappoint();
	void SetDestination(Game& game, float x, float z);
	void Say(int clip);                // audioDevice.PlayOneShot
	void StopVoices();                 // audioDevice.Stop()
	bool Talking() const;              // audioDevice.isPlaying
	void UpdateJumpRope(float dt, Game& game, bool jumpHeld);

	bool  m_present;
	float m_x, m_z;
	float m_dirX, m_dirZ;      // transform.forward
	float m_speed;             // agent.speed
	float m_velMag;            // agent.velocity.magnitude
	float m_coolDown;
	float m_playCool;
	bool  m_playerSeen;
	bool  m_playerSpotted;
	bool  m_disappointed;
	bool  m_jumpRopeStarted;
	float m_fixedAccum;
	float m_retarget;          // limita los A* persiguiendo al jugador
	float m_destX, m_destZ;
	bool  m_wasInBsoda;
	bool  m_touching;          // OnTriggerEnter del jugador
	float m_animTime;          // Animator 'Sprite' (Playtime.anim)
	NavPath m_path;

	// JumpRopeScript + CameraScript
	bool  m_ropeOn;            // jumpRopeScreen activo (OnEnable)
	float m_frozenX, m_frozenZ;
	int   m_jumps;
	float m_jumpDelay;
	float m_ropePosition;
	bool  m_ropeHit;
	bool  m_jumpStarted;
	float m_ropeAnim;          // tiempo de JumpRope.anim (< 0 = RopeIdle)
	float m_jumpHeight;
	float m_jumpVelocity;

	static const int kVoices = 4;
	unsigned m_voices[kVoices];
	unsigned m_music;          // segundo AudioSource: mus_Playtime en bucle
};

} // namespace bb
