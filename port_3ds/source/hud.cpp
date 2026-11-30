#include "hud.h"

#include <citro2d.h>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "yctp_bg_t3x.h"
#include "yctp_pad.h"
#include "yctp_ui_t3x.h"
#include "yctp_baldi_t3x.h"
#include "hud_t3x.h"
#include "items_ui_t3x.h"
#include "gameover_t3x.h"
#include "jumprope_t3x.h"
#include "jumprope_data.h"
#include "item_data.h"

namespace bb {

// MathGame.prefab (canvas 800x600, origen en el centro, Y hacia arriba) en la
// pantalla baja. El aparato va a pantalla completa (cambio del port, primera
// critica): tools/make_yctp_pad.py le quita la antena y el altavoz y recorta
// su caja de YCTP2_NoButtons.png, que aqui se estira a 320x240. Todo lo demas
// sigue la misma transformacion, asi que queda igual que en el original pero
// mas grande (teclas de ~25x32 px en vez de 20x20).
//   imagen: ix = W/2 + ux * W/800,  iy = H/2 - uy * H/600
//   pantalla: x = (ix - cropX) * 320/cropW,  y = (iy - cropY) * 240/cropH
static const float kPadKx = (kPadImageW / 800.0f) * (320.0f / kPadCropW);
static const float kPadKy = (kPadImageH / 600.0f) * (240.0f / kPadCropH);
static const float kPadOx = (kPadImageW * 0.5f - kPadCropX) * (320.0f / kPadCropW);
static const float kPadOy = (kPadImageH * 0.5f - kPadCropY) * (240.0f / kPadCropH);
#define BB_KEY(ux, uy, size, id) { (short)(kPadOx + (ux) * kPadKx - (size) * kPadKx * 0.5f), \
                                   (short)(kPadOy - (uy) * kPadKy - (size) * kPadKy * 0.5f), \
                                   (short)((size) * kPadKx), (short)((size) * kPadKy), (id) }
const UiButton kMathButtons[] = {
	BB_KEY(223.5f, 10.0f, 51.5f, 1), BB_KEY(274.5f, 10.0f, 51.5f, 2), BB_KEY(325.5f, 10.0f, 51.5f, 3),
	BB_KEY(223.5f, 61.0f, 51.5f, 4), BB_KEY(274.5f, 61.0f, 51.5f, 5), BB_KEY(325.5f, 61.0f, 51.5f, 6),
	BB_KEY(223.5f, 112.0f, 51.5f, 7), BB_KEY(274.5f, 112.0f, 51.5f, 8), BB_KEY(325.5f, 112.0f, 51.5f, 9),
	BB_KEY(223.5f, -41.0f, 51.5f, -2), BB_KEY(274.5f, -41.0f, 51.5f, 0), BB_KEY(325.5f, -41.0f, 51.5f, -1),
	// OK es redondo: cuadrado (sin deformar) y centrado en su sitio.
	{ (short)(kPadOx + 274.5f * kPadKx - 154.5f * kPadKx * 0.5f),
	  (short)(kPadOy + 143.0f * kPadKy - 154.5f * kPadKx * 0.5f),
	  (short)(154.5f * kPadKx), (short)(154.5f * kPadKx), -3 }
};
#undef BB_KEY
const int kMathButtonCount = (int)(sizeof(kMathButtons) / sizeof(kMathButtons[0]));

// Indices dentro de yctp_ui.t3x (orden fijado por make_yctp_assets.ps1).
enum {
	UI_GLYPH_FIRST = 0,       // ASCII 32..126
	UI_KEY_FIRST   = 95,      // 0..9
	UI_KEY_MINUS   = 105,
	UI_KEY_C       = 106,
	UI_KEY_OK      = 107,
	UI_CHECK       = 108,
	UI_X           = 109,
	UI_BALDI_FROWN = 110
};

// Orden de dibujo = orden de la jerarquia de MathGame.prefab. citro2d usa
// depth test GEQUAL: mayor profundidad = encima. El marco del aparato (YCTP)
// va ENCIMA de los paneles blancos, que solo asoman por sus huecos.
static const float kDepthBlack   = 0.05f;  // YCTPBG (negro, 1500x1200)
static const float kDepthPanel   = 0.10f;  // ResultBG, TextBG, InputField
static const float kDepthContent = 0.15f;  // marcas, textos, BaldiFeed
static const float kDepthPad     = 0.50f;  // YCTP2_NoButtons (con huecos)
static const float kDepthButtons = 0.60f;  // Buttons

static C2D_SpriteSheet s_bgSheet = NULL;
static C2D_SpriteSheet s_uiSheet = NULL;
static C2D_SpriteSheet s_hudSheet = NULL;   // pizarra del HUD in-game
static C2D_SpriteSheet s_itemSheet = NULL;  // iconos de items + marco ItemSlots
static C2D_SpriteSheet s_goSheet = NULL;    // pantallas de GameOver.unity
static C2D_SpriteSheet s_ropeSheet = NULL;  // cuerda de la comba (JumpRope.anim)
static C2D_SpriteSheet s_feedSheet = NULL;  // BaldiFeed del YCTP (habla y se enfada)

