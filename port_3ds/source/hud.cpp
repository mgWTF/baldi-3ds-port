#include "hud.h"

#include <citro2d.h>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "yctp_bg_t3x.h"
#include "yctp_layout.h"
#include "yctp_ui_t3x.h"
#include "yctp_baldi_t3x.h"
#include "hud_t3x.h"
#include "items_ui_t3x.h"
#include "gameover_t3x.h"
#include "jumprope_t3x.h"
#include "jumprope_data.h"
#include "item_data.h"

namespace bb {

// You Can Think Pad repartido en las dos pantallas (tools/make_yctp_split.py,
// include/yctp_layout.h): arriba el YCTP antiguo con su contenido en los
// huecos; abajo el teclado en un panel verde, unidos por un cable. Teclas de
// 44 px (OK de 104) en el orden del original: 7 8 9 / 4 5 6 / 1 2 3 / C 0 -.
static const short kKeyX0 = 26, kKeyY0 = 40, kKey = 44, kKeyGap = 5;
#define BB_KEY(col, row, id) { (short)(kKeyX0 + (col) * (kKey + kKeyGap)), \
                               (short)(kKeyY0 + (row) * (kKey + kKeyGap)), kKey, kKey, (id) }
const UiButton kMathButtons[] = {
	BB_KEY(0, 0, 7), BB_KEY(1, 0, 8), BB_KEY(2, 0, 9),
	BB_KEY(0, 1, 4), BB_KEY(1, 1, 5), BB_KEY(2, 1, 6),
	BB_KEY(0, 2, 1), BB_KEY(1, 2, 2), BB_KEY(2, 2, 3),
	BB_KEY(0, 3, -2), BB_KEY(1, 3, 0), BB_KEY(2, 3, -1),   // C 0 -
	{ 188, 80, 104, 104, -3 }                              // OK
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
static C2D_SpriteSheet s_hudSheet = NULL;   // pared de ladrillo del HUD in-game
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

// Rectangulo en pixeles de una pantalla.
struct UiRect { float x, y, w, h; };
static UiRect R(const YctpRect& r) { UiRect q = { r.x, r.y, r.w, r.h }; return q; }
static UiRect Inset(const UiRect& r, float d) { UiRect q = { r.x + d, r.y + d, r.w - 2 * d, r.h - 2 * d }; return q; }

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
// superior derecha de la pantalla baja, como en el original.
static const float kInvAnchorX = 320.0f;
static const float kInvAnchorY = 0.0f;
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

static void DrawSheet(C2D_SpriteSheet sheet, size_t index, const UiRect& r, float depth)
{
	if (!sheet) return;
	C2D_Sprite sprite;
	C2D_SpriteFromSheet(&sprite, sheet, index);
	sprite.params.pos.x = r.x;
	sprite.params.pos.y = r.y;
	sprite.params.pos.w = r.w;
	sprite.params.pos.h = r.h;
	sprite.params.center.x = 0.0f;
	sprite.params.center.y = 0.0f;
	sprite.params.depth = depth;
	C2D_DrawSprite(&sprite);
}

// Cable vertical (gris oscuro con un brillo) de y0 a y1 en x.
static void DrawCable(float x, float y0, float y1, float depth)
{
	C2D_DrawRectSolid(x - 3.5f, y0, depth, 7.0f, y1 - y0, C2D_Color32(45, 45, 50, 255));
	C2D_DrawRectSolid(x - 1.5f, y0, depth + 0.01f, 2.0f, y1 - y0, C2D_Color32(110, 110, 120, 255));
}

static const u32 kWhite = C2D_Color32(255, 255, 255, 255);

static void DrawResults(const MathGame& math)
{
	// ResultBG (blanco) por los tres huecos pequenos y una marca en cada uno.
	for (int i = 0; i < 3; ++i) {
		const UiRect h = R(kYctpResultHoles[i]);
		C2D_DrawRectSolid(h.x - 1.0f, h.y - 1.0f, kDepthPanel, h.w + 2.0f, h.h + 2.0f, kWhite);
		if (math.results[i] == 0) continue;
		const UiRect r = SquareIn(h);
		DrawImage(math.results[i] == 1 ? UI_CHECK : UI_X, r.x, r.y, r.w, r.h, kDepthContent);
	}
}

static void DrawQuestion(const MathGame& math)
{
	// TextBG + Text / Text_Fake (0) / Text_Fake (1) en el mismo sitio (en el
	// modo imposible el original muestra las tres formulas una encima de otra).
	const UiRect h = R(kYctpTextHole);
	C2D_DrawRectSolid(h.x - 1.0f, h.y - 1.0f, kDepthPanel, h.w + 2.0f, h.h + 2.0f, kWhite);
	const UiRect text = Inset(h, 3.0f);
	const float cell = 12.0f;
	DrawTextTopLeft(math.question,  text, cell, kDepthContent);
	DrawTextTopLeft(math.question2, text, cell, kDepthContent);
	DrawTextTopLeft(math.question3, text, cell, kDepthContent);
}

static void DrawAnswerField(const MathGame& math)
{
	// InputField: la respuesta en grande; "ENTER ANSWER" gris si esta vacio.
	const UiRect h = R(kYctpAnswerHole);
	C2D_DrawRectSolid(h.x - 1.0f, h.y - 1.0f, kDepthPanel, h.w + 2.0f, h.h + 2.0f, kWhite);
	const UiRect area = Inset(h, 3.0f);
	if (math.answer[0]) {
		float cell = 28.0f;
		const size_t len = std::strlen(math.answer);
		// La 3DS no hace scroll del campo: reducir si no cabe.
		while (cell > 8.0f && TextWidth(math.answer, len, cell) > area.w) cell -= 1.0f;
		DrawTextLine(math.answer, len, area.x, area.y + (area.h - cell) * 0.5f, cell, kDepthContent, NULL);
	} else {
		C2D_ImageTint gray;
		// 50% de (50,50,50) sobre blanco = (152,152,152).
		C2D_PlainImageTint(&gray, C2D_Color32(152, 152, 152, 255), 1.0f);
		const float cell = 11.0f;
		const char* ph = "ENTER ANSWER";
		DrawTextLine(ph, std::strlen(ph), area.x, area.y + (area.h - cell) * 0.5f,
		             cell, kDepthContent, &gray);
	}
}

static void DrawBaldiFeed(const MathGame& math)
{
	// BaldiFeed sobre el negro de YCTPBG.
	const int frame = math.FeedFrame();
	if (frame < 0 || !s_feedSheet) return;     // modo spoop: fuera de la pantalla
	const UiRect r = SquareIn(R(kYctpFeedHole));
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

// Pantalla baja: el cable entra por arriba hasta el panel del teclado.
static void RenderMath(const MathGame& math)
{
	(void)math;
	C2D_DrawRectSolid(0.0f, 0.0f, kDepthBlack, 320.0f, 240.0f, C2D_Color32(0, 0, 0, 255));
	const UiRect panel = R(kYctpKeyPanel);
	DrawCable(160.0f, 0.0f, panel.y + 6.0f, kDepthPanel);
	C2D_DrawRectSolid(150.0f, panel.y - 8.0f, kDepthPanel + 0.02f, 20.0f, 10.0f, C2D_Color32(150, 150, 160, 255));
	DrawSheet(s_bgSheet, 1, panel, kDepthPad);
	DrawKeypad();
}

void HudRenderMathTop(C3D_RenderTarget* top, const MathGame& math)
{
	if (!top) return;
	// Pantalla alta: el YCTP antiguo (titulo nuevo) con su contenido detras de
	// los huecos, y el cable que baja hacia la pantalla baja.
	C2D_Prepare();
	C2D_SceneBegin(top);
	C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
	DrawResults(math);
	DrawQuestion(math);
	DrawAnswerField(math);
	DrawBaldiFeed(math);
	DrawCable(200.0f, kYctpCableTopY - 4.0f, 240.0f, kDepthPanel);
	C2D_DrawRectSolid(190.0f, kYctpCableTopY - 3.0f, kDepthPad + 0.02f, 20.0f, 9.0f, C2D_Color32(150, 150, 160, 255));
	DrawSheet(s_bgSheet, 0, R(kYctpDevice), kDepthPad);
	C2D_Flush();
}

// --- HUD in-game -------------------------------------------------------------
// Elementos del canvas "Hud" de School.unity (640x480), repartidos como en el
// original pero entre las dos pantallas:
//   Pantalla baja (fondo: la pared de ladrillo blanco del colegio en mosaico,
//   tools/make_hud_assets.ps1):
//     NotebookCount - "N/7 Notebooks" ("N Notebooks" en endless), negro,
//                     arriba a la izquierda (5, 0).
//     ItemSlots     - inventario arriba a la derecha (ver InvRect).
//     ItemText      - nombre del item, negro, alineado a la derecha bajo el
//                     inventario (-10, -65) 200x50. Mas grande que el original
//                     (18 pt a escala 0.5 = 9 px, primera critica).
//   Pantalla alta (HudRenderStamina):
//     StaminaSlider - fondo rojo, relleno verde, arriba en el centro.
//     Warning       - "YOU NEED REST!", rojo, debajo de la barra.
static const float kHudDepthBoard = 0.10f;
static const float kHudDepthBar   = 0.20f;
static const float kHudDepthFill  = 0.25f;
static const float kHudDepthText  = 0.40f;

static void RenderGameHud(const Game& game)
{
	// Pared de ladrillo (128x128) en mosaico.
	if (s_hudSheet) {
		for (int ty = 0; ty < 240; ty += 128)
			for (int tx = 0; tx < 320; tx += 128) {
				C2D_Sprite wall;
				C2D_SpriteFromSheet(&wall, s_hudSheet, 0);
				wall.params.pos.x = (float)tx;
				wall.params.pos.y = (float)ty;
				wall.params.pos.w = 128.0f;
				wall.params.pos.h = 128.0f;
				wall.params.center.x = 0.0f;
				wall.params.center.y = 0.0f;
				wall.params.depth = kHudDepthBoard;
				C2D_DrawSprite(&wall);
			}
	}

	C2D_ImageTint ink;
	C2D_PlainImageTint(&ink, C2D_Color32(0, 0, 0, 255), 1.0f);

	// Contador de cuadernos (GameControllerScript.UpdateNotebookCount).
	char count[32];
	if (game.mode == MODE_STORY) std::snprintf(count, sizeof(count), "%d/7 Notebooks", game.notebooks);
	else                         std::snprintf(count, sizeof(count), "%d Notebooks", game.notebooks);
	const float countCell = 32.0f * 0.5f;   // 640x480 -> 320x240
	DrawTextLine(count, std::strlen(count), 5.0f, 5.0f, countCell, kHudDepthText, &ink);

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

		// ItemText: (-10, -65) 200x50, alineado arriba a la derecha, partido
		// por palabras.
		const UiRect tr = InvRect(-10.0f, -65.0f, 200.0f, 50.0f);
		const char* name = ItemName(game.item[game.itemSelected]);
		const float cell = 15.0f;
		char line[64];
		size_t used = 0;
		float y = tr.y;
		const char* q = name;
		while (true) {
			const char* w = q;
			while (*q && *q != ' ') ++q;
			const size_t wl = (size_t)(q - w);
			if (used && TextWidth(line, used, cell) + GlyphAdvance(cell) + TextWidth(w, wl, cell) > tr.w) {
				DrawTextLine(line, used, tr.x + tr.w - TextWidth(line, used, cell), y, cell, kHudDepthText, &ink);
				y += cell * 1.25f;
				used = 0;
			}
			if (used && used + 1 < sizeof(line)) line[used++] = ' ';
			if (used + wl < sizeof(line)) { std::memcpy(line + used, w, wl); used += wl; }
			if (!*q) break;
			++q;
		}
		DrawTextLine(line, used, tr.x + tr.w - TextWidth(line, used, cell), y, cell, kHudDepthText, &ink);
	}
}

void HudRenderStamina(C3D_RenderTarget* top, const Game& game)
{
	if (!top) return;
	// StaminaSlider: arriba en el centro (anclaje (0.5, 1)), 160x20 en el
	// canvas con el fondo en el 25..75% del alto. A escala 0.8 en los 400 px de
	// la pantalla alta (0.625 lo dejaba en 6 px de alto).
	C2D_Prepare();
	C2D_SceneBegin(top);
	C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
	const float k = 0.8f;
	const float barW = 160.0f * k, barH = 10.0f * k;
	const float barX = 200.0f - barW * 0.5f, barY = 5.0f * k;
	float frac = game.stamina / PLAYER_MAX_STAMINA;
	if (frac < 0.0f) frac = 0.0f;
	if (frac > 1.0f) frac = 1.0f;
	C2D_DrawRectSolid(barX, barY, kHudDepthBar, barW, barH, C2D_Color32(255, 0, 0, 255));
	if (frac > 0.0f)
		C2D_DrawRectSolid(barX, barY, kHudDepthFill, barW * frac, barH, C2D_Color32(0, 255, 0, 255));

	// Warning: (0, -20), 24 pt rojo, centrado, si la estamina es negativa.
	if (game.stamina < 0.0f) {
		C2D_ImageTint red;
		C2D_PlainImageTint(&red, C2D_Color32(255, 0, 0, 255), 1.0f);
		const char* warn = "YOU NEED REST!";
		const float cell = 24.0f * 0.625f;
		const size_t len = std::strlen(warn);
		DrawTextLine(warn, len, 200.0f - TextWidth(warn, len, cell) * 0.5f, 20.0f * k, cell, kHudDepthText, &red);
	}
	C2D_Flush();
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
