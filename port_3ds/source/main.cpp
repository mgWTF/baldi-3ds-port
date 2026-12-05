// Baldi's Basics Classic 1.4.3 -> 3DS (fan port, no comercial).
// Copyright original: mystman12 / Basically Games.
// Version estable: solo escuela exportada + Baldi, sin HUD ni minijuego.

#include <3ds.h>
#include <citro3d.h>
#include <citro2d.h>
#include <tex3ds.h>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "school_shbin.h"
#include "sprite_shbin.h"
#include "baldi_t3x.h"
#include "baldi_wave_t3x.h"
#include "door_data.h"
#include "school_t3x.h"
#include "posters_t3x.h"
#include "poster_data.h"
#include "school_geometry.h"
#include "doors_t3x.h"
#include "doors.h"
#include "billboards.h"
#include "walls.h"
#include "vertex.h"
#include "game.h"
#include "mathgame.h"
#include "hud.h"
#include "audio.h"
#include "bully.h"
#include "crafters.h"
#include "sweep.h"
#include "playtime.h"
#include "prize.h"
#include "principal.h"
#include "secret.h"
#include "testroom.h"
#include "menu.h"

#define CLEAR_COLOR 0x8CB4D8FF

#define DISPLAY_TRANSFER_FLAGS \
	(GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) | GX_TRANSFER_RAW_COPY(0) | \
	 GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8) | \
	 GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))

struct SpriteVertex { float pos[3]; float uv[2]; };

static DVLB_s* s_dvlb;
static shaderProgram_s s_program;
static int s_uProjection, s_uModelView;
static C3D_Mtx s_projection;
static C3D_Mtx s_view;
static SchoolVertex* s_vbo;
static size_t s_vertexCount;     // vertices de la escuela
static size_t s_skyFirst;        // primer vertice del skybox (mismo VBO)
static size_t s_skyCount;
static size_t s_entranceFirst;   // quads de las salidas (EntranceScript), mismo VBO
static C3D_Tex s_schoolAtlasTex;
static Tex3DS_Texture s_schoolAtlasT3x;
// Posteres a 200x200 en su propio atlas (tools/make_poster_atlas.py), en la
// unidad de textura 1. El alfa de cada vertice elige: 1 = escuela, 0 = poster.
static C3D_Tex s_posterAtlasTex;
static Tex3DS_Texture s_posterAtlasT3x;

static DVLB_s* s_spriteDvlb;
static shaderProgram_s s_spriteProgram;
static int s_spriteUProj, s_spriteUMv;
static C3D_Tex s_baldiTex;
static Tex3DS_Texture s_baldiT3x;
static C3D_Tex s_waveTex;            // Baldi tutor (BaldiWave.anim)
static Tex3DS_Texture s_waveT3x;
static SpriteVertex* s_spriteVbo;

static C3D_RenderTarget* s_bottomTarget;
static bb::MathGame s_math;
static bb::Doors s_doors;
static bb::Billboards s_billboards;
static bb::Notebooks s_notebooks;
static bb::Items s_items;
static bb::Bully s_bully;
static bb::Crafters s_crafters;
static bb::Sweep s_sweep;
static bb::Playtime s_playtime;
static bb::Prize s_prize;
static bb::Principal s_principal;
static bb::SecretLevel s_secretLevel;   // Secret.unity (final secreto)
static bb::TestRoom    s_testRoom;      // TestRoom.unity (codigo 31718)
static bool s_navDoorBlocked[kDoors_count];

// Las puertas cerradas tapan el raycast de Baldi hacia el jugador.
static bool DoorSightBlocked(void* ctx, float x0, float z0, float x1, float z1)
{
	return static_cast<const bb::Doors*>(ctx)->SightBlocked(x0, z0, x1, z1);
}

// Nueva partida (StartButton: carga School con el modo elegido).
static void ResetRun(bb::Game& game)
{
	// UnityEngine.Random se siembra distinto en cada partida: reloj de tiempo
	// real (ms) + contador de ciclos. Antes de Init(), que ya consume numeros.
	bb::SeedRandom(osGetTime() ^ (svcGetSystemTick() << 17));
	game.Init();
	s_items.Init();
	s_bully.Init();
	s_crafters.Init();
	s_sweep.Init();
	s_playtime.Init();
	s_prize.Init();
	s_principal.Init();
	s_notebooks.Init();
	s_doors.ResetState();
	s_math = bb::MathGame();
}

// Interpola UVs locales (0..1) dentro de la subtextura del atlas. Se usan las
// cuatro esquinas de tex3ds para respetar posibles rotaciones del atlas.
static void AtlasUv(const Tex3DS_SubTexture* sub, float u, float v, float out[2])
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

// Escribe los 6 vertices (2 triangulos) de un quad del atlas en s_vbo[n..].
static size_t AppendQuad(const GeoQuad& quad, float scale, size_t n)
{
	// Los posteres salen de su atlas (unidad 1); el resto, del de la escuela.
	const int poster = (quad.tex >= 0 && quad.tex < kSchoolTextures_count) ? kPosterOfTex[quad.tex] : -1;
	const Tex3DS_SubTexture* sub = poster >= 0
		? Tex3DS_GetSubTexture(s_posterAtlasT3x, (size_t)poster)
		: Tex3DS_GetSubTexture(s_schoolAtlasT3x, (size_t)quad.tex);
	const int idx[6] = {0, 1, 2, 0, 2, 3};
	for (int k = 0; k < 6; ++k) {
		const int i = idx[k];
		s_vbo[n].pos[0] = quad.v[i][0] * scale;
		s_vbo[n].pos[1] = quad.v[i][1] * scale;
		s_vbo[n].pos[2] = quad.v[i][2] * scale;
		AtlasUv(sub, quad.uv[i][0], quad.uv[i][1], s_vbo[n].uv);
		s_vbo[n].color[0] = quad.color[0];
		s_vbo[n].color[1] = quad.color[1];
		s_vbo[n].color[2] = quad.color[2];
		// El alfa del material no se usa (el alfa sale de la textura): aqui
		// elige el atlas en SchoolRender (1 = escuela, 0 = posteres).
		s_vbo[n].color[3] = poster >= 0 ? 0.0f : 1.0f;
		++n;
	}
	return n;
}

