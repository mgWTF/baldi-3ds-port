#include "testroom.h"

#include <tex3ds.h>
#include <cmath>

#include "audio.h"
#include "testroom_data.h"
#include "testroom_face_t3x.h"
#include "testroom_t3x.h"
#include "vertex.h"

namespace bb {

namespace {

// Valores de TestRoom.unity.
const float kPlayerStartX = 9.0f, kPlayerStartZ = -5.0f;   // Player (9, 2, -5)
const float kPlayerRadius = 1.0f;     // CharacterController r 1, altura 1
const float kPlayerY      = 2.0f;
const float kWalkSpeed    = 10.0f;    // PlayerMovement
const float kRunSpeed     = 16.0f;
const float kStaminaMax   = 100.0f;
const float kStaminaDrop  = 10.0f;
const float kStaminaRise  = 10.0f;

const float kEnemyStartX = -10.0f, kEnemyStartZ = 0.0f;    // TestEnemy (-10, 1, 0)
const float kEnemyY      = 1.0f;      // baseOffset 1 sobre el suelo
const float kAgentSpeed  = 3.5f;
const float kAgentAccel  = 8.0f;
const float kAgentRadius = 0.5f;
const float kFixedStep   = 0.02f;     // FixedUpdate de AgentTest

// Cube: BoxCollider 1x1x1 (sin MeshRenderer) y destino unico del deambular.
const float kCubeX = -3.16f, kCubeY = 0.94f, kCubeZ = 0.55f;

// Caras PlaceFace (Billboard, 226x285 a 100 px/unidad) a y 2.
const float kFaceHalfW = 1.13f, kFaceHalfH = 1.425f;
const float kFaceY     = 2.0f;
const float kClickerX  = 0.83f, kClickerZ = 0.0f;           // TestClicker

// NavMesh: el suelo (x +-12.5, z +-10) dentro de las paredes exteriores,
// encogido por el radio del agente; los muros interiores lo agujerean.
const float kNavMinX = -12.5f + kAgentRadius, kNavMaxX = 12.04f - kAgentRadius;
const float kNavMinZ = -8.67f + kAgentRadius, kNavMaxZ = 9.2f - kAgentRadius;

C3D_Tex        s_tex;
Tex3DS_Texture s_t3x = NULL;
C3D_Tex        s_faceTex;
Tex3DS_Texture s_faceT3x = NULL;
SchoolVertex*  s_vbo = NULL;
SchoolVertex*  s_sprVbo = NULL;
int s_skyCount = 0, s_levelCount = 0;

// Muros interiores (los cortos) ensanchados por el radio del agente.
struct Rect { float x0, z0, x1, z1; };
Rect s_holes[4];
int  s_holeCount = 0;

void AtlasUv(Tex3DS_Texture t3x, int tex, float u, float v, float out[2])
{
	const Tex3DS_SubTexture* sub = Tex3DS_GetSubTexture(t3x, (size_t)tex);
	float bl[2], br[2], tr[2], tl[2];
	Tex3DS_SubTextureBottomLeft(sub,  &bl[0], &bl[1]);
	Tex3DS_SubTextureBottomRight(sub, &br[0], &br[1]);
	Tex3DS_SubTextureTopRight(sub,    &tr[0], &tr[1]);
	Tex3DS_SubTextureTopLeft(sub,     &tl[0], &tl[1]);
	const float hu = 0.5f / sub->width, hv = 0.5f / sub->height;
	u = u < hu ? hu : (u > 1.0f - hu ? 1.0f - hu : u);
	v = v < hv ? hv : (v > 1.0f - hv ? 1.0f - hv : v);
	const float iu = 1.0f - u, iv = 1.0f - v;
	out[0] = bl[0] * iu * iv + br[0] * u * iv + tr[0] * u * v + tl[0] * iu * v;
	out[1] = bl[1] * iu * iv + br[1] * u * iv + tr[1] * u * v + tl[1] * iu * v;
}

int AppendQuad(const TestRoomQuad& q, float scale, int n)
{
	const int idx[6] = { 0, 1, 2, 0, 2, 3 };
	for (int k = 0; k < 6; ++k) {
		const int i = idx[k];
		SchoolVertex& v = s_vbo[n++];
		v.pos[0] = q.v[i][0] * scale;
		v.pos[1] = q.v[i][1] * scale;
		v.pos[2] = q.v[i][2] * scale;
		v.color[0] = q.color[i][0]; v.color[1] = q.color[i][1];
		v.color[2] = q.color[i][2]; v.color[3] = 1.0f;
		AtlasUv(s_t3x, q.tex, q.uv[i][0], q.uv[i][1], v.uv);
	}
	return n;
}

bool InRect(const Rect& r, float x, float z, float shrink)
{
	return x > r.x0 + shrink && x < r.x1 - shrink && z > r.z0 + shrink && z < r.z1 - shrink;
}

// El segmento a-b no entra en ningun agujero de la NavMesh.
bool SegmentClear(float ax, float az, float bx, float bz)
{
	for (int h = 0; h < s_holeCount; ++h) {
		const Rect& r = s_holes[h];
		float t0 = 0.0f, t1 = 1.0f;
		const float d[2] = { bx - ax, bz - az };
		const float o[2] = { ax, az };
		const float lo[2] = { r.x0 + 0.01f, r.z0 + 0.01f }, hi[2] = { r.x1 - 0.01f, r.z1 - 0.01f };
		bool hit = true;
		for (int a = 0; a < 2 && hit; ++a) {
			if (std::fabs(d[a]) < 1e-6f) {
				if (o[a] <= lo[a] || o[a] >= hi[a]) hit = false;
			} else {
				float ta = (lo[a] - o[a]) / d[a], tb = (hi[a] - o[a]) / d[a];
				if (ta > tb) { const float t = ta; ta = tb; tb = t; }
				if (ta > t0) t0 = ta;
				if (tb < t1) t1 = tb;
				if (t0 >= t1) hit = false;
			}
		}
		if (hit) return false;
	}
	return true;
}

// NavMesh.SamplePosition: el punto mas cercano dentro de la NavMesh.
void Project(float* x, float* z)
{
	if (*x < kNavMinX) *x = kNavMinX;
	if (*x > kNavMaxX) *x = kNavMaxX;
	if (*z < kNavMinZ) *z = kNavMinZ;
	if (*z > kNavMaxZ) *z = kNavMaxZ;
	for (int h = 0; h < s_holeCount; ++h) {
		const Rect& r = s_holes[h];
		if (!InRect(r, *x, *z, 0.0f)) continue;
		const float dl = *x - r.x0, dr = r.x1 - *x, dd = *z - r.z0, du = r.z1 - *z;
		float m = dl; int side = 0;
		if (dr < m) { m = dr; side = 1; }
		if (dd < m) { m = dd; side = 2; }
		if (du < m) { side = 3; }
		if (side == 0) *x = r.x0; else if (side == 1) *x = r.x1;
		else if (side == 2) *z = r.z0; else *z = r.z1;
	}
}

// Camino mas corto (grafo de visibilidad con las esquinas de los agujeros):
// devuelve el siguiente punto al que dirigirse y la distancia que queda.
void NextCorner(float sx, float sz, float gx, float gz, float* nx, float* nz, float* remaining)
{
	enum { kMax = 2 + 4 * 4 };
	float px[kMax], pz[kMax];
	int n = 0;
	px[n] = sx; pz[n] = sz; ++n;
	px[n] = gx; pz[n] = gz; ++n;
	for (int h = 0; h < s_holeCount; ++h) {
		const Rect& r = s_holes[h];
		const float e = 0.05f;
		const float cx[4] = { r.x0 - e, r.x1 + e, r.x1 + e, r.x0 - e };
		const float cz[4] = { r.z0 - e, r.z0 - e, r.z1 + e, r.z1 + e };
		for (int k = 0; k < 4; ++k) {
			bool inside = false;
			for (int o = 0; o < s_holeCount; ++o) inside = inside || InRect(s_holes[o], cx[k], cz[k], 0.0f);
			if (!inside) { px[n] = cx[k]; pz[n] = cz[k]; ++n; }
		}
	}
	float dist[kMax];
	int prev[kMax];
	bool done[kMax];
	for (int i = 0; i < n; ++i) { dist[i] = 1e30f; prev[i] = -1; done[i] = false; }
	dist[0] = 0.0f;
	for (;;) {
		int u = -1;
		for (int i = 0; i < n; ++i)
			if (!done[i] && dist[i] < 1e29f && (u < 0 || dist[i] < dist[u])) u = i;
		if (u < 0 || u == 1) break;
		done[u] = true;
		for (int v = 0; v < n; ++v) {
			if (done[v]) continue;
			if (!SegmentClear(px[u], pz[u], px[v], pz[v])) continue;
			const float dx = px[v] - px[u], dz = pz[v] - pz[u];
			const float d = dist[u] + std::sqrt(dx * dx + dz * dz);
			if (d < dist[v]) { dist[v] = d; prev[v] = u; }
		}
	}
	if (prev[1] < 0) {             // sin camino: directo
		*nx = gx; *nz = gz;
		const float dx = gx - sx, dz = gz - sz;
		*remaining = std::sqrt(dx * dx + dz * dz);
		return;
	}
	int v = 1;
	while (prev[v] != 0) v = prev[v];
	*nx = px[v]; *nz = pz[v];
	*remaining = dist[1];
}

// Physics.Raycast de AgentTest (capas Default y TransparentFX) desde el
// enemigo hacia el jugador: lo paran los muros (solo por su cara frontal,
// como cualquier MeshCollider) y el BoxCollider del Cube (salvo si el rayo
// sale de dentro de el).
bool SeesPlayer(float ex, float ez, float px, float pz)
{
	const float dx = px - ex, dz = pz - ez;
	for (int w = 0; w < kTestRoomWalls_count; ++w) {
		const TestRoomWall& m = kTestRoomWalls[w];
		if (dx * m.nx + dz * m.nz >= 0.0f) continue;          // cara trasera
		const float wx = m.x1 - m.x0, wz = m.z1 - m.z0;
		const float den = dx * wz - dz * wx;
		if (std::fabs(den) < 1e-6f) continue;
		const float t = ((m.x0 - ex) * wz - (m.z0 - ez) * wx) / den;
		const float s = ((m.x0 - ex) * dz - (m.z0 - ez) * dx) / den;
		if (t > 0.0f && t < 1.0f && s >= 0.0f && s <= 1.0f) return false;
	}
	const float o[3] = { ex, kEnemyY, ez };
	const float d[3] = { dx, kPlayerY - kEnemyY, dz };
	const float c[3] = { kCubeX, kCubeY, kCubeZ };
	bool inside = true;
	float t0 = 0.0f, t1 = 1.0f;
	bool hit = true;
	for (int a = 0; a < 3; ++a) {
		const float lo = c[a] - 0.5f, hi = c[a] + 0.5f;
		if (o[a] < lo || o[a] > hi) inside = false;
		if (std::fabs(d[a]) < 1e-6f) {
			if (o[a] < lo || o[a] > hi) hit = false;
			continue;
		}
		float ta = (lo - o[a]) / d[a], tb = (hi - o[a]) / d[a];
		if (ta > tb) { const float t = ta; ta = tb; tb = t; }
		if (ta > t0) t0 = ta;
		if (tb < t1) t1 = tb;
	}
	if (hit && !inside && t0 <= t1) return false;
	return true;
}

// CharacterController contra los muros (cada Plane, por las dos caras).
void PushOutOfWalls(float* x, float* z, float radius)
{
	for (int iter = 0; iter < 3; ++iter) {
		for (int w = 0; w < kTestRoomWalls_count; ++w) {
			const TestRoomWall& m = kTestRoomWalls[w];
			const float wx = m.x1 - m.x0, wz = m.z1 - m.z0;
			const float len2 = wx * wx + wz * wz;
			float t = ((*x - m.x0) * wx + (*z - m.z0) * wz) / len2;
			t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
			const float cx = m.x0 + wx * t, cz = m.z0 + wz * t;
			const float dx = *x - cx, dz = *z - cz;
			const float d2 = dx * dx + dz * dz;
			if (d2 >= radius * radius) continue;
			const float d = std::sqrt(d2);
			if (d > 1e-5f) {
				*x = cx + dx / d * radius;
				*z = cz + dz / d * radius;
			} else {
				*x = cx + m.nx * radius;
				*z = cz + m.nz * radius;
			}
		}
		// El Cube (1x1x1, de y 0.44 a 1.44) solo roza la parte baja de la
		// esfera del jugador (de y 1 a 3): ahi su radio es ~0.83.
		const float r = std::sqrt(1.0f - (kPlayerY - (kCubeY + 0.5f)) * (kPlayerY - (kCubeY + 0.5f)));
		const float qx = *x < kCubeX - 0.5f ? kCubeX - 0.5f : (*x > kCubeX + 0.5f ? kCubeX + 0.5f : *x);
		const float qz = *z < kCubeZ - 0.5f ? kCubeZ - 0.5f : (*z > kCubeZ + 0.5f ? kCubeZ + 0.5f : *z);
		const float dx = *x - qx, dz = *z - qz;
		const float d2 = dx * dx + dz * dz;
		if (d2 < r * r && d2 > 1e-8f) {
			const float d = std::sqrt(d2);
			*x = qx + dx / d * r;
			*z = qz + dz / d * r;
		}
	}
}

} // namespace

void TestRoom::Init()
{
	s_t3x = Tex3DS_TextureImport(testroom_t3x, testroom_t3x_size, &s_tex, NULL, false);
	if (s_t3x) {
		C3D_TexSetFilter(&s_tex, GPU_NEAREST, GPU_NEAREST);       // filterMode Point
		C3D_TexSetWrap(&s_tex, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
	}
	s_faceT3x = Tex3DS_TextureImport(testroom_face_t3x, testroom_face_t3x_size, &s_faceTex, NULL, false);
	if (s_faceT3x) C3D_TexSetFilter(&s_faceTex, GPU_NEAREST, GPU_NEAREST);

	s_skyCount = kTestRoomSkyQuads_count * 6;
	s_levelCount = kTestRoomQuads_count * 6;
	s_vbo = (SchoolVertex*)linearAlloc((size_t)(s_skyCount + s_levelCount) * sizeof(SchoolVertex));
	s_sprVbo = (SchoolVertex*)linearAlloc(2 * 6 * sizeof(SchoolVertex));
	if (!s_vbo || !s_t3x) return;
	int n = 0;
	for (int q = 0; q < kTestRoomSkyQuads_count; ++q) n = AppendQuad(kTestRoomSkyQuads[q], 400.0f, n);
	for (int q = 0; q < kTestRoomQuads_count; ++q) n = AppendQuad(kTestRoomQuads[q], 1.0f, n);
	GSPGPU_FlushDataCache(s_vbo, (u32)n * sizeof(SchoolVertex));

	// Agujeros de la NavMesh: los muros cortos (los de dentro de la sala).
	s_holeCount = 0;
	for (int w = 0; w < kTestRoomWalls_count && s_holeCount < 4; ++w) {
		const TestRoomWall& m = kTestRoomWalls[w];
		const float wx = m.x1 - m.x0, wz = m.z1 - m.z0;
		if (wx * wx + wz * wz > 10.5f * 10.5f) continue;
		const Rect r = {
			(m.x0 < m.x1 ? m.x0 : m.x1) - kAgentRadius, (m.z0 < m.z1 ? m.z0 : m.z1) - kAgentRadius,
			(m.x0 > m.x1 ? m.x0 : m.x1) + kAgentRadius, (m.z0 > m.z1 ? m.z0 : m.z1) + kAgentRadius,
		};
		bool dup = false;
		for (int h = 0; h < s_holeCount; ++h)
			dup = dup || (std::fabs(s_holes[h].x0 - r.x0) < 0.01f && std::fabs(s_holes[h].z0 - r.z0) < 0.01f);
		if (!dup) s_holes[s_holeCount++] = r;
	}
}

void TestRoom::Exit()
{
	if (s_sprVbo) linearFree(s_sprVbo);
	if (s_vbo) linearFree(s_vbo);
	s_sprVbo = s_vbo = NULL;
	if (s_faceT3x) { Tex3DS_TextureFree(s_faceT3x); C3D_TexDelete(&s_faceTex); }
	if (s_t3x) { Tex3DS_TextureFree(s_t3x); C3D_TexDelete(&s_tex); }
	s_faceT3x = s_t3x = NULL;
}

void TestRoom::Enter(Game& game)
{
	game.px = kPlayerStartX;
	game.pz = kPlayerStartZ;
	game.yaw = 0.0f;
	m_stamina = kStaminaMax;          // PlayerMovement.Start
	m_ex = kEnemyStartX;
	m_ez = kEnemyStartZ;
	m_vx = m_vz = 0.0f;
	m_coolDown = 0.0f;
	m_fixedAcc = 0.0f;
	m_testVoice = 0;
	Wander();                         // AgentTest.Start
}

void TestRoom::Wander()
{
	// wanderer.GetNewTarget(): el Cube "se mueve" a newLocation[id], que es
	// el mismo, y llama a ambience.PlayAudio(): 1 entre 50 redondeado
	// (RoundToInt(Random.Range(0, 49)) == 0) si no estaba sonando.
	if (RandFloat() * 49.0f <= 0.5f && !Audio::IsPlaying(m_testVoice))
		m_testVoice = Audio::Play(CLIP_TEST);   // spatialBlend 0: 2D
	m_destX = kCubeX;
	m_destZ = kCubeZ;
	Project(&m_destX, &m_destZ);
	m_coolDown = 1.0f;
}

void TestRoom::FixedStep(const Game& game)
{
	if (SeesPlayer(m_ex, m_ez, game.px, game.pz)) {
		m_destX = game.px;            // TargetPlayer()
		m_destZ = game.pz;
		Project(&m_destX, &m_destZ);
		m_coolDown = 1.0f;
	} else if (std::sqrt(m_vx * m_vx + m_vz * m_vz) <= 1.0f && m_coolDown <= 0.0f) {
		Wander();
	}
}

void TestRoom::MoveAgent(float dt)
{
	float nx, nz, remaining;
	NextCorner(m_ex, m_ez, m_destX, m_destZ, &nx, &nz, &remaining);
	float dx = nx - m_ex, dz = nz - m_ez;
	const float d = std::sqrt(dx * dx + dz * dz);
	float wantX = 0.0f, wantZ = 0.0f;
	if (d > 1e-4f && remaining > 1e-3f) {
		// autoBraking: frena para pararse justo en el destino.
		float speed = kAgentSpeed;
		const float brake = std::sqrt(2.0f * kAgentAccel * remaining);
		if (brake < speed) speed = brake;
		wantX = dx / d * speed;
		wantZ = dz / d * speed;
	}
	float ax = wantX - m_vx, az = wantZ - m_vz;
	const float a = std::sqrt(ax * ax + az * az), maxA = kAgentAccel * dt;
	if (a > maxA) { ax *= maxA / a; az *= maxA / a; }
	m_vx += ax;
	m_vz += az;
	const float step = std::sqrt(m_vx * m_vx + m_vz * m_vz) * dt;
	if (remaining > 1e-3f && step >= remaining && d >= remaining - 1e-3f) {
		m_ex = m_destX;               // llega
		m_ez = m_destZ;
		m_vx = m_vz = 0.0f;
		return;
	}
	m_ex += m_vx * dt;
	m_ez += m_vz * dt;
	Project(&m_ex, &m_ez);
}

void TestRoom::Update(float dt, Game& game, float fwd, float str, bool run)
{
	// --- PlayerMovement ---
	const float prevX = game.px, prevZ = game.pz;
	const float sy = std::sin(game.yaw), cy = std::cos(game.yaw);
	// a = transform.right * Strafe, b = transform.forward * Forward
	const float mx = cy * str + sy * fwd, mz = -sy * str + cy * fwd;
	const float mag = std::sqrt(mx * mx + mz * mz);
	if (mag > 1e-4f) {
		const float speed = (m_stamina > 0.0f && run) ? kRunSpeed : kWalkSpeed;
		const float sens = mag > 1.0f ? 1.0f : mag;
		game.px += mx / mag * speed * sens * dt;
		game.pz += mz / mag * speed * sens * dt;
	}
	PushOutOfWalls(&game.px, &game.pz, kPlayerRadius);
	const float movedX = game.px - prevX, movedZ = game.pz - prevZ;
	const float vel = std::sqrt(movedX * movedX + movedZ * movedZ) / dt;
	// StaminaUpdate
	if (vel > 0.001f) {
		if (run) {
			m_stamina -= kStaminaDrop * dt;
			if (m_stamina < 0.0f) m_stamina = 0.0f;
		}
	} else if (m_stamina < kStaminaMax) {
		m_stamina += kStaminaRise * dt;
	}

	// --- AgentTest ---
	if (m_coolDown > 0.0f) m_coolDown -= dt;
	m_fixedAcc += dt;
	while (m_fixedAcc >= kFixedStep) {
		m_fixedAcc -= kFixedStep;
		FixedStep(game);
	}
	MoveAgent(dt);
}

void TestRoom::Render(shaderProgram_s* program, int uProjection, int uModelView,
                      const C3D_Mtx& projection, float camX, float camZ, float yaw)
{
	if (!s_vbo || !s_t3x) return;
	C3D_BindProgram(program);
	C3D_AlphaTest(true, GPU_GREATER, 0x7F);
	C3D_TexBind(0, &s_tex);
	C3D_TexEnv* env = C3D_GetTexEnv(0);
	C3D_TexEnvInit(env);
	C3D_TexEnvSrc(env, C3D_RGB, GPU_TEXTURE0, GPU_PRIMARY_COLOR, GPU_PRIMARY_COLOR);
	C3D_TexEnvFunc(env, C3D_RGB, GPU_MODULATE);
	C3D_TexEnvSrc(env, C3D_Alpha, GPU_TEXTURE0, GPU_PRIMARY_COLOR, GPU_PRIMARY_COLOR);
	C3D_TexEnvFunc(env, C3D_Alpha, GPU_REPLACE);
	for (int stage = 1; stage < 6; ++stage) C3D_TexEnvInit(C3D_GetTexEnv(stage));
	C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_ONE, GPU_ZERO, GPU_ONE, GPU_ZERO);
	C3D_AttrInfo* attr = C3D_GetAttrInfo();
	AttrInfo_Init(attr);
	AttrInfo_AddLoader(attr, 0, GPU_FLOAT, 3);
	AttrInfo_AddLoader(attr, 1, GPU_FLOAT, 4);
	AttrInfo_AddLoader(attr, 2, GPU_FLOAT, 2);
	C3D_BufInfo* buf = C3D_GetBufInfo();
	BufInfo_Init(buf);
	BufInfo_Add(buf, s_vbo, sizeof(SchoolVertex), 3, 0x210);
	C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, uProjection, &projection);

