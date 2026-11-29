#include "mathgame.h"
#include "game.h"
#include "constants.h"
#include "audio.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace bb {

static const char* kHints[] = {
	"I GET ANGRIER FOR EVERY PROBLEM YOU GET WRONG",
	"I HEAR EVERY DOOR YOU OPEN"
};
static const char* kEndlessHints[] = {
	"That's more like it...",
	"Keep up the good work or see me after class..."
};

MathGame::MathGame()
{
	active = false;
	problem = 0;
	problemsWrong = 0;
	questionInProgress = false;
	impossibleMode = false;
	endDelay = 0.0f;
	solution = 0.0f;
	question[0] = question2[0] = question3[0] = '\0';
	answer[0] = '\0';
	for (int i = 0; i < 3; ++i) results[i] = 0;
	audioInQueue = 0;
	voice = 0;
}

void MathGame::QueueAudio(ClipId clip)
{
	if (audioInQueue < (int)(sizeof(audioQueue) / sizeof(audioQueue[0])))
		audioQueue[audioInQueue++] = clip;
}

// ClearAudioQueue() + baldiAudio.Stop().
void MathGame::ClearAudio()
{
	audioInQueue = 0;
	Audio::Stop(voice);
	voice = 0;
}

bool MathGame::Talking() const
{
	return active && Audio::IsPlaying(voice);
}

int MathGame::FeedFrame() const
{
	if (feedHidden) return -1;
	if (feedState == FEED_TALK)               // Baldi_Talk: 24 fotogramas en bucle
		return 1 + (int)(feedTime * 60.0f) % 24;
	if (feedState == FEED_FROWN) {            // Baldi_Frown: speed 0.5, se queda al final
		int k = (int)(feedTime * 0.5f * 60.0f);
		if (k < 1) k = 1;
		if (k > 71) k = 71;
		return 24 + k;
	}
	return 0;                                 // Baldi_Idle
}

static const ClipId kNumbers[10] = {
	CLIP_BAL_MATH_0, CLIP_BAL_MATH_1, CLIP_BAL_MATH_2, CLIP_BAL_MATH_3, CLIP_BAL_MATH_4,
	CLIP_BAL_MATH_5, CLIP_BAL_MATH_6, CLIP_BAL_MATH_7, CLIP_BAL_MATH_8, CLIP_BAL_MATH_9
};
static const ClipId kProblems[3] = {
	CLIP_BAL_GENERAL_PROBLEM1, CLIP_BAL_GENERAL_PROBLEM2, CLIP_BAL_GENERAL_PROBLEM3
};
static const ClipId kPraises[5] = {
	CLIP_BAL_PRAISE1, CLIP_BAL_PRAISE2, CLIP_BAL_PRAISE3, CLIP_BAL_PRAISE4, CLIP_BAL_PRAISE5
};

void MathGame::Append(char c)
{
	const size_t n = std::strlen(answer);
	if (n + 1 >= sizeof(answer)) return;
	answer[n] = c;
	answer[n + 1] = '\0';
}

void MathGame::Start(Game& game)
{
	active = true;
	problem = 0;
	problemsWrong = 0;
	questionInProgress = false;
	cheatText = NULL;
	feedState = FEED_IDLE;
	feedTime = 0.0f;
	feedHidden = game.spoopMode;
	for (int i = 0; i < 3; ++i) results[i] = 0;
	question2[0] = question3[0] = '\0';
	ClearAudio();
	game.state = GS_LEARNING;
	game.timeScale = 0.0f;
	game.OnLearningStart();            // gc.ActivateLearningGame()
	if (game.notebooks == 1) {
		QueueAudio(CLIP_BAL_MATH_INTRO);
		QueueAudio(CLIP_BAL_GENERAL_HOWTO);
	}
	NewProblem(game);
}

