#include "bully.h"

#include <cmath>

#include "audio.h"
#include "item_data.h"
#include "walls.h"

namespace bb {

namespace {

const float kSeeDistance = 30.0f;    // FixedUpdate: magnitude <= 30
const float kSpawnMinDistance = 20.0f;
const float kResetTime = 180.0f;     // activeTime >= 180 ...
const float kResetDistance = 120.0f; // ... y el jugador a >= 120

// Random.Range(60f, 120f)
float WaitTime() { return 60.0f + RandFloat() * 60.0f; }

// Mathf.RoundToInt(Random.Range(0f, n))
int RoundRange(float n)
{
	int v = (int)std::floor(RandFloat() * n + 0.5f);
	if (v < 0) v = 0;
	if (v > (int)n) v = (int)n;
	return v;
}

} // namespace

void Bully::Init()
{
	m_started = false;
	m_active = false;
	m_spoken = false;
	m_playerInside = false;
	m_waitTime = 0.0f;
	m_activeTime = 0.0f;
	m_guilt = 0.0f;
	m_x = 5.0f;          // posicion de la escena (bajo el suelo hasta activarse)
	m_z = 0.0f;
	m_voice = 0;
}

void Bully::Reset()
{
	// transform.position -= (0, 20, 0): se esconde bajo el mapa.
	m_waitTime = WaitTime();
	m_active = false;
	m_activeTime = 0.0f;
	m_spoken = false;
	m_playerInside = false;
}

void Bully::Say(int clip)
{
	// AudioSource del Bully: 3D lineal 1..100, PlayOneShot.
	const Audio::Spatial src = { m_x, m_z, 1.0f, 100.0f, true };
	m_voice = Audio::Play3D((ClipId)clip, src);
}

void Bully::Activate(Game& game)
{
	// wanderer.GetNewTargetHallway(): newLocation[RoundToInt(Range(0, 15))]
	// (y suena el AmbienceScript), + 5 en Y. Repite mientras quede a menos de
	// 20 del jugador.
	for (;;) {
		int id = RoundRange(15.0f);
		if (id >= kWanderPoints_count) id = kWanderPoints_count - 1;
		m_x = kWanderPoints[id][0];
		m_z = kWanderPoints[id][1];
		game.PlayAmbience(m_x, m_z);
		const float dx = m_x - game.px, dy = kBullyY - game.PlayerY(), dz = m_z - game.pz;
		if (dx * dx + dy * dy + dz * dz >= kSpawnMinDistance * kSpawnMinDistance) break;
	}
	m_active = true;
	m_playerInside = false;
}

void Bully::Update(float dt, Game& game, bool playerCollider)
{
	// El objeto esta desactivado hasta ActivateSpoopMode (bully.SetActive).
	if (!game.spoopMode || dt <= 0.0f) return;
	if (!m_started) {
		m_started = true;
		m_waitTime = WaitTime();       // Start()
	}

	if (m_waitTime > 0.0f) m_waitTime -= dt;
	else if (!m_active) Activate(game);

	const float dx = m_x - game.px, dz = m_z - game.pz;
	const float dy = kBullyY - game.PlayerY();
	const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);

	if (m_active) {
		m_activeTime += dt;
		if (m_activeTime >= kResetTime && dist >= kResetDistance) {
			Reset();
			return;
		}
	}
	if (m_guilt > 0.0f) m_guilt -= dt;

	if (!m_active) return;
	Audio::SetPosition(m_voice, m_x, m_z);

	// FixedUpdate: raycast (capas 0, 8 y 9) hacia el jugador a <= 30.
	bool seen = dist <= kSeeDistance && !Walls::SegmentBlocked(m_x, m_z, game.px, game.pz);
	if (seen && game.sightBlocked && game.sightBlocked(game.sightCtx, m_x, m_z, game.px, game.pz))
		seen = false;
	if (seen) {
		if (!m_spoken) {
			static const int kTaunts[2] = { CLIP_B_TAKECANDY, CLIP_B_GIVEGREAT };
			Say(kTaunts[RoundRange(1.0f)]);
			m_spoken = true;
		}
		m_guilt = 10.0f;               // "bullying in the halls"
	}

	// OnTriggerEnter: BoxCollider trigger 10x10 contra la capsula del jugador.
	const float reach = kBullyTriggerHalf + PLAYER_COLLISION_RADIUS;
	const bool inside = playerCollider && std::fabs(dx) < reach && std::fabs(dz) < reach;
	const bool entered = inside && !m_playerInside;
	m_playerInside = inside;
	if (!entered) return;

	if (game.item[0] == ITEM_NONE && game.item[1] == ITEM_NONE && game.item[2] == ITEM_NONE) {
		Say(CLIP_B_NOITEMS);           // "What, no items? No items? No pass!"
		return;
	}
	int slot = RoundRange(2.0f);
	while (game.item[slot] == ITEM_NONE) slot = RoundRange(2.0f);
	game.item[slot] = ITEM_NONE;       // gc.LoseItem(num)
	static const int kThanks[2] = { CLIP_B_TAKETHAT, CLIP_B_DONATION };
	Say(kThanks[RoundRange(1.0f)]);
	Reset();
}

void Bully::ResolveCollision(Game& game) const
{
	if (!m_active) return;
	// Circulo (CharacterController r 2) contra la caja del BullyBlocker.
	const float h = kBullyBlockerHalf, r = PLAYER_COLLISION_RADIUS;
	const float lx = game.px - m_x, lz = game.pz - m_z;
	const float cx = lx < -h ? -h : lx > h ? h : lx;
	const float cz = lz < -h ? -h : lz > h ? h : lz;
	const float ox = lx - cx, oz = lz - cz;
	const float d2 = ox * ox + oz * oz;
	if (d2 > 1e-8f) {
		if (d2 >= r * r) return;
		const float d = std::sqrt(d2);
		game.px = m_x + cx + ox / d * r;
		game.pz = m_z + cz + oz / d * r;
	} else {
		// Centro dentro de la caja: sale por el lado mas cercano.
		const float px = h - std::fabs(lx), pz = h - std::fabs(lz);
		if (px < pz) game.px = m_x + (lx >= 0.0f ? h + r : -(h + r));
		else         game.pz = m_z + (lz >= 0.0f ? h + r : -(h + r));
	}
}

} // namespace bb