static void SchoolInit()
{
	// Atlas con todas las texturas de muros/suelos/techos. Las originales
	// tienen maxTextureSize=128 y filterMode=Point en Unity.
	s_schoolAtlasT3x = Tex3DS_TextureImport(school_t3x, school_t3x_size,
	                                        &s_schoolAtlasTex, NULL, false);
	if (!s_schoolAtlasT3x) svcBreak(USERBREAK_PANIC);
	if (Tex3DS_GetNumSubTextures(s_schoolAtlasT3x) != (size_t)kSchoolTextures_count)
		svcBreak(USERBREAK_PANIC);
	C3D_TexSetFilter(&s_schoolAtlasTex, GPU_NEAREST, GPU_NEAREST);
	C3D_TexSetWrap(&s_schoolAtlasTex, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
	s_posterAtlasT3x = Tex3DS_TextureImport(posters_t3x, posters_t3x_size,
	                                        &s_posterAtlasTex, NULL, false);
	if (!s_posterAtlasT3x || Tex3DS_GetNumSubTextures(s_posterAtlasT3x) != (size_t)kPosterCount)
		svcBreak(USERBREAK_PANIC);
	C3D_TexSetFilter(&s_posterAtlasTex, GPU_NEAREST, GPU_NEAREST);
	C3D_TexSetWrap(&s_posterAtlasTex, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);

	// VBO: 6 vertices por quad (ya teselado segun _MainTex scale). Al final
	// van las 6 caras del skybox, escaladas para quedar dentro del far plane.
	s_vertexCount = (size_t)kSchoolQuads_count * 6;
	s_skyFirst = s_vertexCount;
	s_skyCount = (size_t)kSkyQuads_count * 6;
	s_entranceFirst = s_skyFirst + s_skyCount;
	s_vbo = (SchoolVertex*)linearAlloc((s_entranceFirst + (size_t)kEntranceQuads_count * 6) * sizeof(SchoolVertex));
	// Dos bucles separados a proposito: un indice combinado tipo
	// kSkyQuads[q - kSchoolQuads_count] hace que GCC emita el literal
	// &kSkyQuads - 22062*sizeof(GeoQuad), una direccion por debajo de la base
	// del 3DSX que el cargador rechaza ("Failed to load ROM").
	size_t n = 0;
	for (size_t q = 0; q < (size_t)kSchoolQuads_count; ++q)
		n = AppendQuad(kSchoolQuads[q], 1.0f, n);
	for (size_t q = 0; q < (size_t)kSkyQuads_count; ++q)
		n = AppendQuad(kSkyQuads[q], 400.0f, n);
	for (size_t q = 0; q < (size_t)kEntranceQuads_count; ++q)
		n = AppendQuad(kEntranceQuads[q], 1.0f, n);

	s_dvlb = DVLB_ParseFile((u32*)school_shbin, school_shbin_size);
	shaderProgramInit(&s_program);
	shaderProgramSetVsh(&s_program, &s_dvlb->DVLE[0]);
	C3D_BindProgram(&s_program);

	s_uProjection = shaderInstanceGetUniformLocation(s_program.vertexShader, "projection");
	s_uModelView  = shaderInstanceGetUniformLocation(s_program.vertexShader, "modelView");

	C3D_CullFace(GPU_CULL_NONE);
	C3D_AlphaTest(false, GPU_ALWAYS, 0);
	// PICA200 usa profundidad invertida (ver README).
	C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_ALL);

	C3D_AttrInfo* attr = C3D_GetAttrInfo();
	AttrInfo_Init(attr);
	AttrInfo_AddLoader(attr, 0, GPU_FLOAT, 3); // v0 = posicion
	AttrInfo_AddLoader(attr, 1, GPU_FLOAT, 4); // v1 = color del material
	AttrInfo_AddLoader(attr, 2, GPU_FLOAT, 2); // v2 = UV del atlas

	C3D_BufInfo* buf = C3D_GetBufInfo();
	BufInfo_Init(buf);
	BufInfo_Add(buf, s_vbo, sizeof(SchoolVertex), 3, 0x210);

	// Mismo FOV que la Main Camera original (60 grados verticales). Antes se
	// usaban 80, que en la pantalla alta daban ~108 grados horizontales en
	// vez de ~88: efecto ojo de pez, giro "demasiado rapido" y avance que
	// parecia lento respecto a la camara.
	Mtx_PerspTilt(&s_projection, C3D_AngleFromDegrees(bb::CAMERA_FOV_VERTICAL_DEG),
	              C3D_AspectRatioTop, bb::CAMERA_NEAR, 1000.0f, true);

	// --- Baldi: textura y shader de billboard ---
	// Baldi_Slap (5 fotogramas 106x256) y BaldiWave del tutor (100, 71x128).
	s_baldiT3x = Tex3DS_TextureImport(baldi_t3x, baldi_t3x_size,
	                                  &s_baldiTex, NULL, false);
	if (!s_baldiT3x) svcBreak(USERBREAK_PANIC);
	C3D_TexSetFilter(&s_baldiTex, GPU_NEAREST, GPU_NEAREST);
	s_waveT3x = Tex3DS_TextureImport(baldi_wave_t3x, baldi_wave_t3x_size,
	                                 &s_waveTex, NULL, false);
	if (!s_waveT3x) svcBreak(USERBREAK_PANIC);
	C3D_TexSetFilter(&s_waveTex, GPU_NEAREST, GPU_NEAREST);

	s_spriteDvlb = DVLB_ParseFile((u32*)sprite_shbin, sprite_shbin_size);
	shaderProgramInit(&s_spriteProgram);
	shaderProgramSetVsh(&s_spriteProgram, &s_spriteDvlb->DVLE[0]);
	s_spriteUProj = shaderInstanceGetUniformLocation(s_spriteProgram.vertexShader, "projection");
	s_spriteUMv  = shaderInstanceGetUniformLocation(s_spriteProgram.vertexShader, "modelView");
	s_spriteVbo = (SpriteVertex*)linearAlloc(6 * sizeof(SpriteVertex));
}