void MathGame::NewProblem(Game& game)
{
	answer[0] = '\0';
	++problem;

	if (problem <= 3) {
		QueueAudio(kProblems[problem - 1]);
		const bool normal = (game.mode == MODE_STORY)
			? (problem <= 2 || game.notebooks <= 1)
			: (problem <= 2 || game.notebooks != 2);

		if (normal) {
			impossibleMode = false;
			// num = RoundToInt(Random.Range(0f, 9f)) -> 0..9;
			// sign = RoundToInt(Random.Range(0f, 1f)) -> 0 o 1.
			const int n1 = (int)std::floor(RandFloat() * 9.0f + 0.5f);
			const int n2 = (int)std::floor(RandFloat() * 9.0f + 0.5f);
			const int sign = (int)std::floor(RandFloat() + 0.5f);
			QueueAudio(kNumbers[n1]);
			QueueAudio(sign == 0 ? CLIP_BAL_MATH_PLUS : CLIP_BAL_MATH_MINUS);
			QueueAudio(kNumbers[n2]);
			QueueAudio(CLIP_BAL_MATH_EQUALS);
			// Mismo texto que string.Concat del original: "...Q1: \n \n7+9="
			if (sign == 0) {
				solution = (float)(n1 + n2);
				std::snprintf(question, sizeof(question),
				              "SOLVE MATH Q%d: \n \n%d+%d=", problem, n1, n2);
			} else {
				solution = (float)(n1 - n2);
				std::snprintf(question, sizeof(question),
				              "SOLVE MATH Q%d: \n \n%d-%d=", problem, n1, n2);
			}
		} else {
			impossibleMode = true;
			// Voz: chillido + chillido x chillido = (signo siempre 0).
			QueueAudio(CLIP_BAL_SCREECH);
			QueueAudio(CLIP_BAL_MATH_PLUS);
			QueueAudio(CLIP_BAL_SCREECH);
			QueueAudio(CLIP_BAL_MATH_TIMES);
			QueueAudio(CLIP_BAL_SCREECH);
			QueueAudio(CLIP_BAL_MATH_EQUALS);
			// Random.Range(1f, 9999f) da floats, que C# imprime con 7 cifras
			// significativas (p.ej. 7662.553). El signo usa la sobrecarga
			// ENTERA Random.Range(0, 1), que siempre devuelve 0: las tres
			// formulas son siempre de la forma "a+(bXc=" (sin cerrar el
			// parentesis, como en el original).
			char* texts[3] = { question, question2, question3 };
			const size_t sizes[3] = { sizeof(question), sizeof(question2), sizeof(question3) };
			for (int t = 0; t < 3; ++t) {
				const float a = 1.0f + RandFloat() * 9998.0f;
				const float b = 1.0f + RandFloat() * 9998.0f;
				const float c = 1.0f + RandFloat() * 9998.0f;
				std::snprintf(texts[t], sizes[t], "SOLVE MATH Q%d: \n%.7g+(%.7gX%.7g=",
				              problem, (double)a, (double)b, (double)c);
			}
		}
		questionInProgress = true;
	} else {
		endDelay = 5.0f;
		if (!game.spoopMode) {
			// El original no limpia questionText2/3 en estas dos ramas.
			std::strcpy(question, "WOW! YOU EXIST!");
		} else if (game.mode == MODE_ENDLESS && problemsWrong <= 0) {
			std::strcpy(question, kEndlessHints[(int)(RandFloat() + 0.5f) & 1]);
		} else if (game.mode == MODE_STORY && problemsWrong >= 3) {
			std::strcpy(question, "I HEAR MATH THAT BAD");
			question2[0] = question3[0] = '\0';
			game.Hear(game.px, game.pz, NOISE_BAD_MATH);
			++game.failedNotebooks;
		} else {
			std::strcpy(question, kHints[(int)(RandFloat() + 0.5f) & 1]);
			question2[0] = question3[0] = '\0';
		}
		questionInProgress = false;
	}
}

