#pragma once

// Generado por tools/make_menu_assets.py. NO EDITAR A MANO.

namespace bb {

// menu_top.t3x: imagenes a pantalla completa (320x240).
enum MenuTopImage { MTOP_WARNING = 0, MTOP_TITLE = 1, MTOP_HOW = 2, MTOP_CREDITS = 3, MTOP_WIN = 4 };

// menu_ui.t3x: sprite recortado. (x, y, w, h) = recorte dentro del PNG
// original de (srcW x srcH) pixeles, con Y hacia abajo.
struct MenuSprite { short srcW, srcH, x, y, w, h; };
enum MenuUiImage { MUI_START = 0, MUI_START_SEL = 1, MUI_MENU = 2, MUI_MENU_SEL = 3, MUI_HOW = 4, MUI_HOW_SEL = 5, MUI_OPTIONS = 6, MUI_OPTIONS_SEL = 7, MUI_CREDITS = 8, MUI_CREDITS_SEL = 9, MUI_BACK = 10, MUI_BACK_SEL = 11, MUI_BACK_WHITE = 12, MUI_BACK_WHITE_SEL = 13, MUI_EXIT = 14, MUI_EXIT_SEL = 15, MUI_STORY = 16, MUI_STORY_SEL = 17, MUI_ENDLESS = 18, MUI_ENDLESS_SEL = 19, MUI_TURN = 20, MUI_ANALOG = 21, MUI_ANALOG_SEL = 22, MUI_STICK = 23, MUI_CHECK = 24, MUI_HEAD = 25, MUI_CURSOR = 26, MUI_BRICK = 27, MUI_CONTROLS = 28, MUI_CONTROLS_SEL = 29, MUI_COUNT };
static const MenuSprite kMenuSprites[MUI_COUNT] = {
	{ 256, 128, 79, 53, 99, 23 }, // START
	{ 256, 128, 76, 53, 102, 31 }, // START_SEL
	{ 256, 128, 84, 52, 88, 24 }, // MENU
	{ 256, 128, 83, 52, 91, 31 }, // MENU_SEL
	{ 256, 128, 22, 52, 213, 24 }, // HOW
	{ 256, 128, 20, 52, 216, 31 }, // HOW_SEL
	{ 256, 128, 57, 53, 142, 23 }, // OPTIONS
	{ 256, 128, 55, 53, 145, 31 }, // OPTIONS_SEL
	{ 256, 128, 62, 53, 133, 23 }, // CREDITS
	{ 256, 128, 61, 53, 135, 31 }, // CREDITS_SEL
	{ 256, 51, 91, 10, 74, 25 }, // BACK
	{ 256, 51, 88, 10, 77, 31 }, // BACK_SEL
	{ 256, 128, 91, 52, 74, 25 }, // BACK_WHITE
	{ 256, 128, 88, 52, 77, 31 }, // BACK_WHITE_SEL
	{ 128, 128, 37, 37, 55, 56 }, // EXIT
	{ 128, 128, 37, 37, 55, 61 }, // EXIT_SEL
	{ 1024, 256, 18, 16, 220, 224 }, // STORY
	{ 1024, 256, 6, 16, 243, 235 }, // STORY_SEL
	{ 1024, 256, 779, 31, 245, 177 }, // ENDLESS
	{ 1024, 256, 774, 31, 250, 220 }, // ENDLESS_SEL
	{ 256, 128, 24, 31, 209, 67 }, // TURN
	{ 256, 128, 22, 31, 213, 67 }, // ANALOG
	{ 256, 128, 21, 31, 214, 74 }, // ANALOG_SEL
	{ 64, 64, 0, 0, 64, 64 }, // STICK
	{ 32, 32, 5, 2, 23, 29 }, // CHECK
	{ 128, 128, 22, 5, 85, 119 }, // HEAD
	{ 64, 64, 1, 1, 50, 62 }, // CURSOR
	{ 128, 128, 0, 0, 128, 128 }, // BRICK
	{ 256, 128, 46, 54, 164, 23 }, // CONTROLS
	{ 256, 128, 44, 54, 168, 30 }, // CONTROLS_SEL
};

// pause_heads.t3x: 24 fotogramas de asentir y otros tantos de negar,
// uno cada 2/60 s (bucle de 0.8 s). Recorte comun (x, y, w, h) de los PNG
// de 128 px, guardado al 75 % (kPauseHeadW x kPauseHeadH).
static const int kPauseHeadFrames = 24;
static const MenuSprite kPauseHead = { 128, 128, 11, 2, 103, 124 };
static const int kPauseHeadW = 77, kPauseHeadH = 93;

} // namespace bb
