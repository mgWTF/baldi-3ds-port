#pragma once

#include <3ds.h>
#include <citro3d.h>

namespace bb {

// PlayerPrefs del original que usa el port, guardados en
// sdmc:/3ds/baldi3ds/settings.txt.
struct Settings {
	float turnSensitivity;   // "MouseSensitivity" (slider 0.1..10, por defecto 2)
	bool  analogMove;        // "AnalogMove" (por defecto activado)
	int   highBooks;         // "HighBooks": record de cuadernos en Endless
};
void LoadSettings(Settings& s);
void SaveSettings(const Settings& s);

// Warning.unity (WarningScreenScript) y MainMenu.unity. En las secciones
// (Menu, How to play, Options, Controls, Credits) arriba va el nombre en
// grande y abajo todo su contenido; en MainMenu arriba la portada. Se maneja con el tactil, con el
// D-pad + A (seleccion, como con mando en Unity) o con el cursor del juego
// (la mano de Baldi, PlayerSettings.defaultCursor) que mueve el circle pad:
// resalta lo que tiene debajo y A hace clic. B = Back.
class Menu {
public:
	// CONTROLS es del port: los botones de la 3DS, solo para consultar.
	enum Screen { WARNING, MAIN, PLAY, MENU, HOW, OPTIONS, CREDITS, CONTROLS, LOAD, RESULTS };
	enum Action { NONE, START_STORY, START_ENDLESS, EXIT };

	bool Init();
	void Exit();

	void ShowWarning();           // primera pantalla al arrancar
	void SetReady(bool ready) { m_ready = ready; }   // el aviso acepta botones
	void EnterMain();             // carga de MainMenu: mus_Intro + BAL_MainMenu
	// Results.unity: win.png y great.wav; a los 10 s Application.Quit
	// (YouWonScript): Update devuelve EXIT.
	void ShowResults();

	Action Update(u32 down, u32 held, const touchPosition& touch, Settings& settings, float dt);
	void Render(C3D_RenderTarget* top, C3D_RenderTarget* bottom, const Settings& settings) const;
	Screen Current() const { return m_screen; }

	// PauseMenu de School.unity (GameControllerScript.PauseGame): arriba
	// "GAME PAUSE" sobre la escena congelada; abajo la pregunta y las cabezas
	// de Baldi (asentir = YES/ExitGame, negar = NO/UnpauseGame). La cabeza
	// seleccionada se anima (estado Highlighted de su Animator).
	enum PauseResult { PAUSE_NONE, PAUSE_YES, PAUSE_NO };
	void OpenPause();
	PauseResult UpdatePause(u32 down, const touchPosition& touch, float dt);
	void RenderPauseTop(C3D_RenderTarget* top) const;      // sin borrar la escena
	void RenderPauseBottom(C3D_RenderTarget* bottom) const;

	struct Button {
		int   sprite, spriteSel;  // MUI_*
		float cx, cy, scale;      // centro del PNG original en la pantalla baja
		int   id;
	};

private:
	int  Buttons(const Button** out) const;
	void Go(Screen s);
	bool MoveCursor(float dt);         // circle pad -> cursor (true si se movio)
	void DrawCursor() const;
	int  Activate(int id, Settings& settings);
	int  Pages() const;                // paginas de la pantalla (Credits, Controls)
	void UpdatePages(u32 down, const touchPosition& touch);

	Screen m_screen;
	int    m_sel;          // boton seleccionado (indice en la lista)
	int    m_page;         // pagina de Credits / Controls
	int    m_arrowHover;   // flecha bajo el cursor (-1 = ninguna, 0 = <, 1 = >)
	bool   m_ready;
	bool   m_dragSlider;
	float  m_repeat;       // repeticion del D-pad sobre el slider
	int    m_pauseSel;     // 0 = YES (asentir), 1 = NO (negar)
	int    m_pauseHover;   // cabeza bajo el cursor (-1 = ninguna)
	// Cursor (UIController: visible con el raton, oculto con el mando).
	float  m_curX, m_curY; // punta de la mano (hotspot) en la pantalla baja
	bool   m_pointer;      // modo cursor (circle pad); el D-pad lo apaga
	int    m_hover;        // boton bajo el cursor (-1 = ninguno)
	bool   m_cursorDrag;   // A mantenido sobre la barra del slider
	float  m_pauseTime;    // tiempo de la animacion de la cabeza seleccionada
	float  m_resultsTime;  // YouWonScript.delay (10 s)
};

} // namespace bb
