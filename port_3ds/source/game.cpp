#include "game.h"

#include <cmath>
#include <cstring>

#include "school_data.h"
#include "item_data.h"
#include "walls.h"
#include "audio.h"
#include "collision_data.h"

namespace bb {

// TutorBaldi (AudioSource del Baldi del principio).
static const float TUTOR_AUDIO_X = 5.0f, TUTOR_AUDIO_Z = 10.0f;

// Antes la semilla era fija (0x31718) y cada partida repetia exactamente las
// mismas formulas del YCTP. Ahora main.cpp la siembra con el reloj.
static unsigned int s_rngState = 0x31718u;

// splitmix64: reparte bien los bits de una semilla "pobre" (reloj, ticks).
static unsigned int Scramble(unsigned long long x)
{
	x += 0x9E3779B97F4A7C15ull;
	x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
	x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
	x ^= x >> 31;
	return (unsigned int)(x ^ (x >> 32));
}

void SeedRandom(unsigned long long seed)
{
	s_rngState = Scramble(seed);
}

void MixRandom(unsigned long long entropy)
{
	s_rngState ^= Scramble(entropy ^ ((unsigned long long)s_rngState << 32));
}

float RandFloat()
{
	s_rngState = s_rngState * 1664525u + 1013904223u;
	return (float)(s_rngState >> 8) / 16777216.0f;
}

Game::Game()
{
	// Los campos se inicializan en Init(); NavGrid reserva memoria y no se puede memset.
}

void Game::Init()
{
	notebooks = 0;
	failedNotebooks = 0;
	exitsReached = 0;
	for (int e = 0; e < 4; ++e) {
		entranceMap[e] = false;
		nearExitInside[e] = false;
		Walls::SetEntranceOffset(e, 0.0f);   // salidas subidas: puerta al fondo
	}
	item[0] = item[1] = item[2] = ITEM_NONE;
	itemSelected = 0;
	spoopMode = false;
	finaleMode = false;
	debugMode = false;
	sweeping = false;
	hugging = false;
	bootsActive = false;
	jumpRope = false;
	ropeCut = false;
	flipped = false;
	testRoomRequested = false;
	analogMove = true;
	principalBugFixer = 1;
	yaw = 0.0f;
	guilt = 0.0f;
	mode = MODE_STORY;
	state = GS_SCHOOL;
	timeScale = 1.0f;
	nav.Build();                   // una sola vez (las siguientes no hacen nada)

	const SpawnDef& player = kSpawns[0];
	px = player.x; pz = player.z;
	stamina = PLAYER_MAX_STAMINA;
	runHeld = false;
	playerActualSpeed = 0.0f;
	guiltType = "";

	const SpawnDef& baldiSpawn = kSpawns[1];
	baldiActive = false;           // Baldi esta desactivado hasta el modo spoop
	bx = baldiSpawn.x; bz = baldiSpawn.z;
	baldiDirX = 0.0f; baldiDirZ = -1.0f;
	timeToMove = BALDI_BASE_TIME;
	baldiAnger = 0.0f;
	baldiTempAnger = 0.0f;
	baldiWait = 3.0f;
	angerRate = BALDI_ANGER_RATE;
	timeToAnger = 0.0f;
	antiHearing = false;
	antiHearingTime = 0.0f;
	currentPriority = 0;
	coolDown = 0.0f;
	moveFrames = 0;
	prevBX = 0.0f; prevBZ = 0.0f;  // Vector3 'previous' por defecto
	baldiSeesPlayer = false;
	slapTime = 10.0f;              // animacion ya terminada: ultimo fotograma
	inBsoda = false;
	wasInBsoda = false;
	tutorTime = 0.0f;
	baldiPath.valid = false;
	baldiPath.count = baldiPath.pos = 0;
	navDoorBlocked = 0;
	sightBlocked = 0;
	sightCtx = 0;
	fixedAccum = 0.0f;
	retargetTimer = 0.0f;
	destX = bx; destZ = bz;
	gameOverDelay = GAME_OVER_DELAY;
	gameOverScreen = -1.0f;
	gameOverImage = 0;
	restartRequested = false;
	rng = 0x143u;
	StartLevelAudio();
}

// Fuentes de sonido de la escena (School.unity) que suenan desde el inicio.
void Game::StartLevelAudio()
{
	Audio::StopAll();
	slapVoice = 0;
	ambienceVoice = 0;
	learnMusic = 0;
	// GameControllerScript.Start(): schoolMusic.Play().
	schoolMusic = Audio::Play(CLIP_MUS_SCHOOL, 0.7f, true);
	// TutorBaldi: BAL_Hi con PlayOnAwake (3D, log 20..100).
	const Audio::Spatial tutor = { TUTOR_AUDIO_X, TUTOR_AUDIO_Z, 20.0f, 100.0f, false };
	tutorVoice = Audio::Play3D(CLIP_BAL_HI, tutor);
	// Ambience (comedor): bucle 3D lineal 49.5..50, solo se oye dentro.
	const Audio::Spatial cafeteria = { -37.0f, 302.0f, 49.50495f, 50.0f, true };
	Audio::Play3D(CLIP_AMBIENCE, cafeteria, 1.0f, true);
	// 'Audio Source' (hijo de Hall_SwingDoor_Pls): zumbido en bucle, lineal 10..50.
	const Audio::Spatial buzz = { -25.0f, 195.0f, 10.0f, 50.0f, true };
	Audio::Play3D(CLIP_BUZZ, buzz, 1.0f, true);
	// Clips que suenan a menudo: se cargan ya para no leer la SD en mitad
	// de la partida.
	Audio::Preload(CLIP_BAL_SLAP);
	Audio::Preload(CLIP_DOOR_OPEN);
	Audio::Preload(CLIP_DOOR_CLOSE);
	Audio::Preload(CLIP_SWINGDOOR_OPEN);
	Audio::Preload(CLIP_BAL_SCREECH);
	gameOverVoice = 0;
	finaleVoice = 0;
	finaleVolume = 1.0f;
	ambientRed = false;
	ending = 0;
}

// AmbienceScript.PlayAudio(): 1 de cada 50 veces que un NPC elige destino, si
// no esta sonando ya, suena un efecto al azar en ese punto (3D lineal 1..200).
void Game::PlayAmbience(float x, float z)
{
	const int num = (int)std::floor(RandFloat() * 49.0f + 0.5f);
	if (Audio::IsPlaying(ambienceVoice) || num != 0) return;
	static const ClipId kSounds[5] = { CLIP_FRET, CLIP_DULCIMER, CLIP_NOISE, CLIP_CREEPY_SOUND, CLIP_TONE };
	int s = (int)std::floor(RandFloat() * 4.0f + 0.5f);
	if (s < 0) s = 0;
	if (s > 4) s = 4;
	const Audio::Spatial src = { x, z, 1.0f, 200.0f, true };
	ambienceVoice = Audio::Play3D(kSounds[s], src);
}

void Game::OnLearningStart()
{
	Audio::Stop(tutorVoice);          // tutorBaldi.Stop()
	if (!spoopMode) {
		Audio::Stop(schoolMusic);
		schoolMusic = 0;
		if (!Audio::IsPlaying(learnMusic)) learnMusic = Audio::Play(CLIP_MUS_LEARN, 0.7f, true);
	}
}

void Game::OnLearningEnd()
{
	if (!spoopMode) {
		if (!Audio::IsPlaying(schoolMusic)) schoolMusic = Audio::Play(CLIP_MUS_SCHOOL, 0.7f, true);
		Audio::Stop(learnMusic);
		learnMusic = 0;
	}
	if (notebooks == 1 && !spoopMode) {
		// tutorBaldi.PlayOneShot(aud_Prize)
		const Audio::Spatial tutor = { TUTOR_AUDIO_X, TUTOR_AUDIO_Z, 20.0f, 100.0f, false };
		tutorVoice = Audio::Play3D(CLIP_BAL_GETPRIZE, tutor);
	} else if (notebooks == 7 && mode == MODE_STORY) {
		Audio::Play(CLIP_BAL_ALLNOTEBOOKS, 0.8f);
	}
}

void Game::SetDestination(float x, float z)
{
	// NavMeshAgent.SetDestination: la ruta puede quedar "pendiente" unos
	// frames (el A* se reparte con Continue en UpdateBaldi).
	nav.RequestPath(bx, bz, x, z, navDoorBlocked, &baldiPath);
	destX = x;
	destZ = z;
}

void Game::Wander()
{
	// wanderer.GetNewTarget(): newLocation[RoundToInt(Random.Range(0f, 28f))].
	int id = (int)std::floor(RandFloat() * 28.0f + 0.5f);
	if (id < 0) id = 0;
	if (id >= kWanderPoints_count) id = kWanderPoints_count - 1;
	SetDestination(kWanderPoints[id][0], kWanderPoints[id][1]);
	PlayAmbience(kWanderPoints[id][0], kWanderPoints[id][1]);   // ambience.PlayAudio()
	coolDown = 1.0f;
	currentPriority = 0;
}

void Game::TargetPlayer()
{
	// agent.SetDestination(player.position) en cada FixedUpdate. Con el A*
	// en la 3DS solo se recalcula si el jugador se ha movido o cada 0.25 s.
	const float dx = destX - px, dz = destZ - pz;
	if (retargetTimer <= 0.0f || dx * dx + dz * dz > 1.0f) {
		SetDestination(px, pz);
		retargetTimer = 0.25f;
	}
	coolDown = 1.0f;
	currentPriority = 0;
}

void Game::GetAngry(float value)
{
	if (!spoopMode) ActivateSpoopMode();
	baldiAnger = baldiAnger + value;
	if (baldiAnger < BALDI_MIN_ANGER) baldiAnger = BALDI_MIN_ANGER;
	baldiWait = BaldiWaitForAnger(baldiAnger);
}

void Game::GetTempAngry(float value)
{
	baldiTempAnger += value;
}

void Game::Hear(float x, float z, int priority)
{
	// Los que llaman comprueban baldi.isActiveAndEnabled.
	if (!baldiActive || antiHearing || priority < currentPriority) return;
	SetDestination(x, z);
	currentPriority = priority;
}

void Game::ActivateAntiHearing(float t)
{
	if (!baldiActive) return;      // TapePlayerScript: if (baldi.isActiveAndEnabled)
	Wander();
	antiHearing = true;
	antiHearingTime = t;
}

void Game::ResetGuilt(const char* type, float t)
{
	if (t >= guilt) {
		guilt = t;
		guiltType = type;
	}
}

void Game::ActivateSpoopMode()
{
	if (spoopMode) return;
	spoopMode = true;
	// baldiTutor.SetActive(false); baldi.SetActive(true) -> BaldiScript.Start():
	// timeToMove = baseTime y Wander(). Las salidas se tapan (Lower()).
	baldiActive = true;
	for (int e = 0; e < 4; ++e) LowerEntrance(e);
	// audioDevice.PlayOneShot(aud_Hang); learnMusic.Stop(); schoolMusic.Stop().
	Audio::Play(CLIP_MUS_HANG);
	Audio::Stop(learnMusic);
	Audio::Stop(schoolMusic);
	learnMusic = schoolMusic = 0;
	timeToMove = BALDI_BASE_TIME;
	// 'previous' es un Vector3 sin inicializar (0,0,0) en Unity: el primer
	// Move() nunca cree que Baldi esta parado (si no, deambularia y olvidaria
	// lo que acaba de oir).
	prevBX = 0.0f; prevBZ = 0.0f;
	Wander();
}

void Game::ActivateFinaleMode()
{
	finaleMode = true;
	exitsReached = 0;
	// Raise all the entrances (aud_AllNotebooks suena en OnLearningEnd).
	for (int e = 0; e < 4; ++e) RaiseEntrance(e);
}

void Game::LowerEntrance(int e)
{
	Walls::SetEntranceOffset(e, Walls::EntranceOffset(e) - 10.0f);
	if (finaleMode) entranceMap[e] = true;   // wall.material = map
}

void Game::RaiseEntrance(int e)
{
	Walls::SetEntranceOffset(e, Walls::EntranceOffset(e) + 10.0f);
}

void Game::UpdateExits()
{
	// NearExitTriggerScript.OnTriggerEnter: el trigger baja con su salida,
	// asi que solo lo toca el jugador (y = 4) con la salida subida.
	for (int i = 0; i < kNearExits_count; ++i) {
		const NearExitDef& t = kNearExits[i];
		const float y = t.y + Walls::EntranceOffset(t.entrance);
		const bool inside = y - 2.5f < 4.0f + 1.0f && y + 2.5f > 4.0f - 1.0f &&
		                    px > t.minX - PLAYER_COLLISION_RADIUS && px < t.maxX + PLAYER_COLLISION_RADIUS &&
		                    pz > t.minZ - PLAYER_COLLISION_RADIUS && pz < t.maxZ + PLAYER_COLLISION_RADIUS;
		if (inside && !nearExitInside[t.entrance] && exitsReached < 3 && finaleMode) {
			ExitReached();
			LowerEntrance(t.entrance);
			if (baldiActive) Hear((t.minX + t.maxX) * 0.5f, (t.minZ + t.maxZ) * 0.5f, 8);
		}
		nearExitInside[t.entrance] = inside;
	}
	// ExitTriggerScript (junto a la puerta del fondo; baja con su salida, asi
	// que solo sirve la que sigue abierta): con 7 cuadernos se acaba.
	if (notebooks >= 7 && ending == 0) {
		for (int i = 0; i < kExitTriggers_count; ++i) {
			const NearExitDef& t = kExitTriggers[i];
			const float y = t.y + Walls::EntranceOffset(t.entrance);
			const float r = PLAYER_COLLISION_RADIUS + 0.1f;
			if (y - 5.0f < 5.0f && y + 5.0f > 3.0f &&
			    px > t.minX - r && px < t.maxX + r && pz > t.minZ - r && pz < t.maxZ + r)
				ending = failedNotebooks >= 7 ? 2 : 1;
		}
	}
	// GameControllerScript.Update: acabado MachineRev, MachineLoop en bucle.
	if (finaleMode && exitsReached == 3 && !Audio::IsPlaying(finaleVoice))
		finaleVoice = Audio::Play(CLIP_LOUD_NOISE_3_LOOP, finaleVolume, true);
}

void Game::CollectNotebook()
{
	++notebooks;
	if (mode == MODE_STORY && notebooks >= 7) ActivateFinaleMode();
}

static const char* const kItemNames[] = {
	"Nothing",
	"Energy flavored Zesty Bar",
	"Yellow Door Lock",
	"Principal's Keys",
	"BSODA",
	"Quarter",
	"Baldi Anti Hearing and Disorienting Tape",
	"Alarm Clock",
	"WD-NoSquee (Door Type)",
	"Safety Scissors",
	"Big Ol' Boots",
	"Teleportation Teleporter"
};

const char* ItemName(int id)
{
	if (id < 0 || id >= (int)(sizeof(kItemNames) / sizeof(kItemNames[0]))) return kItemNames[0];
	return kItemNames[id];
}

void Game::CollectItem(int id)
{
	if      (item[0] == ITEM_NONE) item[0] = id;
	else if (item[1] == ITEM_NONE) item[1] = id;
	else if (item[2] == ITEM_NONE) item[2] = id;
	else                           item[itemSelected] = id;
}

void Game::ResetItem()
{
	item[itemSelected] = ITEM_NONE;
}

void Game::SelectItem(int slot)
{
	if (slot >= 0 && slot <= 2) itemSelected = slot;
}

void Game::ExitReached()
{
	++exitsReached;
	if (exitsReached == 1) {
		// Todo rojo, el "switch" y en bucle el ruido de maquina flojo.
		ambientRed = true;
		Audio::Play(CLIP_MEC_SLINGSHOT, 0.8f * finaleVolume);
		Audio::Stop(finaleVoice);
		finaleVoice = Audio::Play(CLIP_QUIET_NOISE_LOOP, finaleVolume, true);
	}
	if (exitsReached == 2) {
		finaleVolume = 0.8f;
		Audio::Stop(finaleVoice);
		finaleVoice = Audio::Play(CLIP_LOUDNOISEINTROLOOP, finaleVolume, true);
	}
	if (exitsReached == 3) {
		// "Play a even louder sound": Loud noise 3 una vez; luego el bucle
		// (Update de GameControllerScript).
		Audio::Stop(finaleVoice);
		finaleVoice = Audio::Play(CLIP_LOUD_NOISE_3, finaleVolume, false);
	}
}

void Game::SetPlayerMove(float dx, float dz, bool running, float dt)
{
	// PlayerScript.PlayerMove(): direccion normalizada * velocidad *
	// sensibilidad. Al correr (con stamina) la sensibilidad es 1; andando es
	// el modulo de la entrada, limitado a 1 (stick analogico).
	runHeld = running;
	const float len = std::sqrt(dx * dx + dz * dz);
	if (len < 0.0001f) return;
	float speed = PLAYER_WALK_SPEED;
	// sensitivityActive (opcion "Analog Movement"): andando, la velocidad
	// sigue la inclinacion del stick; desactivada, siempre la completa.
	float sensitivity = analogMove ? (len > 1.0f ? 1.0f : len) : 1.0f;
	if (stamina > 0.0f && running) {
		speed = PLAYER_RUN_SPEED;
		sensitivity = 1.0f;
		if (playerActualSpeed > 0.1f && !hugging && !sweeping) ResetGuilt("running", GUILT_RUNNING);
	}
	float step = speed * sensitivity * dt * timeScale;
	// Gotta Sweep te arrastra: solo queda el 30 % del movimiento propio (el
	// arrastre lo suma Sweep). Las botas lo anulan.
	// Saltando a la comba no se mueve (salvo que el Sweep le arrastre).
	// 1st Prize abrazando: le coloca Prize (sin botas no hay movimiento propio).
	if (sweeping && !bootsActive) step *= 0.3f;
	else if (hugging && !bootsActive) return;
	else if (jumpRope) return;
	px += dx / len * step;
	pz += dz / len * step;
}

void Game::MoveBaldi()
{
	// Move(): si no se ha movido desde el golpe anterior y no tiene nada
	// pendiente (coolDown < 0), vuelve a deambular. Luego 10 FixedUpdate a
	// velocidad 75 y la animacion de la bofetada.
	const float dx = bx - prevBX, dz = bz - prevBZ;
	if (dx * dx + dz * dz < 1e-6f && coolDown < 0.0f) Wander();
	moveFrames = BALDI_MOVE_FRAMES;
	timeToMove = baldiWait - baldiTempAnger;
	prevBX = bx; prevBZ = bz;
	slapTime = 0.0f;               // baldiAnimator.SetTrigger("slap")
	// baldiAudio.PlayOneShot(slap): el AudioSource va con Baldi (lineal 5..200).
	const Audio::Spatial src = { bx, bz, 5.0f, 200.0f, true };
	slapVoice = Audio::Play3D(CLIP_BAL_SLAP, src);
}

void Game::FixedBaldi()
{
	// agent.speed = speed solo durante moveFrames; aceleracion 10000.
	if (moveFrames > 0) {
		--moveFrames;
		const float ox = bx, oz = bz;
		// agent.velocity = velocidad del BSODA en cada Update: mientras esta
		// dentro del spray el golpe no lo acerca al jugador.
		if (!inBsoda) NavGrid::Step(&baldiPath, BALDI_SPEED * 0.02f, &bx, &bz);
		const float mx = bx - ox, mz = bz - oz;
		const float m = std::sqrt(mx * mx + mz * mz);
		if (m > 1e-4f) { baldiDirX = mx / m; baldiDirZ = mz / m; }
	}

	// Raycast hacia el jugador (capas 0, 8 y 9, sin triggers): muros y
	// puertas cerradas tapan la vision; los muebles (capa 2) no.
	bool seen = !Walls::SegmentBlocked(bx, bz, px, pz);
	if (seen && sightBlocked && sightBlocked(sightCtx, bx, bz, px, pz)) seen = false;
	baldiSeesPlayer = seen;
	if (seen) TargetPlayer();
}

void Game::UpdateBaldi(float dt)
{
	if (timeToMove > 0.0f) timeToMove -= dt;
	else MoveBaldi();

	if (coolDown > 0.0f) coolDown -= dt;
	if (baldiTempAnger > 0.0f) baldiTempAnger -= BALDI_TEMP_ANGER_DECAY * dt;
	else baldiTempAnger = 0.0f;

	if (antiHearingTime > 0.0f) antiHearingTime -= dt;
	else antiHearing = false;

	if (mode == MODE_ENDLESS) {
		if (timeToAnger > 0.0f) {
			timeToAnger -= dt;
		} else {
			timeToAnger = BALDI_ANGER_FREQUENCY;
			GetAngry(angerRate);
			angerRate += BALDI_ANGER_RATE_RATE;
		}
	}

	if (retargetTimer > 0.0f) retargetTimer -= dt;
	// Al salir del spray, el NavMeshAgent recalcula su ruta desde donde lo
	// ha dejado el empujon (si no, iria en linea recta y podria cruzar muros).
	if (wasInBsoda && !inBsoda) SetDestination(destX, destZ);
	wasInBsoda = inBsoda;
	slapTime += dt;
	Audio::SetPosition(slapVoice, bx, bz);

	// FixedUpdate a 50 Hz (Time.fixedDeltaTime = 0.02).
	fixedAccum += dt;
	int steps = 0;
	while (fixedAccum >= 0.02f && steps < 8) {
		fixedAccum -= 0.02f;
		FixedBaldi();
		++steps;
	}
	if (steps >= 8) fixedAccum = 0.0f;
}

void Game::UpdatePlayer(float dt)
{
	// PlayerScript.StaminaCheck(): se gasta corriendo en movimiento, baja a
	// -5 al agotarse y solo se recupera estando quieto.
	if (playerActualSpeed > 0.1f) {
		if (runHeld && stamina > 0.0f) stamina -= PLAYER_STAMINA_RATE * dt;
		if (stamina < 0.0f && stamina > PLAYER_MIN_STAMINA) stamina = PLAYER_MIN_STAMINA;
	} else if (stamina < PLAYER_MAX_STAMINA) {
		stamina += PLAYER_STAMINA_RATE * dt;
		if (stamina > PLAYER_MAX_STAMINA) stamina = PLAYER_MAX_STAMINA;
	}

	if (guilt > 0.0f) {
		guilt -= dt;
		if (guilt < 0.0f) guilt = 0.0f;
	}

	if (bootsActive) {
		// BootTimer: 15 s (se gestiona con un contador en el port completo).
	}
}

void Game::CheckCollisions(float dt)
{
	(void)dt;
	if (state == GS_GAMEOVER || !baldiActive || debugMode) return;
	// PlayerScript.OnTriggerEnter("Baldi"): trigger de Baldi (r 0.5) contra el
	// CharacterController del jugador (r 2).
	const float r = 0.5f + PLAYER_COLLISION_RADIUS;
	const float dx = px - bx, dz = pz - bz;
	if (dx * dx + dz * dz < r * r) {
		state = GS_GAMEOVER;
		gameOverDelay = GAME_OVER_DELAY;
		gameOverScreen = -1.0f;
	}
}

void Game::Update(float dtUnscaled)
{
	if (state == GS_GAMEOVER) {
		// Time.timeScale = 0; gameOverDelay -= unscaledDeltaTime * 0.5.
		if (gameOverScreen < 0.0f) {
			gameOverDelay -= dtUnscaled * 0.5f;
			// audioDevice.PlayOneShot(aud_buzz) en cada frame: los chillidos se
			// amontonan y forman el zumbido del game over.
			Audio::Play(CLIP_BAL_SCREECH);
			if (gameOverDelay <= 0.0f) {
				gameOverDelay = 0.0f;
				gameOverScreen = 0.0f;
				Audio::StopAll();          // LoadScene(GameOver) corta todo el audio
				// GameOverScript: chance = Random.Range(1f, 99f); < 98 -> una de
				// las 5 imagenes (RoundToInt(Random.Range(0f, 4f))), si no la rara.
				const float chance = 1.0f + RandFloat() * 98.0f;
				if (chance < 98.0f) {
					gameOverImage = (int)std::floor(RandFloat() * 4.0f + 0.5f);
					if (gameOverImage > 4) gameOverImage = 4;
				} else {
					gameOverImage = 5;
				}
			}
		} else {
			gameOverScreen += dtUnscaled;
			// Imagen rara: a los 5 s se agranda en rojo y suena ohno.
			if (gameOverImage == 5 && gameOverScreen >= 5.0f && !Audio::IsPlaying(gameOverVoice))
				gameOverVoice = Audio::Play(CLIP_OHNO);
			// 5 s y vuelta al menu; la rara se agranda en rojo y a los 10 s
			// cierra el juego (aqui: se reinicia la partida).
			const float limit = gameOverImage == 5 ? 10.0f : 5.0f;
			if (gameOverScreen >= limit) restartRequested = true;
		}
		return;
	}

	const float dt = (state == GS_LEARNING || state == GS_PAUSED)
		? 0.0f : dtUnscaled * timeScale;
	if (dt <= 0.0f) return;

	tutorTime += dt;
	nav.Continue(4000);            // A* pendiente (todos los agentes): ~4000 nodos por frame
	UpdatePlayer(dt);
	UpdateExits();
	if (baldiActive) UpdateBaldi(dt);
	CheckCollisions(dt);
}

} // namespace bb