bool HudInit()
{
	s_bgSheet = C2D_SpriteSheetLoadFromMem(yctp_bg_t3x, yctp_bg_t3x_size);
	s_uiSheet = C2D_SpriteSheetLoadFromMem(yctp_ui_t3x, yctp_ui_t3x_size);
	s_hudSheet = C2D_SpriteSheetLoadFromMem(hud_t3x, hud_t3x_size);
	s_itemSheet = C2D_SpriteSheetLoadFromMem(items_ui_t3x, items_ui_t3x_size);
	s_goSheet = C2D_SpriteSheetLoadFromMem(gameover_t3x, gameover_t3x_size);
	s_ropeSheet = C2D_SpriteSheetLoadFromMem(jumprope_t3x, jumprope_t3x_size);
	s_feedSheet = C2D_SpriteSheetLoadFromMem(yctp_baldi_t3x, yctp_baldi_t3x_size);
	return s_bgSheet != NULL && s_uiSheet != NULL && s_hudSheet != NULL && s_itemSheet != NULL;
}

void HudExit()
{
	if (s_feedSheet) C2D_SpriteSheetFree(s_feedSheet);
	s_feedSheet = NULL;
	if (s_ropeSheet) C2D_SpriteSheetFree(s_ropeSheet);
	s_ropeSheet = NULL;
	if (s_goSheet) C2D_SpriteSheetFree(s_goSheet);
	s_goSheet = NULL;
	if (s_itemSheet) C2D_SpriteSheetFree(s_itemSheet);
	s_itemSheet = NULL;
	if (s_hudSheet) C2D_SpriteSheetFree(s_hudSheet);
	s_hudSheet = NULL;
	if (s_uiSheet) C2D_SpriteSheetFree(s_uiSheet);
	if (s_bgSheet) C2D_SpriteSheetFree(s_bgSheet);
	s_uiSheet = NULL;
	s_bgSheet = NULL;
}

static void DrawImage(size_t index, float x, float y, float w, float h, float depth,
                      const C2D_ImageTint* tint = NULL)
{
	if (!s_uiSheet) return;
	C2D_Sprite sprite;
	C2D_SpriteFromSheet(&sprite, s_uiSheet, index);
	sprite.params.pos.x = x;
	sprite.params.pos.y = y;
	sprite.params.pos.w = w;
	sprite.params.pos.h = h;
	sprite.params.center.x = 0.0f;
	sprite.params.center.y = 0.0f;
	sprite.params.depth = depth;
	if (tint) C2D_DrawSpriteTinted(&sprite, tint);
	else      C2D_DrawSprite(&sprite);
}

// Rectangulo de un RectTransform del prefab (canvas 800x600, origen en el
// centro, Y hacia arriba) en pixeles de la pantalla baja (320x240).
struct UiRect { float x, y, w, h; };
static UiRect PrefabRect(float cx, float cy, float w, float h)
{
	UiRect r;
	r.w = w * kPadKx;
	r.h = h * kPadKy;
	r.x = kPadOx + cx * kPadKx - r.w * 0.5f;
	r.y = kPadOy - cy * kPadKy - r.h * 0.5f;
	return r;
}

// Las imagenes que no deben deformarse (marcas, Baldi) van cuadradas,
// centradas en su rectangulo.
static UiRect SquareIn(const UiRect& r)
{
	const float s = r.w < r.h ? r.w : r.h;
	UiRect q = { r.x + (r.w - s) * 0.5f, r.y + (r.h - s) * 0.5f, s, s };
	return q;
}

static void DrawGlyph(char c, float x, float y, float cell, float depth,
                      const C2D_ImageTint* tint)
{
	const unsigned int code = (unsigned int)(unsigned char)c;
	const size_t index = (code >= 32 && code <= 126)
		? (size_t)(code - 32) : (size_t)('?' - 32);
	DrawImage(index, x, y, cell, cell, depth, tint);
}

static float GlyphAdvance(float cell)
{
	// Avance medio de Comic Sans en mayusculas (~0.58 em). Con 0.66
	// "SOLVE MATH Q1:" no cabia en una linea del enunciado y la formula
	// acababa en una 4a linea tapada por el marco.
	return cell * 0.58f;
}

static float TextWidth(const char* text, size_t len, float cell)
{
	if (len == 0) return 0.0f;
	return (float)(len - 1) * GlyphAdvance(cell) + cell;
}

