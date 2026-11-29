#include "crafters.h"

#include <cmath>

#include "audio.h"
#include "item_data.h"
#include "items.h"
#include "sweep.h"
#include "walls.h"

namespace bb {

namespace {

const float kCraftersY = 2.0f;        // transform.position.y (baseOffset 1, escala 2)
const float kShowDestDist = 20.0f;    // (pos - destination) <= 20 ...
const float kShowPlayerDist = 60.0f;  // ... y jugador a >= 60 -> visible
const float kAngerTime = 1.0f;
const float kSpeedUp = 60.0f;         // agent.speed += 60 * dt enfadado
const float kCatchRadius = 2.0f + PLAYER_COLLISION_RADIUS;  // capsula r1 x2 + jugador
const float kSprayReach = 5.0f + 2.0f; // esfera del BSODA + capsula del calcetin

float Dist3(float ax, float ay, float az, float bx, float by, float bz)
{
	const float dx = ax - bx, dy = ay - by, dz = az - bz;
	return std::sqrt(dx * dx + dy * dy + dz * dz);
}

} // namespace

void Crafters::Init()
{
	m_started = false;
	m_active = false;
	m_spriteOn = false;
	m_angry = false;
	m_gettingAngry = false;
	m_anger = 0.0f;
	m_forceShowTime = 0.0f;
	m_speed = kCraftersSpeed;
	m_x = kCraftersX;
	m_z = kCraftersZ;
	m_destX = m_x;                 // destination por defecto: donde esta
	m_destZ = m_z;
	m_retarget = 0.0f;
	m_fixedAccum = 0.0f;
	m_wasInBsoda = false;
	m_dirX = 0.0f; m_dirZ = 1.0f;
	m_triggerInside = 0;
	m_voice = 0;
	m_path.valid = false;
	m_path.count = m_path.pos = 0;
}

void Crafters::SetDestination(Game& game, float x, float z)
{
	game.nav.RequestPath(m_x, m_z, x, z, game.navDoorBlocked, &m_path);
	m_destX = x;
	m_destZ = z;
}

void Crafters::GiveLocation(Game& game, float x, float z, bool flee)
{
	if (m_angry || !m_active) return;
	SetDestination(game, x, z);
	if (flee) m_forceShowTime = 3.0f;  // se deja ver mientras huye
}

bool Crafters::InCameraView(const Game& game, float camYaw) const
{
	// renderer.isVisible: el sprite cae dentro del frustum de la camara
	// (no tiene en cuenta los muros; de eso se encarga el raycast).
	const float dx = m_x - game.px, dz = m_z - game.pz;
	const float along = dx * std::sin(camYaw) + dz * std::cos(camYaw);
	const float lateral = dx * std::cos(camYaw) - dz * std::sin(camYaw);
	const float half = m_angry ? kCraftersAngryHalfW : kCraftersHalfW;
	if (along <= CAMERA_NEAR - half) return false;
	static const float tanH = std::tan(CAMERA_FOV_VERTICAL_DEG * 0.5f * 0.017453292f) * (400.0f / 240.0f);
	return std::fabs(lateral) - half < along * tanH;
}

void Crafters::Update(float dt, Game& game, const Items& items, const Sweep& sweep,
                      float camYaw, bool playerCollider)
{
	// crafters.SetActive(true) en ActivateSpoopMode; SetActive(false) al
	// atrapar al jugador (ya no vuelve).
	if (!game.spoopMode || dt <= 0.0f) return;
	if (!m_started) {
		m_started = true;
		m_active = true;               // Start(): sprite.SetActive(false)
		m_spriteOn = false;
	}
	if (!m_active) return;

	// --- CraftersTrigger: OnTriggerEnter / OnTriggerExit del jugador --------
	for (int i = 0; i < kCrafterTriggers_count; ++i) {
		const CrafterTriggerDef& t = kCrafterTriggers[i];
		const float r = PLAYER_COLLISION_RADIUS;
		const bool in = playerCollider &&
		                game.px > t.minX - r && game.px < t.maxX + r &&
		                game.pz > t.minZ - r && game.pz < t.maxZ + r;
		const unsigned bit = 1u << i;
		const bool was = (m_triggerInside & bit) != 0;
		if (in && !was) GiveLocation(game, t.goX, t.goZ, false);
		if (!in && was) GiveLocation(game, t.fleeX, t.fleeZ, true);
		if (in) m_triggerInside |= bit;
		else    m_triggerInside &= ~bit;
	}

	// --- Update() -------------------------------------------------------------
	if (m_forceShowTime > 0.0f) m_forceShowTime -= dt;
	if (m_gettingAngry) {
		m_anger += dt;
		if (m_anger >= kAngerTime && !m_angry) {
			m_angry = true;
			const Audio::Spatial src = { m_x, m_z, 20.0f, 600.0f, true };
			m_voice = Audio::Play3D(CLIP_CFT_INTRO, src);   // el "woooosh"
		}
	} else if (m_anger > 0.0f) {
		m_anger -= dt;
	}

	const float playerDist = Dist3(m_x, kCraftersY, m_z, game.px, game.PlayerY(), game.pz);
	if (!m_angry) {
		const float destDist = Dist3(m_x, 0.0f, m_z, m_destX, 0.0f, m_destZ);
		m_spriteOn = (destDist <= kShowDestDist && playerDist >= kShowPlayerDist) || m_forceShowTime > 0.0f;
	} else {
		m_speed += kSpeedUp * dt;
		// TargetPlayer() en cada Update (aqui, con A* limitado a 4 por segundo
		// o cuando el jugador se aleja del destino).
		if (m_retarget > 0.0f) m_retarget -= dt;
		const float ddx = m_destX - game.px, ddz = m_destZ - game.pz;
		if (m_retarget <= 0.0f || ddx * ddx + ddz * ddz > 1.0f) {
			SetDestination(game, game.px, game.pz);
			m_retarget = 0.25f;
		}
		if (!Audio::IsPlaying(m_voice)) {
			const Audio::Spatial src = { m_x, m_z, 20.0f, 600.0f, true };
			m_voice = Audio::Play3D(CLIP_CFT_LOOP, src);
		}
	}

	// --- Movimiento (NavMeshAgent) y BSODA (BsodaEffectScript) ----------------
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
	// Gotta Sweep (r 6) contra su capsula (r 2): velocity = forward * speed
	// * 0.1 + la del Sweep.
	if (!inBsoda && sweep.Present()) {
		const float sx = sweep.X() - m_x, sz = sweep.Z() - m_z;
		const float reach = kSweepRadius + 2.0f;
		if (sx * sx + sz * sz < reach * reach) {
			inBsoda = true;
			const float nx = m_x + (sweep.VX() + m_dirX * m_speed * 0.1f) * dt;
			const float nz = m_z + (sweep.VZ() + m_dirZ * m_speed * 0.1f) * dt;
			if (!Walls::SegmentBlocked(m_x, m_z, nx, nz)) { m_x = nx; m_z = nz; }
		}
	}
	if (!inBsoda) {
		// Al salir del spray el agente recalcula la ruta desde donde quedo.
		if (m_wasInBsoda) SetDestination(game, m_destX, m_destZ);
		const float ox = m_x, oz = m_z;
		NavGrid::Step(&m_path, m_speed * dt, &m_x, &m_z);
		const float mx = m_x - ox, mz = m_z - oz, m = std::sqrt(mx * mx + mz * mz);
		if (m > 1e-4f) { m_dirX = mx / m; m_dirZ = mz / m; }
	}
	m_wasInBsoda = inBsoda;
	Audio::SetPosition(m_voice, m_x, m_z);

	// --- FixedUpdate (50 Hz): con 7 cuadernos, si le ve y esta en pantalla --
	m_fixedAccum += dt;
	while (m_fixedAccum >= 0.02f) {
		m_fixedAccum -= 0.02f;
		if (game.notebooks >= 7) {
			bool sees = m_spriteOn && !Walls::SegmentBlocked(m_x, m_z, game.px, game.pz);
			if (sees && game.sightBlocked && game.sightBlocked(game.sightCtx, m_x, m_z, game.px, game.pz))
				sees = false;
			m_gettingAngry = sees && InCameraView(game, camYaw);
		}
	}

	// --- OnTriggerEnter con el jugador estando enfadado -----------------------
	if (m_angry && playerCollider) {
		const float dx = m_x - game.px, dz = m_z - game.pz;
		if (dx * dx + dz * dz < kCatchRadius * kCatchRadius) {
			game.px = kPlayerWarpX;        // Player_WarpPoint (y = 4)
			game.pz = kPlayerWarpZ;
			game.bx = kBaldiWarpX;         // baldiAgent.Warp(Baldi_WarpPoint)
			game.bz = kBaldiWarpZ;
			game.baldiPath.valid = false;  // Warp borra la ruta del agente
			game.baldiPath.count = game.baldiPath.pos = 0;
			m_active = false;              // gameObject.SetActive(false)
			m_spriteOn = false;
			Audio::Stop(m_voice);
			m_voice = 0;
		}
	}
}

} // namespace bb
