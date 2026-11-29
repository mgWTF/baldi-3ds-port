#include "doors.h"

#include "doors_t3x.h"
#include "audio.h"

#include <cmath>

namespace bb {

namespace {

// Interpola UVs locales (0..1) dentro de la subtextura del atlas, igual que
// hace la escuela (respeta posibles rotaciones de la region de tex3ds).
void AtlasUv(const Tex3DS_SubTexture* sub, float u, float v, float out[2])
{
	float bl[2], br[2], tr[2], tl[2];
	Tex3DS_SubTextureBottomLeft(sub,  &bl[0], &bl[1]);
	Tex3DS_SubTextureBottomRight(sub, &br[0], &br[1]);
	Tex3DS_SubTextureTopRight(sub,    &tr[0], &tr[1]);
	Tex3DS_SubTextureTopLeft(sub,     &tl[0], &tl[1]);
	const float iu = 1.0f - u, iv = 1.0f - v;
	out[0] = bl[0] * iu * iv + br[0] * u * iv + tr[0] * u * v + tl[0] * iu * v;
	out[1] = bl[1] * iu * iv + br[1] * u * iv + tr[1] * u * v + tl[1] * iu * v;
}

bool NearTrigger(const DoorEntry& d, const Game& game)
{
	const float dx = game.px - d.x;
	const float dz = game.pz - d.z;
	const float lateral = dx * d.right[0] + dz * d.right[1];
	const float depth   = dx * d.normal[0] + dz * d.normal[1];
	// El collider trigger original es un cubo algo mas ancho que el quad.
	return std::fabs(lateral) <= d.halfWidth + 2.0f &&
	       std::fabs(depth)   <= d.halfWidth + 3.0f;
}

bool NearInteract(const DoorEntry& d, const Game& game, float* outDist)
{
	const float dx = game.px - d.x;
	const float dz = game.pz - d.z;
	const float dist = std::sqrt(dx * dx + dz * dz);
	if (dist < 0.001f || dist > d.openingDistance) return false;

	const float lateral = dx * d.right[0] + dz * d.right[1];
	const float depth   = dx * d.normal[0] + dz * d.normal[1];
	if (std::fabs(lateral) > d.halfWidth + 1.5f) return false;
	if (std::fabs(depth) > 6.0f) return false;

	// Raycast centrico: hay que mirar hacia la puerta.
	const float toX = -dx / dist, toZ = -dz / dist;
	const float dirX = std::sin(game.yaw), dirZ = std::cos(game.yaw);
	if (dirX * toX + dirZ * toZ < 0.45f) return false;

	if (outDist) *outDist = dist;
	return true;
}

bool NearItemRay(const DoorEntry& d, const Game& game, float* outDist)
{
	const float dx = game.px - d.x;
	const float dz = game.pz - d.z;
	const float dist = std::sqrt(dx * dx + dz * dz);
	if (dist < 0.001f || dist > ITEM_RAY_DISTANCE) return false;
	const float toX = -dx / dist, toZ = -dz / dist;
	const float dirX = std::sin(game.yaw), dirZ = std::cos(game.yaw);
	if (dirX * toX + dirZ * toZ < 0.55f) return false;
	if (outDist) *outDist = dist;
	return true;
}

// AudioSource de cada puerta (_DoorOut): 3D logaritmico 5..125.
void DoorSound(const DoorEntry& d, ClipId clip)
{
	const Audio::Spatial src = { d.x, d.z, 5.0f, 125.0f, false };
	Audio::Play3D(clip, src);
}

// DoorAudioTrigger (NeedMoreScript): cajas trigger delante de las tres
// puertas amarillas del principio (x0, x1, z0, z1), ampliadas con el radio
// del CharacterController del jugador.
const float kNeedMoreBoxes[3][4] = {
	{ 49.0f, 51.0f,  0.0f, 10.0f },   // DoorAudioTrigger (1)
	{-41.0f,-39.0f,  0.0f, 10.0f },   // DoorAudioTrigger (2)
	{  0.0f, 10.0f, 49.0f, 51.0f },   // DoorAudioTrigger
};

} // namespace

void Doors::OpenNormal(int i)
{
	State& s = m_states[i];
	if (s.silentOpens <= 0 && s.openTime <= 0.0f)
		DoorSound(kDoorEntries[i], CLIP_DOOR_OPEN);
	s.openTime = 3.0f;
}

void Doors::Init()
{
	m_atlasT3x = Tex3DS_TextureImport(doors_t3x, doors_t3x_size,
	                                  &m_atlasTex, NULL, false);
	if (!m_atlasT3x) svcBreak(USERBREAK_PANIC);
	if (Tex3DS_GetNumSubTextures(m_atlasT3x) != (size_t)kDoorTextures_count)
		svcBreak(USERBREAK_PANIC);
	C3D_TexSetFilter(&m_atlasTex, GPU_NEAREST, GPU_NEAREST);
	C3D_TexSetWrap(&m_atlasTex, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);

	m_vbo = (SchoolVertex*)linearAlloc((size_t)kDoorQuads_count * 6 *
	                                   sizeof(SchoolVertex));
	const int idx[6] = {0, 1, 2, 0, 2, 3};
	size_t n = 0;
	for (int q = 0; q < kDoorQuads_count; ++q) {
		const DoorQuad& quad = kDoorQuads[q];
		const Tex3DS_SubTexture* sub =
			Tex3DS_GetSubTexture(m_atlasT3x, (size_t)quad.tex);
		for (int k = 0; k < 6; ++k) {
			const int i = idx[k];
			SchoolVertex& v = m_vbo[n++];
			v.pos[0] = quad.v[i][0];
			v.pos[1] = quad.v[i][1];
			v.pos[2] = quad.v[i][2];
			v.color[0] = quad.color[0];
			v.color[1] = quad.color[1];
			v.color[2] = quad.color[2];
			v.color[3] = quad.color[3];
			AtlasUv(sub, quad.uv[i][0], quad.uv[i][1], v.uv);
		}
	}

	for (int i = 0; i < kDoors_count; ++i) {
		m_states[i].openTime = 0.0f;
		m_states[i].lockTime = 0.0f;
		m_states[i].locked = kDoorEntries[i].swinging;
		m_states[i].lockedLook = false;
		m_states[i].requirementMet = false;
		m_states[i].wasNear = false;
		m_states[i].npcNear = 0;
		m_states[i].silentOpens = 0;
	}
	for (int k = 0; k < 3; ++k) m_needMoreInside[k] = false;
	for (int k = 0; k < kMaxNpcs; ++k) m_npcs[k].active = false;
}

void Doors::SetNpc(int slot, bool active, float x, float z)
{
	if (slot <= 0 || slot >= kMaxNpcs) return;
	m_npcs[slot].active = active;
	m_npcs[slot].x = x;
	m_npcs[slot].z = z;
}

void Doors::Exit()
{
	linearFree(m_vbo);
	Tex3DS_TextureFree(m_atlasT3x);
	C3D_TexDelete(&m_atlasTex);
}

void Doors::Update(float dt, Game& game)
{
	m_npcs[0].active = game.baldiActive;
	m_npcs[0].x = game.bx;
	m_npcs[0].z = game.bz;
	for (int i = 0; i < kDoors_count; ++i) {
		const DoorEntry& d = kDoorEntries[i];
		State& s = m_states[i];

		if (d.swinging && !s.requirementMet && game.notebooks >= 2)
			s.requirementMet = true;

		if (s.lockTime > 0.0f) {
			s.lockTime -= dt;
			if (s.lockTime <= 0.0f) {
				s.lockTime = 0.0f;
				if (!d.swinging || s.requirementMet) s.locked = false;
			}
		}
		if (d.swinging && s.requirementMet && s.lockTime <= 0.0f)
			s.locked = false;
		if (!s.locked) s.lockedLook = false;   // UnlockDoor(): material 'closed'

		if (s.openTime > 0.0f) {
			s.openTime -= dt;
			if (s.openTime <= 0.0f) {
				s.openTime = 0.0f;
				// Se cierra la puerta normal: door_close si no esta engrasada.
				if (!d.swinging && s.silentOpens <= 0) DoorSound(d, CLIP_DOOR_CLOSE);
			}
		}

		if (d.swinging && !s.locked && NearTrigger(d, game)) {
			if (!s.wasNear) {
				// SwingingDoorScript.OnTriggerEnter del jugador (2+ cuadernos).
				if (game.notebooks >= 2) DoorSound(d, CLIP_SWINGDOOR_OPEN);
				game.Hear(d.x, d.z, NOISE_DOOR);
			}
			s.wasNear = true;
			s.openTime = 2.0f;
		} else {
			s.wasNear = false;
		}

		// OnTriggerStay con un NPC: Baldi y los demas abren las puertas al
		// pasar (sin que Baldi lo oiga). Las amarillas solo si no estan
		// bloqueadas; suenan al entrar cada NPC (OnTriggerEnter).
		for (int k = 0; k < kMaxNpcs; ++k) {
			const Npc& npc = m_npcs[k];
			bool in = false;
			if (npc.active) {
				const float dx = npc.x - d.x, dz = npc.z - d.z;
				const float lat = dx * d.right[0] + dz * d.right[1];
				const float dep = dx * d.normal[0] + dz * d.normal[1];
				in = std::fabs(lat) <= d.halfWidth + 0.5f && std::fabs(dep) <= 2.0f;
			}
			const unsigned char bit = (unsigned char)(1u << k);
			if (in && !s.locked) {
				if (d.swinging) {
					if (!(s.npcNear & bit)) DoorSound(d, CLIP_SWINGDOOR_OPEN);
					s.openTime = 2.0f;
				} else {
					OpenNormal(i);
				}
			}
			if (in) s.npcNear |= bit;
			else    s.npcNear &= (unsigned char)~bit;
		}
	}

	// NeedMoreScript: "necesitas mas cuadernos" (2D) al entrar con menos de 2.
	for (int k = 0; k < 3; ++k) {
		const float* b = kNeedMoreBoxes[k];
		const float r = PLAYER_COLLISION_RADIUS;
		const bool inside = game.px > b[0] - r && game.px < b[1] + r &&
		                    game.pz > b[2] - r && game.pz < b[3] + r;
		if (inside && !m_needMoreInside[k] && game.notebooks < 2)
			Audio::Play(CLIP_BAL_DOOR);
		m_needMoreInside[k] = inside;
	}
}

void Doors::NavBlocked(bool* out) const
{
	// SwingingDoorScript.LockDoor() activa 'obstacle' (NavMeshObstacle); el
	// bloqueo inicial (menos de 2 cuadernos) solo tiene la barrera del jugador.
	// Las puertas normales (DoorScript) no tienen NavMeshObstacle: bloqueadas
	// (detencion) solo frenan al jugador; los NPC pasan aunque no se abran.
	for (int i = 0; i < kDoors_count; ++i)
		out[i] = kDoorEntries[i].swinging && m_states[i].locked && m_states[i].lockTime > 0.0f;
}

bool Doors::SightBlocked(float x0, float z0, float x1, float z1) const
{
	// La barrera (MeshCollider, capa 0) tapa el raycast de Baldi: en las
	// normales mientras estan cerradas y en las amarillas mientras estan
	// bloqueadas (antes de 2 cuadernos o con el cerrojo).
	for (int i = 0; i < kDoors_count; ++i) {
		const DoorEntry& d = kDoorEntries[i];
		const State& st = m_states[i];
		const bool barrier = d.swinging ? st.locked : (st.openTime <= 0.0f);
		if (!barrier) continue;
		// Segmento de la puerta: centro +- right * halfWidth.
		const float ax = d.x - d.right[0] * d.halfWidth, az = d.z - d.right[1] * d.halfWidth;
		const float bx = d.x + d.right[0] * d.halfWidth, bz = d.z + d.right[1] * d.halfWidth;
		const float rx = x1 - x0, rz = z1 - z0, sx = bx - ax, sz = bz - az;
		const float den = rx * sz - rz * sx;
		if (std::fabs(den) < 1e-6f) continue;
		const float t = ((ax - x0) * sz - (az - z0) * sx) / den;
		const float u = ((ax - x0) * rz - (az - z0) * rx) / den;
		if (t >= 0.0f && t <= 1.0f && u >= 0.0f && u <= 1.0f) return true;
	}
	return false;
}

void Doors::ResetState()
{
	for (int i = 0; i < kDoors_count; ++i) {
		m_states[i].openTime = 0.0f;
		m_states[i].lockTime = 0.0f;
		m_states[i].locked = kDoorEntries[i].swinging;
		m_states[i].lockedLook = false;
		m_states[i].requirementMet = false;
		m_states[i].wasNear = false;
		m_states[i].npcNear = 0;
		m_states[i].silentOpens = 0;
	}
	for (int k = 0; k < 3; ++k) m_needMoreInside[k] = false;
	for (int k = 0; k < kMaxNpcs; ++k) m_npcs[k].active = false;
}

void Doors::Interact(Game& game)
{
	int best = -1;
	float bestDist = 0.0f;
	for (int i = 0; i < kDoors_count; ++i) {
		const DoorEntry& d = kDoorEntries[i];
		if (d.swinging || m_states[i].locked) continue;
		float dist = 0.0f;
		if (NearInteract(d, game, &dist) && (best < 0 || dist < bestDist)) {
			best = i;
			bestDist = dist;
		}
	}
	if (best < 0) return;

	OpenNormal(best);
	// Baldi oye la puerta (prioridad 1) salvo que este rociada con WD-NoSquee.
	if (m_states[best].silentOpens <= 0)
		game.Hear(kDoorEntries[best].x, kDoorEntries[best].z, NOISE_DOOR);
	else
		--m_states[best].silentOpens;
}

// Puerta normal apuntada con el rayo de UseItem (<= 10 unidades).
static int AimedNormalDoor(const Game& game)
{
	int best = -1;
	float bestDist = 0.0f;
	for (int i = 0; i < kDoors_count; ++i) {
		const DoorEntry& d = kDoorEntries[i];
		if (d.swinging) continue;
		float dist = 0.0f;
		if (NearItemRay(d, game, &dist) && (best < 0 || dist < bestDist)) {
			best = i;
			bestDist = dist;
		}
	}
	return best;
}

bool Doors::SilenceDoor(Game& game)
{
	const int i = AimedNormalDoor(game);
	if (i < 0) return false;
	m_states[i].silentOpens = 4;
	return true;
}

bool Doors::UseKey(Game& game)
{
	const int i = AimedNormalDoor(game);
	if (i < 0 || !m_states[i].locked) return false;
	// UnlockDoor() solo quita bDoorLocked: lockTime sigue bajando (el texto
	// de la detencion sigue contando).
	m_states[i].locked = false;
	OpenNormal(i);                  // OpenDoor()
	return true;
}

void Doors::LockDoor(int door, float time)
{
	if (door < 0 || door >= kDoors_count) return;
	m_states[door].locked = true;   // bDoorLocked
	m_states[door].lockTime = time;
}

float Doors::LockTime(int door) const
{
	return (door >= 0 && door < kDoors_count) ? m_states[door].lockTime : 0.0f;
}

int Doors::FindDoor(float x, float z)
{
	int best = -1;
	float bestD = 1e9f;
	for (int i = 0; i < kDoors_count; ++i) {
		const float dx = kDoorEntries[i].x - x, dz = kDoorEntries[i].z - z;
		const float d = dx * dx + dz * dz;
		if (d < bestD) { bestD = d; best = i; }
	}
	return best;
}

bool Doors::UseItem(Game& game)
{
	int best = -1;
	float bestDist = 0.0f;
	for (int i = 0; i < kDoors_count; ++i) {
		const DoorEntry& d = kDoorEntries[i];
		if (!d.swinging) continue;
		float dist = 0.0f;
		if (NearItemRay(d, game, &dist) && (best < 0 || dist < bestDist)) {
			best = i;
			bestDist = dist;
		}
	}
	if (best < 0) return false;

	State& s = m_states[best];
	s.locked = true;
	s.lockedLook = true;            // LockDoor(): material 'locked'
	s.lockTime = DOOR_LOCK_TIME;
	s.openTime = 0.0f;
	return true;
}

void Doors::ResolveCollision(Game& game, float oldX, float oldZ)
{
	// Dos pasadas: si dos puertas muy juntas se empujan entre si, la segunda
	// pasada deja al jugador en una posicion estable.
	for (int pass = 0; pass < 2; ++pass) {
		for (int i = 0; i < kDoors_count; ++i) {
			const DoorEntry& d = kDoorEntries[i];
			const State& s = m_states[i];
			// Abierta = sin barrera. Cerrada o bloqueada = pared.
			if (s.openTime > 0.0f) continue;

			const float dx = game.px - d.x;
			const float dz = game.pz - d.z;
			float lateral = dx * d.right[0] + dz * d.right[1];
			float depth   = dx * d.normal[0] + dz * d.normal[1];

			const float limitLat = d.halfWidth + PLAYER_COLLISION_RADIUS;
			const float limitDep = DOOR_COLLISION_HALF_THICK + PLAYER_COLLISION_RADIUS;
			if (std::fabs(lateral) >= limitLat || std::fabs(depth) >= limitDep)
				continue;

			const float overlapLat = limitLat - std::fabs(lateral);
			const float overlapDep = limitDep - std::fabs(depth);

			const float oldDx = oldX - d.x;
			const float oldDz = oldZ - d.z;
			const float oldDepth = oldDx * d.normal[0] + oldDz * d.normal[1];

			if (overlapDep <= overlapLat + 0.1f) {
				// Salir por la cara por la que vino (o por la que ocupaba antes
				// de que la puerta se cerrara).
				const float sign = (std::fabs(oldDepth) > 0.001f)
					? (oldDepth > 0.0f ? 1.0f : -1.0f)
					: (depth >= 0.0f ? 1.0f : -1.0f);
				depth = sign * limitDep;
			} else {
				const float sign = lateral >= 0.0f ? 1.0f : -1.0f;
				lateral = sign * limitLat;
			}

			game.px = d.x + d.right[0] * lateral + d.normal[0] * depth;
			game.pz = d.z + d.right[1] * lateral + d.normal[1] * depth;
		}
	}
}

void Doors::Render(shaderProgram_s* program, int uProjection, int uModelView,
                   const C3D_Mtx& projection, const C3D_Mtx& view, bool ambientRed)
{
	C3D_BindProgram(program);
	// Cada puerta son dos quads espalda con espalda (DoorScript.inside y
	// .outside) con la misma textura: con culling solo se ve la cara que
	// mira a la camara, asi que el pomo y el letrero salen igual por ambos
	// lados. Sin culling (y con un solo quad) la cara trasera salia espejada.
	C3D_CullFace(GPU_CULL_BACK_CCW);
	C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_ALL);
	// Puertas abiertas (Door_80/FacultyDoor_80) y amarillas son Standard
	// Cutout en Unity: su ventana es transparente y deja ver lo de detras.
	C3D_AlphaTest(true, GPU_GREATER, 0x7F);
	C3D_TexBind(0, &m_atlasTex);
	C3D_TexEnv* env = C3D_GetTexEnv(0);
	C3D_TexEnvInit(env);
	C3D_TexEnvSrc(env, C3D_RGB, GPU_TEXTURE0, GPU_PRIMARY_COLOR, GPU_PRIMARY_COLOR);
	C3D_TexEnvFunc(env, C3D_RGB, GPU_MODULATE);
	C3D_TexEnvSrc(env, C3D_Alpha, GPU_TEXTURE0, GPU_PRIMARY_COLOR, GPU_PRIMARY_COLOR);
	C3D_TexEnvFunc(env, C3D_Alpha, GPU_REPLACE);
	C3D_TexEnv* red = C3D_GetTexEnv(1);
	C3D_TexEnvInit(red);
	if (ambientRed) {
		C3D_TexEnvSrc(red, C3D_RGB, GPU_PREVIOUS, GPU_CONSTANT, GPU_PRIMARY_COLOR);
		C3D_TexEnvFunc(red, C3D_RGB, GPU_MODULATE);
		C3D_TexEnvColor(red, 0xFF0000FF);
	}
	C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD,
	               GPU_ONE, GPU_ZERO, GPU_ONE, GPU_ZERO);

	C3D_AttrInfo* attr = C3D_GetAttrInfo();
	AttrInfo_Init(attr);
	AttrInfo_AddLoader(attr, 0, GPU_FLOAT, 3);
	AttrInfo_AddLoader(attr, 1, GPU_FLOAT, 4);
	AttrInfo_AddLoader(attr, 2, GPU_FLOAT, 2);
	C3D_BufInfo* buf = C3D_GetBufInfo();
	BufInfo_Init(buf);
	BufInfo_Add(buf, m_vbo, sizeof(SchoolVertex), 3, 0x210);

	C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, uProjection, &projection);
	C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, uModelView,  &view);

	for (int i = 0; i < kDoors_count; ++i) {
		const DoorEntry& d = kDoorEntries[i];
		const State& s = m_states[i];
		int quad = d.closedQuad;
		if (d.swinging ? s.lockedLook : s.locked) quad = d.lockedQuad;
		else if (s.openTime > 0.0f) quad = d.openQuad;
		C3D_DrawArrays(GPU_TRIANGLES, quad * 6, 6 * kDoorFacesPerState);
	}
	C3D_CullFace(GPU_CULL_NONE);
	C3D_TexEnvInit(C3D_GetTexEnv(1));
}

} // namespace bb