static void DrawTextLine(const char* text, size_t len, float x, float y,
                         float cell, float depth, const C2D_ImageTint* tint)
{
	const float step = GlyphAdvance(cell);
	for (size_t i = 0; i < len; ++i)
		if (text[i] != ' ') DrawGlyph(text[i], x + (float)i * step, y, cell, depth, tint);
}

// TextMeshPro con alineacion TopLeft (257): saltos de linea explicitos y
// ajuste por palabras dentro del ancho del RectTransform.
static void DrawTextTopLeft(const char* text, const UiRect& r, float cell,
                            float depth, const C2D_ImageTint* tint = NULL)
{
	if (!text || !*text) return;
	const float lineH = cell * 1.25f;
	float y = r.y;
	const char* p = text;
	while (*p) {
		const char* nl = std::strchr(p, '\n');
		const char* segEnd = nl ? nl : p + std::strlen(p);
		char line[160];
		size_t used = 0;
		const char* q = p;
		while (q < segEnd) {
			const char* word = q;
			while (q < segEnd && *q != ' ') ++q;
			size_t wordLen = (size_t)(q - word);
			// TMP parte por caracteres una palabra mas larga que la linea
			// (formulas del modo imposible: "7662.553+(1234.567X9876.543=").
			while (wordLen && TextWidth(word, wordLen, cell) > r.w) {
				size_t fit = 1;
				const float room = r.w - (used ? TextWidth(line, used, cell) + GlyphAdvance(cell) : 0.0f);
				while (fit < wordLen && TextWidth(word, fit + 1, cell) <= room) ++fit;
				if (used && TextWidth(word, 1, cell) > room) fit = 0;
				if (fit && used + fit < sizeof(line)) {
					std::memcpy(line + used, word, fit);
					used += fit;
				}
				DrawTextLine(line, used, r.x, y, cell, depth, tint);
				y += lineH;
				used = 0;
				word += fit;
				wordLen -= fit;
			}
			if (used && wordLen &&
			    TextWidth(line, used, cell) + GlyphAdvance(cell) + TextWidth(word, wordLen, cell) > r.w) {
				DrawTextLine(line, used, r.x, y, cell, depth, tint);
				y += lineH;
				used = 0;
			}
			if (used + wordLen + 1 < sizeof(line)) {
				std::memcpy(line + used, word, wordLen);
				used += wordLen;
				if (q < segEnd) line[used++] = ' ';  // conservar el espacio
			}
			if (q < segEnd) ++q;
		}
		DrawTextLine(line, used, r.x, y, cell, depth, tint);
		y += lineH;
		if (!nl) break;
		p = nl + 1;
	}
}

static bool Inside(const UiButton& b, const touchPosition& touch)
{
	return touch.px >= b.x && touch.px < b.x + b.w
	    && touch.py >= b.y && touch.py < b.y + b.h;
}

static int ButtonAt(const touchPosition& touch, bool touching)
{
	// -999 = ningun boton. No se puede usar 0 porque es el digito 0.
	if (!touching) return -999;
	for (int i = 0; i < kMathButtonCount; ++i) {
		if (Inside(kMathButtons[i], touch)) return kMathButtons[i].id;
	}
	return -999;
}

// --- Inventario (canvas "Hud" de School.unity) ------------------------------
// Todos los elementos estan anclados arriba a la derecha con pivot (1, 1).
// Se usan las medidas del canvas (640x480) a escala 1:1 en vez de 0.5 para
// que los huecos midan 32 px y se puedan tocar con el lapiz. Ancla: esquina
// superior derecha del interior de la pizarra.
static const float kInvAnchorX = 298.0f;
static const float kInvAnchorY = 34.0f;
// GameControllerScript.itemSelectOffset (escena): -80, -40, 0.
static const float kItemSelectOffset[3] = { -80.0f, -40.0f, 0.0f };
// ItemSlot0/1/2: anchoredPosition dentro de ItemImages, 32x32.
static const float kItemSlotPos[3][2] = { { -76.0f, -8.0f }, { -38.0f, -10.0f }, { 0.0f, -10.0f } };

// Rectangulo de un elemento anclado arriba-derecha con pivot (1, 1).
static UiRect InvRect(float posX, float posY, float w, float h)
{
	UiRect r;
	r.w = w;
	r.h = h;
	r.x = kInvAnchorX + posX - w;
	r.y = kInvAnchorY - posY;
	return r;
}

// Zona tactil de cada hueco: la columna del rectangulo rojo (ItemSelect,
// 30x50) ampliada un poco y con todo el alto del marco (67).
static int InventorySlotAt(const touchPosition& touch)
{
	for (int i = 0; i < 3; ++i) {
		const UiRect r = InvRect(kItemSelectOffset[i], 0.0f, 30.0f, 67.0f);
		if (touch.px >= r.x - 5.0f && touch.px < r.x + r.w + 5.0f &&
		    touch.py >= r.y && touch.py < r.y + r.h)
			return i;
	}
	return -1;
}

