#pragma once

#include <3ds.h>
#include <citro3d.h>

#include "game.h"

namespace bb {

// Final secreto (Secret.unity): se carga al llegar a la salida con los 7
// cuadernos fallados. Un pasillo, una puerta (DoorScript) y una sala con un
// Baldi quieto y deformado, un platano y "filename2". Al entrar en el trigger
// de filename2 (r 30) suena recording.wav (dos veces a la vez: el objeto y
// su sprite llevan cada uno Script.cs) y, cuando acaba, Application.Quit.
// Sin HUD en pantalla (el canvas del nivel esta en el mundo, lejos) y en
// silencio hasta la grabacion (la musica va a una fuente con volumen 0).
class SecretLevel {
public:
	void Init();                    // atlas y VBO (despues de SchoolInit)
	void Exit();

	void Enter(Game& game);         // jugador en su sitio, puerta cerrada
	void Leave();                   // de vuelta a los muros del colegio

	// A (Interact): abre la puerta si se la apunta a menos de 15.
	void Interact(const Game& game);
	// Puerta (DoorScript) y trigger de filename2. Devuelve true cuando la
	// grabacion ha terminado (Application.Quit).
	bool Update(float dt, const Game& game, bool playerCollider);

	// Escena con el shader de la escuela (mismos uniformes que SchoolRender).
	void Render(shaderProgram_s* program, int uProjection, int uModelView,
	            const C3D_Mtx& projection, float camX, float camZ, float eye, float yaw);

private:
	float    m_openTime;           // DoorScript.openTime
	bool     m_open;
	bool     m_played;
	unsigned m_voices[2];
};

} // namespace bb
