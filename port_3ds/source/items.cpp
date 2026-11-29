#include "items.h"

#include <cmath>

#include "walls.h"
#include "audio.h"

namespace bb {

namespace {

const float kPickupDistance = 10.0f;  // PickupScript: Distance(player, pickup) < 10
const float kUseDistance    = 10.0f;  // UseItem: Distance(player, objetivo) <= 10
const float kSprayLife      = 30.0f;  // BsodaSparyScript.lifeSpan
const float kAlarmRingTime  = 30.0f;  // AlarmClockScript.timeLeft
const float kAlarmLifeSpan  = 35.0f;  // AlarmClockScript.lifeSpan
const int   kAlarmPriority  = NOISE_ALARM;  // baldi.Hear(transform.position, 8)
const float kAntiHearing    = 30.0f;  // TapePlayerScript.Play -> ActivateAntiHearing(30)
const float kBootTime       = 15.0f;  // PlayerScript.BootTimer
const float kBaldiRadius    = 0.5f;   // margen del collider de Baldi contra el spray

// Rayo en planta desde el jugador (centro de la pantalla) contra un circulo.
// Devuelve la distancia al punto de impacto o -1.
float RayCircle(const Game& game, float cx, float cz, float r)
{
	const float fx = std::sin(game.yaw), fz = std::cos(game.yaw);
	const float dx = cx - game.px, dz = cz - game.pz;
	const float along = dx * fx + dz * fz;
	if (along <= 0.0f) return -1.0f;
	const float perp = std::fabs(dx * fz - dz * fx);
	if (perp > r) return -1.0f;
	return along - std::sqrt(r * r - perp * perp);
}

// Rayo en planta contra la AABB de una maquina (BoxCollider). -1 si no toca.
float RayBox(const Game& game, const VendingDef& m)
{
	const float d[2] = { std::sin(game.yaw), std::cos(game.yaw) };
	const float o[2] = { game.px, game.pz };
	const float lo[2] = { m.minX, m.minZ };
	const float hi[2] = { m.maxX, m.maxZ };
	float tmin = 0.0f, tmax = 1e9f;
	for (int a = 0; a < 2; ++a) {
		if (std::fabs(d[a]) < 1e-6f) {
			if (o[a] < lo[a] || o[a] > hi[a]) return -1.0f;
		} else {
			float t1 = (lo[a] - o[a]) / d[a];
			float t2 = (hi[a] - o[a]) / d[a];
			if (t1 > t2) { const float t = t1; t1 = t2; t2 = t; }
			if (t1 > tmin) tmin = t1;
			if (t2 < tmax) tmax = t2;
			if (tmin > tmax) return -1.0f;
		}
	}
	return tmin;
}

bool Visible(const Game& game, float t)
{
	const float hx = game.px + std::sin(game.yaw) * t;
	const float hz = game.pz + std::cos(game.yaw) * t;
	return !Walls::SegmentBlocked(game.px, game.pz, hx, hz);
}

float Dist2(float ax, float az, float bx, float bz)
{
	const float dx = ax - bx, dz = az - bz;
	return dx * dx + dz * dz;
}

} // namespace

void Items::Init()
{
	for (int i = 0; i < kPickups_count; ++i) {
		const PickupDef& p = kPickups[i];
		m_up[i] = p.active;
		m_x[i] = p.x;
		m_z[i] = p.z;
		if (p.randomSpawn && kWanderPoints_count > 15) {
			// QuarterSpawnScript.Start(): wanderer.QuarterExclusive() y la
			// moneda va a esa posicion + 4 en Y (la Y ya es 4 en kPickups).
			int id = (int)std::floor(1.0f + RandFloat() * 14.0f + 0.5f);
			if (id < 1) id = 1;
			if (id > 15) id = 15;
			m_x[i] = kWanderPoints[id][0];
			m_z[i] = kWanderPoints[id][1];
		}
	}
	for (int i = 0; i < kDevices_count; ++i) m_deviceClosed[i] = false;
	for (int i = 0; i < kMaxSprays; ++i) m_sprays[i].live = false;
	for (int i = 0; i < kMaxAlarms; ++i) { m_alarms[i].live = false; m_alarms[i].voice = 0; }
	m_teleportsLeft = 0;
	m_teleportBase = 0.0f;
	m_teleportTimer = 0.0f;
	m_bootTime = 0.0f;
	m_bootAnimTime = -1.0f;
}

void Items::Update(float dt, Game& game)
{
	if (dt <= 0.0f) return;

	// --- BSODA: avanza recto (es un trigger: atraviesa paredes) y arrastra a
	// Baldi mientras esta dentro de la esfera (BsodaEffectScript).
	game.inBsoda = false;
	for (int i = 0; i < kMaxSprays; ++i) {
		Spray& s = m_sprays[i];
		if (!s.live) continue;
		const float vx = s.dirX * kSpraySpeed, vz = s.dirZ * kSpraySpeed;
		s.x += vx * dt;
		s.z += vz * dt;
		s.life -= dt;
		if (s.life < 0.0f) { s.live = false; continue; }
		const float r = kSprayRadius + kBaldiRadius;
		if (Dist2(s.x, s.z, game.bx, game.bz) < r * r) {
			game.inBsoda = true;
			// agent.velocity = velocidad del spray; el NavMesh no deja que
			// Baldi atraviese muros: si hay uno delante, se queda quieto.
			const float nx = game.bx + vx * dt, nz = game.bz + vz * dt;
			if (!Walls::SegmentBlocked(game.bx, game.bz, nx, nz)) {
				game.bx = nx;
				game.bz = nz;
			}
		}
	}

	// --- Despertadores: suenan a los 30 s (Baldi oye, prioridad 8) y
	// desaparecen a los 35 s.
	for (int i = 0; i < kMaxAlarms; ++i) {
		Alarm& a = m_alarms[i];
		if (!a.live) continue;
		if (a.timeLeft >= 0.0f) {
			a.timeLeft -= dt;
		} else if (!a.rang) {
			a.rang = true;
			game.Hear(a.x, a.z, kAlarmPriority);
			// audioDevice.clip = ring; loop = false; Play()
			Audio::Stop(a.voice);
			const Audio::Spatial src = { a.x, a.z, 50.0f, 500.0f, false };
			a.voice = Audio::Play3D(CLIP_BELL, src);
		}
		a.lifeSpan -= dt;
		if (a.lifeSpan < 0.0f) {
			a.live = false;             // Destroy(gameObject): se corta su audio
			Audio::Stop(a.voice);
		}
	}

	// --- Teletransportador: saltos a puntos aleatorios (GetNewTarget:
	// newLocation[RoundToInt(Random.Range(0f, 28f))]).
	if (m_teleportsLeft > 0) {
		m_teleportTimer -= dt;
		if (m_teleportTimer < 0.0f) {
			int id = (int)std::floor(RandFloat() * 28.0f + 0.5f);
			if (id < 0) id = 0;
			if (id >= kWanderPoints_count) id = kWanderPoints_count - 1;
			game.PlayAmbience(kWanderPoints[id][0], kWanderPoints[id][1]);
			game.px = kWanderPoints[id][0];
			game.pz = kWanderPoints[id][1];
			Audio::Play(CLIP_TELEPORT);   // audioDevice.PlayOneShot(aud_Teleport)
			--m_teleportsLeft;
			m_teleportBase *= 1.1f;
			m_teleportTimer = m_teleportBase;
		}
	}

	// --- Botas: 15 s activas (sin Gotta Sweep ni 1st Prize no se notan) y
	// la animacion del HUD dura 15 s + 2 s de subida.
	if (m_bootTime > 0.0f) {
		m_bootTime -= dt;
		if (m_bootTime <= 0.0f) game.bootsActive = false;
	}
	if (m_bootAnimTime >= 0.0f) {
		m_bootAnimTime += dt;
		if (m_bootAnimTime > kBootTime + 2.0f) m_bootAnimTime = -1.0f;
	}
}

bool Items::BootsImage(float* canvasY) const
{
	// BootAnimation: baja de y=375 a -375 a 375 u/s (2 s), se oculta hasta
	// completar 15 s y vuelve a subir otros 2 s.
	const float t = m_bootAnimTime;
	if (t < 0.0f) return false;
	if (t < 2.0f)      { *canvasY = 375.0f - 375.0f * t; return true; }
	if (t < kBootTime) return false;
	*canvasY = -375.0f + 375.0f * (t - kBootTime);
	return true;
}

bool Items::TryPickup(Game& game)
{
	if (game.timeScale == 0.0f || game.state != GS_SCHOOL) return false;
	int best = -1;
	float bestT = 1e9f;
	for (int i = 0; i < kPickups_count; ++i) {
		if (!m_up[i]) continue;
		const float t = RayCircle(game, m_x[i], m_z[i], kPickups[i].radius);
		if (t >= 0.0f && t < bestT) { bestT = t; best = i; }
	}
	if (best < 0) return false;
	// Vector3.Distance en 3D: los pickups estan a y 4, como el jugador salvo
	// con Fliparoo (height 6).
	const float pdy = kPickups[best].y - game.PlayerY();
	if (Dist2(m_x[best], m_z[best], game.px, game.pz) + pdy * pdy >= kPickupDistance * kPickupDistance) return false;
	if (!Visible(game, bestT)) return false;

	m_up[best] = false;                 // gameObject.SetActive(false)
	game.CollectItem(kPickups[best].item);
	return true;
}

bool Items::UseSelected(Game& game, Doors& doors, Prize& prize)
{
	if (game.timeScale == 0.0f || game.state != GS_SCHOOL || Teleporting()) return false;
	const int id = game.item[game.itemSelected];
	switch (id) {
	case ITEM_ZESTY_BAR:                       // stamina = maxStamina * 2
		game.stamina = PLAYER_MAX_STAMINA * ZESTY_STAMINA_MULT;
		game.ResetItem();
		return true;

	case ITEM_YELLOW_DOOR_LOCK:                // SwingingDoor.LockDoor(15)
		if (doors.UseItem(game)) { game.ResetItem(); return true; }
		return false;

	case ITEM_PRINCIPAL_KEYS:                  // abre una puerta bloqueada
		if (doors.UseKey(game)) { game.ResetItem(); return true; }
		return false;

	case ITEM_BSODA: {                         // Instantiate(bsodaSpray, ...)
		int slot = 0;
		for (int i = 0; i < kMaxSprays; ++i) if (!m_sprays[i].live) { slot = i; break; }
		Spray& s = m_sprays[slot];
		s.live = true;
		s.x = game.px;
		s.z = game.pz;
		s.dirX = std::sin(game.yaw);
		s.dirZ = std::cos(game.yaw);
		s.yaw = game.yaw;
		s.life = kSprayLife;
		Audio::Play(CLIP_SODA_SPRAY);   // audioDevice.PlayOneShot(aud_Soda)
		game.ResetItem();
		game.ResetGuilt("drink", 1.0f);
		return true;
	}

	case ITEM_QUARTER:
	case ITEM_ANTI_HEARING_TAPE: {
		// Raycast: maquinas (solo moneda) y aparatos con TapePlayerScript
		// (moneda -> telefono, cinta -> radiocasete). Gana el mas cercano.
		int bestMachine = -1, bestDevice = -1;
		float bestT = 1e9f;
		if (id == ITEM_QUARTER) {
			for (int i = 0; i < kVending_count; ++i) {
				const float t = RayBox(game, kVending[i]);
				if (t >= 0.0f && t < bestT) { bestT = t; bestMachine = i; }
			}
		}
		for (int i = 0; i < kDevices_count; ++i) {
			if (kDevices[i].usedBy != id) continue;
			const float t = RayCircle(game, kDevices[i].x, kDevices[i].z, kDevices[i].radius);
			if (t >= 0.0f && t < bestT) { bestT = t; bestDevice = i; bestMachine = -1; }
		}
		if ((bestMachine < 0 && bestDevice < 0) || !Visible(game, bestT)) return false;
		if (bestMachine >= 0) {
			const VendingDef& m = kVending[bestMachine];
			// Las maquinas estan a y 4 (Vector3.Distance en 3D, ver Fliparoo).
			const float mdy = 4.0f - game.PlayerY();
			if (Dist2(m.x, m.z, game.px, game.pz) + mdy * mdy > kUseDistance * kUseDistance) return false;
			game.ResetItem();
			game.CollectItem(m.item);          // BSODA (4) o Zesty Bar (1)
			return true;
		}
		const DeviceDef& d = kDevices[bestDevice];
		if (Dist2(d.x, d.z, game.px, game.pz) > kUseDistance * kUseDistance) return false;
		m_deviceClosed[bestDevice] = true;    // sprite = closedSprite
		{
			// TapePlayerScript.Play(): audioDevice.Play() (3D log 10..500).
			const Audio::Spatial src = { d.x, d.z, 10.0f, 500.0f, false };
			Audio::Play3D(CLIP_ANTIHEARING, src);
		}
		game.ActivateAntiHearing(kAntiHearing);
		game.ResetItem();
		return true;
	}

	case ITEM_ALARM_CLOCK: {                   // Instantiate(alarmClock, ...)
		int slot = 0;
		for (int i = 0; i < kMaxAlarms; ++i) if (!m_alarms[i].live) { slot = i; break; }
		Alarm& a = m_alarms[slot];
		a.live = true;
		a.x = game.px;
		a.y = 4.0f;                     // playerTransform.position (Player.y = 4)
		a.z = game.pz;
		a.timeLeft = kAlarmRingTime;
		a.lifeSpan = kAlarmLifeSpan;
		a.rang = false;
		{
			// AlarmClockDrop: clocktick en bucle con PlayOnAwake (log 50..500).
			Audio::Stop(a.voice);
			const Audio::Spatial src = { a.x, a.z, 50.0f, 500.0f, false };
			a.voice = Audio::Play3D(CLIP_CLOCKTICK, src, 1.0f, true);
		}
		game.ResetItem();
		return true;
	}

	case ITEM_WD_NOSQUEE:                      // DoorScript.SilenceDoor()
		if (doors.SilenceDoor(game)) {
			Audio::Play(CLIP_CAN_SPRAY);   // audioDevice.PlayOneShot(aud_Spray)
			game.ResetItem();
			return true;
		}
		return false;

	case ITEM_BOOTS:                           // ActivateBoots + BootAnimation
		game.bootsActive = true;
		m_bootTime = kBootTime;
		m_bootAnimTime = 0.0f;
		game.ResetItem();
		return true;

	case ITEM_TELEPORTER:                      // StartCoroutine(Teleporter())
		m_teleportsLeft = 12 + (int)(RandFloat() * 4.0f);   // Random.Range(12, 16)
		if (m_teleportsLeft > 15) m_teleportsLeft = 15;
		m_teleportBase = 0.2f;
		m_teleportTimer = m_teleportBase;
		game.ResetItem();
		return true;

	case ITEM_SCISSORS:
		// Cortan la comba de Playtime (que se pone triste) o, apuntando a
		// 1st Prize, le hacen girar sin control 15 s (GoCrazy).
		if (game.jumpRope) {
			game.jumpRope = false;      // player.DeactivateJumpRope()
			game.ropeCut = true;        // playtimeScript.Disappoint()
			game.ResetItem();
			return true;
		}
		if (prize.RayHit(game)) {
			prize.GoCrazy();
			game.ResetItem();
			return true;
		}
		return false;

	default:
		return false;
	}
}

void Items::OnLearningEnded(Game& game)
{
	if (game.stamina < PLAYER_MAX_STAMINA) game.stamina = PLAYER_MAX_STAMINA;
	if (game.notebooks == 1 && !game.spoopMode) {
		for (int i = 0; i < kPickups_count; ++i)
			if (kPickups[i].reward) m_up[i] = true;   // quarter.SetActive(true)
	}
}

} // namespace bb
