#pragma once

// Constantes extraidas de GameControllerScript.cs, BaldiScript.cs,
// PlayerScript.cs y de la escena School.unity (bloques &21218, &21229, &21340).
// Todos los valores marcados como "serialized" son los reales del juego original.

namespace bb {

// ---------------------------------------------------------------- modo / estados
enum GameMode { MODE_STORY = 0, MODE_ENDLESS = 1 };

enum GameStateId {
	GS_SCHOOL = 0,   // partida en curso
	GS_LEARNING,     // minijuego de mate (timeScale = 0)
	GS_PAUSED,
	GS_GAMEOVER,
	GS_FINALE,
	GS_RESULTS
};

// ---------------------------------------------------------------- items (IDs del juego)
enum ItemId {
	ITEM_NONE = 0,
	ITEM_ZESTY_BAR = 1,
	ITEM_YELLOW_DOOR_LOCK = 2,
	ITEM_PRINCIPAL_KEYS = 3,
	ITEM_BSODA = 4,
	ITEM_QUARTER = 5,
	ITEM_ANTI_HEARING_TAPE = 6,
	ITEM_ALARM_CLOCK = 7,
	ITEM_WD_NOSQUEE = 8,
	ITEM_SCISSORS = 9,
	ITEM_BOOTS = 10,
	ITEM_TELEPORTER = 11
};

const int INVENTORY_SLOTS = 3;

// ---------------------------------------------------------------- Baldi (serialized)
const float BALDI_BASE_TIME        = 3.0f;
const float BALDI_SPEED            = 75.0f;    // solo durante los 10 FixedUpdate del golpe
const float BALDI_SPEED_SCALE      = 0.65f;
const float BALDI_VIBRATION_DIST   = 50.0f;
const float BALDI_ANGER_RATE       = 0.01f;
const float BALDI_ANGER_RATE_RATE  = 0.00025f;
const float BALDI_ANGER_FREQUENCY  = 1.0f;     // segundos
const float BALDI_MIN_ANGER        = 0.5f;
const float BALDI_TEMP_ANGER_DECAY = 0.02f;    // por segundo
const int   BALDI_MOVE_FRAMES      = 10;       // rafaga de FixedUpdate
const int   BALDI_VISION_MASK      = 769;      // 0x301 = layers 0, 8, 9

// baldiWait = -3*a/(a + 2/scale) + 3
inline float BaldiWaitForAnger(float anger)
{
	return -3.0f * anger / (anger + 2.0f / BALDI_SPEED_SCALE) + 3.0f;
}

const float BALDI_SNAP_DISTANCE = 0.5f; // tolerancia para alcanzar un waypoint

// ---------------------------------------------------------------- Player (serialized)
const float PLAYER_WALK_SPEED   = 10.0f;
const float PLAYER_RUN_SPEED    = 16.0f;
const float PLAYER_SLOW_SPEED   = 4.0f;   // declarado pero no usado en PlayerScript
const float PLAYER_MAX_STAMINA  = 100.0f;
const float PLAYER_STAMINA_RATE = 10.0f;  // por segundo (drenaje y recuperacion)
const float PLAYER_MIN_STAMINA  = -5.0f;
const float PLAYER_SENSITIVITY  = 1.0f;
const float PLAYER_FAILSAFE     = 1.0f;   // sweepingFailsave / huggingFailsave

// Colision 2D del jugador con muros y puertas. CharacterController del
// Player en School.unity: m_Radius 2, m_SkinWidth 0.08 (los muros son quads
// de grosor 0). Con 1.2 el jugador se pegaba a los muros y la camara los
// atravesaba.
const float PLAYER_COLLISION_RADIUS = 2.0f;
const float WALL_COLLISION_HALF_THICK = 0.08f;

// Camara: Main Camera de School.unity -> field of view 60 (vertical en Unity),
// near clip 0.3. Mtx_PerspTilt recibe el FOV del eje corto de la pantalla
// (el vertical de la pantalla alta, que esta girada 90 grados).
const float CAMERA_FOV_VERTICAL_DEG = 60.0f;
const float CAMERA_NEAR = 0.3f;
// Altura de los ojos. Main Camera es HIJA de Player (localPosition.y 0.25)
// y Player tiene y = 4 y scale.y = 4: camara en 4 + 0.25*4 = 5. CameraScript
// guarda ese offset (0, 1, 0) en Start() y lo reaplica en LateUpdate.
const float CAMERA_EYE_HEIGHT = 5.0f;

// Giro en 3DS (en el original es el raton). Velocidad maxima y rampa de
// aceleracion para poder hacer ajustes finos con toques cortos.
const float PLAYER_TURN_SPEED     = 2.6f;  // rad/s (~150 grados/s)
const float PLAYER_TURN_ACCEL     = 14.0f; // rad/s^2 hasta la velocidad maxima
const float PAD_DEADZONE          = 18.0f; // unidades del circle pad (max ~156)
const float PAD_MAX               = 150.0f;
const float DOOR_COLLISION_HALF_THICK = 0.6f;

// ---------------------------------------------------------------- reglas globales
const int   NOTEBOOKS_TO_WIN   = 7;
const float GAME_OVER_DELAY     = 0.5f;
const float GAME_OVER_FADE_TIME = 1.0f;
const float FAR_CLIP_SCALE      = 400.0f;

// ---------------------------------------------------------------- prioridades de oido
// Regla: gana la mayor; empate gana el nuevo. Se resetea a 0 en cada Wander().
const int NOISE_DOOR         = 1;
const int NOISE_TAPE         = 4;
const int NOISE_BAD_MATH     = 7;
const int NOISE_DETENTION    = 8;
const int NOISE_ALARM        = 8;
const int NOISE_NEAR_EXIT    = 8;

// ---------------------------------------------------------------- duraciones de items
const float ZESTY_STAMINA_MULT     = 2.0f;  // stamina = maxStamina * 2
const float DOOR_LOCK_TIME         = 15.0f;
const float ANTI_HEARING_TIME      = 30.0f;
const float BOOTS_TIME             = 15.0f;
const float ITEM_RAY_DISTANCE      = 10.0f;
const float TELEPORTER_BASE_TIME   = 0.2f;
const float TELEPORTER_INCREASE    = 1.1f;
const int   TELEPORTER_MIN_JUMPS   = 12;
const int   TELEPORTER_MAX_JUMPS   = 16;

// ---------------------------------------------------------------- culpa (Principal)
// "running" 0.1s | "faculty" 1s | "drink" 1s | "escape" door.lockTime
const float GUILT_RUNNING  = 0.1f;
const float GUILT_FACULTY  = 1.0f;
const float GUILT_DRINK    = 1.0f;

// ---------------------------------------------------------------- NPC (serialized)
const float PRINCIPAL_SPEED   = 30.0f;
const float SWEEP_SPEED       = 50.0f;
const float CRAFTERS_SPEED    = 30.0f;
const float PLAYTIME_WANDER   = 15.0f;
const float PLAYTIME_CHASE    = 20.0f;
const float PRIZE_HUG_VEL     = 5.0f;

} // namespace bb