bool HudInput(u32 down, const touchPosition& touch, Game& game, MathGame& math)
{
	const bool touching = (down & KEY_TOUCH) != 0;

	if (math.Active()) {
		int id = ButtonAt(touch, touching);
		// Atajos para probar sin pantalla tactil.
		if      (down & KEY_A)      id = -3; // OK
		else if (down & KEY_B)      id = -2; // C
		else if (down & KEY_X)      id = -1; // -
		else if (down & KEY_Y)      id = 0;  // 0

		if (id == -3) {
			math.CheckAnswer(game);
			return true;
		}
		if (id >= -2 && id <= 9) {
			math.ButtonPress(id);
			return true;
		}
		return false;
	}

	// Inventario: tocar un hueco lo selecciona (en el original: rueda del
	// raton o teclas 1/2/3).
	if (touching && game.state == GS_SCHOOL) {
		const int slot = InventorySlotAt(touch);
		if (slot >= 0) {
			game.SelectItem(slot);
			return true;
		}
	}
	return false;
}

static void DrawPad()
{
	if (!s_bgSheet) return;
	// El aparato (sin antena ni altavoz) a pantalla completa. Su PNG tiene
	// huecos transparentes para resultados, enunciado, Baldi y respuesta.
	C2D_Sprite sprite;
	C2D_SpriteFromSheet(&sprite, s_bgSheet, 0);
	sprite.params.pos.x = 0.0f;
	sprite.params.pos.y = 0.0f;
	sprite.params.pos.w = 320.0f;
	sprite.params.pos.h = 240.0f;
	sprite.params.center.x = 0.0f;
	sprite.params.center.y = 0.0f;
	sprite.params.depth = kDepthPad;
	C2D_DrawSprite(&sprite);
}

static void DrawResults(const MathGame& math)
{
	// ResultBG: (-200, 45) 100x160, blanco. Result1/2/3 son HIJOS suyos, asi
	// que su anchoredPosition es relativa al centro de ResultBG. Antes se
	// usaba como absoluta y las marcas salian en mitad de la pantalla.
	const float bgX = -200.0f, bgY = 45.0f;
	const UiRect bg = PrefabRect(bgX, bgY, 100.0f, 160.0f);
	C2D_DrawRectSolid(bg.x, bg.y, kDepthPanel, bg.w, bg.h, C2D_Color32(255, 255, 255, 255));

	const float rel[3][2] = { { 0.0f, 55.0f }, { -4.4f, 0.6f }, { -6.5f, -57.7f } };
	for (int i = 0; i < 3; ++i) {
		if (math.results[i] == 0) continue;
		const UiRect r = SquareIn(PrefabRect(bgX + rel[i][0], bgY + rel[i][1], 53.0f, 53.0f));
		DrawImage(math.results[i] == 1 ? UI_CHECK : UI_X, r.x, r.y, r.w, r.h, kDepthContent);
	}
}

static void DrawQuestion(const MathGame& math)
{
	// TextBG: (23, 30) 350x175, blanco. Text / Text_Fake (0) / Text_Fake (1):
	// hijos en (-14.9, 0) 296x175, TMP 30 pt, negro, TopLeft. Los tres se
	// superponen en el mismo sitio: en el modo imposible el original muestra
	// las tres formulas una encima de otra.
	const UiRect bg = PrefabRect(23.0f, 30.0f, 350.0f, 175.0f);
	C2D_DrawRectSolid(bg.x, bg.y, kDepthPanel, bg.w, bg.h, C2D_Color32(255, 255, 255, 255));
	const UiRect text = PrefabRect(23.0f - 14.9f, 30.0f, 296.0f, 175.0f);
	const float cell = 30.0f * kPadKx;
	DrawTextTopLeft(math.question,  text, cell, kDepthContent);
	DrawTextTopLeft(math.question2, text, cell, kDepthContent);
	DrawTextTopLeft(math.question3, text, cell, kDepthContent);
}

static void DrawAnswerField(const MathGame& math)
{
	// InputField (TMP): (32.4, -101) 250x90, blanco. Text Area con margenes
	// 10/6.5 (sizeDelta -20,-13). Respuesta: 66 pt negro TopLeft.
	// Placeholder "ENTER ANSWER": 28 pt, color (0.196, 0.196, 0.196, 0.5),
	// alineado a la izquierda y centrado en vertical.
	const UiRect bg = PrefabRect(32.4f, -101.0f, 250.0f, 90.0f);
	C2D_DrawRectSolid(bg.x, bg.y, kDepthPanel, bg.w, bg.h, C2D_Color32(255, 255, 255, 255));
	const UiRect area = PrefabRect(32.4f, -101.5f, 230.0f, 77.0f);

	if (math.answer[0]) {
		float cell = 66.0f * kPadKx;
		const size_t len = std::strlen(math.answer);
		// La 3DS no hace scroll del campo: reducir si no cabe.
		while (cell > 8.0f && TextWidth(math.answer, len, cell) > area.w) cell -= 1.0f;
		DrawTextLine(math.answer, len, area.x, area.y, cell, kDepthContent, NULL);
	} else {
		C2D_ImageTint gray;
		// 50% de (50,50,50) sobre blanco = (152,152,152).
		C2D_PlainImageTint(&gray, C2D_Color32(152, 152, 152, 255), 1.0f);
		const float cell = 28.0f * kPadKx;
		const char* ph = "ENTER ANSWER";
		DrawTextLine(ph, std::strlen(ph), area.x, area.y + (area.h - cell) * 0.5f,
		             cell, kDepthContent, &gray);
	}
}

