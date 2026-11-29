#include "secret.h"

#include <tex3ds.h>
#include <cmath>

#include "audio.h"
#include "secret_data.h"
#include "secret_geometry.h"
#include "secret_sprites_t3x.h"
#include "secret_t3x.h"
#include "vertex.h"
#include "walls.h"

namespace bb {

namespace {

C3D_Tex         s_tex;
Tex3DS_Texture  s_t3x = NULL;
C3D_Tex         s_sprTex;
Tex3DS_Texture  s_sprT3x = NULL;
SchoolVertex*   s_vbo = NULL;        // cielo, nivel y puerta (cerrada + abierta)
SchoolVertex*   s_sprVbo = NULL;     // billboards (se reescriben cada frame)
int s_skyFirst, s_skyCount, s_levelFirst, s_levelCount, s_doorFirst, s_doorCount;

// Centro de la puerta (_DoorOut) y su plano para el raycast de Interact.
const float kDoorX = (kSecretDoorBox[0] + kSecretDoorBox[1]) * 0.5f;
const float kDoorZ = (kSecretDoorBox[2] + kSecretDoorBox[3]) * 0.5f;

void AtlasUv(Tex3DS_Texture t3x, int tex, float u, float v, float out[2])
{
	const Tex3DS_SubTexture* sub = Tex3DS_GetSubTexture(t3x, (size_t)tex);
	float bl[2], br[2], tr[2], tl[2];
	Tex3DS_SubTextureBottomLeft(sub,  &bl[0], &bl[1]);
	Tex3DS_SubTextureBottomRight(sub, &br[0], &br[1]);
	Tex3DS_SubTextureTopRight(sub,    &tr[0], &tr[1]);
	Tex3DS_SubTextureTopLeft(sub,     &tl[0], &tl[1]);
	// Medio texel hacia dentro: con el filtro bilineal el borde mezclaba el
	// texel vecino del atlas y dejaba un marco claro alrededor de la foto
	// falsa, que en Unity (textura suelta, Clamp) no existe.
	const float hu = 0.5f / sub->width, hv = 0.5f / sub->height;
	u = u < hu ? hu : (u > 1.0f - hu ? 1.0f - hu : u);
	v = v < hv ? hv : (v > 1.0f - hv ? 1.0f - hv : v);
	const float iu = 1.0f - u, iv = 1.0f - v;
	out[0] = bl[0] * iu * iv + br[0] * u * iv + tr[0] * u * v + tl[0] * iu * v;
	out[1] = bl[1] * iu * iv + br[1] * u * iv + tr[1] * u * v + tl[1] * iu * v;
}

int AppendQuad(const GeoQuad& q, float scale, int n)
{
	const int idx[6] = { 0, 1, 2, 0, 2, 3 };
	for (int k = 0; k < 6; ++k) {
		const int i = idx[k];
		SchoolVertex& v = s_vbo[n++];
		v.pos[0] = q.v[i][0] * scale;
		v.pos[1] = q.v[i][1] * scale;
		v.pos[2] = q.v[i][2] * scale;
		v.color[0] = q.color[0]; v.color[1] = q.color[1];
		v.color[2] = q.color[2]; v.color[3] = q.color[3];
		AtlasUv(s_t3x, q.tex, q.uv[i][0], q.uv[i][1], v.uv);
	}
	return n;
}

void Dist2(float ax, float az, float bx, float bz, float* d2)
{
	const float dx = ax - bx, dz = az - bz;
	*d2 = dx * dx + dz * dz;
}

} // namespace

void SecretLevel::Init()
{
	s_t3x = Tex3DS_TextureImport(secret_t3x, secret_t3x_size, &s_tex, NULL, false);
	if (s_t3x) {
		C3D_TexSetFilter(&s_tex, GPU_NEAREST, GPU_NEAREST);
		C3D_TexSetWrap(&s_tex, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
	}
	s_sprT3x = Tex3DS_TextureImport(secret_sprites_t3x, secret_sprites_t3x_size, &s_sprTex, NULL, false);
	if (s_sprT3x) C3D_TexSetFilter(&s_sprTex, GPU_NEAREST, GPU_NEAREST);

	s_skyFirst = 0;
	s_skyCount = kSecretSkyQuads_count * 6;
	s_levelFirst = s_skyCount;
	s_levelCount = kSecretSchoolQuads_count * 6;
	s_doorFirst = s_levelFirst + s_levelCount;
	s_doorCount = kSecretDoorQuadsPerState * 6;   // por estado
	s_vbo = (SchoolVertex*)linearAlloc((size_t)(s_doorFirst + 2 * s_doorCount) * sizeof(SchoolVertex));
	s_sprVbo = (SchoolVertex*)linearAlloc((size_t)kSecretSprites_count * 6 * sizeof(SchoolVertex));
	if (!s_vbo || !s_t3x) return;
	int n = 0;
	for (int q = 0; q < kSecretSkyQuads_count; ++q) n = AppendQuad(kSecretSkyQuads[q], 400.0f, n);
	for (int q = 0; q < kSecretSchoolQuads_count; ++q) n = AppendQuad(kSecretSchoolQuads[q], 1.0f, n);
	for (int q = 0; q < 2 * kSecretDoorQuadsPerState; ++q) n = AppendQuad(kSecretDoorQuads[q], 1.0f, n);
	GSPGPU_FlushDataCache(s_vbo, (u32)n * sizeof(SchoolVertex));
}

void SecretLevel::Exit()
{
	if (s_sprVbo) linearFree(s_sprVbo);
	if (s_vbo) linearFree(s_vbo);
	s_sprVbo = s_vbo = NULL;
	if (s_sprT3x) { Tex3DS_TextureFree(s_sprT3x); C3D_TexDelete(&s_sprTex); }
	if (s_t3x) { Tex3DS_TextureFree(s_t3x); C3D_TexDelete(&s_tex); }
	s_sprT3x = s_t3x = NULL;
}

void SecretLevel::Enter(Game& game)
{
	game.px = kSecretPlayerX;
	game.pz = kSecretPlayerZ;
	game.yaw = kSecretPlayerYaw;
	m_openTime = 0.0f;
	m_open = false;
	m_played = false;
	m_voices[0] = m_voices[1] = 0;
	Walls::SetSecretLevel(true);
}

void SecretLevel::Leave()
{
	Walls::SetSecretLevel(false);
}

void SecretLevel::Interact(const Game& game)
{
	// DoorScript: raycast del centro de la pantalla contra el trigger de la
	// puerta y jugador a menos de openingDistance de ella.
	float d2;
	Dist2(game.px, game.pz, kDoorX, kDoorZ, &d2);
	if (d2 >= kSecretDoorOpeningDistance * kSecretDoorOpeningDistance) return;
	const float dx = std::sin(game.yaw), dz = std::cos(game.yaw);
	if (std::fabs(dz) < 1e-4f) return;
	const float t = (kDoorZ - game.pz) / dz;
	if (t <= 0.0f) return;
	const float hx = game.px + dx * t;
	if (hx < kSecretDoorBox[0] || hx > kSecretDoorBox[1]) return;
	// OpenDoor(): sonido si no estaba abierta, 3 s abierta.
	if (!m_open) {
		const Audio::Spatial src = { kDoorX, kDoorZ, 5.0f, 125.0f, false };
		Audio::Play3D(CLIP_DOOR_OPEN, src);
	}
	m_open = true;
	m_openTime = 3.0f;
	Walls::SetSecretDoorClosed(false);
}

bool SecretLevel::Update(float dt, const Game& game, bool playerCollider)
{
	// DoorScript.Update: se cierra sola (con su sonido) a los 3 s.
	if (m_openTime > 0.0f) m_openTime -= dt;
	if (m_openTime <= 0.0f && m_open) {
		m_open = false;
		Walls::SetSecretDoorClosed(true);
		const Audio::Spatial src = { kDoorX, kDoorZ, 5.0f, 125.0f, false };
		Audio::Play3D(CLIP_DOOR_CLOSE, src);
	}

	// Script.OnTriggerEnter("Player"): la grabacion, una vez por fuente.
	float d2;
	Dist2(game.px, game.pz, kFilename2X, kFilename2Z, &d2);
	const float r = kFilename2Radius + PLAYER_COLLISION_RADIUS;
	if (!m_played && playerCollider && d2 < r * r) {
		const Audio::Spatial src = { kFilename2X, kFilename2Z, 10.0f, 500.0f, false };
		m_voices[0] = Audio::Play3D(CLIP_RECORDING, src);
		m_voices[1] = Audio::Play3D(CLIP_RECORDING, src);
		m_played = true;
	}
	// Script.Update: acabado el audio, Application.Quit().
	return m_played && !Audio::IsPlaying(m_voices[0]) && !Audio::IsPlaying(m_voices[1]);
}

void SecretLevel::Render(shaderProgram_s* program, int uProjection, int uModelView,
                         const C3D_Mtx& projection, float camX, float camZ, float eye, float yaw)
{
	if (!s_vbo || !s_t3x) return;
	C3D_BindProgram(program);
	C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_ALL);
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

	// Cielo (Skybox/6 Sided): solo rotacion, sin profundidad.
	C3D_Mtx skyView;
	Mtx_Identity(&skyView);
	Mtx_RotateY(&skyView, -yaw, true);
	C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, uModelView, &skyView);
	C3D_CullFace(GPU_CULL_NONE);
	C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
	C3D_DrawArrays(GPU_TRIANGLES, s_skyFirst, s_skyCount);
	C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_ALL);

	C3D_Mtx view;
	Mtx_Identity(&view);
	Mtx_RotateY(&view, -yaw, true);
	Mtx_Translate(&view, -camX, -eye, -camZ, true);
	C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, uModelView, &view);
	C3D_CullFace(GPU_CULL_BACK_CCW);
	C3D_DrawArrays(GPU_TRIANGLES, s_levelFirst, s_levelCount);
	// Puerta: materiales 'closed' o 'open' de DoorScript.
	C3D_DrawArrays(GPU_TRIANGLES, s_doorFirst + (m_open ? s_doorCount : 0), s_doorCount);
	C3D_CullFace(GPU_CULL_NONE);

	// Billboards (Billboard.cs): platano, Baldi y filename2.
	if (!s_sprVbo || !s_sprT3x) return;
	// Billboard.cs con el padre girado y escalado (el Baldi): esquina (u, v)
	// -> centro + K * Rcamara * (u, v, 0). Rcamara = Euler(0, yaw, 0):
	// (u, v, 0) -> (u cos, v, -u sin). Con K = identidad es un billboard normal.
	const float cy = std::cos(yaw), sy = std::sin(yaw);
	int n = 0;
	for (int s = 0; s < kSecretSprites_count; ++s) {
		const SecretSprite& b = kSecretSprites[s];
		float c[4][3];
		const float us[4] = { -0.5f, 0.5f, 0.5f, -0.5f }, vs[4] = { -0.5f, -0.5f, 0.5f, 0.5f };
		for (int k = 0; k < 4; ++k) {
			const float u = us[k] * b.w, v = vs[k] * b.h;
			const float r[3] = { u * cy, v, -u * sy };
			for (int a = 0; a < 3; ++a)
				c[k][a] = (a == 0 ? b.x : a == 1 ? b.y : b.z) +
				          b.k[a * 3 + 0] * r[0] + b.k[a * 3 + 1] * r[1] + b.k[a * 3 + 2] * r[2];
		}
		const float uv[4][2] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } };
		const int idx[6] = { 0, 1, 2, 0, 2, 3 };
		for (int k = 0; k < 6; ++k) {
			SchoolVertex& v = s_sprVbo[n++];
			v.pos[0] = c[idx[k]][0]; v.pos[1] = c[idx[k]][1]; v.pos[2] = c[idx[k]][2];
			v.color[0] = v.color[1] = v.color[2] = v.color[3] = 1.0f;
			AtlasUv(s_sprT3x, b.tex, uv[idx[k]][0], uv[idx[k]][1], v.uv);
		}
	}
	GSPGPU_FlushDataCache(s_sprVbo, (u32)n * sizeof(SchoolVertex));
	// C3D_GetBufInfo() marca el BufInfo como modificado: sin volver a pedirlo,
	// la GPU seguiria leyendo el VBO del nivel.
	buf = C3D_GetBufInfo();
	BufInfo_Init(buf);
	BufInfo_Add(buf, s_sprVbo, sizeof(SchoolVertex), 3, 0x210);
	C3D_TexBind(0, &s_sprTex);
	C3D_DrawArrays(GPU_TRIANGLES, 0, n);
}

} // namespace bb