void MathGame::ButtonPress(int value)
{
	if (value >= 0 && value <= 9) {
		Append((char)('0' + value));
	} else if (value == -1) {
		Append('-');
	} else {
		answer[0] = '\0';
	}
}

void MathGame::ApplyCheatText()
{
	if (!cheatText) return;
	std::snprintf(question, sizeof(question), "%s", cheatText);
	question2[0] = question3[0] = '\0';
}

// OKButton(): el boton OK (A o la pantalla tactil) llama a CheckAnswer sin
// mirar questionInProgress, asi que los codigos valen tambien al acabar.
void MathGame::CheckAnswer(Game& game)
{
	questionInProgress = false;

	// Codigos del original. Despues se corrige la respuesta como cualquier
	// otra (normalmente cuenta como fallo).
	if (std::strcmp(answer, "31718") == 0) {
		cheatText = "THIS IS WHERE IT ALL BEGAN";
		ApplyCheatText();
		// LoadSceneAsync("TestRoom"): al cargar la escena desaparece todo lo
		// demas, asi que no hace falta seguir.
		game.testRoomRequested = true;
		return;
	} else if (std::strcmp(answer, "53045009") == 0) {
		cheatText = "USE THESE TO STICK TO THE CEILING!";
		game.flipped = true;           // gc.Fliparoo()
	}
	if (problem > 3) { ApplyCheatText(); return; }

	char expected[16];
	std::snprintf(expected, sizeof(expected), "%d", (int)solution);
	if (std::strcmp(answer, expected) == 0 && !impossibleMode) {
		results[problem - 1] = 1;
		ClearAudio();
		int praise = (int)std::floor(RandFloat() * 4.0f + 0.5f);
		if (praise > 4) praise = 4;
		QueueAudio(kPraises[praise]);
		NewProblem(game);
	} else {
		++problemsWrong;
		results[problem - 1] = 2;
		if (!game.spoopMode) {
			// baldiFeed.SetTrigger("angry"): Any State -> Baldi_Frown.
			feedState = FEED_FROWN;
			feedTime = 0.0f;
			game.ActivateSpoopMode();
		}
		if (game.mode == MODE_STORY) {
			if (problem == 3) game.GetAngry(1.0f);
			else game.GetTempAngry(0.25f);
		} else {
			game.GetAngry(1.0f);
		}
		ClearAudio();
		NewProblem(game);
	}
	ApplyCheatText();
}

void MathGame::Update(Game& game, float dtUnscaled)
{
	if (!active) return;
	ApplyCheatText();
	// baldiFeed.SetBool("talking", baldiAudio.isPlaying): Idle <-> Talk sin
	// tiempo de salida; de Baldi_Frown no se sale.
	feedTime += dtUnscaled;
	const bool talking = Audio::IsPlaying(voice);
	if (feedState == FEED_IDLE && talking) { feedState = FEED_TALK; feedTime = 0.0f; }
	else if (feedState == FEED_TALK && !talking) { feedState = FEED_IDLE; feedTime = 0.0f; }
	// Update(): si Baldi no habla y queda cola (y no es modo spoop), suena
	// el siguiente clip. La voz es 2D (spatialBlend 0).
	if (!Audio::IsPlaying(voice) && audioInQueue > 0 && !game.spoopMode) {
		voice = Audio::Play(audioQueue[0]);
		for (int i = 1; i < audioInQueue; ++i) audioQueue[i - 1] = audioQueue[i];
		--audioInQueue;
	}
	if (problem > 3) {
		endDelay -= dtUnscaled;
		if (endDelay <= 0.0f) ExitGame(game);
	}
}

void MathGame::ExitGame(Game& game)
{
	if (problemsWrong <= 0 && game.mode == MODE_ENDLESS) game.GetAngry(-1.0f);
	active = false;
	ClearAudio();                      // Destroy(subject): se corta la voz
	game.state = GS_SCHOOL;
	game.timeScale = 1.0f;
}

} // namespace bb
