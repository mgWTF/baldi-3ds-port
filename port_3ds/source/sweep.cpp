#include "sweep.h"

#include <cmath>

#include "audio.h"
#include "item_data.h"
#include "walls.h"

namespace bb {

namespace {

const float kBaldiTriggerR = 0.5f * 1.6f;     // CapsuleCollider de Baldi (escala 1.6)

float WaitTime() { return 120.0f + RandFloat() * 60.0f; }   // Random.Range(120, 180)

bool Touching(float ax, float az, float bx, float bz, float r)
{
	const float dx = ax - bx, dz = az - bz;
	return dx * dx + dz * dz < r * r;
}

} // namespace

void Sweep::Init()
{
	m_present = false;
	m_active = false;
	m_wanders = 0;
	m_waitTime = 0.0f;
	m_coolDown = 0.0f;
	m_x = kSweepX;
	m_z = kSweepZ;
	m_vx = m_vz = 0.0f;
	m_fixedAccum = 0.0f;
	m_touching = 0;
	m_voice = 0;
	m_path.valid = false;
	m_path.count = m_path.pos = 0;
}

void Sweep::Say(int clip)
{
	// AudioSource: 3D logaritmico 25..500, PlayOneShot.
	const Audio::Spatial src = { m_x, m_z, 25.0f, 500.0f, false };
	m_voice = Audio::Play3D((ClipId)clip, src);
}

void Sweep::SetDestination(Game& game, float x, float z)
{
	game.nav.RequestPath(m_x, m_z, x, z, game.navDoorBlocked, &m_path);
}

void Sweep::Wander(Game& game)
{
	// wanderer.GetNewTargetHallway(): newLocation[RoundToInt(Range(0, 15))]
	// (tambien suena el AmbienceScript).
	int id = (int)std::floor(RandFloat() * 15.0f + 0.5f);
	if (id > 15) id = 15;
	if (id >= kWanderPoints_count) id = kWanderPoints_count - 1;
	game.PlayAmbience(kWanderPoints[id][0], kWanderPoints[id][1]);
	SetDestination(game, kWanderPoints[id][0], kWanderPoints[id][1]);
	m_coolDown = 1.0f;
	++m_wanders;
}

void Sweep::Update(float dt, Game& game, const NpcTouch* npcs, int npcCount, bool playerCollider)
{
	// gottaSweep.SetActive(true) en ActivateSpoopMode -> Start().
	if (!game.spoopMode || dt <= 0.0f) return;
	if (!m_present) {
		m_present = true;
		m_waitTime = WaitTime();
	}

	// --- Update() ---------------------------------------------------------------
	if (m_coolDown > 0.0f) m_coolDown -= dt;
	if (m_waitTime > 0.0f) {
		m_waitTime -= dt;
	} else if (!m_active) {
		m_active = true;
		m_wanders = 0;
		Wander(game);
		Say(CLIP_GS_INTRO);            // "Looks like it's sweeping time!"
	}

	// --- NavMeshAgent (50 u/s) -------------------------------------------------
	const float ox = m_x, oz = m_z;
	NavGrid::Step(&m_path, kSweepSpeed * dt, &m_x, &m_z);
	m_vx = (m_x - ox) / dt;
	m_vz = (m_z - oz) / dt;
	Audio::SetPosition(m_voice, m_x, m_z);

	// --- FixedUpdate (50 Hz) ----------------------------------------------------
	m_fixedAccum += dt;
	while (m_fixedAccum >= 0.02f) {
		m_fixedAccum -= 0.02f;
		const bool stopped = m_vx * m_vx + m_vz * m_vz <= 0.01f;   // velocity <= 0.1
		if (stopped && m_coolDown <= 0.0f && m_wanders < 5 && m_active) {
			Wander(game);
		} else if (m_wanders >= 5) {
			// GoHome(): vuelve al armario y espera otra vez.
			SetDestination(game, kSweepX, kSweepZ);
			m_waitTime = WaitTime();
			m_wanders = 0;
			m_active = false;
		}
	}

	// --- Trigger (capsula r 6): OnTriggerEnter suena; OnTriggerStay arrastra --
	const bool player = playerCollider && Touching(game.px, game.pz, m_x, m_z, kSweepRadius + PLAYER_COLLISION_RADIUS);
	const bool baldi = game.baldiActive && Touching(game.bx, game.bz, m_x, m_z, kSweepRadius + kBaldiTriggerR);
	unsigned now = (player ? 1u : 0u) | (baldi ? 2u : 0u);
	for (int i = 0; i < npcCount && i < 30; ++i)
		if (npcs[i].active && Touching(npcs[i].x, npcs[i].z, m_x, m_z, kSweepRadius + npcs[i].radius))
			now |= 4u << i;
	if (now & ~m_touching) Say(CLIP_GS_GOTTASWEEP);   // "Gotta sweep sweep sweep!"
	m_touching = now;

	// PlayerScript: moveDirection = gottaSweep.velocity * dt + input * 0.3
	// (el 0.3 lo aplica Game::SetPlayerMove). Las botas lo anulan.
	game.sweeping = player;
	if (player && !game.bootsActive) {
		game.px += m_vx * dt;
		game.pz += m_vz * dt;
	}
	// BsodaEffectScript de Baldi: velocity = forward * speed * 0.1 + la del
	// Sweep. Fuera del golpe de regla agent.speed es 0.
	if (baldi) {
		const float own = game.moveFrames > 0 ? BALDI_SPEED * 0.1f : 0.0f;
		const float nx = game.bx + (m_vx + game.baldiDirX * own) * dt;
		const float nz = game.bz + (m_vz + game.baldiDirZ * own) * dt;
		if (!Walls::SegmentBlocked(game.bx, game.bz, nx, nz)) { game.bx = nx; game.bz = nz; }
		game.inBsoda = true;
	}
}

} // namespace bb
