#include "notebooks.h"

#include <3ds.h>
#include <cmath>

#include "walls.h"
#include "audio.h"

namespace bb {

namespace {

const float kRespawnTime     = 120.0f;  // NotebookScript.respawnTime
const float kRespawnDistance = 60.0f;   // solo cuenta lejos del jugador

} // namespace

void Notebooks::Init()
{
	for (int i = 0; i < kNotebooks_count; ++i) {
		m_up[i] = true;          // Start(): up = true
		m_respawn[i] = 0.0f;
	}
	m_frame = 0;
}

float Notebooks::SpriteLift() const
{
	return std::sin((float)m_frame * 0.017453292f) * 0.5f + 1.0f;
}

void Notebooks::Update(float dt, const Game& game)
{
	if (game.mode != MODE_ENDLESS || dt <= 0.0f) return;
	for (int i = 0; i < kNotebooks_count; ++i) {
		const NotebookDef& n = kNotebooks[i];
		if (m_respawn[i] > 0.0f) {
			const float dx = n.x - game.px, dz = n.z - game.pz;
			if (dx * dx + dz * dz > kRespawnDistance * kRespawnDistance)
				m_respawn[i] -= dt;
		} else if (!m_up[i]) {
			m_up[i] = true;      // vuelve a y = 4 y audioDevice.Play()
			const Audio::Spatial src = { n.x, n.z, 10.0f, 500.0f, false };
			Audio::Play3D(CLIP_RESPAWN, src);
		}
	}
}

bool Notebooks::TryCollect(Game& game, MathGame& math)
{
	if (game.timeScale == 0.0f || game.state != GS_SCHOOL) return false;

	// Rayo del centro de la pantalla: la camara solo gira en Y y esta a la
	// altura del centro del collider, asi que basta el test en planta.
	const float fx = std::sin(game.yaw), fz = std::cos(game.yaw);
	int best = -1;
	float bestT = 1e9f;
	for (int i = 0; i < kNotebooks_count; ++i) {
		if (!m_up[i]) continue;
		const NotebookDef& n = kNotebooks[i];
		const float dx = n.x - game.px, dz = n.z - game.pz;
		const float along = dx * fx + dz * fz;
		if (along <= 0.0f) continue;
		const float perp = std::fabs(dx * fz - dz * fx);
		if (perp > n.radius) continue;
		const float t = along - std::sqrt(n.radius * n.radius - perp * perp);
		if (t < bestT) { bestT = t; best = i; }
	}
	if (best < 0) return false;

	const NotebookDef& n = kNotebooks[best];
	// Vector3.Distance(player.position, transform.position): en 3D (con
	// Fliparoo el jugador esta a height 6).
	const float dx = n.x - game.px, dy = n.y - game.PlayerY(), dz = n.z - game.pz;
	if (dx * dx + dy * dy + dz * dz >= n.openingDistance * n.openingDistance) return false;
	const float hitX = game.px + fx * bestT, hitZ = game.pz + fz * bestT;
	if (Walls::SegmentBlocked(game.px, game.pz, hitX, hitZ)) return false;

	m_up[best] = false;              // position.y = -20
	m_respawn[best] = kRespawnTime;
	// El instante de la recogida tambien cambia las preguntas del YCTP.
	MixRandom(svcGetSystemTick());
	game.CollectNotebook();
	math.Start(game);
	return true;
}

} // namespace bb