static void BaldiRender(const bb::Game& game, float camYaw, const C3D_Mtx& view)
{
	const float cy = std::cos(camYaw);
	const float sy = std::sin(camYaw);
	const float rx = cy, rz = -sy;  // derecha de la camara (Billboard.cs)

	// Antes del modo spoop se ve el Baldi tutor (TutorBaldi) saludando; despues,
	// Baldi con su regla. Tamanos del original: sprites a 100 px/unidad con
	// escala 2 dentro de un objeto a escala 1.6 (x3.2).
	const Tex3DS_SubTexture* sub;
	C3D_Tex* tex;
	float cx, cyw, cz, hw, hh;
	if (game.baldiActive) {
		// Baldi_Slap con el Animator a velocidad 0.5: fotogramas 0000, 0006,
		// 0012, 0018 en t = 0, 0.2, 0.267, 0.333 s y el 0024 desde 0.4 s.
		const float t = game.slapTime * 0.5f;
		const int frame = t < 0.1f ? 0 : t < 0.1333f ? 1 : t < 0.1667f ? 2 : t < 0.2f ? 3 : 4;
		sub = Tex3DS_GetSubTexture(s_baldiT3x, (size_t)frame);
		tex = &s_baldiTex;
		cx = game.bx; cz = game.bz;
		cyw = 4.017f;                       // BaldiSprite: y del Baldi (1.617) + 1.5 * 1.6
		hw = 1.06f * 3.2f * 0.5f;           // 106 px
		hh = 2.56f * 3.2f * 0.5f;           // 256 px
	} else {
		// BaldiWave a velocidad 0.5: 100 fotogramas a 30 fps reales y se
		// queda en el ultimo (sin bucle).
		int frame = (int)(game.tutorTime * 0.5f * 60.0f);
		if (frame > 99) frame = 99;
		sub = Tex3DS_GetSubTexture(s_waveT3x, (size_t)frame);
		tex = &s_waveTex;
		cx = 3.4f; cyw = 3.93f; cz = 10.0f; // BaldiTutorSprite
		hw = 1.42f * 3.2f * 0.5f;           // 142 px
		hh = 2.56f * 3.2f * 0.5f;
	}

	const float corners[4][3] = {
		{cx - rx * hw, cyw - hh, cz - rz * hw}, // abajo-izq
		{cx + rx * hw, cyw - hh, cz + rz * hw}, // abajo-der
		{cx + rx * hw, cyw + hh, cz + rz * hw}, // arriba-der
		{cx - rx * hw, cyw + hh, cz - rz * hw}  // arriba-izq
	};
	float uvs[4][2];
	Tex3DS_SubTextureBottomLeft(sub,  &uvs[0][0], &uvs[0][1]);
	Tex3DS_SubTextureBottomRight(sub, &uvs[1][0], &uvs[1][1]);
	Tex3DS_SubTextureTopRight(sub,    &uvs[2][0], &uvs[2][1]);
	Tex3DS_SubTextureTopLeft(sub,     &uvs[3][0], &uvs[3][1]);
	const int idx[6] = {0, 1, 2, 0, 2, 3};
	for (int k = 0; k < 6; ++k) {
		const int i = idx[k];
		s_spriteVbo[k].pos[0] = corners[i][0];
		s_spriteVbo[k].pos[1] = corners[i][1];
		s_spriteVbo[k].pos[2] = corners[i][2];
		s_spriteVbo[k].uv[0] = uvs[i][0];
		s_spriteVbo[k].uv[1] = uvs[i][1];
	}
	GSPGPU_FlushDataCache(s_spriteVbo, 6 * sizeof(SpriteVertex));

	C3D_BindProgram(&s_spriteProgram);
	C3D_AttrInfo* attr = C3D_GetAttrInfo();
	AttrInfo_Init(attr);
	AttrInfo_AddLoader(attr, 0, GPU_FLOAT, 3);
	AttrInfo_AddLoader(attr, 1, GPU_FLOAT, 2);
	C3D_BufInfo* buf = C3D_GetBufInfo();
	BufInfo_Init(buf);
	BufInfo_Add(buf, s_spriteVbo, sizeof(SpriteVertex), 2, 0x10);

	C3D_CullFace(GPU_CULL_NONE);            // billboard: siempre visible
	C3D_AlphaTest(true, GPU_GREATER, 0x40); // recortar transparencia del sprite
	C3D_TexBind(0, tex);
	C3D_TexEnv* env = C3D_GetTexEnv(0);
	C3D_TexEnvInit(env);
	C3D_TexEnvSrc(env, C3D_Both, GPU_TEXTURE0, GPU_PRIMARY_COLOR, GPU_PRIMARY_COLOR);
	C3D_TexEnvFunc(env, C3D_Both, GPU_MODULATE);

	C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, s_spriteUProj, &s_projection);
	C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, s_spriteUMv,  &view);
	C3D_DrawArrays(GPU_TRIANGLES, 0, 6);
}

// Modo de culling de la escuela (ver SchoolRender).
static const GPU_CULLMODE kSchoolCullMode = GPU_CULL_BACK_CCW;

// Camara: posicion, altura de los ojos y giro. En el game over se coloca
// delante de Baldi (CameraScript.LateUpdate con ps.gameOver).
// roll: Fliparoo, la camara girada 180 en Z (se ve boca abajo).
struct Camera { float x, z, eye, yaw; bool sky; bool roll; };