static void DrawBaldiFeed(const MathGame& math)
{
	// BaldiFeed: (-180, -110) 110x110. El fondo negro es YCTPBG.
	const int frame = math.FeedFrame();
	if (frame < 0 || !s_feedSheet) return;     // modo spoop: fuera de la pantalla
	const UiRect r = SquareIn(PrefabRect(-180.0f, -110.0f, 110.0f, 110.0f));
	C2D_Sprite sprite;
	C2D_SpriteFromSheet(&sprite, s_feedSheet, (size_t)frame);
	C2D_SpriteSetPos(&sprite, r.x, r.y);
	C2D_SpriteSetDepth(&sprite, kDepthContent);
	C2D_SpriteScale(&sprite, r.w / sprite.params.pos.w, r.h / sprite.params.pos.h);
	C2D_DrawSprite(&sprite);
}

static void DrawKeypad()
{
	for (int i = 0; i < kMathButtonCount; ++i) {
		const UiButton& b = kMathButtons[i];
		size_t tex;
		if (b.id >= 0 && b.id <= 9) tex = (size_t)(UI_KEY_FIRST + b.id);
		else if (b.id == -1)        tex = UI_KEY_MINUS;
		else if (b.id == -2)        tex = UI_KEY_C;
		else                        tex = UI_KEY_OK;
		DrawImage(tex, (float)b.x, (float)b.y, (float)b.w, (float)b.h, kDepthButtons);
	}
}

static void RenderMath(const MathGame& math)
{
	// YCTPBG: negro a pantalla completa (se ve por los huecos sin panel).
	C2D_DrawRectSolid(0.0f, 0.0f, kDepthBlack, 320.0f, 240.0f, C2D_Color32(0, 0, 0, 255));
	DrawResults(math);
	DrawQuestion(math);
	DrawAnswerField(math);
	DrawBaldiFeed(math);
	DrawPad();
	DrawKeypad();
}

// --- HUD in-game (pantalla baja fuera del YCTP) -----------------------------
// Fondo: pizarra "wow" del original (tools/make_hud_assets.ps1), 240x180
// escalada a 320x240. Interior de la pizarra en pantalla: x 19..300,
// y 32..207. Elementos del canvas "Hud" de School.unity (640x480):
//   NotebookCount  - TMP 32 pt, "N/7 Notebooks" ("N Notebooks" en endless),
//                    arriba a la izquierda. En el original es negro sobre la
//                    escena; sobre la pizarra se escribe en blanco "tiza".
//   StaminaSlider  - fondo rojo, relleno verde, 0..100 (stamina / 100).
//                    Aqui abajo en el centro (en el original va arriba).
//   Warning        - "YOU NEED REST!", rojo, 24 pt, visible si stamina < 0.
//   (Inventario: ItemSlots arriba a la derecha, pendiente de la seleccion
//    tactil.)
static const float kHudDepthBoard = 0.10f;
static const float kHudDepthBar   = 0.20f;
static const float kHudDepthFill  = 0.25f;
static const float kHudDepthText  = 0.40f;

