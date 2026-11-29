#include "menu.h"

#include <citro2d.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <sys/stat.h>

#include "audio.h"
#include "constants.h"
#include "hud.h"
#include "menu_data.h"
#include "menu_pages.h"
#include "menu_pages_t3x.h"
#include "menu_top_t3x.h"
#include "menu_ui_t3x.h"
#include "pause_heads_t3x.h"

namespace bb {

// --- PlayerPrefs ----------------------------------------------------------------

static const char* const kSettingsDir = "sdmc:/3ds/baldi3ds";
static const char* const kSettingsFile = "sdmc:/3ds/baldi3ds/settings.txt";

void LoadSettings(Settings& s)
{
	// Valores de MainMenu.unity: TurnSlider 2, AnalogToggle activado.
	s.turnSensitivity = 2.0f;
	s.analogMove = true;
	s.highBooks = 0;
	FILE* f = std::fopen(kSettingsFile, "r");
	if (!f) return;
	char line[64];
	while (std::fgets(line, sizeof(line), f)) {
		float v;
		int i;
		if (std::sscanf(line, "turn=%f", &v) == 1 && v >= 0.1f && v <= 10.0f) s.turnSensitivity = v;
		else if (std::sscanf(line, "analog=%d", &i) == 1) s.analogMove = i != 0;
		else if (std::sscanf(line, "highbooks=%d", &i) == 1 && i >= 0) s.highBooks = i;
	}
	std::fclose(f);
}

void SaveSettings(const Settings& s)
{
	mkdir("sdmc:/3ds", 0777);
	mkdir(kSettingsDir, 0777);
	FILE* f = std::fopen(kSettingsFile, "w");
	if (!f) return;
	std::fprintf(f, "turn=%.2f\nanalog=%d\nhighbooks=%d\n", s.turnSensitivity, s.analogMove ? 1 : 0, s.highBooks);
	std::fclose(f);
}

// --- Menu -------------------------------------------------------------------------

namespace {

C2D_SpriteSheet s_top = NULL;
C2D_SpriteSheet s_ui = NULL;
C2D_SpriteSheet s_heads = NULL;   // cabezas del menu de pausa
C2D_SpriteSheet s_pages = NULL;   // titulos de seccion y paginas de Credits / Controls

enum ButtonId { B_START, B_MENU, B_EXIT, B_STORY, B_ENDLESS, B_BACK, B_HOW, B_OPTIONS, B_CREDITS, B_TURN, B_ANALOG, B_CONTROLS };

// Pantalla baja (320x240). Los botones se colocan por el centro de su PNG
// original (asi el normal y el _Selected, recortados distinto, no se mueven).
const Menu::Button kMain[] = {
	{ MUI_START, MUI_START_SEL, 160.0f, 82.0f, 1.2f, B_START },
	{ MUI_MENU, MUI_MENU_SEL, 160.0f, 150.0f, 1.2f, B_MENU },
	{ MUI_EXIT, MUI_EXIT_SEL, 290.0f, 30.0f, 0.8f, B_EXIT },
};
const Menu::Button kPlay[] = {
	{ MUI_STORY, MUI_STORY_SEL, 82.0f, 100.0f, 0.55f, B_STORY },
	{ MUI_ENDLESS, MUI_ENDLESS_SEL, 238.0f, 100.0f, 0.55f, B_ENDLESS },
	{ MUI_BACK, MUI_BACK_SEL, 160.0f, 212.0f, 1.0f, B_BACK },
};
// Controls (del port) entre Options y Credits: el original tiene tres botones
// cada 50 px; con cuatro van cada 40.
const Menu::Button kMenu[] = {
	{ MUI_HOW, MUI_HOW_SEL, 160.0f, 35.0f, 1.0f, B_HOW },
	{ MUI_OPTIONS, MUI_OPTIONS_SEL, 160.0f, 75.0f, 1.0f, B_OPTIONS },
	{ MUI_CONTROLS, MUI_CONTROLS_SEL, 160.0f, 115.0f, 1.0f, B_CONTROLS },
	{ MUI_CREDITS, MUI_CREDITS_SEL, 160.0f, 155.0f, 1.0f, B_CREDITS },
	{ MUI_BACK, MUI_BACK_SEL, 160.0f, 212.0f, 1.0f, B_BACK },
};
const Menu::Button kBackOnly[] = {
	{ MUI_BACK, MUI_BACK_SEL, 160.0f, 212.0f, 1.0f, B_BACK },
};
// Credits: fondo negro y Back_White.
const Menu::Button kBackWhite[] = {
	{ MUI_BACK_WHITE, MUI_BACK_WHITE_SEL, 160.0f, 212.0f, 1.0f, B_BACK },
};
const Menu::Button kOptions[] = {
	{ MUI_TURN, MUI_TURN, 160.0f, 38.0f, 0.75f, B_TURN },
	{ MUI_ANALOG, MUI_ANALOG_SEL, 160.0f, 140.0f, 0.75f, B_ANALOG },
	{ MUI_BACK, MUI_BACK_SEL, 160.0f, 212.0f, 1.0f, B_BACK },
};

// TurnSlider: 0.1..10, barra roja con relleno verde y el 'Stick' de asa.
const float kSliderMin = 0.1f, kSliderMax = 10.0f;
const float kBarX = 60.0f, kBarW = 200.0f, kBarY = 74.0f, kBarH = 10.0f;

struct Rect { float x, y, w, h; };

// Rectangulo en pantalla del recorte 'sprite' con el centro del recorte de
// 'ref' en (cx, cy). Con ref = la version normal de un boton, la _Selected
// (recortada algo distinta por el subrayado) queda alineada con ella.
Rect SpriteRect(int sprite, int ref, float cx, float cy, float scale)
{
	const MenuSprite& m = kMenuSprites[sprite];
	const MenuSprite& r0 = kMenuSprites[ref];
	Rect r;
	r.w = m.w * scale;
	r.h = m.h * scale;
	r.x = cx + (m.x - (r0.x + r0.w * 0.5f)) * scale;
	r.y = cy + (m.y - (r0.y + r0.h * 0.5f)) * scale;
	return r;
}

Rect SpriteRect(int sprite, float cx, float cy, float scale)
{
	return SpriteRect(sprite, sprite, cx, cy, scale);
}

void DrawUi(int sprite, const Rect& r, float depth = 0.5f)
{
	C2D_Sprite s;
	C2D_SpriteFromSheet(&s, s_ui, (size_t)sprite);
	s.params.pos.x = r.x;
	s.params.pos.y = r.y;
	s.params.pos.w = r.w;
	s.params.pos.h = r.h;
	s.params.center.x = 0.0f;
	s.params.center.y = 0.0f;
	s.params.depth = depth;
	C2D_DrawSprite(&s);
}

void DrawTop(int image)
{
	C2D_Sprite s;
	C2D_SpriteFromSheet(&s, s_top, (size_t)image);
	s.params.pos.x = 40.0f;   // 320x240 centrado en los 400 px
	s.params.pos.y = 0.0f;
	s.params.pos.w = 320.0f;
	s.params.pos.h = 240.0f;
	s.params.center.x = 0.0f;
	s.params.center.y = 0.0f;
	s.params.depth = 0.5f;
	C2D_DrawSprite(&s);
}

// Imagen de un sprite sheet en un rectangulo (titulos y paginas del port,
// imagenes a pantalla completa en la pantalla baja).
void DrawSheet(C2D_SpriteSheet sheet, int image, float x, float y, float w, float h, float depth = 0.3f)
{
	C2D_Sprite s;
	C2D_SpriteFromSheet(&s, sheet, (size_t)image);
	s.params.pos.x = x;
	s.params.pos.y = y;
	s.params.pos.w = w;
	s.params.pos.h = h;
	s.params.center.x = 0.0f;
	s.params.center.y = 0.0f;
	s.params.depth = depth;
	C2D_DrawSprite(&s);
}

// Nombre de la seccion en grande en la pantalla alta.
void DrawTitle(int image)
{
	DrawSheet(s_pages, image, 0.0f, (240.0f - kTitleH) * 0.5f - 12.0f, kTitleW, kTitleH, 0.5f);
}

// Flechas de pagina (< y >) a los lados del Back de la pantalla baja.
const float kArrowY = 212.0f;
const float kArrowX[2] = { 40.0f, 280.0f };

bool HitPt(const Rect& r, float x, float y)
{
	const float pad = 6.0f;
	return x >= r.x - pad && x < r.x + r.w + pad && y >= r.y - pad && y < r.y + r.h + pad;
}

bool Hit(const Rect& r, const touchPosition& t)
{
	return HitPt(r, (float)t.px, (float)t.py);
}

bool OnSliderBar(float x, float y)
{
	return y >= kBarY - 12.0f && y <= kBarY + kBarH + 12.0f && x >= kBarX - 10.0f && x <= kBarX + kBarW + 10.0f;
}

} // namespace

bool Menu::Init()
{
	s_top = C2D_SpriteSheetLoadFromMem(menu_top_t3x, menu_top_t3x_size);
	s_ui = C2D_SpriteSheetLoadFromMem(menu_ui_t3x, menu_ui_t3x_size);
	s_heads = C2D_SpriteSheetLoadFromMem(pause_heads_t3x, pause_heads_t3x_size);
	s_pages = C2D_SpriteSheetLoadFromMem(menu_pages_t3x, menu_pages_t3x_size);
	ShowWarning();
	return s_top && s_ui && s_pages;
}

void Menu::Exit()
{
	if (s_heads) C2D_SpriteSheetFree(s_heads);
	s_heads = NULL;
	if (s_pages) C2D_SpriteSheetFree(s_pages);
	s_pages = NULL;
	if (s_ui) C2D_SpriteSheetFree(s_ui);
	if (s_top) C2D_SpriteSheetFree(s_top);
	s_ui = s_top = NULL;
}

void Menu::ShowWarning()
{
	m_screen = WARNING;
	m_sel = 0;
	m_page = 0;
	m_arrowHover = -1;
	m_ready = false;
	m_dragSlider = false;
	m_repeat = 0.0f;
	m_curX = 160.0f;
	m_curY = 120.0f;
	m_pointer = false;
	m_hover = -1;
	m_cursorDrag = false;
	m_pauseHover = -1;
}

bool Menu::MoveCursor(float dt)
{
	// El circle pad hace de raton: mas inclinado, mas rapido.
	circlePosition cp;
	hidCircleRead(&cp);
	const float x = (float)cp.dx, y = (float)cp.dy;
	const float mag = std::sqrt(x * x + y * y);
	if (mag <= PAD_DEADZONE) return false;
	float t = (mag - PAD_DEADZONE) / (PAD_MAX - PAD_DEADZONE);
	if (t > 1.0f) t = 1.0f;
	const float speed = 40.0f + 200.0f * t * t;   // pixeles por segundo
	m_curX += x / mag * speed * dt;
	m_curY -= y / mag * speed * dt;
	m_curX = m_curX < 0.0f ? 0.0f : m_curX > 319.0f ? 319.0f : m_curX;
	m_curY = m_curY < 0.0f ? 0.0f : m_curY > 239.0f ? 239.0f : m_curY;
	m_pointer = true;
	return true;
}

void Menu::DrawCursor() const
{
	// CursorSprite (64x64, hotspot 10,2) a la mitad: el canvas de 640x480 se
	// ve a 320x240 en la pantalla baja.
	const MenuSprite& m = kMenuSprites[MUI_CURSOR];
	const float s = 0.5f;
	const Rect r = { m_curX + (m.x - 10.0f) * s, m_curY + (m.y - 2.0f) * s, m.w * s, m.h * s };
	DrawUi(MUI_CURSOR, r, 0.9f);
}

void Menu::EnterMain()
{
	// MenuController: dos AudioSource 2D con PlayOnAwake (sin bucle).
	Audio::StopAll();
	Audio::Play(CLIP_MUS_INTRO);
	Audio::Play(CLIP_BAL_MAINMENU);
	Go(MAIN);
}

void Menu::ShowResults()
{
	// Results.unity: el AudioSource del canvas WIN (great.wav, PlayOnAwake).
	Audio::StopAll();
	Audio::Play(CLIP_GREAT);
	m_resultsTime = 0.0f;
	m_pointer = false;
	Go(RESULTS);
}

void Menu::Go(Screen s)
{
	m_screen = s;
	m_sel = 0;
	m_page = 0;
	m_arrowHover = -1;
	m_dragSlider = false;
	m_hover = -1;
	m_cursorDrag = false;
}

int Menu::Buttons(const Button** out) const
{
	switch (m_screen) {
	// El numero sale del tamano de cada lista (al anadir Controls la de Menu
	// paso a 5 y un 4 fijo dejaba fuera el Back).
#define BB_LIST(a) *out = a; return (int)(sizeof(a) / sizeof(a[0]))
	case MAIN:     BB_LIST(kMain);
	case PLAY:     BB_LIST(kPlay);
	case MENU:     BB_LIST(kMenu);
	case HOW:      BB_LIST(kBackOnly);
	case CREDITS:  BB_LIST(kBackWhite);
	case CONTROLS: BB_LIST(kBackOnly);
	case OPTIONS:  BB_LIST(kOptions);
#undef BB_LIST
	default:      *out = 0;         return 0;
	}
}

int Menu::Activate(int id, Settings& settings)
{
	switch (id) {
	case B_START:   Go(PLAY); break;      // PlayMenu
	case B_MENU:    Go(MENU); break;      // MenuMenu
	case B_EXIT:    return EXIT;          // ExitButtonScript: Application.Quit()
	case B_STORY:   Go(LOAD); return START_STORY;     // StartButton + LoadScreen
	case B_ENDLESS: Go(LOAD); return START_ENDLESS;
	case B_HOW:     Go(HOW); break;       // Story (How to play)
	case B_OPTIONS: Go(OPTIONS); break;
	case B_CREDITS: Go(CREDITS); break;
	case B_CONTROLS: Go(CONTROLS); break;
	case B_ANALOG:  settings.analogMove = !settings.analogMove; break;
	case B_BACK:
		if (m_screen == OPTIONS) SaveSettings(settings);   // OptionsManager (PlayerPrefs)
		Go(m_screen == PLAY || m_screen == MENU ? MAIN : MENU);
		break;
	default: break;
	}
	return NONE;
}

int Menu::Pages() const
{
	return (m_screen == CREDITS || m_screen == CONTROLS) ? 2 : 1;
}

void Menu::UpdatePages(u32 down, const touchPosition& touch)
{
	const int n = Pages();
	if (n < 2) return;
	int step = 0;
	// D-pad izquierda/derecha o L/R; tocar una flecha; o el cursor encima y A.
	if (down & (KEY_DLEFT | KEY_L)) step = -1;
	if (down & (KEY_DRIGHT | KEY_R)) step = 1;
	m_arrowHover = -1;
	for (int i = 0; i < 2; ++i) {
		const Rect r = { kArrowX[i] - 20.0f, kArrowY - 15.0f, 40.0f, 30.0f };
		if ((down & KEY_TOUCH) && Hit(r, touch)) step = i ? 1 : -1;
		if (m_pointer && HitPt(r, m_curX, m_curY)) {
			m_arrowHover = i;
			if (down & KEY_A) step = i ? 1 : -1;
		}
	}
	if (step) m_page = (m_page + step + n) % n;
}

Menu::Action Menu::Update(u32 down, u32 held, const touchPosition& touch, Settings& settings, float dt)
{
	if (m_screen == WARNING) {
		// WarningScreenScript: Input.anyKeyDown -> MainMenu.
		if (m_ready && (down & (KEY_A | KEY_B | KEY_X | KEY_Y | KEY_L | KEY_R | KEY_ZL | KEY_ZR |
		                        KEY_START | KEY_SELECT | KEY_DUP | KEY_DDOWN | KEY_DLEFT |
		                        KEY_DRIGHT | KEY_TOUCH)))
			EnterMain();
		return NONE;
	}
	if (m_screen == LOAD) return NONE;
	if (m_screen == RESULTS) {
		// YouWonScript: delay 10 s y Application.Quit().
		m_resultsTime += dt;
		return m_resultsTime >= 10.0f ? EXIT : NONE;
	}

	const Button* list;
	const int n = Buttons(&list);

	// Cursor: el circle pad lo mueve; el D-pad vuelve a la seleccion (como
	// UIController al pasar del raton al mando).
	MoveCursor(dt);
	if (down & (KEY_DUP | KEY_DDOWN | KEY_DLEFT | KEY_DRIGHT)) {
		m_pointer = false;
		m_cursorDrag = false;
	}
	m_hover = -1;
	if (m_pointer) {
		for (int i = 0; i < n; ++i) {
			const bool over = list[i].id == B_TURN
				? OnSliderBar(m_curX, m_curY)
				: HitPt(SpriteRect(list[i].sprite, list[i].cx, list[i].cy, list[i].scale), m_curX, m_curY);
			if (over) { m_hover = i; break; }
		}
		if (m_hover >= 0) m_sel = m_hover;   // el D-pad sigue desde aqui
		if (down & KEY_A) {
			// Clic: pulsa el boton bajo el cursor (o agarra el slider).
			if (m_hover >= 0 && list[m_hover].id == B_TURN) m_cursorDrag = true;
			else if (m_hover >= 0) return (Action)Activate(list[m_hover].id, settings);
		}
		if (m_cursorDrag) {
			if (held & KEY_A) {
				float t = (m_curX - kBarX) / kBarW;
				t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
				settings.turnSensitivity = kSliderMin + t * (kSliderMax - kSliderMin);
			} else {
				m_cursorDrag = false;
			}
		}
	}

	UpdatePages(down, touch);

	// Tactil: el boton tocado se selecciona y se pulsa.
	if (down & KEY_TOUCH) {
		if (m_screen == OPTIONS && OnSliderBar(touch.px, touch.py)) {
			m_dragSlider = true;
			m_sel = 0;
		} else {
			for (int i = 0; i < n; ++i) {
				if (list[i].id == B_TURN) continue;
				if (Hit(SpriteRect(list[i].sprite, list[i].cx, list[i].cy, list[i].scale), touch)) {
					m_sel = i;
					return (Action)Activate(list[i].id, settings);
				}
			}
		}
	}
	if (!(held & KEY_TOUCH)) m_dragSlider = false;
	if (m_dragSlider) {
		float t = (touch.px - kBarX) / kBarW;
		t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
		settings.turnSensitivity = kSliderMin + t * (kSliderMax - kSliderMin);
	}

	// D-pad: arriba/abajo (y izquierda/derecha en la eleccion de modo).
	if (n > 0) {
		const bool sideways = m_screen == PLAY;
		if ((down & KEY_DUP) || (sideways && (down & KEY_DLEFT))) m_sel = m_sel > 0 ? m_sel - 1 : 0;
		if ((down & KEY_DDOWN) || (sideways && (down & KEY_DRIGHT))) m_sel = m_sel < n - 1 ? m_sel + 1 : n - 1;
		if (sideways && (down & KEY_DDOWN)) m_sel = n - 1;          // Back
		if (m_sel >= n) m_sel = n - 1;
		// Slider de giro con el D-pad (pasos de 0.1, repeticion al mantener).
		if (!m_pointer && list[m_sel].id == B_TURN) {
			const u32 lr = held & (KEY_DLEFT | KEY_DRIGHT);
			if (down & (KEY_DLEFT | KEY_DRIGHT)) m_repeat = -0.35f;
			else if (lr) m_repeat += 1.0f / 60.0f;
			if ((down & (KEY_DLEFT | KEY_DRIGHT)) || (lr && m_repeat >= 0.05f)) {
				if (m_repeat >= 0.05f) m_repeat = 0.0f;
				settings.turnSensitivity += (lr & KEY_DRIGHT) ? 0.1f : -0.1f;
				if (settings.turnSensitivity < kSliderMin) settings.turnSensitivity = kSliderMin;
				if (settings.turnSensitivity > kSliderMax) settings.turnSensitivity = kSliderMax;
			}
		}
		if ((down & KEY_A) && !m_pointer) return (Action)Activate(list[m_sel].id, settings);
		if (down & KEY_B) {
			for (int i = 0; i < n; ++i)
				if (list[i].id == B_BACK) return (Action)Activate(B_BACK, settings);
		}
	}
	return NONE;
}

void Menu::Render(C3D_RenderTarget* top, C3D_RenderTarget* bottom, const Settings& settings) const
{
	C2D_Prepare();
	const u32 white = C2D_Color32(255, 255, 255, 255);
	const u32 black = C2D_Color32(0, 0, 0, 255);

	// --- Pantalla alta: la imagen del canvas activo ----------------------------
	// Fondo negro en el aviso y en Credits (igual que su pantalla baja).
	C2D_TargetClear(top, (m_screen == WARNING || m_screen == CREDITS) ? black : white);
	C2D_SceneBegin(top);
	C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
	switch (m_screen) {
	case WARNING: DrawTop(MTOP_WARNING); break;
	// Secciones: el nombre en grande (el contenido va en la pantalla baja).
	case MENU:     DrawTitle(MP_TITLE_MENU); break;
	case HOW:      DrawTitle(MP_TITLE_HOW); break;
	case OPTIONS:  DrawTitle(MP_TITLE_OPTIONS); break;
	case CONTROLS:
	case CREDITS: {
		DrawTitle(m_screen == CREDITS ? MP_TITLE_CREDITS : MP_TITLE_CONTROLS);
		char pg[16];
		std::snprintf(pg, sizeof(pg), "%d/%d", m_page + 1, Pages());
		HudText(pg, 200.0f, 168.0f, 16.0f, 200.0f, m_screen == CREDITS ? white : black);
		break;
	}
	case RESULTS: DrawTop(MTOP_WIN); break;       // WOW (win.png) sobre blanco
	case PLAY: {
		// StoryText / EndlessText (TextUnderliner: subrayado el seleccionado).
		char endless[160];
		std::snprintf(endless, sizeof(endless),
		              "Endless Mode:\n\nCollect as many notebooks as you can!\nHigh Score: %d Notebooks",
		              settings.highBooks);
		HudText("Story Mode:\n\nCollect all 7 notebooks, and then exit the school, to win!",
		        200.0f, 16.0f, 17.0f, 370.0f, black, (m_pointer ? m_hover : m_sel) == 0);
		HudText(endless, 200.0f, 128.0f, 17.0f, 370.0f, black, (m_pointer ? m_hover : m_sel) == 1);
		break;
	}
	case LOAD: {
		// LoadScreen: la cabeza (HeadSpin, 200 x 0.84) y "LOAD" encima.
		const float size = 200.0f * 0.84f * 0.625f;
		DrawUi(MUI_HEAD, SpriteRect(MUI_HEAD, 200.0f, 120.0f, size / 128.0f));
		HudText("LOAD", 200.0f, 120.0f - 15.0f, 30.0f, 400.0f, black, false, 0.6f);
		break;
	}
	default: DrawTop(MTOP_TITLE); break;   // MainMenu
	}
	C2D_Flush();

	// --- Pantalla baja: el fondo del canvas (blanco; negro en el aviso y en
	// Credits), el contenido de la seccion y sus botones --------------------
	const bool dark = m_screen == WARNING || m_screen == CREDITS;
	C2D_TargetClear(bottom, dark ? black : white);
	C2D_SceneBegin(bottom);
	C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
	switch (m_screen) {
	// Story_0 entera, con el Back encima como en su canvas.
	case HOW:      DrawSheet(s_top, MTOP_HOW, 0.0f, 0.0f, 320.0f, 240.0f); break;
	case CREDITS:  DrawSheet(s_pages, MP_CREDITS_1 + m_page, 0.0f, 0.0f, kPageW, kPageH); break;
	case CONTROLS: DrawSheet(s_pages, MP_CONTROLS_1 + m_page, 0.0f, 0.0f, kPageW, kPageH); break;
	default: break;
	}
	if (Pages() > 1) {
		for (int i = 0; i < 2; ++i)
			HudText(i ? ">" : "<", kArrowX[i], kArrowY - 24.0f, 48.0f, 60.0f,
			        dark ? white : black, m_pointer && m_arrowHover == i);
	}
	const Button* list;
	const int n = Buttons(&list);
	for (int i = 0; i < n; ++i) {
		const Button& b = list[i];
		// Resaltado: el boton bajo el cursor o, con el D-pad, el seleccionado.
		const bool sel = i == (m_pointer ? m_hover : m_sel);
		const int spr = sel ? b.spriteSel : b.sprite;
		DrawUi(spr, SpriteRect(spr, b.sprite, b.cx, b.cy, b.scale));
		if (b.id == B_TURN) {
			// Slider: fondo rojo, relleno verde y el asa.
			const float t = (settings.turnSensitivity - kSliderMin) / (kSliderMax - kSliderMin);
			if (sel) C2D_DrawRectSolid(kBarX - 2.0f, kBarY - 2.0f, 0.4f, kBarW + 4.0f, kBarH + 4.0f, black);
			C2D_DrawRectSolid(kBarX, kBarY, 0.45f, kBarW, kBarH, C2D_Color32(255, 0, 0, 255));
			C2D_DrawRectSolid(kBarX, kBarY, 0.5f, kBarW * t, kBarH, C2D_Color32(0, 255, 0, 255));
			const float hs = 30.0f;
			Rect h = { kBarX + kBarW * t - hs * 0.5f, kBarY + kBarH * 0.5f - hs * 0.5f, hs, hs };
			DrawUi(MUI_STICK, h, 0.6f);
			char v[16];
			std::snprintf(v, sizeof(v), "%.1f", settings.turnSensitivity);
			HudText(v, 160.0f, kBarY + 18.0f, 14.0f, 300.0f, black);
		} else if (b.id == B_ANALOG && settings.analogMove) {
			// Checkmark: (97, -18) desde el centro del Toggle (256x128).
			const float cx = b.cx + 97.0f * b.scale, cy = b.cy + 18.0f * b.scale;
			DrawUi(MUI_CHECK, SpriteRect(MUI_CHECK, cx, cy, b.scale), 0.6f);
		}
	}
	if (m_pointer && n > 0) DrawCursor();
	C2D_Flush();
}

// --- Menu de pausa ---------------------------------------------------------------

namespace {

// Cabezas en la pantalla baja (YES a la izquierda y NO a la derecha, como
// BaldiNodButton (-158) y BaldiShakeButton (+172) del canvas).
const float kHeadY = 122.0f;
const float kHeadX[2] = { 88.0f, 232.0f };
const float kHeadScale = 1.1f;

Rect HeadRect(int which)
{
	Rect r;
	r.w = kPauseHeadW * kHeadScale;
	r.h = kPauseHeadH * kHeadScale;
	r.x = kHeadX[which] - r.w * 0.5f;
	r.y = kHeadY - r.h * 0.5f;
	return r;
}

} // namespace

void Menu::OpenPause()
{
	m_pauseSel = 1;        // NO seleccionado: pulsar A sin querer no sale de la partida
	m_pauseTime = 0.0f;
	m_pauseHover = -1;
}

Menu::PauseResult Menu::UpdatePause(u32 down, const touchPosition& touch, float dt)
{
	m_pauseTime += dt;
	// Teclas del original: Y = salir (ExitGame), N = seguir (UnpauseGame).
	// En la 3DS: Y = YES, B = NO; o elegir cabeza con el D-pad y pulsar A.
	if (down & KEY_Y) return PAUSE_YES;
	if (down & KEY_B) return PAUSE_NO;
	if (down & KEY_TOUCH) {
		for (int i = 0; i < 2; ++i)
			if (Hit(HeadRect(i), touch)) return i == 0 ? PAUSE_YES : PAUSE_NO;
	}
	// Cursor: la cabeza que tiene debajo se anima; A hace clic en ella.
	MoveCursor(dt);
	if (down & (KEY_DUP | KEY_DDOWN | KEY_DLEFT | KEY_DRIGHT)) m_pointer = false;
	if (m_pointer) {
		int hover = -1;
		for (int i = 0; i < 2; ++i)
			if (HitPt(HeadRect(i), m_curX, m_curY)) hover = i;
		if (hover != m_pauseHover) m_pauseTime = 0.0f;
		m_pauseHover = hover;
		if (hover >= 0) m_pauseSel = hover;
		if (down & KEY_A) return hover == 0 ? PAUSE_YES : hover == 1 ? PAUSE_NO : PAUSE_NONE;
		return PAUSE_NONE;
	}
	if ((down & KEY_DLEFT) && m_pauseSel != 0) { m_pauseSel = 0; m_pauseTime = 0.0f; }
	if ((down & KEY_DRIGHT) && m_pauseSel != 1) { m_pauseSel = 1; m_pauseTime = 0.0f; }
	if (down & KEY_A) return m_pauseSel == 0 ? PAUSE_YES : PAUSE_NO;
	return PAUSE_NONE;
}

void Menu::RenderPauseTop(C3D_RenderTarget* top) const
{
	// PauseText: "GAME PAUSE" negro sobre la escena (BG Blocker transparente).
	C2D_Prepare();
	C2D_SceneBegin(top);
	C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
	HudText("GAME PAUSE", 200.0f, 92.0f, 36.0f, 400.0f, C2D_Color32(0, 0, 0, 255), false, 0.7f);
	C2D_Flush();
}

void Menu::RenderPauseBottom(C3D_RenderTarget* bottom) const
{
	const u32 black = C2D_Color32(0, 0, 0, 255);
	C2D_Prepare();
	C2D_TargetClear(bottom, C2D_Color32(255, 255, 255, 255));
	C2D_SceneBegin(bottom);
	C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
	// Fondo: la pared de ladrillo blanco del colegio en mosaico (contrasta
	// con la pizarra del HUD de la partida).
	for (int ty = 0; ty < 240; ty += 128)
		for (int tx = 0; tx < 320; tx += 128) {
			const Rect r = { (float)tx, (float)ty, 128.0f, 128.0f };
			DrawUi(MUI_BRICK, r, 0.1f);
		}
	HudText("ARE YOU SURE YOU WANT TO QUIT?", 160.0f, 22.0f, 17.0f, 300.0f, black);
	// Bald_Nod / Baldi_Shake: quietas en su primer fotograma (Normal, speed 0)
	// y en bucle de 0.8 s la seleccionada (Highlighted).
	int frame = (int)(m_pauseTime * 30.0f) % kPauseHeadFrames;
	const int animated = m_pointer ? m_pauseHover : m_pauseSel;
	for (int i = 0; i < 2; ++i) {
		const int f = (i == animated ? frame : 0) + i * kPauseHeadFrames;
		C2D_Sprite spr;
		C2D_SpriteFromSheet(&spr, s_heads, (size_t)f);
		const Rect r = HeadRect(i);
		spr.params.pos.x = r.x;
		spr.params.pos.y = r.y;
		spr.params.pos.w = r.w;
		spr.params.pos.h = r.h;
		spr.params.center.x = 0.0f;
		spr.params.center.y = 0.0f;
		spr.params.depth = 0.5f;
		C2D_DrawSprite(&spr);
		HudText(i == 0 ? "YES" : "NO", kHeadX[i], 186.0f, 24.0f, 200.0f, black);
	}
	if (m_pointer) DrawCursor();
	C2D_Flush();
}

} // namespace bb
