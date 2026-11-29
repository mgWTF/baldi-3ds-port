#pragma once

#include <3ds.h>
#include <citro3d.h>

#include "game.h"

namespace bb {

// TestRoom.unity: la escena que carga el codigo 31718 del YCTP ("THIS IS
// WHERE IT ALL BEGAN"). Una sala de pruebas con la textura "Place the
// holder", dos caras PlaceFace y nada de interfaz:
//   - Player con PlayerMovement (no PlayerScript): anda a 10, corre a 16 con
//     su propia estamina (100, -10/s corriendo, +10/s parado), sin gravedad
//     a y 2 y la camara en el mismo punto (CameraScript_Simple, sin mirar
//     atras).
//   - TestEnemy (AgentTest + NavMeshAgent 3.5/8): si un Raycast llega al
//     jugador va a por el; si no, y va a menos de 1 sin cooldown, vuelve al
//     Cube (su AILocationSelector solo tiene ese destino). Cada vez que lo
//     pide, AmbienceScript tiene 1 entre 98 de sonar Test.wav (2D).
//   - TestClicker: una cara quieta (su ClickableTest esta desactivado).
//   - 1st Prize esta desactivado en la escena.
class TestRoom {
public:
	void Init();
	void Exit();

	void Enter(Game& game);         // posicion y estado iniciales de la escena

	// fwd/str: ejes "Forward" y "Strafe" (-1..1); run: boton "Run".
	void Update(float dt, Game& game, float fwd, float str, bool run);

	void Render(shaderProgram_s* program, int uProjection, int uModelView,
	            const C3D_Mtx& projection, float camX, float camZ, float yaw);

	static float EyeHeight() { return 2.0f; }   // Player.y 2 + offset 0

private:
	void FixedStep(const Game& game);
	void Wander();
	void MoveAgent(float dt);

	float    m_stamina;
	float    m_ex, m_ez;           // TestEnemy (NavMeshAgent)
	float    m_vx, m_vz;
	float    m_destX, m_destZ;
	float    m_coolDown;
	float    m_fixedAcc;
	unsigned m_testVoice;          // audioDevice del Cube (AmbienceScript)
};

} // namespace bb