static void RenderGameHud(const Game& game)
{
	if (s_hudSheet) {
		C2D_Sprite board;
		C2D_SpriteFromSheet(&board, s_hudSheet, 0);
		board.params.pos.x = 0.0f;
		board.params.pos.y = 0.0f;
		board.params.pos.w = 320.0f;
		board.params.pos.h = 240.0f;
		board.params.center.x = 0.0f;
		board.params.center.y = 0.0f;
		board.params.depth = kHudDepthBoard;
		C2D_DrawSprite(&board);
	}

	C2D_ImageTint chalk;
	C2D_PlainImageTint(&chalk, C2D_Color32(240, 240, 240, 255), 1.0f);

	// Contador de cuadernos (GameControllerScript.UpdateNotebookCount).
	char count[32];
	if (game.mode == MODE_STORY) std::snprintf(count, sizeof(count), "%d/7 Notebooks", game.notebooks);
	else                         std::snprintf(count, sizeof(count), "%d Notebooks", game.notebooks);
	const float countCell = 32.0f * 0.5f;   // 640x480 -> 320x240
	DrawTextLine(count, std::strlen(count), 24.0f, 36.0f, countCell, kHudDepthText, &chalk);

	// Barra de estamina: mismo 16:1 que el slider original (160x20 con el
	// fondo ocupando el 25..75% del alto), a escala x1 para que se lea bien.
	const float barW = 160.0f, barH = 10.0f;
	const float barX = 160.0f - barW * 0.5f, barY = 186.0f;
	float frac = game.stamina / PLAYER_MAX_STAMINA;
	if (frac < 0.0f) frac = 0.0f;
	if (frac > 1.0f) frac = 1.0f;
	C2D_DrawRectSolid(barX, barY, kHudDepthBar, barW, barH, C2D_Color32(255, 0, 0, 255));
	if (frac > 0.0f)
		C2D_DrawRectSolid(barX, barY, kHudDepthFill, barW * frac, barH, C2D_Color32(0, 255, 0, 255));

	// Inventario: ItemBG (blanco) -> ItemSelect (rojo) -> iconos -> marco
	// ItemSlots (con huecos) -> ItemText (nombre del item seleccionado).
	{
		const UiRect bg = InvRect(0.0f, 0.0f, 110.0f, 50.0f);
		C2D_DrawRectSolid(bg.x, bg.y, kHudDepthBar, bg.w, bg.h, C2D_Color32(255, 255, 255, 255));
		const UiRect sel = InvRect(kItemSelectOffset[game.itemSelected], 0.0f, 30.0f, 50.0f);
		C2D_DrawRectSolid(sel.x, sel.y, kHudDepthFill, sel.w, sel.h, C2D_Color32(255, 0, 0, 255));
		if (s_itemSheet) {
			for (int i = 0; i < 3; ++i) {
				const int id = game.item[i];
				if (id <= 0 || id >= kItemIcons_count) continue;
				const UiRect r = InvRect(kItemSlotPos[i][0], kItemSlotPos[i][1], 32.0f, 32.0f);
				C2D_Sprite icon;
				C2D_SpriteFromSheet(&icon, s_itemSheet, (size_t)id);
				icon.params.pos.x = r.x; icon.params.pos.y = r.y;
				icon.params.pos.w = r.w; icon.params.pos.h = r.h;
				icon.params.center.x = 0.0f; icon.params.center.y = 0.0f;
				icon.params.depth = 0.30f;
				C2D_DrawSprite(&icon);
			}
			const UiRect fr = InvRect(0.0f, 0.0f, 128.0f, 67.0f);
			C2D_Sprite frame;
			C2D_SpriteFromSheet(&frame, s_itemSheet, (size_t)kItemSlotsFrameTex);
			frame.params.pos.x = fr.x; frame.params.pos.y = fr.y;
			frame.params.pos.w = fr.w; frame.params.pos.h = fr.h;
			frame.params.center.x = 0.0f; frame.params.center.y = 0.0f;
			frame.params.depth = 0.35f;
			C2D_DrawSprite(&frame);
		}

		// ItemText (nombre del item seleccionado). En el original va bajo el
		// inventario, a 18 pt y alineado a la derecha; a escala 0.5 quedaba en
		// 9 px y costaba leerlo (primera critica). Aqui va en grande y centrado
		// en el hueco libre de la pizarra, entre el inventario y la barra de
		// estamina, partido por palabras. En tiza sobre la pizarra.
		const char* name = ItemName(game.item[game.itemSelected]);
		const float cell = 15.0f;
		const float maxW = 262.0f;
		const float areaTop = 106.0f, areaBottom = 172.0f;
		char lines[3][64];
		size_t lens[3] = { 0, 0, 0 };
		int count = 0;
		const char* q = name;
		while (*q && count < 3) {
			const char* w = q;
			while (*q && *q != ' ') ++q;
			const size_t wl = (size_t)(q - w);
			size_t& used = lens[count];
			if (used && TextWidth(lines[count], used, cell) + GlyphAdvance(cell) + TextWidth(w, wl, cell) > maxW) {
				if (count == 2) break;
				++count;
			}
			size_t& cur = lens[count];
			if (cur && cur + 1 < sizeof(lines[0])) lines[count][cur++] = ' ';
			if (cur + wl < sizeof(lines[0])) { std::memcpy(lines[count] + cur, w, wl); cur += wl; }
			if (*q) ++q;
		}
		const int n = count + 1;
		const float lineH = cell * 1.25f;
		float y = areaTop + ((areaBottom - areaTop) - lineH * (float)n) * 0.5f;
		for (int i = 0; i < n; ++i, y += lineH)
			DrawTextLine(lines[i], lens[i], 160.0f - TextWidth(lines[i], lens[i], cell) * 0.5f, y, cell,
			             kHudDepthText, &chalk);
	}

	if (game.stamina < 0.0f) {
		C2D_ImageTint red;
		C2D_PlainImageTint(&red, C2D_Color32(255, 0, 0, 255), 1.0f);
		const char* warn = "YOU NEED REST!";
		const float cell = 24.0f * 0.5f;
		const size_t len = std::strlen(warn);
		DrawTextLine(warn, len, 160.0f - TextWidth(warn, len, cell) * 0.5f,
		             barY - cell - 4.0f, cell, kHudDepthText, &red);
	}
}

