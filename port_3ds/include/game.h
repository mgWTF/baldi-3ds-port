#pragma once

#include "nav.h"
#include "constants.h"

namespace bb {

// GameControllerScript.itemNames (mismo indice que ITEM_*).
const char* ItemName(int id);

float RandFloat(); // LCG propio, sin <random> (ahorro de I-cache)
// Siembra el generador (main.cpp lo llama al arrancar con el reloj de la
// consola) y mezcla entropia extra (p.ej. el tick al abrir un cuaderno).
void SeedRandom(unsigned long long seed);
void MixRandom(unsigned long long entropy);

class Game {
public:
	Game();

	void Init();
	void Update(float dtUnscaled);

	// API que sustituye a las llamadas de GameControllerScript / MathGameScript.
	void GetAngry(float value);
	void GetTempAngry(float value);
	void Hear(float x, float z, int priority);
	void ActivateAntiHearing(float t);
	void ResetGuilt(const char* type, float t);
	void ActivateSpoopMode();
	void ActivateFinaleMode();
	void CollectNotebook();
	// GameControllerScript.CollectItem: primer hueco libre o, si los tres
	// estan ocupados, sustituye el seleccionado.
	void CollectItem(int id);
	void ResetItem();                  // vacia el hueco seleccionado
	void SelectItem(int slot);         // 0..2 (tactil)
	void ExitReached();
	// EntranceScript.Lower()/Raise() de entrance_0..3 (South, West, North,
	// East): bajan/suben 10 u el tramo de la salida (Walls::EntranceOffset).
	// En la final, Lower() pone el poster del mapa en el muro que la tapa.
	void LowerEntrance(int e);
	void RaiseEntrance(int e);
	bool entranceMap[4];
	// GameControllerScript.ActivateLearningGame / DeactivateLearningGame
	// (musica del YCTP, voz del tutor y premio).
	void OnLearningStart();
	void OnLearningEnd();

	// Entrada del jugador. (dx, dz) es la direccion en el mundo con modulo
	// 0..1 (stick analogico); se normaliza como PlayerScript.PlayerMove().
	void SetPlayerMove(float dx, float dz, bool running, float dt);
	// Velocidad real tras resolver colisiones (cc.velocity.magnitude).
	void SetPlayerActualSpeed(float speed) { playerActualSpeed = speed; }

	GameMode mode;
	GameStateId state;
	float timeScale;

	int notebooks;
	int failedNotebooks;
	int exitsReached;
	int item[3];          // inventario: ITEM_* por hueco (0 = vacio)
	int itemSelected;     // hueco seleccionado (0..2)
	bool spoopMode;
	bool finaleMode;
	bool debugMode;

	// Jugador
	float px, pz, yaw;
	float stamina;
	bool  runHeld;
	float playerActualSpeed;
	float guilt;
	const char* guiltType;
	bool sweeping;
	bool hugging;
	bool bootsActive;
	bool jumpRope;        // PlayerScript.jumpRope (minijuego de Playtime)
	bool analogMove;      // PlayerPrefs "AnalogMove" (sensitivityActive)
	int  principalBugFixer;   // PlayerScript: 0 tras una detencion (anula el abrazo de 1st Prize)
	bool ropeCut;         // tijeras durante la comba: Playtime.Disappoint()
	// GameControllerScript.Fliparoo() (codigo 53045009 en el YCTP): el
	// jugador sube a height 6 con la camara girada 180 en Z (offset 0,-1,0,
	// asi que los ojos siguen a 5), fliparoo = 180 invierte transform.right y
	// flipaturn = -1 el giro del raton. Dura lo que dure la escena.
	bool flipped;
	float PlayerY() const { return flipped ? 6.0f : 4.0f; }   // PlayerScript.height
	// MathGameScript: codigo 31718 -> SceneManager.LoadSceneAsync("TestRoom").
	bool testRoomRequested;

