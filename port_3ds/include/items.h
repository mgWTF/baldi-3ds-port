#pragma once

#include "item_data.h"
#include "game.h"
#include "doors.h"
#include "prize.h"

namespace bb {

// Pickups del mapa (PickupScript), uso de items (GameControllerScript.UseItem)
// y los objetos que crean: spray de BSODA, despertador, teletransporte, botas.
class Items {
public:
	static const int kMaxSprays = 4;
	static const int kMaxAlarms = 4;

	struct Spray {          // BSODA_Spray.prefab + BsodaSparyScript
		bool  live;
		float x, z;
		float dirX, dirZ;   // transform.forward (rotacion de la camara al lanzar)
		float yaw;          // orientacion fija del sprite
		float life;         // 30 s
	};
	struct Alarm {          // AlarmClockDrop.prefab + AlarmClockScript
		bool  live;
		float x, y, z;
		float timeLeft;     // 30 s hasta sonar
		float lifeSpan;     // 35 s hasta desaparecer
		bool  rang;
		unsigned voice;     // AudioSource (clocktick en bucle, luego bell)
	};

	// Coloca la moneda de QuarterSpawnScript en un punto aleatorio
	// (newLocation[RoundToInt(Random.Range(1f, 15f))]). Llamar despues de
	// sembrar el generador.
	void Init();

	// Temporizadores: sprays, despertadores, teletransporte y botas. dt ya
	// escalado (0 durante el YCTP).
	void Update(float dt, Game& game);

	// Interact (A): raycast del centro contra las capsulas de los pickups;
	// < 10 unidades y sin muro delante -> CollectItem(id).
	bool TryPickup(Game& game);

	// UseItem (B) con el item del hueco seleccionado. Devuelve true si se
	// ha gastado. Ver items.cpp para el efecto de cada item.
	bool UseSelected(Game& game, Doors& doors, Prize& prize);

	// GameControllerScript.DeactivateLearningGame: estamina a 100 y, si es
	// el primer cuaderno y no se ha fallado nada, aparece la moneda premio.
	void OnLearningEnded(Game& game);

	// Teletransportador en curso: el CharacterController esta desactivado y
	// el jugador no se puede mover.
	bool Teleporting() const { return m_teleportsLeft > 0; }

	// BootAnimation: altura en el canvas del HUD (640x480, centro 0) de la
	// imagen de las botas, o false si no se ve.
	bool BootsImage(float* canvasY) const;

	bool  Up(int i) const { return m_up[i]; }
	float X(int i) const { return m_x[i]; }
	float Z(int i) const { return m_z[i]; }
	bool  DeviceClosed(int i) const { return m_deviceClosed[i]; }
	const Spray& GetSpray(int i) const { return m_sprays[i]; }
	const Alarm& GetAlarm(int i) const { return m_alarms[i]; }

private:
	bool  m_up[kPickups_count];
	float m_x[kPickups_count];
	float m_z[kPickups_count];
	bool  m_deviceClosed[kDevices_count > 0 ? kDevices_count : 1];
	Spray m_sprays[kMaxSprays];
	Alarm m_alarms[kMaxAlarms];

	// Teleporter(): 12..15 saltos, el primero a los 0.2 s y cada intervalo
	// x1.1 respecto al anterior.
	int   m_teleportsLeft;
	float m_teleportBase;
	float m_teleportTimer;

	// BootTimer (15 s) y BootAnimation.
	float m_bootTime;
	float m_bootAnimTime;   // tiempo desde que se usaron (-1 = inactivo)
};

} // namespace bb
