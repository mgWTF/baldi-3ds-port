#pragma once

#include <3ds.h>
#include <citro3d.h>
#include <tex3ds.h>

#include "door_data.h"
#include "game.h"
#include "vertex.h"

namespace bb {

// Modulo de puertas. La geometria estatica sale de door_data.h; el estado
// (abierta / cerrada / bloqueada) se mantiene aqui y se actualiza por frame.
class Doors {
public:
	void Init();
	void Exit();

	void Update(float dt, Game& game);
	// NPC (aparte de Baldi, que se lee de Game) que abren puertas al pasar
	// (OnTriggerStay con tag "NPC"). Llamar cada frame antes de Update().
	static const int kMaxNpcs = 6;      // 0 = Baldi, 1..5 = otros
	void SetNpc(int slot, bool active, float x, float z);
	// Impide que el jugador atraviese una puerta cerrada o bloqueada.
	// oldX/oldZ son la posicion anterior al movimiento de este frame; se usan
	// para decidir de que lado de la puerta debe salir si el hueco se cierra
	// mientras esta dentro.
	void ResolveCollision(Game& game, float oldX, float oldZ);
	void Interact(Game& game);      // A: abrir puerta normal cercana
	bool UseItem(Game& game);       // B: bloquear puerta amarilla cercana
	// Item 8 (WD-NoSquee): la puerta normal apuntada (<= 10) abre en silencio
	// las 4 proximas veces (DoorScript.SilenceDoor).
	bool SilenceDoor(Game& game);
	// Item 3 (llaves del director): desbloquea y abre la puerta normal
	// apuntada si esta bloqueada (la del despacho, tras una detencion).
	bool UseKey(Game& game);

	// DoorScript.LockDoor(time) de la puerta normal 'door' (la del despacho
	// del director) y su lockTime (texto de la detencion, culpa "escape").
	void  LockDoor(int door, float time);
	float LockTime(int door) const;
	// Puerta mas cercana a (x, z) (para localizar 'officeDoor').
	static int FindDoor(float x, float z);

	// Puertas que cortan el NavMesh (kDoors_count booleanos).
	void NavBlocked(bool* out) const;
	// true si alguna puerta cerrada/bloqueada tapa el segmento (vision de Baldi).
	bool SightBlocked(float x0, float z0, float x1, float z1) const;
	// Estado inicial de todas las puertas (nueva partida tras el game over).
	void ResetState();

	// Dibuja las puertas usando el mismo shader que la escuela. Debe llamarse
	// justo despues de SchoolRender() y antes de los sprites.
	// ambientRed: luz ambiente roja de la final (materiales Diffuse).
	void Render(shaderProgram_s* program, int uProjection, int uModelView,
	            const C3D_Mtx& projection, const C3D_Mtx& view, bool ambientRed = false);

private:
	struct State {
		float openTime;   // >0 mientras la puerta este abierta
		float lockTime;   // >0 mientras la puerta este bloqueada
		bool  locked;
		bool  lockedLook;      // amarillas: material 'locked' (solo LockDoor; las de 2
		                       // cuadernos empiezan bloqueadas con el material normal)
		bool  requirementMet;  // amarillas: 2 cuadernos
		bool  wasNear;         // para sonar solo al entrar en el trigger
		unsigned char npcNear; // bit por NPC dentro del trigger (OnTriggerEnter)
		int   silentOpens;     // WD-NoSquee: aperturas sin ruido restantes
	};

	void OpenNormal(int i);    // DoorScript.OpenDoor() (con su sonido)

	State  m_states[kDoors_count];
	struct Npc { bool active; float x, z; };
	Npc    m_npcs[kMaxNpcs];
	bool   m_needMoreInside[3];  // NeedMoreScript: jugador dentro del trigger
	C3D_Tex m_atlasTex;
	Tex3DS_Texture m_atlasT3x;
	SchoolVertex* m_vbo;
};

} // namespace bb