void HudRenderReticle(C3D_RenderTarget* top, bool showBoots, float canvasY)
{
	if (!top) return;
	// citro2d necesita su shader/estado tras la escena 3D (ver HudRender).
	C2D_Prepare();
	C2D_SceneBegin(top);
	// El punto se pinta siempre encima: sin test contra la profundidad 3D.
	C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
	// Reticle: Image negra 2x2 en (0, 0) del canvas 640x480 (ScaleWithScreen
	// Size, match width). En la pantalla alta (400x240) son ~1.25 px: 2x2.
	C2D_DrawRectSolid(199.0f, 119.0f, 0.5f, 2.0f, 2.0f, C2D_Color32(0, 0, 0, 255));

	// Boots: Image 200x200 centrada en (0, canvasY) del canvas 640x480
	// (escala 400/640 = 0.625 en la pantalla alta).
	if (showBoots && s_itemSheet) {
		const float k = 0.625f, size = 200.0f * k;
		C2D_Sprite boots;
		C2D_SpriteFromSheet(&boots, s_itemSheet, (size_t)kBootsUiTex);
		boots.params.pos.x = 200.0f - size * 0.5f;
		boots.params.pos.y = 120.0f - canvasY * k - size * 0.5f;
		boots.params.pos.w = size;
		boots.params.pos.h = size;
		boots.params.center.x = 0.0f;
		boots.params.center.y = 0.0f;
		boots.params.depth = 0.6f;
		C2D_DrawSprite(&boots);
	}
	C2D_Flush();
}

float HudTextWidth(const char* text, float cell)
{
	return TextWidth(text, std::strlen(text), cell);
}

void HudText(const char* text, float x, float y, float cell, float wrapWidth,
             u32 color, bool underline, float depth)
{
	// Lineas centradas en x, separadas por '\n' y partidas por palabras para
	// no pasar de wrapWidth. TextUnderliner: subrayado bajo cada linea.
	C2D_ImageTint tint;
	C2D_PlainImageTint(&tint, color, 1.0f);
	const float lineH = cell * 1.15f;
	const char* p = text;
	while (*p) {
		// Siguiente linea: hasta '\n' o hasta la ultima palabra que quepa.
		const char* end = p;
		const char* lastSpace = 0;
		while (*end && *end != '\n') {
			if (*end == ' ') lastSpace = end;
			if (TextWidth(p, (size_t)(end - p + 1), cell) > wrapWidth && lastSpace) {
				end = lastSpace;
				break;
			}
			++end;
		}
		const size_t len = (size_t)(end - p);
		const float w = TextWidth(p, len, cell);
		DrawTextLine(p, len, x - w * 0.5f, y, cell, depth, &tint);
		if (underline && len > 0)
			C2D_DrawRectSolid(x - w * 0.5f, y + cell * 0.95f, depth, w, cell * 0.08f + 1.0f, color);
		y += lineH;
		p = end;
		if (*p == ' ' || *p == '\n') ++p;
	}
}

void HudRenderDetention(C3D_RenderTarget* top, float lockTime)
{
	if (!top || lockTime <= 0.0f) return;
	// Mathf.CeilToInt(door.lockTime). TMP de 36 (x 0.625) rojo, Middle.
	char text[64];
	std::snprintf(text, sizeof(text), "You have detention! \n%d seconds remain!", (int)std::ceil(lockTime));
	C2D_Prepare();
	C2D_SceneBegin(top);
	C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
	const float cell = 36.0f * 0.625f;
	HudText(text, 200.0f, 120.0f - cell * 1.15f, cell, 380.0f, C2D_Color32(255, 0, 0, 255), false, 0.6f);
	C2D_Flush();
}