	// Default-Skybox: solo rotacion, sin profundidad.
	C3D_Mtx skyView;
	Mtx_Identity(&skyView);
	Mtx_RotateY(&skyView, -yaw, true);
	C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, uModelView, &skyView);
	C3D_CullFace(GPU_CULL_NONE);
	C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
	C3D_DrawArrays(GPU_TRIANGLES, 0, s_skyCount);
	C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_ALL);

	C3D_Mtx view;
	Mtx_Identity(&view);
	Mtx_RotateY(&view, -yaw, true);
	Mtx_Translate(&view, -camX, -EyeHeight(), -camZ, true);
	C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, uModelView, &view);
	C3D_CullFace(GPU_CULL_BACK_CCW);
	C3D_DrawArrays(GPU_TRIANGLES, s_skyCount, s_levelCount);
	C3D_CullFace(GPU_CULL_NONE);

	// Caras PlaceFace (Billboard.cs): TestClicker y TestEnemy.
	if (!s_sprVbo || !s_faceT3x) return;
	const float cy = std::cos(yaw), sy = std::sin(yaw);
	const float pos[2][2] = { { kClickerX, kClickerZ }, { m_ex, m_ez } };
	int n = 0;
	for (int s = 0; s < 2; ++s) {
		float c[4][3];
		const float us[4] = { -1.0f, 1.0f, 1.0f, -1.0f }, vs[4] = { -1.0f, -1.0f, 1.0f, 1.0f };
		for (int k = 0; k < 4; ++k) {
			const float u = us[k] * kFaceHalfW, v = vs[k] * kFaceHalfH;
			c[k][0] = pos[s][0] + u * cy;
			c[k][1] = kFaceY + v;
			c[k][2] = pos[s][1] - u * sy;
		}
		const float uv[4][2] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } };
		const int idx[6] = { 0, 1, 2, 0, 2, 3 };
		for (int k = 0; k < 6; ++k) {
			SchoolVertex& v = s_sprVbo[n++];
			v.pos[0] = c[idx[k]][0]; v.pos[1] = c[idx[k]][1]; v.pos[2] = c[idx[k]][2];
			v.color[0] = v.color[1] = v.color[2] = v.color[3] = 1.0f;
			AtlasUv(s_faceT3x, 0, uv[idx[k]][0], uv[idx[k]][1], v.uv);
		}
	}
	GSPGPU_FlushDataCache(s_sprVbo, (u32)n * sizeof(SchoolVertex));
	buf = C3D_GetBufInfo();           // marca el BufInfo como modificado
	BufInfo_Init(buf);
	BufInfo_Add(buf, s_sprVbo, sizeof(SchoolVertex), 3, 0x210);
	C3D_TexBind(0, &s_faceTex);
	C3D_DrawArrays(GPU_TRIANGLES, 0, n);
}

} // namespace bb
