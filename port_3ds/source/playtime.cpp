#include "playtime.h"

#include <cmath>

#include "audio.h"
#include "item_data.h"
#include "items.h"
#include "jumprope_data.h"
#include "sweep.h"
#include "walls.h"

namespace bb {

namespace {

const float kWanderSpeed = 15.0f;
const float kChaseSpeed = 20.0f;
const float kSeeDistance = 80.0f;
const float kPlaytimeY = 2.0f;             // transform.position.y (baseOffset 1, escala 2)
const float kPlayCool = 15.0f;
const float kWarpBack = 10.0f;             // agent.Warp(pos - forward * 10)
const float kSprayReach = 5.0f + kPlaytimeRadius;
const float kAnimLoop = 0.5166667f;        // Playtime.anim m_StopTime
const float kRopeAnimEnd = 1.0166667f;     // JumpRope.anim m_StopTime
// CameraScript (School.unity): initVelocity 5, gravity 10.
const float kJumpVelocity = 5.0f;
const float kGravity = 10.0f;

const int kNumbers[5] = { CLIP_PT_1, CLIP_PT_2, CLIP_PT_3, CLIP_PT_4, CLIP_PT_5 };
const int kRandom[2] = { CLIP_PT_LAUGH, CLIP_PT_WANNAPLAY };   // aud_Random

} // namespace

void Playtime::Init()
{
	m_present = false;
	m_x = kPlaytimeX;
	m_z = kPlaytimeZ;
	m_dirX = 0.0f; m_dirZ = 1.0f;
	m_speed = kChaseSpeed;             // NavMeshAgent.m_Speed hasta el primer Wander
	m_velMag = 0.0f;
	m_coolDown = 0.0f;
	m_playCool = 0.0f;
	m_playerSeen = false;
	m_playerSpotted = false;
	m_disappointed = false;
	m_jumpRopeStarted = false;
	m_fixedAccum = 0.0f;
	m_retarget = 0.0f;
	m_destX = m_x; m_destZ = m_z;
	m_wasInBsoda = false;
	m_touching = false;
	m_animTime = 0.0f;
	m_path.valid = false;
	m_path.count = m_path.pos = 0;

	m_ropeOn = false;
	m_frozenX = m_frozenZ = 0.0f;
	m_jumps = 0;
	m_jumpDelay = 0.0f;
	m_ropePosition = 0.0f;
	m_ropeHit = true;
	m_jumpStarted = false;
	m_ropeAnim = -1.0f;
	m_jumpHeight = 0.0f;
	m_jumpVelocity = 0.0f;
	for (int i = 0; i < kVoices; ++i) m_voices[i] = 0;
	m_music = 0;
}

int Playtime::Texture() const
{
	if (m_disappointed) return kPlaytimeSadTex;           // PlaytimeSad
	const float t = std::fmod(m_animTime, kAnimLoop);
	int k = (int)(t * 12.0f);                              // clave k a los k/12 s
	if (k >= kPlaytimeFrames_count) k = kPlaytimeFrames_count - 1;
	return kPlaytimeTex[k];
}

int Playtime::RopeFrame() const
{
	if (m_ropeAnim < 0.0f) return -1;
	int k = (int)(m_ropeAnim * 15.0f) - 1;                 // clave k en (k + 1) / 15
	if (k < 0) k = 0;
	if (k >= kRopeFrames_count) k = kRopeFrames_count - 1;
	return k;
}

void Playtime::Say(int clip)
{
	// AudioSource: 3D lineal 1..80. PlayOneShot se superpone a lo que suene.
	int slot = 0;
	for (int i = 0; i < kVoices; ++i)
		if (!Audio::IsPlaying(m_voices[i])) { slot = i; break; }
	Audio::Stop(m_voices[slot]);
	const Audio::Spatial src = { m_x, m_z, 1.0f, 80.0f, true };
	m_voices[slot] = Audio::Play3D((ClipId)clip, src);
}

void Playtime::StopVoices()
{
	for (int i = 0; i < kVoices; ++i) {
		Audio::Stop(m_voices[i]);
		m_voices[i] = 0;
	}
}

bool Playtime::Talking() const
{
	for (int i = 0; i < kVoices; ++i)
		if (Audio::IsPlaying(m_voices[i])) return true;
	return false;
}

void Playtime::SetDestination(Game& game, float x, float z)
{
	game.nav.RequestPath(m_x, m_z, x, z, game.navDoorBlocked, &m_path);
	m_destX = x;
	m_destZ = z;
}

void Playtime::Wander(Game& game)
{
	// wanderer.GetNewTargetHallway(): newLocation[RoundToInt(Range(0, 15))]
	// (y el AmbienceScript).
	int id = (int)std::floor(RandFloat() * 15.0f + 0.5f);
	if (id >= kWanderPoints_count) id = kWanderPoints_count - 1;
	game.PlayAmbience(kWanderPoints[id][0], kWanderPoints[id][1]);
	SetDestination(game, kWanderPoints[id][0], kWanderPoints[id][1]);
	m_speed = kWanderSpeed;
	m_playerSpotted = false;
	const int audVal = (int)std::floor(RandFloat() + 0.5f);   // RoundToInt(Range(0, 1))
	if (!Talking()) Say(kRandom[audVal ? 1 : 0]);              // risa / "wanna play?"
	m_coolDown = 1.0f;
}

void Playtime::TargetPlayer(Game& game)
{
	m_disappointed = false;
	// agent.SetDestination(player) en cada FixedUpdate: aqui el A* se repite
	// cada 0.2 s o si el jugador se aleja del destino.
	const float ddx = m_destX - game.px, ddz = m_destZ - game.pz;
	if (m_retarget <= 0.0f || ddx * ddx + ddz * ddz > 1.0f) {
		SetDestination(game, game.px, game.pz);
		m_retarget = 0.2f;
	}
	m_speed = kChaseSpeed;
	m_coolDown = 0.2f;
	if (!m_playerSpotted) {
		m_playerSpotted = true;
		Say(CLIP_PT_LETSPLAY);         // "Let's play!"
	}
}

void Playtime::Disappoint()
{
	m_disappointed = true;
	StopVoices();
	Say(CLIP_PT_SAD);
}

void Playtime::UpdateJumpRope(float dt, Game& game, bool jumpHeld)
{
	// jumpRopeScreen.SetActive(true/false): OnEnable al aparecer.
	if (game.jumpRope && !m_ropeOn) {
		m_jumpDelay = 1.0f;
		m_ropeHit = true;
		m_jumpStarted = false;
		m_jumps = 0;
		m_jumpHeight = 0.0f;           // cs.jumpHeight = 0 (la velocidad no)
		m_ropeAnim = -1.0f;            // el Animator vuelve a RopeIdle
		Say(CLIP_PT_READYGO);          // "Ready? Go!"
	}
	m_ropeOn = game.jumpRope;
	if (!m_ropeOn) return;

	// CameraScript.Update: el salto (A mantenido salta al tocar el suelo).
	m_jumpVelocity -= kGravity * dt;
	m_jumpHeight += m_jumpVelocity * dt;
	if (m_jumpHeight <= 0.0f) {
		m_jumpHeight = 0.0f;
		if (jumpHeld) m_jumpVelocity = kJumpVelocity;
	}

	// Animacion de la cuerda (JumpRope.anim, sin bucle; luego RopeIdle).
	if (m_ropeAnim >= 0.0f) {
		m_ropeAnim += dt;
		if (m_ropeAnim >= kRopeAnimEnd) m_ropeAnim = -1.0f;
	}

	// JumpRopeScript.Update
	if (m_jumpDelay > 0.0f) {
		m_jumpDelay -= dt;
	} else if (!m_jumpStarted) {
		m_jumpStarted = true;
		m_ropePosition = 1.0f;
		m_ropeAnim = 0.0f;             // rope.SetTrigger("ActivateJumpRope")
		m_ropeHit = false;
	}
	if (m_ropePosition > 0.0f) {
		m_ropePosition -= dt;
	} else if (!m_ropeHit) {
		// RopeHit(): la cuerda pasa por los pies.
		m_ropeHit = true;
		if (m_jumpHeight <= 0.2f) {
			// Fail(): vuelta a empezar; 2 s para que acabe "Oops".
			m_jumps = 0;
			m_jumpDelay = 2.0f;
			Say(CLIP_PT_OOPS);
		} else {
			// Success(): cuenta el salto en voz alta.
			StopVoices();
			Say(kNumbers[m_jumps < 5 ? m_jumps : 4]);
			++m_jumps;
			m_jumpDelay = 0.5f;
			if (m_jumps >= 5) {
				StopVoices();
				Say(CLIP_PT_CONGRATS);
				game.jumpRope = false;     // ps.DeactivateJumpRope()
				m_ropeOn = false;
			}
		}
		m_jumpStarted = false;
	}
}

void Playtime::Update(float dt, Game& game, const Items& items, const Sweep& sweep,
                      bool playerCollider, bool jumpHeld)
{
	// playtime.SetActive(true) en ActivateSpoopMode -> Start(): Wander() y el
	// AudioSource de la musica (PlayOnAwake, bucle, lineal 10..70).
	if (!game.spoopMode) return;
	if (!m_present) {
		m_present = true;
		const Audio::Spatial src = { m_x, m_z, 10.0f, 70.0f, true };
		m_music = Audio::Play3D(CLIP_MUS_PLAYTIME, src, 1.0f, true);
		Wander(game);
	}
	if (dt <= 0.0f) return;

	// GameControllerScript.UseItem (tijeras durante la comba): Disappoint().
	if (game.ropeCut) {
		game.ropeCut = false;
		Disappoint();
	}
	// PlayerScript.Update: si el jugador se mueve >= 1 durante la comba
	// (le arrastra el Sweep, le teletransportan...), se acaba sin mas.
	if (game.jumpRope) {
		const float fx = game.px - m_frozenX, fz = game.pz - m_frozenZ;
		if (fx * fx + fz * fz >= 1.0f) game.jumpRope = false;
	}
	UpdateJumpRope(dt, game, jumpHeld);

	// --- Update() ---------------------------------------------------------------
	if (m_coolDown > 0.0f) m_coolDown -= dt;
	if (m_playCool >= 0.0f) {
		m_playCool -= dt;
	} else if (m_disappointed) {
		m_playCool = 0.0f;
		m_disappointed = false;
	}
	if (m_retarget > 0.0f) m_retarget -= dt;
	m_animTime += dt;

	// --- NavMeshAgent y BsodaEffectScript (spray o Gotta Sweep) ----------------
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
		const float reach = kSweepRadius + kPlaytimeRadius;
		if (sx * sx + sz * sz < reach * reach) {
			inBsoda = true;
			const float nx = m_x + (sweep.VX() + m_dirX * m_speed * 0.1f) * dt;
			const float nz = m_z + (sweep.VZ() + m_dirZ * m_speed * 0.1f) * dt;
			if (!Walls::SegmentBlocked(m_x, m_z, nx, nz)) { m_x = nx; m_z = nz; }
		}
	}
	if (!inBsoda) {
		if (m_wasInBsoda) SetDestination(game, m_destX, m_destZ);
		const float bx = m_x, bz = m_z;
		NavGrid::Step(&m_path, m_speed * dt, &m_x, &m_z);
		const float mx = m_x - bx, mz = m_z - bz, m = std::sqrt(mx * mx + mz * mz);
		if (m > 1e-4f) { m_dirX = mx / m; m_dirZ = mz / m; }
	}
	m_wasInBsoda = inBsoda;
	{
		const float mx = m_x - ox, mz = m_z - oz;
		m_velMag = std::sqrt(mx * mx + mz * mz) / dt;
	}

