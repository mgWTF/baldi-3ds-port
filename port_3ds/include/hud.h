#pragma once

#include <3ds.h>
#include <citro3d.h>
#include "game.h"
#include "mathgame.h"

namespace bb {

struct UiButton { short x, y, w, h; int id; };

// Ids: 0..9 digitos, -1 menos, -2 borrar, -3 OK.
extern const UiButton kMathButtons[];
extern const int kMathButtonCount;

bool HudInit();
void HudExit();

// Comprueba el teclado tactil del YCTP. Devuelve true si consumo la entrada.
bool HudInput(u32 down, const touchPosition& touch, Game& game, MathGame& math);

// Dibuja la pantalla baja. Debe llamarse dentro de un frame de citro3d,
// despues de la escena 3D de la pantalla alta.
void HudRender(const Game& game, const MathGame& math, C3D_RenderTarget* target);

// You Can Think Pad en la pantalla alta (el aparato con el enunciado, las
// marcas, Baldi y la respuesta); el teclado lo dibuja HudRender abajo.
void HudRenderMathTop(C3D_RenderTarget* top, const MathGame& math);

// Barra de estamina y "YOU NEED REST!" arriba en el centro de la pantalla
// alta (StaminaSlider y Warning del canvas Hud). Fuera del YCTP.
void HudRenderStamina(C3D_RenderTarget* top, const Game& game);

// Reticle del canvas "Hud" original: punto negro 2x2 en el centro de la
// pantalla alta. Marca el rayo de Interact (cuadernos, puertas).
// Llamar despues de la escena 3D y antes de HudRender().
// Tambien dibuja la imagen "Boots" del HUD original (BootAnimation) si
// showBoots: canvasY es su altura en el canvas 640x480 (centro 0, Y arriba).
void HudRenderReticle(C3D_RenderTarget* top, bool showBoots = false, float canvasY = 0.0f);

// Texto con la fuente del YCTP en la escena de citro2d activa: lineas
// centradas en x ('\n' y ajuste por palabras a wrapWidth), color RGBA de
// C2D_Color32 y subrayado opcional (TextUnderliner).
void HudText(const char* text, float x, float y, float cell, float wrapWidth,
             u32 color, bool underline = false, float depth = 0.5f);
float HudTextWidth(const char* text, float cell);

// DetentionText del HUD (canvas 640x480): "You have detention! / N seconds
// remain!" en rojo, centrado en la pantalla alta, mientras dure la detencion.
void HudRenderDetention(C3D_RenderTarget* top, float lockTime);

// Canvas JumpRope de Playtime (pantalla alta): cuerda (indice de
// kRopeFrames, -1 = RopeIdle), "Time to jump rope!" y la cuenta "n/5".
void HudRenderJumpRope(C3D_RenderTarget* top, int jumps, int ropeFrame);

// Game over: sin HUD (pantallas negras) mientras dura la camara delante de
// Baldi (screenTime < 0); despues la imagen de GameOver.unity (0..4, o 5 =
// la rara, que a los 5 s se agranda x5 y se tine de rojo).
void HudRenderGameOver(C3D_RenderTarget* top, C3D_RenderTarget* bottom,
                       float screenTime, int image);

} // namespace bb