void HudRenderJumpRope(C3D_RenderTarget* top, int jumps, int ropeFrame)
{
	if (!top) return;
	// Canvas 'JumpRope' (800x600, match width): en la pantalla alta escala
	// 0.5, asi que el canvas visible es 800x480 y la Image 'Rope' (100x100 a
	// escala 8x6 = 800x600) asoma recortada 30 px arriba y abajo.
	C2D_Prepare();
	C2D_SceneBegin(top);
	C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
	if (s_ropeSheet && ropeFrame >= 0 && ropeFrame < kRopeFrames_count &&
	    kRopeFrames[ropeFrame].sheet >= 0) {
		// Fotograma recortado en la imagen de 320x240: x1.25 -> 400x300.
		const RopeFrame& f = kRopeFrames[ropeFrame];
		C2D_Sprite rope;
		C2D_SpriteFromSheet(&rope, s_ropeSheet, (size_t)f.sheet);
		rope.params.pos.x = f.x * 1.25f;
		rope.params.pos.y = f.y * 1.25f - 30.0f;
		rope.params.pos.w = f.w * 1.25f;
		rope.params.pos.h = f.h * 1.25f;
		rope.params.center.x = 0.0f;
		rope.params.center.y = 0.0f;
		rope.params.depth = 0.5f;
		C2D_DrawSprite(&rope);
	}
	// TextMeshPro negros de 36 (18 px): "Time to jump rope!" (Top, rect de
	// 400x50 centrado en y +40) y la cuenta "n/5" (Middle, 200x50 en y -85).
	const float cell = 36.0f * 0.5f;
	static const char kIns[] = "Time to jump rope!";
	const size_t insLen = sizeof(kIns) - 1;
	DrawTextLine(kIns, insLen, 200.0f - TextWidth(kIns, insLen, cell) * 0.5f,
	             120.0f - (40.0f + 25.0f) * 0.5f, cell, 0.6f, NULL);
	char count[8];
	std::snprintf(count, sizeof(count), "%d/5", jumps);
	const size_t cntLen = std::strlen(count);
	DrawTextLine(count, cntLen, 200.0f - TextWidth(count, cntLen, cell) * 0.5f,
	             120.0f + 85.0f * 0.5f - cell * 0.5f, cell, 0.6f, NULL);
	C2D_Flush();
}

void HudRenderGameOver(C3D_RenderTarget* top, C3D_RenderTarget* bottom,
                       float screenTime, int image)
{
	C2D_Prepare();
	if (screenTime >= 0.0f && s_goSheet && top) {
		C2D_SceneBegin(top);
		C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
		C2D_DrawRectSolid(0.0f, 0.0f, 0.1f, 400.0f, 240.0f, C2D_Color32(0, 0, 0, 255));
		// Image a pantalla completa en el canvas 4:3: en la pantalla alta,
		// cuadrada de 240 px centrada.
		float size = 240.0f;
		const bool rareRed = image == 5 && screenTime >= 5.0f;
		if (rareRed) size *= 5.0f;   // localScale (5, 5, 1)
		C2D_Sprite spr;
		C2D_SpriteFromSheet(&spr, s_goSheet, (size_t)(image < 0 ? 0 : image > 5 ? 5 : image));
		spr.params.pos.x = 200.0f - size * 0.5f;
		spr.params.pos.y = 120.0f - size * 0.5f;
		spr.params.pos.w = size;
		spr.params.pos.h = size;
		spr.params.center.x = 0.0f;
		spr.params.center.y = 0.0f;
		spr.params.depth = 0.5f;
		if (rareRed) {
			C2D_ImageTint red;
			C2D_PlainImageTint(&red, C2D_Color32(255, 0, 0, 255), 0.5f);  // image.color = rojo
			C2D_DrawSpriteTinted(&spr, &red);
		} else {
			C2D_DrawSprite(&spr);
		}
		C2D_Flush();
	}
	if (bottom) {
		C2D_TargetClear(bottom, C2D_Color32(0, 0, 0, 255));
		C2D_SceneBegin(bottom);
		C2D_Flush();
	}
}

void HudRender(const Game& game, const MathGame& math, C3D_RenderTarget* target)
{
	if (!target) return;

	// La escena 3D (escuela, puertas, Baldi) deja enlazados su propio shader,
	// AttrInfo/BufInfo y texenv. citro2d NO los vuelve a fijar en
	// C2D_SceneBegin: sin este C2D_Prepare() los sprites del YCTP se dibujaban
	// con el shader/VBO del billboard de Baldi y la pantalla baja quedaba
	// negra (el minijuego "no se abria"). SchoolRender() restaura todo su
	// estado (incluidas las etapas 1..5 del texenv) al principio de cada frame.
	C2D_Prepare();

	// C2D_TargetClear hace bswap: C2D_Color32(0,0,0,255)=0xFF000000 ->
	// registro GPU 0x000000FF (RGBA negro opaco). El literal 0x000000FF
	// produciria 0xFF000000 = rojo, que era el bug de la pantalla baja.
	C2D_TargetClear(target, C2D_Color32(0, 0, 0, 255));
	C2D_SceneBegin(target);

	if (math.Active()) RenderMath(math);
	else               RenderGameHud(game);

	// C2D acumula vertices hasta C2D_Flush/C2D_SceneBegin. Sin este flush,
	// el hook de fin de frame dibujaria la interfaz en el ultimo target
	// activo (la pantalla alta en lugar de la baja).
	C2D_Flush();
}

} // namespace bb
