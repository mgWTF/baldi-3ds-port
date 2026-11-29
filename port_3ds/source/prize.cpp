#include "prize.h"

#include <cmath>

#include "audio.h"
#include "item_data.h"
#include "items.h"
#include "sweep.h"
#include "walls.h"

namespace bb {

namespace {

const float kRad2Deg = 57.29578f;
const float kDeg2Rad = 0.017453292f;
const float kSprayReach = 5.0f + kPrizeBoxHalf;
const float kHugSpeed = 5.0f;            // OnTriggerStay: velocity.magnitude > 5

const int kFound[2]  = { CLIP_1PR_AMCOMING, CLIP_1PR_ISEEYOU };
const int kLost[2]   = { CLIP_1PR_HAVELOST, CLIP_1PR_OHNO };
const int kHug[2]    = { CLIP_1PR_IHUG, CLIP_1PR_MARRY };
const int kRandom[2] = { CLIP_1PR_BEENPROGRAMMED, CLIP_1PR_AMLOOKING };

// Mathf.DeltaAngle(current, target): diferencia mas corta en [-180, 180].
float DeltaAngle(float current, float target)
{
	float d = std::fmod(target - current, 360.0f);
	if (d > 180.0f) d -= 360.0f;
	if (d < -180.0f) d += 360.0f;
	return d;
}

float Wrap360(float a)
{
	a = std::fmod(a, 360.0f);
	return a < 0.0f ? a + 360.0f : a;
}

// Mathf.RoundToInt(Random.Range(0f, n)).
int RoundRange(float n) { return (int)std::floor(RandFloat() * n + 0.5f); }

} // namespace

void Prize::Init()
{
	m_present = false;
	m_x = kPrizeX;
	m_z = kPrizeZ;
	m_yaw = 0.0f;
	m_vx = m_vz = 0.0f;
	m_speed = 0.0f;
	m_currentSpeed = 0.0f;
	m_coolDown = 0.0f;
	m_autoBrakeCool = 0.0f;
	m_autoBraking = true;
	m_crazyTime = 0.0f;
	m_playerSeen = false;
	m_hugAnnounced = false;
	m_touching = false;
	m_hugFailsave = 0.0f;
	m_fixedAccum = 0.0f;
	m_retarget = 0.0f;
	m_repath = 0.0f;
	m_destX = m_x; m_destZ = m_z;
	m_path.valid = false;
	m_path.count = m_path.pos = 0;
	for (int i = 0; i < kVoices; ++i) m_voices[i] = 0;
	m_motor = 0;
}

int Prize::Texture(float camX, float camZ) const
{
	float angleF = std::atan2(camZ - m_z, camX - m_x) * kRad2Deg;
	if (angleF < 0.0f) angleF += 360.0f;
	angleF += m_yaw;
	int angle = (int)std::floor(angleF / 22.5f + 0.5f);
	angle %= 16;
	if (angle < 0) angle += 16;
	return kPrizeTex[angle];
}

void Prize::Say(int clip)
{
	// audioDevice: 3D lineal 5..120, PlayOneShot.
	int slot = 0;
	for (int i = 0; i < kVoices; ++i)
		if (!Audio::IsPlaying(m_voices[i])) { slot = i; break; }
	Audio::Stop(m_voices[slot]);
	const Audio::Spatial src = { m_x, m_z, 5.0f, 120.0f, true };
	m_voices[slot] = Audio::Play3D((ClipId)clip, src);
}

bool Prize::Talking() const
{
	for (int i = 0; i < kVoices; ++i)
		if (Audio::IsPlaying(m_voices[i])) return true;
	return false;
}

void Prize::SetDestination(Game& game, float x, float z)
{
	game.nav.RequestPath(m_x, m_z, x, z, game.navDoorBlocked, &m_path);
	m_destX = x;
	m_destZ = z;
}

void Prize::Wander(Game& game)
{
	int id = RoundRange(15.0f);
	if (id >= kWanderPoints_count) id = kWanderPoints_count - 1;
	game.PlayAmbience(kWanderPoints[id][0], kWanderPoints[id][1]);
	SetDestination(game, kWanderPoints[id][0], kWanderPoints[id][1]);
	m_hugAnnounced = false;
	const int num = RoundRange(9.0f);
	if (!Talking() && num == 0 && m_coolDown <= 0.0f)
		Say(kRandom[RoundRange(1.0f) ? 1 : 0]);
	m_coolDown = 1.0f;
}

void Prize::TargetPlayer(Game& game)
{
	// agent.SetDestination(player) en cada FixedUpdate: A* cada 0.2 s o si el
	// jugador se aleja del destino.
	const float ddx = m_destX - game.px, ddz = m_destZ - game.pz;
	if (m_retarget <= 0.0f || ddx * ddx + ddz * ddz > 1.0f) {
		SetDestination(game, game.px, game.pz);
		m_retarget = 0.2f;
	}
	m_coolDown = 0.5f;
}

bool Prize::PlayerInBox(const Game& game) const
{
	// BoxCollider (girado con el cuerpo) contra la capsula del jugador.
	const float fx = std::sin(m_yaw * kDeg2Rad), fz = std::cos(m_yaw * kDeg2Rad);
	const float dx = game.px - m_x, dz = game.pz - m_z;
	const float lx = dx * fz - dz * fx;   // eje derecho (cos, -sin)
	const float lz = dx * fx + dz * fz;   // eje adelante
	const float cx = lx < -kPrizeBoxHalf ? -kPrizeBoxHalf : lx > kPrizeBoxHalf ? kPrizeBoxHalf : lx;
	const float cz = lz < -kPrizeBoxHalf ? -kPrizeBoxHalf : lz > kPrizeBoxHalf ? kPrizeBoxHalf : lz;
	const float ex = lx - cx, ez = lz - cz;
	return ex * ex + ez * ez < PLAYER_COLLISION_RADIUS * PLAYER_COLLISION_RADIUS;
}

bool Prize::RayHit(const Game& game) const
{
	if (!m_present) return false;
	const float fx = std::sin(m_yaw * kDeg2Rad), fz = std::cos(m_yaw * kDeg2Rad);
	const float ox = game.px - m_x, oz = game.pz - m_z;
	const float dx = std::sin(game.yaw), dz = std::cos(game.yaw);
	// Rayo en el espacio local de la caja.
	const float o[2] = { ox * fz - oz * fx, ox * fx + oz * fz };
	const float d[2] = { dx * fz - dz * fx, dx * fx + dz * fz };
	float tmin = 0.0f, tmax = 1e9f;
	for (int a = 0; a < 2; ++a) {
		if (std::fabs(d[a]) < 1e-6f) {
			if (o[a] < -kPrizeBoxHalf || o[a] > kPrizeBoxHalf) return false;
		} else {
			float t1 = (-kPrizeBoxHalf - o[a]) / d[a];
			float t2 = (kPrizeBoxHalf - o[a]) / d[a];
			if (t1 > t2) { const float t = t1; t1 = t2; t2 = t; }
			if (t1 > tmin) tmin = t1;
			if (t2 < tmax) tmax = t2;
			if (tmin > tmax) return false;
		}
	}
	const float hx = game.px + dx * tmin, hz = game.pz + dz * tmin;
	if (Walls::SegmentBlocked(game.px, game.pz, hx, hz)) return false;
	if (game.sightBlocked && game.sightBlocked(game.sightCtx, game.px, game.pz, hx, hz)) return false;
	return true;
}

void Prize::Move(float dt, Game& game)
{
	// NavMeshAgent: velocidad deseada hacia el steeringTarget con modulo
	// agent.speed (con autoBraking frena para parar en el destino); la
	// velocidad real se acerca a ella a 'acceleration' u/s^2. Sin rotacion
	// propia (angularSpeed 0): la orienta el script.
	float desX = 0.0f, desZ = 0.0f;
	if (m_path.valid && m_path.pos < m_path.count) {
		NavPath& p = m_path;
		// Esquina superada: la siguiente ya se ve en linea recta.
		while (p.pos < p.count - 1) {
			const float cx = p.x[p.pos] - m_x, cz = p.z[p.pos] - m_z;
			if (cx * cx + cz * cz < 1.0f ||
			    game.nav.Clear(m_x, m_z, p.x[p.pos + 1], p.z[p.pos + 1], game.navDoorBlocked))
				++p.pos;
			else
				break;
		}
		const float cx = p.x[p.pos] - m_x, cz = p.z[p.pos] - m_z;
		const float dist = std::sqrt(cx * cx + cz * cz);
		const float vmag = std::sqrt(m_vx * m_vx + m_vz * m_vz);
		if (p.pos == p.count - 1 && dist <= (vmag * dt > 0.1f ? vmag * dt : 0.1f)) {
			p.pos = p.count;           // ha llegado
		} else if (dist > 1e-4f) {
			float s = m_speed;
			if (m_autoBraking && p.pos == p.count - 1) {
				const float brake = std::sqrt(2.0f * kPrizeAccel * dist);
				if (brake < s) s = brake;
			}
			desX = cx / dist * s;
			desZ = cz / dist * s;
			// Se ha salido de la ruta (derrape, BSODA): recalcular.
			if (m_repath <= 0.0f &&
			    !game.nav.Clear(m_x, m_z, p.x[p.pos], p.z[p.pos], game.navDoorBlocked)) {
				SetDestination(game, m_destX, m_destZ);
				m_repath = 0.5f;
			}
		}
	}
	float ax = desX - m_vx, az = desZ - m_vz;
	const float amag = std::sqrt(ax * ax + az * az), maxA = kPrizeAccel * dt;
	if (amag > maxA) { ax *= maxA / amag; az *= maxA / amag; }
	m_vx += ax;
	m_vz += az;
	Integrate(dt, game);
}

void Prize::Integrate(float dt, Game& game)
{
	// El agente no sale del NavMesh: resbala por el borde (se anula la
	// componente de la velocidad que choca).
	const float nx = m_x + m_vx * dt, nz = m_z + m_vz * dt;
	const bool* doors = game.navDoorBlocked;
	// Fuera de la malla (p. ej. empujado contra un mueble): sale libremente.
	if (!game.nav.Clear(m_x, m_z, m_x, m_z, doors) || game.nav.Clear(m_x, m_z, nx, nz, doors)) {
		m_x = nx; m_z = nz;
	} else if (game.nav.Clear(m_x, m_z, nx, m_z, doors)) {
		m_x = nx; m_vz = 0.0f;
	} else if (game.nav.Clear(m_x, m_z, m_x, nz, doors)) {
		m_z = nz; m_vx = 0.0f;
	} else {
		m_vx = m_vz = 0.0f;
	}
}

void Prize::Update(float dt, Game& game, const Items& items, const Sweep& sweep, bool playerCollider)
{
	// firstPrize.SetActive(true) en ActivateSpoopMode -> Start(): coolDown 1,
	// Wander() y motorAudio (PlayOnAwake, bucle, lineal 1..80).
	if (!game.spoopMode) return;
	if (!m_present) {
		m_present = true;
		const Audio::Spatial src = { m_x, m_z, 1.0f, 80.0f, true };
		m_motor = Audio::Play3D(CLIP_1PR_MOTOR, src, 1.0f, true);
		m_coolDown = 1.0f;
		Wander(game);
	}
	if (dt <= 0.0f) return;

	// --- Update() ---------------------------------------------------------------
	if (m_coolDown > 0.0f) m_coolDown -= dt;
	if (m_autoBrakeCool > 0.0f) m_autoBrakeCool -= dt;
	else m_autoBraking = true;
	if (m_retarget > 0.0f) m_retarget -= dt;
	if (m_repath > 0.0f) m_repath -= dt;

	// steeringTarget: la esquina actual de la ruta; sin ruta, su posicion
	// (atan2(0, 0) = 0: tiende a mirar al norte).
	float sx = m_x, sz = m_z;
	if (m_path.valid && m_path.pos < m_path.count) {
		sx = m_path.x[m_path.pos];
		sz = m_path.z[m_path.pos];
	}
	const float target = std::atan2(sx - m_x, sz - m_z) * kRad2Deg;
	const float angleDiff = DeltaAngle(m_yaw, target);
	if (m_crazyTime <= 0.0f) {
		if (std::fabs(angleDiff) < 5.0f) {
			if (sx != m_x || sz != m_z) m_yaw = Wrap360(target);   // LookAt
			m_speed = m_currentSpeed;
		} else {
			m_yaw = Wrap360(m_yaw + kPrizeTurnSpeed * (angleDiff < 0.0f ? -1.0f : 1.0f) * dt);
			m_speed = 0.0f;
		}
	} else {
		m_speed = 0.0f;
		m_yaw = Wrap360(m_yaw + 180.0f * dt);   // GoCrazy: gira sin parar
		m_crazyTime -= dt;
	}

	// --- Movimiento y BsodaEffectScript ---------------------------------------
	bool pushed = false;
	for (int i = 0; i < Items::kMaxSprays && !pushed; ++i) {
		const Items::Spray& s = items.GetSpray(i);
		if (!s.live) continue;
		const float dx = s.x - m_x, dz = s.z - m_z;
		if (dx * dx + dz * dz >= kSprayReach * kSprayReach) continue;
		m_vx = s.dirX * kSpraySpeed;   // agent.velocity = la del refresco
		m_vz = s.dirZ * kSpraySpeed;
		pushed = true;
	}
	if (!pushed && sweep.Present()) {
		const float dx = sweep.X() - m_x, dz = sweep.Z() - m_z;
		const float reach = kSweepRadius + kPrizeBoxHalf;
		if (dx * dx + dz * dz < reach * reach) {
			const float fx = std::sin(m_yaw * kDeg2Rad), fz = std::cos(m_yaw * kDeg2Rad);
			m_vx = fx * m_speed * 0.1f + sweep.VX();
			m_vz = fz * m_speed * 0.1f + sweep.VZ();
			pushed = true;
		}
	}
	if (pushed) Integrate(dt, game);
	else Move(dt, game);
	const float vmag = std::sqrt(m_vx * m_vx + m_vz * m_vz);

	// motorAudio.pitch = (velocity.magnitude + 1) * timeScale.
	Audio::SetPosition(m_motor, m_x, m_z);
	Audio::SetPitch(m_motor, (vmag + 1.0f) * game.timeScale);
	for (int i = 0; i < kVoices; ++i) Audio::SetPosition(m_voices[i], m_x, m_z);

	// --- FixedUpdate (50 Hz) ----------------------------------------------------
	m_fixedAccum += dt;
	while (m_fixedAccum >= 0.02f) {
		m_fixedAccum -= 0.02f;
		bool sees = !Walls::SegmentBlocked(m_x, m_z, game.px, game.pz);
		if (sees && game.sightBlocked && game.sightBlocked(game.sightCtx, m_x, m_z, game.px, game.pz))
			sees = false;
		if (sees) {
			if (!m_playerSeen && !Talking()) Say(kFound[RoundRange(1.0f) ? 1 : 0]);
			m_playerSeen = true;
			TargetPlayer(game);
			m_currentSpeed = kPrizeRunSpeed;
		} else {
			m_currentSpeed = kPrizeNormSpeed;
			const float ddx = m_x - m_destX, ddz = m_z - m_destZ;
			if (m_playerSeen && m_coolDown <= 0.0f) {
				if (!Talking()) Say(kLost[RoundRange(1.0f) ? 1 : 0]);
				m_playerSeen = false;
				Wander(game);
			} else if (vmag <= 1.0f && m_coolDown <= 0.0f && ddx * ddx + ddz * ddz < 25.0f) {
				Wander(game);
			}
		}
	}

	// --- Trigger con el jugador ---------------------------------------------------
	const bool inside = playerCollider && PlayerInBox(game);
	if (inside && !m_touching) {
		// FirstPrizeScript.OnTriggerEnter
		if (!Talking() && !m_hugAnnounced) {
			Say(kHug[RoundRange(1.0f) ? 1 : 0]);   // "I hug you!" / "Marry me!"
			m_hugAnnounced = true;
		}
		m_autoBraking = false;
	}
	if (!inside && m_touching) {
		m_autoBrakeCool = 1.0f;        // OnTriggerExit
		game.hugging = false;          // PlayerScript.OnTriggerExit
	}
	m_touching = inside;
	// PlayerScript.OnTriggerStay: abrazo si va a mas de 5 u/s.
	if (inside && vmag > kHugSpeed) {
		game.hugging = true;
		m_hugFailsave = 1.0f;
	}
	if (m_hugFailsave > 0.0f) m_hugFailsave -= dt;
	else game.hugging = false;

	// PlayerScript.PlayerMove con hugging (sin botas y sin el Sweep, que
	// manda): moveDirection = velocity * 1.2 * dt + (pos + round(forward) * 3
	// - jugador). El jugador queda pegado delante de el.
	// principalBugFixer: 0 justo tras una detencion (el movimiento del abrazo
	// se multiplica por el) hasta que el director vuelve a deambular.
	if (game.hugging && !game.bootsActive && !(game.sweeping && !game.bootsActive) && game.principalBugFixer) {
		const float fx = std::floor(std::sin(m_yaw * kDeg2Rad) + 0.5f);
		const float fz = std::floor(std::cos(m_yaw * kDeg2Rad) + 0.5f);
		const float tx = m_x + fx * 3.0f + m_vx * 1.2f * dt;
		const float tz = m_z + fz * 3.0f + m_vz * 1.2f * dt;
		// cc.Move no atraviesa muros: avanzar en pasos de <= 0.5 u chocando.
		const float mx = tx - game.px, mz = tz - game.pz;
		const int steps = (int)(std::sqrt(mx * mx + mz * mz) / 0.5f) + 1;
		for (int i = 0; i < steps; ++i) {
			const float ox = game.px, oz = game.pz;
			game.px += mx / (float)steps;
			game.pz += mz / (float)steps;
			Walls::ResolveCollision(game, ox, oz);
		}
	}
}

} // namespace bb