	// --- Baldi (BaldiScript) ---------------------------------------------------
	// Inactivo hasta el modo spoop: antes solo se ve el Baldi tutor saludando.
	bool  baldiActive;
	float bx, bz;
	float baldiDirX, baldiDirZ;  // transform.forward (camara del game over)
	float timeToMove;
	float baldiAnger;
	float baldiTempAnger;
	float baldiWait;
	float antiHearingTime;
	bool  antiHearing;
	float timeToAnger;
	float angerRate;
	float coolDown;
	int   currentPriority;
	int   moveFrames;            // FixedUpdate restantes del golpe de regla
	float prevBX, prevBZ;        // 'previous' de Move()
	bool  baldiSeesPlayer;       // 'db': el raycast llega al jugador
	float slapTime;              // tiempo desde el ultimo golpe (animacion)
	// BsodaEffectScript.inBsoda: dentro del spray su velocidad es la del
	// refresco (lo empuja Items) y el golpe de regla no lo mueve.
	bool  inBsoda;
	float tutorTime;             // tiempo de juego (saludo del tutor)

	NavGrid nav;
	NavPath baldiPath;

	// Mundo que Game no conoce (lo fija main.cpp): puertas amarillas que
	// bloquean el NavMesh y puertas que tapan la vision de Baldi.
	const bool* navDoorBlocked;
	bool (*sightBlocked)(void* ctx, float x0, float z0, float x1, float z1);
	void* sightCtx;

	// --- Game over ---------------------------------------------------------------
	// Fase 1: gameOverDelay 0.5 -> 0 (farClipPlane = delay * 400, camara
	// delante de Baldi). Fase 2: pantalla de GameOver.unity (5 s, o 10 s la
	// imagen rara). Luego restartRequested.
	float gameOverDelay;
	float gameOverScreen;        // < 0 mientras dura la fase 1
	int   gameOverImage;         // 0..4, o 5 = imagen rara (99.png)
	bool  restartRequested;

	// --- Audio (voces de bb::Audio, 0 = ninguna) --------------------------------
	unsigned schoolMusic;        // SchoolMusic (mus_School, 2D 0.7, bucle)
	unsigned learnMusic;         // LearnMusic (mus_Learn, 2D 0.7, bucle)
	unsigned tutorVoice;         // TutorBaldi (BAL_Hi al empezar)
	unsigned slapVoice;          // Baldi (BAL_Slap, sigue a Baldi)
	unsigned ambienceVoice;      // AmbienceGenerator (sonidos al deambular)
	unsigned gameOverVoice;      // RandomImage de GameOver.unity (ohno)
	unsigned finaleVoice;        // audioDevice de GameControllerScript con clip (ruidos de la final)
	float    finaleVolume;       // audioDevice.volume (0.8 desde la 2a salida)

	// ExitReached 1: RenderSettings.ambientLight = rojo. Los materiales Diffuse
	// (escuela, puertas) solo conservan el canal rojo; sprites y cielo no.
	bool ambientRed;
	// ExitTriggerScript: 1 = Results, 2 = Secret (los 7 cuadernos fallados).
	int  ending;

	// AmbienceScript.PlayAudio() (lo llama cada GetNewTarget del selector de
	// destinos: Baldi al deambular y el teletransportador).
	void PlayAmbience(float x, float z);

private:
	void StartLevelAudio();
	void UpdateBaldi(float dt);
	void FixedBaldi();
	void MoveBaldi();
	void TargetPlayer();
	void SetDestination(float x, float z);
	void UpdatePlayer(float dt);
	void CheckCollisions(float dt);
	void Wander();
	void UpdateExits();          // NearExitTriggerScript
	bool nearExitInside[4];

	float fixedAccum;            // acumulador de FixedUpdate (50 Hz)
	bool  wasInBsoda;            // para recalcular la ruta al salir del spray
	float retargetTimer;         // limita los A* mientras persigue al jugador
	float destX, destZ;          // ultimo destino pedido (SetDestination)
	unsigned int rng;
};

} // namespace bb