static void SchoolRender(const Camera& cam, const bool* entranceMap, bool ambientRed)
{
	const float camYaw = cam.yaw;
	// BaldiRender dejo su propio shader/layout/textura: restaurar todo antes
	// de dibujar la escuela.
	C3D_BindProgram(&s_program);
	C3D_CullFace(GPU_CULL_NONE);
	C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_ALL);
	// Materiales Cutout de Unity (ventanas): las texturas opacas tienen alfa 1
	// y las recortables 0/1 (_Cutoff 0.5), asi que un unico alpha test basta.
	// Sin el, los huecos de las ventanas salian como un cuadro blanco.
	C3D_AlphaTest(true, GPU_GREATER, 0x7F);
	// La escuela usa el atlas: TEXTURE0 * color del vertice (el color trae
	// el _Color del material, p.ej. 0.48 en las variantes oscuras). El alfa
	// sale solo de la textura para que _Color.a no recorte nada.
	C3D_TexBind(0, &s_schoolAtlasTex);
	C3D_TexBind(1, &s_posterAtlasTex);
	// citro2d (C2D_Prepare en HudRender) configura etapas extra del texenv
	// para tintes/circulos; dejarlas en "PREVIOUS" para que no alteren la
	// escuela, las puertas ni Baldi.
	for (int stage = 1; stage < 6; ++stage) C3D_TexEnvInit(C3D_GetTexEnv(stage));
	// Etapa 0: atlas segun el alfa del vertice (1 = escuela, 0 = posteres).
	C3D_TexEnv* env = C3D_GetTexEnv(0);
	C3D_TexEnvInit(env);
	C3D_TexEnvSrc(env, C3D_Both, GPU_TEXTURE0, GPU_TEXTURE1, GPU_PRIMARY_COLOR);
	C3D_TexEnvOpRgb(env, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_ALPHA);
	C3D_TexEnvOpAlpha(env, GPU_TEVOP_A_SRC_ALPHA, GPU_TEVOP_A_SRC_ALPHA, GPU_TEVOP_A_SRC_ALPHA);
	C3D_TexEnvFunc(env, C3D_Both, GPU_INTERPOLATE);
	// Etapa 1: por el color del material (p.ej. 0.48 en las variantes
	// oscuras). El alfa se queda el de la textura, para el alpha test.
	C3D_TexEnv* mat = C3D_GetTexEnv(1);
	C3D_TexEnvSrc(mat, C3D_RGB, GPU_PREVIOUS, GPU_PRIMARY_COLOR, GPU_PRIMARY_COLOR);
	C3D_TexEnvFunc(mat, C3D_RGB, GPU_MODULATE);
	C3D_TexEnvSrc(mat, C3D_Alpha, GPU_PREVIOUS, GPU_PRIMARY_COLOR, GPU_PRIMARY_COLOR);
	C3D_TexEnvFunc(mat, C3D_Alpha, GPU_REPLACE);
	// citro2d puede dejar blending activo; la escuela se dibuja opaca.
	C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD,
	               GPU_ONE, GPU_ZERO, GPU_ONE, GPU_ZERO);
	// No llamar a C3D_SetViewport aqui: C3D_FrameDrawOn ya fija 240x400
	// (framebuffer con tilt). 400x240 recortaba 160 px de la pantalla alta.
	C3D_AttrInfo* attr = C3D_GetAttrInfo();
	AttrInfo_Init(attr);
	AttrInfo_AddLoader(attr, 0, GPU_FLOAT, 3); // posicion
	AttrInfo_AddLoader(attr, 1, GPU_FLOAT, 4); // color del material
	AttrInfo_AddLoader(attr, 2, GPU_FLOAT, 2); // UV del atlas
	C3D_BufInfo* buf = C3D_GetBufInfo();
	BufInfo_Init(buf);
	BufInfo_Add(buf, s_vbo, sizeof(SchoolVertex), 3, 0x210);
	C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, s_uProjection, &s_projection);

	// Skybox (Skybox/6 Sided del original): solo rotacion de la camara, sin
	// test ni escritura de profundidad; todo lo demas se pinta encima. Es lo
	// que se ve por ventanas, salidas y por encima de la valla.
	if (s_skyCount && cam.sky) {
		C3D_Mtx skyView;
		Mtx_Identity(&skyView);
		if (cam.roll) Mtx_RotateZ(&skyView, (float)M_PI, true);
		Mtx_RotateY(&skyView, -camYaw, true);
		C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, s_uModelView, &skyView);
		C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
		C3D_DrawArrays(GPU_TRIANGLES, (int)s_skyFirst, (int)s_skyCount);
		C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_ALL);
	}

	// Vista en primera persona: RotY(-yaw) * Translate(-eye).
	C3D_Mtx modelView;
	Mtx_Identity(&modelView);
	if (cam.roll) Mtx_RotateZ(&modelView, (float)M_PI, true);
	// El yaw ya esta en radianes. Antes se pasaba por C3D_Angle(), que
	// multiplica por 2*pi (vueltas -> radianes): la camara giraba 6.28 veces
	// mas que la direccion de movimiento del jugador.
	Mtx_RotateY(&modelView, -camYaw, true);
	Mtx_Translate(&modelView, -cam.x, -cam.eye, -cam.z, true);
	s_view = modelView;

	// Back-face culling como en Unity (Standard/Legacy cullean la cara
	// trasera). Los muros entre dos zonas son DOS quads espalda con espalda
	// en el mismo plano (pared normal/oscura, poster/ladrillo...); sin
	// culling se peleaban por la profundidad y salian "rayados".
	// export_geometry.py orienta todo con el mismo convenio (cara frontal
	// hacia -cross(p1-p0, p2-p0)), incluidos techos con escala negativa y
	// las mallas de props segun sus normales.
	C3D_CullFace(kSchoolCullMode);
	C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, s_uModelView,  &modelView);
	// RenderSettings.ambientLight rojo (1a salida en la final): los materiales
	// Legacy Diffuse se iluminan solo con el ambiente, asi que quedan con el
	// canal rojo. El cielo (ya dibujado) no cambia.
	if (ambientRed) {
		C3D_TexEnv* red = C3D_GetTexEnv(2);
		C3D_TexEnvInit(red);
		C3D_TexEnvSrc(red, C3D_RGB, GPU_PREVIOUS, GPU_CONSTANT, GPU_PRIMARY_COLOR);
		C3D_TexEnvFunc(red, C3D_RGB, GPU_MODULATE);
		C3D_TexEnvColor(red, 0xFF0000FF);   // ABGR: rojo opaco
	}
	C3D_DrawArrays(GPU_TRIANGLES, 0, (int)s_vertexCount);

	// Salidas: cada tramo desplazado en Y (Lower/Raise). El muro que tapa la
	// boca lleva el poster del mapa si se bajo en la final.
	for (int e = 0; e < 4; ++e) {
		C3D_Mtx mv = modelView;
		Mtx_Translate(&mv, 0.0f, bb::Walls::EntranceOffset(e), 0.0f, true);
		C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, s_uModelView, &mv);
		const int* r = kEntranceRanges[e];
		C3D_DrawArrays(GPU_TRIANGLES, (int)s_entranceFirst + r[0] * 6, r[1] * 6);
		if (entranceMap[e] && r[5] > 0)
			C3D_DrawArrays(GPU_TRIANGLES, (int)s_entranceFirst + r[4] * 6, r[5] * 6);
		else
			C3D_DrawArrays(GPU_TRIANGLES, (int)s_entranceFirst + r[2] * 6, r[3] * 6);
	}
	C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, s_uModelView, &modelView);
	C3D_CullFace(GPU_CULL_NONE);
	C3D_TexEnvInit(C3D_GetTexEnv(1));   // sprites (Sprites-Default) sin tinte
	C3D_TexEnvInit(C3D_GetTexEnv(2));
	// La unidad 1 se queda con el atlas de posteres: el resto (puertas,
	// sprites, citro2d) solo lee TEXTURE0. No desatarla con C3D_TexBind(1,
	// NULL): esta version de citro3d no admite NULL (lee la direccion 0xC).
}

static void SchoolExit()
{
	Tex3DS_TextureFree(s_waveT3x);
	C3D_TexDelete(&s_waveTex);
	Tex3DS_TextureFree(s_baldiT3x);
	C3D_TexDelete(&s_baldiTex);
	Tex3DS_TextureFree(s_schoolAtlasT3x);
	C3D_TexDelete(&s_schoolAtlasTex);
	Tex3DS_TextureFree(s_posterAtlasT3x);
	C3D_TexDelete(&s_posterAtlasTex);
	linearFree(s_spriteVbo);
	shaderProgramFree(&s_spriteProgram);
	DVLB_Free(s_spriteDvlb);
	linearFree(s_vbo);
	shaderProgramFree(&s_program);
	DVLB_Free(s_dvlb);
}