	// --- FixedUpdate (50 Hz) ----------------------------------------------------
	m_fixedAccum += dt;
	while (m_fixedAccum >= 0.02f) {
		m_fixedAccum -= 0.02f;
		if (!game.jumpRope) {
			const float dx = game.px - m_x, dy = game.PlayerY() - kPlaytimeY, dz = game.pz - m_z;
			bool sees = m_playCool <= 0.0f &&
			            std::sqrt(dx * dx + dy * dy + dz * dz) <= kSeeDistance &&
			            !Walls::SegmentBlocked(m_x, m_z, game.px, game.pz);
			if (sees && game.sightBlocked && game.sightBlocked(game.sightCtx, m_x, m_z, game.px, game.pz))
				sees = false;
			if (sees) {
				m_playerSeen = true;
				TargetPlayer(game);
			} else if (m_playerSeen && m_coolDown <= 0.0f) {
				m_playerSeen = false;
				Wander(game);
			} else if (m_velMag <= 1.0f && m_coolDown <= 0.0f) {
				Wander(game);
			}
			m_jumpRopeStarted = false;
		} else {
			if (!m_jumpRopeStarted) {
				// Se aparta 10 unidades hacia atras (sin atravesar muros).
				float back = kWarpBack;
				while (back > 0.0f &&
				       Walls::SegmentBlocked(m_x, m_z, m_x - m_dirX * back, m_z - m_dirZ * back))
					back -= 0.5f;
				if (back > 0.0f) {
					m_x -= m_dirX * back;
					m_z -= m_dirZ * back;
				}
				m_path.valid = false;
				m_path.count = m_path.pos = 0;
			}
			m_jumpRopeStarted = true;
			m_speed = 0.0f;
			m_playCool = kPlayCool;
		}
	}

	// --- PlayerScript.OnTriggerEnter("Playtime") ----------------------------
	const float px = game.px - m_x, pz = game.pz - m_z;
	const float reach = kPlaytimeRadius + PLAYER_COLLISION_RADIUS;
	const bool touching = playerCollider && px * px + pz * pz < reach * reach;
	if (touching && !m_touching && !game.jumpRope && m_playCool <= 0.0f) {
		game.jumpRope = true;          // ActivateJumpRope()
		m_frozenX = game.px;
		m_frozenZ = game.pz;
	}
	m_touching = touching;

	for (int i = 0; i < kVoices; ++i) Audio::SetPosition(m_voices[i], m_x, m_z);
	Audio::SetPosition(m_music, m_x, m_z);
}

} // namespace bb
