#pragma once

#include <cstdio>

#include "audio_clips.h"

namespace bb {

class Game;

// Reproduccion de MathGameScript.cs (Classic 1.4.3).
// 3 problemas por cuaderno, numeros 0..9, suma/resta. Con 2+ cuadernos el
// tercer problema entra en "impossibleMode" (operaciones con 3 operandos).
class MathGame {
public:
	MathGame();

	void Start(Game& game);
	void Update(Game& game, float dtUnscaled);
	void ButtonPress(int value);  // 0..9 digito, -1 menos, -2 borrar
	void CheckAnswer(Game& game);
	void ExitGame(Game& game);
	// Cambio de escena (TestRoom): el YCTP desaparece sin mas.
	void Abort() { active = false; ClearAudio(); }

	bool Active() const { return active; }
	// baldiAudio.isPlaying (animacion "talking" de baldiFeed).
	bool Talking() const;
	// BaldiFeed (BaldiFeed.controller, Animator en tiempo sin escalar):
	// subtextura de yctp_baldi.t3s, o -1 si no se ve. En modo spoop, Start()
	// lo saca de la pantalla (baldiFeedTransform a -1000).
	int FeedFrame() const;

	int  problem;
	int  problemsWrong;
	int  results[3];        // 0=vacio, 1=bien, 2=mal
	bool questionInProgress;
	bool impossibleMode;
	float endDelay;
	float solution;
	char question[160];
	char question2[160];
	char question3[160];
	char answer[16];

private:
	void NewProblem(Game& game);
	// CheatText(): corrutina que reescribe el enunciado cada frame mientras
	// dure el YCTP (questionText2/3 vacios). NULL = sin codigo.
	void ApplyCheatText();
	const char* cheatText;
	void Append(char c);
	// Cola de voz de Baldi (QueueAudio / PlayQueue / ClearAudioQueue).
	void QueueAudio(ClipId clip);
	void ClearAudio();
	bool active;
	enum { FEED_IDLE, FEED_TALK, FEED_FROWN };
	int   feedState;
	float feedTime;
	bool  feedHidden;
	ClipId audioQueue[20];
	int audioInQueue;
	unsigned voice;
};

} // namespace bb
