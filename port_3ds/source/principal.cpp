#include "principal.h"

#include <cmath>
#include <cstring>

#include "audio.h"
#include "bully.h"
#include "doors.h"
#include "item_data.h"
#include "items.h"
#include "sweep.h"
#include "walls.h"

namespace bb {

namespace {

const float kSprayReach = 5.0f + kPrincipalRadius;
// PrincipalScript.lockTime y audTimes (PRI_15Sec .. PRI_99Sec).
const int kLockTime[5] = { 15, 30, 45, 60, 99 };
const int kTimes[5] = { CLIP_PRI_15SEC, CLIP_PRI_30SEC, CLIP_PRI_45SEC, CLIP_PRI_60SEC, CLIP_PRI_99SEC };
const int kScolds[3] = { CLIP_PRI_KNOWBETTER, CLIP_PRI_WHENLEARN, CLIP_PRI_YOURPARENTS };

bool InBox(const float b[4], float x, float z, float pad)
{
	return x > b[0] - pad && x < b[1] + pad && z > b[2] - pad && z < b[3] + pad;
}

} // namespace

void Principal::Init()
{
	m_present = false;
	m_x = kPrincipalX;
	m_z = kPrincipalZ;
	m_dirX = 0.0f; m_dirZ = 1.0f;
	m_velMag = 0.0f;
	m_stopped = false;
	m_seesRuleBreak = false;
	m_timeSeenRuleBreak = 0.0f;
	m_angry = false;
	m_inOffice = false;
	m_bullySeen = false;
	m_touchingBully = false;
	m_coolDown = 0.0f;
	m_detentions = 0;
	m_fixedAccum = 0.0f;
	m_retarget = 0.0f;
	m_destX = m_x; m_destZ = m_z;
	m_wasInBsoda = false;
	m_path.valid = false;
	m_path.count = m_path.pos = 0;
	m_officeDoor = Doors::FindDoor(kOfficeDoorX, kOfficeDoorZ);
	m_playerInOffice = false;
	m_queued = 0;
	m_voice = 0;
	m_quiet = 0;
}

float Principal::DetentionTime(const Doors& doors) const
{
	return doors.LockTime(m_officeDoor);
}

void Principal::Queue(int clip)
{
	if (m_queued < kQueueMax) m_queue[m_queued++] = clip;
}

void Principal::SetDestination(Game& game, float x, float z)
{
	game.nav.RequestPath(m_x, m_z, x, z, game.navDoorBlocked, &m_path);
	m_destX = x;
	m_destZ = z;
}

bool Principal::Sees(const Game& game, float tx, float tz) const
{
	// Physics.Raycast sin limite de distancia: los muros y las puertas cerradas
	// tapan la vista.
	if (Walls::SegmentBlocked(m_x, m_z, tx, tz)) return false;
	if (game.sightBlocked && game.sightBlocked(game.sightCtx, m_x, m_z, tx, tz)) return false;
	return true;
}

void Principal::Wander(Game& game)
{
	game.principalBugFixer = 1;
	// wanderer.GetNewTarget(): newLocation[RoundToInt(Range(0, 28))] + ambiente.
	int id = (int)std::floor(RandFloat() * 28.0f + 0.5f);
	if (id >= kWanderPoints_count) id = kWanderPoints_count - 1;
	game.PlayAmbience(kWanderPoints[id][0], kWanderPoints[id][1]);
	SetDestination(game, kWanderPoints[id][0], kWanderPoints[id][1]);
	m_stopped = false;
	m_coolDown = 1.0f;
	if (RandFloat() * 10.0f <= 1.0f) {
		// quietAudioDevice.PlayOneShot(aud_Whistle): logaritmico 20..150.
		const Audio::Spatial src = { m_x, m_z, 20.0f, 150.0f, false };
		m_quiet = Audio::Play3D(CLIP_PRI_WHISTLE, src);
	}
}

void Principal::TargetPlayer(Game& game)
{
	// agent.SetDestination(player) en cada FixedUpdate (A* limitado).
	const float ddx = m_destX - game.px, ddz = m_destZ - game.pz;
	if (m_retarget <= 0.0f || ddx * ddx + ddz * ddz > 1.0f) {
		SetDestination(game, game.px, game.pz);
		m_retarget = 0.2f;
	}
	m_coolDown = 1.0f;
}

void Principal::CorrectPlayer(const Game& game)
{
	m_queued = 0;   // ClearAudioQueue
	const char* t = game.guiltType ? game.guiltType : "";
	if (std::strcmp(t, "faculty") == 0)      Queue(CLIP_PRI_NOFACULTY);
	else if (std::strcmp(t, "running") == 0) Queue(CLIP_PRI_NORUNNING);
	else if (std::strcmp(t, "drink") == 0)   Queue(CLIP_PRI_NODRINKING);
	else if (std::strcmp(t, "escape") == 0)  Queue(CLIP_PRI_NOESCAPING);
}

void Principal::Update(float dt, Game& game, const Items& items, const Sweep& sweep,
                       Bully& bully, Doors& doors, bool playerCollider)
{
	if (dt <= 0.0f) return;

	// --- PlayerScript (siempre, este o no el director) ------------------------
	// FacultyTriggerScript.OnTriggerStay: culpa "faculty" durante 1 s.
	if (playerCollider) {
		for (int i = 0; i < kFacultyBoxes_count; ++i)
			if (InBox(kFacultyBoxes[i], game.px, game.pz, PLAYER_COLLISION_RADIUS))
				game.ResetGuilt("faculty", 1.0f);
	}
	// OnTriggerExit("Office Trigger"): culpa "escape" = lo que le queda a la
	// puerta del despacho bloqueada.
	const bool playerInOffice = playerCollider && InBox(kOfficeBox, game.px, game.pz, PLAYER_COLLISION_RADIUS);
	if (m_playerInOffice && !playerInOffice)
		game.ResetGuilt("escape", doors.LockTime(m_officeDoor));
	m_playerInOffice = playerInOffice;

	// principal.SetActive(true) en ActivateSpoopMode.
	if (!game.spoopMode) return;
	m_present = true;

	// --- Update() ---------------------------------------------------------------
	if (m_seesRuleBreak) {
		m_timeSeenRuleBreak += dt;
		if (m_timeSeenRuleBreak >= 0.5f && !m_angry) {
			m_angry = true;
			m_seesRuleBreak = false;
			m_timeSeenRuleBreak = 0.0f;
			TargetPlayer(game);
			CorrectPlayer(game);
		}
	} else {
		m_timeSeenRuleBreak = 0.0f;
	}
	if (m_coolDown > 0.0f) m_coolDown -= dt;
	if (m_retarget > 0.0f) m_retarget -= dt;

	// AudioQueueScript.Update: la siguiente frase cuando acaba la anterior.
	if (!Audio::IsPlaying(m_voice) && m_queued > 0) {
		const Audio::Spatial src = { m_x, m_z, 25.0f, 410.0f, true };
		m_voice = Audio::Play3D((ClipId)m_queue[0], src);
		for (int i = 1; i < m_queued; ++i) m_queue[i - 1] = m_queue[i];
		--m_queued;
	}

	// --- NavMeshAgent (30 u/s) y BsodaEffectScript ----------------------------
	const float ox = m_x, oz = m_z;
	bool inBsoda = false;
	for (int i = 0; i < Items::kMaxSprays; ++i) {
		const Items::Spray& s = items.GetSpray(i);
		if (!s.live) continue;
		const float sx = s.x - m_x, sz = s.z - m_z;
		if (sx * sx + sz * sz >= kSprayReach * kSprayReach) continue;
		inBsoda = true;
		const float nx = m_x + s.dirX * kSpraySpeed * dt, nz = m_z + s.dirZ * kSpraySpeed * dt;
		if (!Walls::SegmentBlocked(m_x, m_z, nx, nz)) { m_x = nx; m_z = nz; }
		break;
	}
	if (!inBsoda && sweep.Present()) {
		const float sx = sweep.X() - m_x, sz = sweep.Z() - m_z;
		const float reach = kSweepRadius + kPrincipalRadius;
		if (sx * sx + sz * sz < reach * reach) {
			inBsoda = true;
			const float nx = m_x + (sweep.VX() + m_dirX * kPrincipalSpeed * 0.1f) * dt;
			const float nz = m_z + (sweep.VZ() + m_dirZ * kPrincipalSpeed * 0.1f) * dt;
			if (!Walls::SegmentBlocked(m_x, m_z, nx, nz)) { m_x = nx; m_z = nz; }
		}
	}
	if (!inBsoda) {
		if (m_wasInBsoda) SetDestination(game, m_destX, m_destZ);
		if (!m_stopped) {
			const float bx = m_x, bz = m_z;
			NavGrid::Step(&m_path, kPrincipalSpeed * dt, &m_x, &m_z);
			const float mx = m_x - bx, mz = m_z - bz, m = std::sqrt(mx * mx + mz * mz);
			if (m > 1e-4f) { m_dirX = mx / m; m_dirZ = mz / m; }
		}
	}
	m_wasInBsoda = inBsoda;
	{
		const float mx = m_x - ox, mz = m_z - oz;
		m_velMag = std::sqrt(mx * mx + mz * mz) / dt;
	}

	// --- OnTriggerStay / Exit -----------------------------------------------------
	// Office Trigger: el director dentro de su despacho no ve infracciones.
	m_inOffice = InBox(kOfficeBox, m_x, m_z, kPrincipalRadius);
	// BullyScript.OnTriggerStay: si toca al Bully con culpa, el Bully se va.
	const float bh = kBullyTriggerHalf + kPrincipalRadius;
	const bool touchingBully = bully.Active() && std::fabs(bully.X() - m_x) < bh && std::fabs(bully.Z() - m_z) < bh;
	if (touchingBully && bully.Guilt() > 0.0f) bully.Reset();
	if (m_touchingBully && !touchingBully) m_bullySeen = false;   // OnTriggerExit("Its a Bully")
	m_touchingBully = touchingBully;

	// --- FixedUpdate (50 Hz) ----------------------------------------------------
	m_fixedAccum += dt;
	while (m_fixedAccum >= 0.02f) {
		m_fixedAccum -= 0.02f;
		if (!m_angry) {
			if (Sees(game, game.px, game.pz) && game.guilt > 0.0f && !m_inOffice) {
				m_seesRuleBreak = true;
			} else {
				m_seesRuleBreak = false;
				if (m_velMag <= 1.0f && m_coolDown <= 0.0f) Wander(game);
			}
			// TargetBully(): una vez hasta que deje de tocarle.
			if (bully.Active() && bully.Guilt() > 0.0f && !m_inOffice && !m_angry &&
			    Sees(game, bully.X(), bully.Z()) && !m_bullySeen) {
				SetDestination(game, bully.X(), bully.Z());
				Queue(CLIP_PRI_NOBULLYING);
				m_bullySeen = true;
			}
		} else {
			TargetPlayer(game);
		}
	}

	// --- OnTriggerStay con el jugador estando enfadado: detencion -----------------
	if (m_angry && playerCollider) {
		const float dx = game.px - m_x, dz = game.pz - m_z;
		const float reach = kPrincipalRadius + PLAYER_COLLISION_RADIUS;
		if (dx * dx + dz * dz < reach * reach) {
			m_inOffice = true;
			game.principalBugFixer = 0;
			m_x = kPrincipalDetentionX;           // agent.Warp(principalDetentionPoint)
			m_z = kPrincipalDetentionZ;
			m_path.valid = false;
			m_path.count = m_path.pos = 0;
			m_stopped = true;                     // agent.isStopped = true
			game.px = kPlayerDetentionX;          // Player_DetentionPoint (y = 4)
			game.pz = kPlayerDetentionZ;
			Queue(CLIP_DELAY);
			Queue(kTimes[m_detentions]);          // "15 seconds" .. "99 seconds"
			Queue(CLIP_PRI_DETENTIONFORYOU);
			int num = (int)std::floor(RandFloat() * 2.0f + 0.5f);   // RoundToInt(Range(0, 2))
			if (num > 2) num = 2;
			Queue(kScolds[num]);
			doors.LockDoor(m_officeDoor, (float)kLockTime[m_detentions]);
			if (game.baldiActive) game.Hear(m_x, m_z, 8);
			m_coolDown = 5.0f;
			m_angry = false;
			if (++m_detentions > 4) m_detentions = 4;
		}
	}

	Audio::SetPosition(m_voice, m_x, m_z);
	Audio::SetPosition(m_quiet, m_x, m_z);
}

} // namespace bb