// Reparto de memoria cuando el juego va instalado como CIA. Sin esto libctru
// parte la memoria libre a medias entre el heap y la memoria lineal. En la 3DS
// original eso deja unos 21 MB de memoria lineal: las texturas la llenan y el
// audio, que tambien va ahi, se queda en silencio. El juego usa unos 2,2 MB de
// heap (medido jugando), asi que con 8 MB fijos el resto va a la memoria
// lineal. Con el .3dsx el reparto lo decide el Homebrew Launcher.
extern "C" u32 __ctru_heap_size;
u32 __ctru_heap_size = 8u * 1024u * 1024u;

int main()
{
	gfxInitDefault();
	C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);

	C3D_RenderTarget* target = C3D_RenderTargetCreate(240, 400, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
	C3D_RenderTargetSetOutput(target, GFX_TOP, GFX_LEFT, DISPLAY_TRANSFER_FLAGS);

	romfsInit();
	bb::Audio::Init();   // sin sdmc:/3ds/dspfirm.cdc el juego va en silencio

	// Warning.unity sale en cuanto hay graficos; mientras se ve, se carga
	// todo lo demas (texturas de la escuela, puertas, sprites, HUD).
	C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
	C2D_Prepare();
	s_bottomTarget = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
	bb::Settings settings;
	bb::LoadSettings(settings);
	bb::Menu menu;
	menu.Init();
	menu.ShowWarning();
	C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
		menu.Render(target, s_bottomTarget, settings);
	C3D_FrameEnd(0);

	SchoolInit();
	s_doors.Init();
	s_billboards.Init();
	s_notebooks.Init();
	bb::HudInit();
	s_secretLevel.Init();
	s_testRoom.Init();
	menu.SetReady(true);

	bb::Game game;
	bool inGame = false;        // false: Warning / MainMenu; true: School
	bool inSecret = false;      // dentro de inGame: el nivel del final secreto
	bool inTestRoom = false;    // dentro de inGame: TestRoom.unity
	bool highSaved = false;     // HighBooks ya guardado en este game over

	float turnVel = 0.0f;       // velocidad de giro actual (rad/s), con rampa
	bool lookBehind = false;    // CameraScript: LookBehind gira la camara 180
	u64 lastTick = svcGetSystemTick();

	while (aptMainLoop()) {
		hidScanInput();
		const u32 held = hidKeysHeld();
		const u32 down = hidKeysDown();

		if (!inGame) {
			// --- Warning y menu principal ------------------------------------
			const u64 menuTick = svcGetSystemTick();
			float menuDt = (float)(menuTick - lastTick) / (float)SYSCLOCK_ARM11;
			lastTick = menuTick;
			if (menuDt > 1.0f / 15.0f) menuDt = 1.0f / 15.0f;
			touchPosition mt;
			hidTouchRead(&mt);
			const bb::Menu::Action act = menu.Update(down, held, mt, settings, menuDt);
			if (act == bb::Menu::EXIT) break;
			bb::Audio::SetListener(0.0f, 0.0f, 0.0f);
			bb::Audio::Update();
			C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
				menu.Render(target, s_bottomTarget, settings);   // LoadScreen si se ha elegido modo
			C3D_FrameEnd(0);
			if (act == bb::Menu::START_STORY || act == bb::Menu::START_ENDLESS) {
				bb::Audio::StopAll();
				ResetRun(game);
				game.mode = act == bb::Menu::START_ENDLESS ? bb::MODE_ENDLESS : bb::MODE_STORY;
				game.analogMove = settings.analogMove;
				turnVel = 0.0f;
				highSaved = false;
				inGame = true;
				lastTick = svcGetSystemTick();
			}
			continue;
		}
		// dt real: si el framerate baja (Old 3DS), movimiento, giro y juego
		// siguen yendo a la misma velocidad en tiempo real.
		const u64 nowTick = svcGetSystemTick();
		float frameDt = (float)(nowTick - lastTick) / (float)SYSCLOCK_ARM11;
		lastTick = nowTick;
		if (frameDt < 1.0f / 120.0f) frameDt = 1.0f / 120.0f;
		if (frameDt > 1.0f / 15.0f) frameDt = 1.0f / 15.0f;

		// InputAction.PauseOrCancel (START): PauseGame / UnpauseGame. No durante
		// el YCTP ni en el game over. En pausa Time.timeScale = 0 (el audio
		// sigue sonando, como en Unity).
		bool inputBlocked = false;
		if ((down & KEY_START) && !s_math.Active()) {
			if (game.state == bb::GS_PAUSED) {
				game.state = bb::GS_SCHOOL;
				inputBlocked = true;
			} else if (game.state == bb::GS_SCHOOL) {
				game.state = bb::GS_PAUSED;
				menu.OpenPause();
			}
		}
		if (game.state == bb::GS_PAUSED) {
			touchPosition pt;
			hidTouchRead(&pt);
			const bb::Menu::PauseResult pr = menu.UpdatePause(down & ~KEY_START, pt, frameDt);
			if (pr == bb::Menu::PAUSE_YES) {          // ExitGame: vuelta a MainMenu
				game.state = bb::GS_SCHOOL;
				if (inSecret) { s_secretLevel.Leave(); inSecret = false; }
				inTestRoom = false;
				inGame = false;
				menu.EnterMain();
				continue;
			}
			if (pr == bb::Menu::PAUSE_NO) game.state = bb::GS_SCHOOL;   // UnpauseGame
			inputBlocked = true;
		}

		// --- TestRoom.unity: PlayerMovement, AgentTest y nada de interfaz ----
		// (la pausa es del port: la escena original no tiene GameController
		// y solo se salia cerrando el juego).
		if (inTestRoom) {
			if (!inputBlocked && game.state == bb::GS_SCHOOL) {
				float turnInput = 0.0f;
				if (held & KEY_L) turnInput -= 1.0f;
				if (held & KEY_R) turnInput += 1.0f;
				circlePosition cs;
				hidCstickRead(&cs);
				if (std::fabs((float)cs.dx) > bb::PAD_DEADZONE) turnInput += (float)cs.dx / bb::PAD_MAX;
				if (turnInput > 1.0f) turnInput = 1.0f;
				if (turnInput < -1.0f) turnInput = -1.0f;
				const float target = turnInput * bb::PLAYER_TURN_SPEED * (settings.turnSensitivity * 0.5f);
				const float maxStep = bb::PLAYER_TURN_ACCEL * frameDt;
				if (turnInput == 0.0f) turnVel = 0.0f;
				else if (turnVel < target) turnVel = (turnVel + maxStep > target) ? target : turnVel + maxStep;
				else if (turnVel > target) turnVel = (turnVel - maxStep < target) ? target : turnVel - maxStep;
				game.yaw += turnVel * frameDt;
				if (game.yaw >  (float)M_PI) game.yaw -= 2.0f * (float)M_PI;
				if (game.yaw < -(float)M_PI) game.yaw += 2.0f * (float)M_PI;
				circlePosition cp;
				hidCircleRead(&cp);
				float fwd = 0.0f, str = 0.0f;
				const float cpx = (float)cp.dx, cpy = (float)cp.dy;
				if (std::sqrt(cpx * cpx + cpy * cpy) > bb::PAD_DEADZONE) {
					fwd = cpy / bb::PAD_MAX;
					str = cpx / bb::PAD_MAX;
				}
				if (held & KEY_DUP)   fwd = 1.0f;
				if (held & KEY_DDOWN) fwd = -1.0f;
				s_testRoom.Update(frameDt, game, fwd, str, (held & (KEY_B | KEY_ZR)) != 0);
			} else {
				turnVel = 0.0f;
			}
			Mtx_PerspTilt(&s_projection, C3D_AngleFromDegrees(bb::CAMERA_FOV_VERTICAL_DEG),
			              C3D_AspectRatioTop, bb::CAMERA_NEAR, 1000.0f, true);
			bb::Audio::SetListener(game.px, game.pz, game.yaw);
			bb::Audio::Update();
			C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
				C3D_RenderTargetClear(target, C3D_CLEAR_ALL, CLEAR_COLOR, 0);
				C3D_FrameDrawOn(target);
				s_testRoom.Render(&s_program, s_uProjection, s_uModelView, s_projection,
				                  game.px, game.pz, game.yaw);
				if (game.state == bb::GS_PAUSED) {
					menu.RenderPauseTop(target);
					menu.RenderPauseBottom(s_bottomTarget);
				} else {
					C2D_Prepare();
					C2D_TargetClear(s_bottomTarget, C2D_Color32(0, 0, 0, 255));
					C2D_SceneBegin(s_bottomTarget);
					C2D_Flush();
				}
			C3D_FrameEnd(0);
			continue;
		}

		touchPosition touch;
		hidTouchRead(&touch);
		const bool uiUsed = bb::HudInput(down, touch, game, s_math);
		// MathGameScript: codigo 31718 -> LoadSceneAsync("TestRoom"). La escena
		// nueva no tiene nada de la escuela (ni su audio).
		if (game.testRoomRequested) {
			s_math.Abort();
			const bool analog = game.analogMove;
			game.Init();
			game.analogMove = analog;
			bb::Audio::StopAll();
			s_testRoom.Enter(game);
			inTestRoom = true;
			turnVel = 0.0f;
			continue;
		}
		const float prevX = game.px, prevZ = game.pz;
		lookBehind = false;
		bool jumpHeld = false;      // InputAction.Jump (comba de Playtime)

		if (!uiUsed && !inputBlocked && !s_math.Active() && game.state == bb::GS_SCHOOL) {
			// Controles (validos en la 3DS original, sin ZL/ZR ni C-stick):
			//   circle pad / D-pad arriba-abajo = moverse, L/R = girar,
			//   B mantenido = correr, Y mantenido = mirar atras,
			//   A = Interact (o saltar en la comba), X = UseItem,
			//   D-pad izquierda/derecha = hueco anterior/siguiente (rueda).
			// En la New 3DS ZR (correr), ZL (mirar atras) y el C-stick (girar)
			// funcionan ademas.
			// A = Interact: primero el raycast de los cuadernos (NotebookScript),
			// luego los pickups y, si no habia nada delante, las puertas.
			// Durante la comba de Playtime, A es saltar (InputAction.Jump).
			if (inSecret) {
				if (down & KEY_A) s_secretLevel.Interact(game);   // su DoorScript
			} else if (game.jumpRope) {
				jumpHeld = (held & KEY_A) != 0;
			} else if (down & KEY_A) {
				if (!s_notebooks.TryCollect(game, s_math) && !s_items.TryPickup(game))
					s_doors.Interact(game);
			}
			// X = UseItem: usa el item del hueco seleccionado.
			if ((down & KEY_X) && !inSecret) s_items.UseSelected(game, s_doors, s_prize);
			// Rueda del raton: Decrease/IncreaseItemSelection (con vuelta).
			if (down & KEY_DLEFT)  game.SelectItem((game.itemSelected + 2) % 3);
			if (down & KEY_DRIGHT) game.SelectItem((game.itemSelected + 1) % 3);

			// --- Giro: L/R o C-stick (New 3DS) ---
			float turnInput = 0.0f;
			if (held & KEY_L) turnInput -= 1.0f;
			if (held & KEY_R) turnInput += 1.0f;
			circlePosition cs;
			hidCstickRead(&cs);
			if (std::fabs((float)cs.dx) > bb::PAD_DEADZONE)
				turnInput += (float)cs.dx / bb::PAD_MAX;
			if (turnInput > 1.0f) turnInput = 1.0f;
			if (turnInput < -1.0f) turnInput = -1.0f;

			// "Turn Sensitivity" de las opciones (2 = la velocidad por defecto).
			const float target = turnInput * bb::PLAYER_TURN_SPEED * (settings.turnSensitivity * 0.5f);
			const float maxStep = bb::PLAYER_TURN_ACCEL * frameDt;
			if (turnInput == 0.0f) turnVel = 0.0f;           // parar en seco
			else if (turnVel < target) turnVel = (turnVel + maxStep > target) ? target : turnVel + maxStep;
			else if (turnVel > target) turnVel = (turnVel - maxStep < target) ? target : turnVel - maxStep;
			// Fliparoo: flipaturn = -1 invierte el giro.
			game.yaw += turnVel * frameDt * game.timeScale * (game.flipped ? -1.0f : 1.0f);
			if (game.yaw >  (float)M_PI) game.yaw -= 2.0f * (float)M_PI;
			if (game.yaw < -(float)M_PI) game.yaw += 2.0f * (float)M_PI;

			// --- Movimiento: circle pad (analogico) + D-pad arriba/abajo ---
			circlePosition cp;
			hidCircleRead(&cp);
			float fwd = 0.0f, str = 0.0f;
			const float cpx = (float)cp.dx, cpy = (float)cp.dy;
			if (std::sqrt(cpx * cpx + cpy * cpy) > bb::PAD_DEADZONE) {
				fwd = cpy / bb::PAD_MAX;
				str = cpx / bb::PAD_MAX;
			}
			if (held & KEY_DUP)   fwd = 1.0f;
			if (held & KEY_DDOWN) fwd = -1.0f;
			// Fliparoo: con la camara girada 180 en Z, transform.right apunta
			// a la izquierda.
			if (game.flipped) str = -str;

			// Mirar atras (InputAction.LookBehind): Y (o ZL) mantenido. Solo
			// gira la camara; el movimiento sigue la direccion del jugador.
			// CameraScript no mira atras durante la comba.
			lookBehind = (held & (KEY_Y | KEY_ZL)) != 0 && !game.jumpRope;

			// transform.forward = (sin yaw, cos yaw), transform.right = (cos yaw, -sin yaw)
			const float sy = std::sin(game.yaw), cy = std::cos(game.yaw);
			const float dx = sy * fwd + cy * str;
			const float dz = cy * fwd - sy * str;
			// Teleporter(): el CharacterController esta desactivado mientras salta.
			if (!s_items.Teleporting())
				game.SetPlayerMove(dx, dz, (held & (KEY_B | KEY_ZR)) != 0, frameDt);
		} else {
			turnVel = 0.0f;
		}

		// --- Final secreto: solo el jugador, su puerta y filename2 -------------
		if (inSecret) {
			const float sdt = game.state == bb::GS_PAUSED ? 0.0f : frameDt;
			if (sdt > 0.0f) {
				game.Update(frameDt);                        // estamina (PlayerScript)
				if (s_secretLevel.Update(sdt, game, true)) break;   // Application.Quit
				bb::Walls::ResolveCollision(game, prevX, prevZ);
				const float mx = game.px - prevX, mz = game.pz - prevZ;
				game.SetPlayerActualSpeed(std::sqrt(mx * mx + mz * mz) / sdt);
			}
			const float camYaw = game.yaw + (lookBehind ? (float)M_PI : 0.0f);
			Mtx_PerspTilt(&s_projection, C3D_AngleFromDegrees(bb::CAMERA_FOV_VERTICAL_DEG),
			              C3D_AspectRatioTop, bb::CAMERA_NEAR, 1000.0f, true);
			bb::Audio::SetListener(game.px, game.pz, camYaw);
			bb::Audio::Update();
			C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
				C3D_RenderTargetClear(target, C3D_CLEAR_ALL, CLEAR_COLOR, 0);
				C3D_FrameDrawOn(target);
				s_secretLevel.Render(&s_program, s_uProjection, s_uModelView, s_projection,
				                     game.px, game.pz, bb::CAMERA_EYE_HEIGHT, camYaw);
				if (game.state == bb::GS_PAUSED) {
					menu.RenderPauseTop(target);
					menu.RenderPauseBottom(s_bottomTarget);
				} else {
					// Sin HUD en pantalla: el canvas del nivel esta en el mundo.
					C2D_Prepare();
					C2D_TargetClear(s_bottomTarget, C2D_Color32(0, 0, 0, 255));
					C2D_SceneBegin(s_bottomTarget);
					C2D_Flush();
				}
			C3D_FrameEnd(0);
			continue;
		}

		const float gameDt = (game.state == bb::GS_LEARNING || game.state == bb::GS_PAUSED)
			? 0.0f : frameDt * game.timeScale;
		const bool wasLearning = s_math.Active();
		s_math.Update(game, frameDt);
		// DeactivateLearningGame: estamina a 100 y moneda del 1er cuaderno.
		if (wasLearning && !s_math.Active()) {
			game.OnLearningEnd();          // musica y voz del tutor
			s_items.OnLearningEnded(game);
		}
		// Mundo visible para la IA de Baldi (NavMeshObstacle y raycast).
		s_doors.NavBlocked(s_navDoorBlocked);
		game.navDoorBlocked = s_navDoorBlocked;
		game.sightBlocked = DoorSightBlocked;
		game.sightCtx = &s_doors;
		// Items antes que Baldi: el BSODA marca game.inBsoda y ese mismo frame
		// el golpe de regla ya no lo mueve. En el game over (timeScale 0 en el
		// original) no se mueve nada.
		if (game.state != bb::GS_GAMEOVER) {
			s_items.Update(gameDt, game);
			// Gotta Sweep tambien antes que Baldi: su arrastre anula el golpe.
			// Capsula del calcetin (r 1 x2), de Playtime y la caja de 1st Prize.
			const bb::Sweep::NpcTouch touch[4] = {
				{ s_crafters.Active(), s_crafters.X(), s_crafters.Z(), 2.0f },
				{ s_playtime.Present(), s_playtime.X(), s_playtime.Z(), kPlaytimeRadius },
				{ s_prize.Present(), s_prize.X(), s_prize.Z(), kPrizeBoxHalf },
				{ s_principal.Present(), s_principal.X(), s_principal.Z(), kPrincipalRadius },
			};
			s_sweep.Update(gameDt, game, touch, 4, !s_items.Teleporting());
		}
		game.Update(frameDt);
		// GameControllerScript: al pasar a la escena GameOver, en Endless guarda
		// el record de cuadernos (PlayerPrefs "HighBooks").
		if (game.state == bb::GS_GAMEOVER && game.gameOverScreen >= 0.0f && !highSaved) {
			highSaved = true;
			if (game.mode == bb::MODE_ENDLESS && game.notebooks > settings.highBooks) {
				settings.highBooks = game.notebooks;
				bb::SaveSettings(settings);
			}
		}
		// ExitTriggerScript: con los 7 cuadernos, la escena Results; si se
		// fallaron los 7, la escena Secret.
		if (game.ending == 2) {
			const bool analog = game.analogMove;
			game.Init();                  // escena nueva: otro GameController
			game.analogMove = analog;
			bb::Audio::StopAll();         // su musica va a una fuente con volumen 0
			s_secretLevel.Enter(game);
			inSecret = true;
			turnVel = 0.0f;
			continue;
		}
		if (game.ending != 0) {
			inGame = false;
			menu.ShowResults();
			continue;
		}
		// GameOverScript: a los 5 s vuelve a MainMenu; la imagen rara cierra el
		// juego a los 10 s (Application.Quit).
		if (game.restartRequested) {
			if (game.gameOverImage == 5) break;
			inGame = false;
			menu.EnterMain();
			continue;
		}
		if (game.state != bb::GS_GAMEOVER)
			s_crafters.Update(gameDt, game, s_items, s_sweep, game.yaw + (lookBehind ? (float)M_PI : 0.0f),
			                  !s_items.Teleporting());
		if (game.state != bb::GS_GAMEOVER)
			s_playtime.Update(gameDt, game, s_items, s_sweep, !s_items.Teleporting(), jumpHeld);
		if (game.state != bb::GS_GAMEOVER)
			s_prize.Update(gameDt, game, s_items, s_sweep, !s_items.Teleporting());
		if (game.state != bb::GS_GAMEOVER)
			s_principal.Update(gameDt, game, s_items, s_sweep, s_bully, s_doors, !s_items.Teleporting());
		s_doors.SetNpc(1, s_crafters.Active(), s_crafters.X(), s_crafters.Z());
		s_doors.SetNpc(2, s_sweep.Present(), s_sweep.X(), s_sweep.Z());
		s_doors.SetNpc(3, s_playtime.Present(), s_playtime.X(), s_playtime.Z());
		s_doors.SetNpc(4, s_prize.Present(), s_prize.X(), s_prize.Z());
		s_doors.SetNpc(5, s_principal.Present(), s_principal.X(), s_principal.Z());
		s_doors.Update(gameDt, game);
		s_notebooks.Update(gameDt, game);
		if (game.state != bb::GS_GAMEOVER) s_bully.Update(gameDt, game, !s_items.Teleporting());
		s_notebooks.Tick();
		if (!s_items.Teleporting()) {   // sin collider durante el teletransporte
			s_bully.ResolveCollision(game);   // BullyBlocker (antes que los muros)
			bb::Walls::ResolveCollision(game, prevX, prevZ);
			s_doors.ResolveCollision(game, prevX, prevZ);
		}

		// Velocidad real tras colisiones (cc.velocity): decide stamina y culpa.
		{
			const float mx = game.px - prevX, mz = game.pz - prevZ;
			game.SetPlayerActualSpeed(gameDt > 0.0f ? std::sqrt(mx * mx + mz * mz) / gameDt : 0.0f);
		}

		const float camYaw = game.yaw + (lookBehind ? (float)M_PI : 0.0f);
		Camera cam = { game.px, game.pz, bb::CAMERA_EYE_HEIGHT, camYaw, true, game.flipped };
		if (game.jumpRope) cam.eye += s_playtime.JumpHeight();   // jumpHeightV3
		const bool gameOver = game.state == bb::GS_GAMEOVER;
		float farClip = 1000.0f;
		if (gameOver) {
			// CameraScript con ps.gameOver: delante de Baldi (BaldiOffset 0,5,2)
			// mirandole. Skybox negro y farClipPlane = gameOverDelay * 400.
			cam.x = game.bx + game.baldiDirX * 2.0f;
			cam.z = game.bz + game.baldiDirZ * 2.0f;
			cam.eye = 1.617f + 5.0f;
			cam.yaw = std::atan2(-game.baldiDirX, -game.baldiDirZ);
			cam.sky = false;
			cam.roll = false;           // LookAt con el arriba del mundo
			farClip = game.gameOverDelay * 400.0f;
			if (farClip < bb::CAMERA_NEAR + 0.05f) farClip = bb::CAMERA_NEAR + 0.05f;
		}
		Mtx_PerspTilt(&s_projection, C3D_AngleFromDegrees(bb::CAMERA_FOV_VERTICAL_DEG),
		              C3D_AspectRatioTop, bb::CAMERA_NEAR, farClip, true);

		bb::Audio::SetListener(cam.x, cam.z, cam.yaw, cam.roll);   // AudioListener = camara
		bb::Audio::Update();
		C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
			// MathGame.prefab tapa toda la pantalla con su fondo negro: mientras
			// dura el YCTP la escuela no se ve (arriba queda en negro).
			const bool learning = s_math.Active();
			C3D_RenderTargetClear(target, C3D_CLEAR_ALL, (gameOver || learning) ? 0x000000FF : CLEAR_COLOR, 0);
			C3D_FrameDrawOn(target);
			if (!learning && (!gameOver || game.gameOverScreen < 0.0f)) {
				SchoolRender(cam, game.entranceMap, game.ambientRed);
				s_doors.Render(&s_program, s_uProjection, s_uModelView,
				               s_projection, s_view, game.ambientRed);
				// Sprites decorativos (Billboard.cs): miran siempre a la camara.
				s_billboards.Render(&s_program, s_uProjection, s_uModelView,
				                    s_projection, s_view, cam.yaw, s_notebooks, s_items, s_bully, s_crafters, s_sweep,
				                    s_playtime, s_prize, s_principal, cam.x, cam.z);
				BaldiRender(game, cam.yaw, s_view);
			}

			// La interfaz va al final: C2D_Flush deja los vertices en la
			// pantalla baja y no altera la escuela ya dibujada arriba.
			if (gameOver) {
				// KeepTheHudOff: sin HUD; despues, la pantalla de GameOver.unity.
				bb::HudRenderGameOver(target, s_bottomTarget, game.gameOverScreen,
				                      game.gameOverImage);
			} else {
				if (!learning) {
					float bootsY = 0.0f;
					const bool boots = s_items.BootsImage(&bootsY);
					bb::HudRenderReticle(target, boots, bootsY);
					if (game.jumpRope)
						bb::HudRenderJumpRope(target, s_playtime.Jumps(), s_playtime.RopeFrame());
					bb::HudRenderDetention(target, s_principal.DetentionTime(s_doors));
					if (game.state != bb::GS_PAUSED) bb::HudRenderStamina(target, game);
				} else {
					bb::HudRenderMathTop(target, s_math);   // el YCTP arriba, el teclado abajo
				}
				if (game.state == bb::GS_PAUSED) {
					menu.RenderPauseTop(target);
					menu.RenderPauseBottom(s_bottomTarget);
				} else {
					bb::HudRender(game, s_math, s_bottomTarget);
				}
			}
		C3D_FrameEnd(0);
		// No gfxFlushBuffers/gfxSwapBuffers: los targets ya transfieren a los LCD.
	}

	menu.Exit();
	s_secretLevel.Exit();
	s_testRoom.Exit();
	bb::HudExit();
	s_billboards.Exit();
	s_doors.Exit();
	SchoolExit();
	C2D_Fini();
	C3D_Fini();
	bb::Audio::Exit();
	romfsExit();
	gfxExit();
	return 0;
}
