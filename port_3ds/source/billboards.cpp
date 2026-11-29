#include "billboards.h"
#include "walls.h"

#include "billboards_t3x.h"
#include "billboard_data.h"

#include <cmath>
#include <cstdlib>

namespace bb {

void Billboards::Init()
{
	m_t3x = Tex3DS_TextureImport(billboards_t3x, billboards_t3x_size,
	                             &m_tex, NULL, false);
	if (!m_t3x) svcBreak(USERBREAK_PANIC);
	if (Tex3DS_GetNumSubTextures(m_t3x) != (size_t)kBillboardTextures_count)
		svcBreak(USERBREAK_PANIC);
	// filterMode 0 (Point) en los .meta originales.
	C3D_TexSetFilter(&m_tex, GPU_NEAREST, GPU_NEAREST);
	C3D_TexSetWrap(&m_tex, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);

	m_vbo = (SchoolVertex*)linearAlloc((size_t)(kBillboards_count + kNotebooks_count + kPickups_count +
	                                            kDevices_count + Items::kMaxSprays + Items::kMaxAlarms + 6) *
	                                   6 * sizeof(SchoolVertex));
	m_texUv = (float (*)[4][2])std::malloc((size_t)kBillboardTextures_count * sizeof(*m_texUv));
	for (int i = 0; i < kBillboardTextures_count; ++i) {
		const Tex3DS_SubTexture* sub = Tex3DS_GetSubTexture(m_t3x, (size_t)i);
		float (*uv)[2] = m_texUv[i];
		Tex3DS_SubTextureBottomLeft(sub,  &uv[0][0], &uv[0][1]);
		Tex3DS_SubTextureBottomRight(sub, &uv[1][0], &uv[1][1]);
		Tex3DS_SubTextureTopRight(sub,    &uv[2][0], &uv[2][1]);
		Tex3DS_SubTextureTopLeft(sub,     &uv[3][0], &uv[3][1]);
	}
	m_pkUv = (float (*)[4][2])std::malloc((size_t)(kPickups_count > 0 ? kPickups_count : 1) *
	                                      sizeof(*m_pkUv));
	for (int i = 0; i < kPickups_count; ++i) {
		const Tex3DS_SubTexture* sub = Tex3DS_GetSubTexture(m_t3x, (size_t)kPickups[i].tex);
		float (*uv)[2] = m_pkUv[i];
		Tex3DS_SubTextureBottomLeft(sub,  &uv[0][0], &uv[0][1]);
		Tex3DS_SubTextureBottomRight(sub, &uv[1][0], &uv[1][1]);
		Tex3DS_SubTextureTopRight(sub,    &uv[2][0], &uv[2][1]);
		Tex3DS_SubTextureTopLeft(sub,     &uv[3][0], &uv[3][1]);
	}
	m_uv = (float (*)[4][2])std::malloc((size_t)kBillboards_count * sizeof(*m_uv));
	m_nbUv = (float (*)[4][2])std::malloc((size_t)(kNotebooks_count > 0 ? kNotebooks_count : 1) *
	                                      sizeof(*m_nbUv));
	for (int i = 0; i < kNotebooks_count; ++i) {
		const Tex3DS_SubTexture* sub = Tex3DS_GetSubTexture(m_t3x, (size_t)kNotebooks[i].tex);
		float (*uv)[2] = m_nbUv[i];
		Tex3DS_SubTextureBottomLeft(sub,  &uv[0][0], &uv[0][1]);
		Tex3DS_SubTextureBottomRight(sub, &uv[1][0], &uv[1][1]);
		Tex3DS_SubTextureTopRight(sub,    &uv[2][0], &uv[2][1]);
		Tex3DS_SubTextureTopLeft(sub,     &uv[3][0], &uv[3][1]);
	}

	// Esquinas: abajo-izq, abajo-der, arriba-der, arriba-izq. Tex3DS respeta
	// la posible rotacion de la region del atlas.
	for (int i = 0; i < kBillboards_count; ++i) {
		const BillboardDef& b = kBillboards[i];
		const Tex3DS_SubTexture* sub = Tex3DS_GetSubTexture(m_t3x, (size_t)b.tex);
		float (*uv)[2] = m_uv[i];
		Tex3DS_SubTextureBottomLeft(sub,  &uv[0][0], &uv[0][1]);
		Tex3DS_SubTextureBottomRight(sub, &uv[1][0], &uv[1][1]);
		Tex3DS_SubTextureTopRight(sub,    &uv[2][0], &uv[2][1]);
		Tex3DS_SubTextureTopLeft(sub,     &uv[3][0], &uv[3][1]);
		if (b.flipX) {
			for (int k = 0; k < 2; ++k) {
				float t = uv[0][k]; uv[0][k] = uv[1][k]; uv[1][k] = t;
				t = uv[3][k]; uv[3][k] = uv[2][k]; uv[2][k] = t;
			}
		}
	}
}

void Billboards::Exit()
{
	std::free(m_texUv);
	std::free(m_pkUv);
	std::free(m_nbUv);
	std::free(m_uv);
	linearFree(m_vbo);
	Tex3DS_TextureFree(m_t3x);
	C3D_TexDelete(&m_tex);
}

size_t Billboards::EmitQuad(size_t n, float cx, float cy, float cz, float halfW, float halfH,
                            float rx, float rz, int tex)
{
	const int idx[6] = {0, 1, 2, 0, 2, 3};
	const float corners[4][3] = {
		{ cx - rx * halfW, cy - halfH, cz - rz * halfW },
		{ cx + rx * halfW, cy - halfH, cz + rz * halfW },
		{ cx + rx * halfW, cy + halfH, cz + rz * halfW },
		{ cx - rx * halfW, cy + halfH, cz - rz * halfW },
	};
	for (int k = 0; k < 6; ++k) {
		const int c = idx[k];
		SchoolVertex& v = m_vbo[n++];
		v.pos[0] = corners[c][0];
		v.pos[1] = corners[c][1];
		v.pos[2] = corners[c][2];
		v.color[0] = v.color[1] = v.color[2] = v.color[3] = 1.0f;
		v.uv[0] = m_texUv[tex][c][0];
		v.uv[1] = m_texUv[tex][c][1];
	}
	return n;
}

void Billboards::Render(shaderProgram_s* program, int uProjection, int uModelView,
                        const C3D_Mtx& projection, const C3D_Mtx& view, float camYaw,
                        const Notebooks& notebooks, const Items& items,
                        const Bully& bully, const Crafters& crafters,
                        const Sweep& sweep, const Playtime& playtime,
                        const Prize& prize, const Principal& principal, float camX, float camZ)
{

	// Billboard.cs: LookAt(pos + camRot * forward). La camara solo gira en Y,
	// asi que el eje "derecha" del sprite es el de la camara y "arriba" es Y.
	const float rx = std::cos(camYaw), rz = -std::sin(camYaw);
	const int idx[6] = {0, 1, 2, 0, 2, 3};
	size_t n = 0;
	for (int i = 0; i < kBillboards_count; ++i) {
		const BillboardDef& b = kBillboards[i];
		// Los de una salida (cartel EXIT, planta) bajan y suben con ella.
		const float by = b.y + (b.entrance >= 0 ? Walls::EntranceOffset(b.entrance) : 0.0f);
		const float corners[4][3] = {
			{ b.x - rx * b.halfW, by - b.halfH, b.z - rz * b.halfW },
			{ b.x + rx * b.halfW, by - b.halfH, b.z + rz * b.halfW },
			{ b.x + rx * b.halfW, by + b.halfH, b.z + rz * b.halfW },
			{ b.x - rx * b.halfW, by + b.halfH, b.z - rz * b.halfW },
		};
		for (int k = 0; k < 6; ++k) {
			const int c = idx[k];
			SchoolVertex& v = m_vbo[n++];
			v.pos[0] = corners[c][0];
			v.pos[1] = corners[c][1];
			v.pos[2] = corners[c][2];
			v.color[0] = v.color[1] = v.color[2] = v.color[3] = 1.0f; // Sprites-Default
			v.uv[0] = m_uv[i][c][0];
			v.uv[1] = m_uv[i][c][1];
		}
	}
	// Cuadernos que siguen en su sitio: sprite hijo en y + SpriteLift().
	const float lift = notebooks.SpriteLift();
	for (int i = 0; i < kNotebooks_count; ++i) {
		if (!notebooks.Up(i)) continue;
		const NotebookDef& b = kNotebooks[i];
		const float cy = b.y + lift;
		const float corners[4][3] = {
			{ b.x - rx * b.halfW, cy - b.halfH, b.z - rz * b.halfW },
			{ b.x + rx * b.halfW, cy - b.halfH, b.z + rz * b.halfW },
			{ b.x + rx * b.halfW, cy + b.halfH, b.z + rz * b.halfW },
			{ b.x - rx * b.halfW, cy + b.halfH, b.z - rz * b.halfW },
		};
		for (int k = 0; k < 6; ++k) {
			const int c = idx[k];
			SchoolVertex& v = m_vbo[n++];
			v.pos[0] = corners[c][0];
			v.pos[1] = corners[c][1];
			v.pos[2] = corners[c][2];
			v.color[0] = v.color[1] = v.color[2] = v.color[3] = 1.0f;
			v.uv[0] = m_nbUv[i][c][0];
			v.uv[1] = m_nbUv[i][c][1];
		}
	}
	// Pickups activos (PickupScript + PickupAnimationScript: misma flotacion).
	for (int i = 0; i < kPickups_count; ++i) {
		if (!items.Up(i)) continue;
		const PickupDef& b = kPickups[i];
		const float px = items.X(i), pz = items.Z(i);
		const float cy = b.y + lift;
		const float corners[4][3] = {
			{ px - rx * b.halfW, cy - b.halfH, pz - rz * b.halfW },
			{ px + rx * b.halfW, cy - b.halfH, pz + rz * b.halfW },
			{ px + rx * b.halfW, cy + b.halfH, pz + rz * b.halfW },
			{ px - rx * b.halfW, cy + b.halfH, pz - rz * b.halfW },
		};
		for (int k = 0; k < 6; ++k) {
			const int c = idx[k];
			SchoolVertex& v = m_vbo[n++];
			v.pos[0] = corners[c][0];
			v.pos[1] = corners[c][1];
			v.pos[2] = corners[c][2];
			v.color[0] = v.color[1] = v.color[2] = v.color[3] = 1.0f;
			v.uv[0] = m_pkUv[i][c][0];
			v.uv[1] = m_pkUv[i][c][1];
		}
	}
	// Radiocasete y telefono (Billboard): abiertos o con closedSprite.
	for (int i = 0; i < kDevices_count; ++i) {
		const DeviceDef& d = kDevices[i];
		if (items.DeviceClosed(i))
			n = EmitQuad(n, d.sx, d.sy, d.sz, d.closedHalfW, d.closedHalfH, rx, rz, d.texClosed);
		else
			n = EmitQuad(n, d.sx, d.sy, d.sz, d.halfW, d.halfH, rx, rz, d.texOpen);
	}
	// Despertadores dejados en el suelo (AlarmClockDrop con Billboard).
	for (int i = 0; i < Items::kMaxAlarms; ++i) {
		const Items::Alarm& a = items.GetAlarm(i);
		if (a.live) n = EmitQuad(n, a.x, a.y, a.z, kAlarmHalf, kAlarmHalf, rx, rz, kAlarmTex);
	}
	// Sprays de BSODA: sin Billboard; conservan la rotacion de la camara del
	// momento en que se lanzaron (plano perpendicular a su direccion).
	for (int i = 0; i < Items::kMaxSprays; ++i) {
		const Items::Spray& s = items.GetSpray(i);
		if (!s.live) continue;
		n = EmitQuad(n, s.x, 4.0f, s.z, kSprayHalf, kSprayHalf,
		             std::cos(s.yaw), -std::sin(s.yaw), kSprayTex);
	}
	// Its a Bully (BullySprite con Billboard) mientras esta en el mapa.
	if (bully.Active())
		n = EmitQuad(n, bully.X(), kBullyY, bully.Z(), kBullyHalf, kBullyHalf, rx, rz, kBullyTex);
	// Arts and Crafters: sprite normal o enfadado (CraftersSprite, Billboard).
	if (crafters.SpriteVisible()) {
		if (crafters.Angry())
			n = EmitQuad(n, crafters.X(), kCraftersSpriteY, crafters.Z(), kCraftersAngryHalfW,
			             kCraftersAngryHalfH, rx, rz, kCraftersAngryTex);
		else
			n = EmitQuad(n, crafters.X(), kCraftersSpriteY, crafters.Z(), kCraftersHalfW,
			             kCraftersHalfH, rx, rz, kCraftersTex);
	}
	// Gotta Sweep (SweepSprite, Billboard): siempre visible mientras existe.
	if (sweep.Present())
		n = EmitQuad(n, sweep.X(), kSweepSpriteY, sweep.Z(), kSweepHalfW, kSweepHalfH, rx, rz, kSweepTex);
	// Playtime (PlaytimeSprite, Billboard): Playtime.anim o PlaytimeSad.
	if (playtime.Present())
		n = EmitQuad(n, playtime.X(), kPlaytimeSpriteY, playtime.Z(), kPlaytimeHalfW, kPlaytimeHalfH,
		             rx, rz, playtime.Texture());
	// 1st Prize (PrizeSprite, Billboard): uno de 16 sprites segun la camara.
	if (prize.Present())
		n = EmitQuad(n, prize.X(), kPrizeSpriteY, prize.Z(), kPrizeHalfW, kPrizeHalfH,
		             rx, rz, prize.Texture(camX, camZ));
	// Principal of the Thing (PrincipalSprite, Billboard).
	if (principal.Present())
		n = EmitQuad(n, principal.X(), kPrincipalSpriteY, principal.Z(), kPrincipalHalfW, kPrincipalHalfH,
		             rx, rz, kPrincipalTex);
	if (n == 0) return;

	// El VBO se reescribe cada frame: vaciar la cache para que la GPU lo vea.
	GSPGPU_FlushDataCache(m_vbo, n * sizeof(SchoolVertex));

	C3D_BindProgram(program);
	C3D_CullFace(GPU_CULL_NONE);
	C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_ALL);
	C3D_AlphaTest(true, GPU_GREATER, 0x7F);   // PNG con alfa recortado
	C3D_TexBind(0, &m_tex);
	C3D_TexEnv* env = C3D_GetTexEnv(0);
	C3D_TexEnvInit(env);
	C3D_TexEnvSrc(env, C3D_RGB, GPU_TEXTURE0, GPU_PRIMARY_COLOR, GPU_PRIMARY_COLOR);
	C3D_TexEnvFunc(env, C3D_RGB, GPU_MODULATE);
	C3D_TexEnvSrc(env, C3D_Alpha, GPU_TEXTURE0, GPU_PRIMARY_COLOR, GPU_PRIMARY_COLOR);
	C3D_TexEnvFunc(env, C3D_Alpha, GPU_REPLACE);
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
	C3D_DrawArrays(GPU_TRIANGLES, 0, (int)n);
}

} // namespace bb
