#pragma once

// Generado por tools/make_audio.py. NO EDITAR A MANO.
// 120 clips referenciados por el juego, PCM16 mono en romfs:/audio/.

namespace bb {

enum ClipId {
	CLIP_1PR_AMCOMING, // Characters/1stPrize/1PR_AmComing.wav (22050 Hz, 4.0 s)
	CLIP_1PR_AMLOOKING, // Characters/1stPrize/1PR_AmLooking.wav (22050 Hz, 2.1 s)
	CLIP_1PR_BEENPROGRAMMED, // Characters/1stPrize/1PR_BeenProgrammed.wav (22050 Hz, 4.1 s)
	CLIP_1PR_HAVELOST, // Characters/1stPrize/1PR_HaveLost.wav (22050 Hz, 3.6 s)
	CLIP_1PR_IHUG, // Characters/1stPrize/1PR_IHug.wav (22050 Hz, 2.9 s)
	CLIP_1PR_ISEEYOU, // Characters/1stPrize/1PR_ISeeYou.wav (22050 Hz, 2.8 s)
	CLIP_1PR_MARRY, // Characters/1stPrize/1PR_Marry.wav (22050 Hz, 1.8 s)
	CLIP_1PR_OHNO, // Characters/1stPrize/1PR_OhNo.wav (22050 Hz, 1.9 s)
	CLIP_1PR_MOTOR, // Characters/1stPrize/Sounds/1PR_Motor.wav (22050 Hz, 2.4 s)
	CLIP_BANG, // Characters/1stPrize/Sounds/Bang.wav (22050 Hz, 4.0 s)
	CLIP_CFT_INTRO, // Characters/Arts&Crafters/CFT_Intro.wav (22050 Hz, 4.1 s)
	CLIP_CFT_LOOP, // Characters/Arts&Crafters/CFT_Loop.wav (22050 Hz, 12.2 s)
	CLIP_BAL_ALLNOTEBOOKS, // Characters/Baldi/BAL_AllNotebooks.wav (22050 Hz, 15.4 s)
	CLIP_BAL_MAINMENU, // Characters/Baldi/BAL_MainMenu.wav (22050 Hz, 9.9 s)
	CLIP_BAL_DOOR, // Characters/Baldi/BaldiTutor/BAL_Door.wav (22050 Hz, 4.7 s)
	CLIP_BAL_GETPRIZE, // Characters/Baldi/BaldiTutor/BAL_GetPrize.wav (22050 Hz, 25.6 s)
	CLIP_BAL_GETPRIZE_MOBILE, // Characters/Baldi/BaldiTutor/BAL_GetPrize_Mobile.wav (22050 Hz, 8.8 s)
	CLIP_BAL_HI, // Characters/Baldi/BaldiTutor/BAL_Hi.wav (22050 Hz, 5.9 s)
	CLIP_BAL_MATH_EQUALS, // Characters/Baldi/MathGame/BAL_Math_Equals.wav (22050 Hz, 1.3 s)
	CLIP_BAL_MATH_MINUS, // Characters/Baldi/MathGame/BAL_Math_Minus.wav (22050 Hz, 1.2 s)
	CLIP_BAL_MATH_PLUS, // Characters/Baldi/MathGame/BAL_Math_Plus.wav (22050 Hz, 0.9 s)
	CLIP_BAL_MATH_TIMES, // Characters/Baldi/MathGame/BAL_Math_Times.wav (22050 Hz, 1.1 s)
	CLIP_BAL_GENERAL_HOWTO, // Characters/Baldi/MathGame/Intro/BAL_General_HowTo.wav (22050 Hz, 9.7 s)
	CLIP_BAL_MATH_INTRO, // Characters/Baldi/MathGame/Intro/BAL_Math_Intro.wav (22050 Hz, 9.7 s)
	CLIP_BAL_MATH_0, // Characters/Baldi/MathGame/Numbers/BAL_Math_0.wav (22050 Hz, 1.1 s)
	CLIP_BAL_MATH_1, // Characters/Baldi/MathGame/Numbers/BAL_Math_1.wav (22050 Hz, 1.4 s)
	CLIP_BAL_MATH_2, // Characters/Baldi/MathGame/Numbers/BAL_Math_2.wav (22050 Hz, 1.0 s)
	CLIP_BAL_MATH_3, // Characters/Baldi/MathGame/Numbers/BAL_Math_3.wav (22050 Hz, 1.0 s)
	CLIP_BAL_MATH_4, // Characters/Baldi/MathGame/Numbers/BAL_Math_4.wav (22050 Hz, 1.0 s)
	CLIP_BAL_MATH_5, // Characters/Baldi/MathGame/Numbers/BAL_Math_5.wav (22050 Hz, 1.2 s)
	CLIP_BAL_MATH_6, // Characters/Baldi/MathGame/Numbers/BAL_Math_6.wav (22050 Hz, 1.2 s)
	CLIP_BAL_MATH_7, // Characters/Baldi/MathGame/Numbers/BAL_Math_7.wav (22050 Hz, 1.1 s)
	CLIP_BAL_MATH_8, // Characters/Baldi/MathGame/Numbers/BAL_Math_8.wav (22050 Hz, 0.8 s)
	CLIP_BAL_MATH_9, // Characters/Baldi/MathGame/Numbers/BAL_Math_9.wav (22050 Hz, 1.1 s)
	CLIP_BAL_PRAISE1, // Characters/Baldi/MathGame/Praises/BAL_Praise1.wav (22050 Hz, 1.9 s)
	CLIP_BAL_PRAISE2, // Characters/Baldi/MathGame/Praises/BAL_Praise2.wav (22050 Hz, 3.1 s)
	CLIP_BAL_PRAISE3, // Characters/Baldi/MathGame/Praises/BAL_Praise3.wav (22050 Hz, 1.3 s)
	CLIP_BAL_PRAISE4, // Characters/Baldi/MathGame/Praises/BAL_Praise4.wav (22050 Hz, 3.4 s)
	CLIP_BAL_PRAISE5, // Characters/Baldi/MathGame/Praises/BAL_Praise5.wav (22050 Hz, 3.5 s)
	CLIP_BAL_GENERAL_PROBLEM1, // Characters/Baldi/MathGame/Problems/BAL_General_Problem1.wav (22050 Hz, 1.8 s)
	CLIP_BAL_GENERAL_PROBLEM2, // Characters/Baldi/MathGame/Problems/BAL_General_Problem2.wav (22050 Hz, 1.6 s)
	CLIP_BAL_GENERAL_PROBLEM3, // Characters/Baldi/MathGame/Problems/BAL_General_Problem3.wav (22050 Hz, 2.0 s)
	CLIP_BAL_MATH_DIVIDED, // Characters/Baldi/MathGame/Unused/BAL_Math_Divided.wav (22050 Hz, 1.6 s)
	CLIP_BAL_SCREECH, // Characters/Baldi/Sounds/BAL_Screech.wav (22050 Hz, 2.1 s)
	CLIP_BAL_SLAP, // Characters/Baldi/Sounds/BAL_Slap.wav (22050 Hz, 0.8 s)
	CLIP_B_DONATION, // Characters/Bully/B_Donation.wav (22050 Hz, 11.9 s)
	CLIP_B_GIVEGREAT, // Characters/Bully/B_GiveGreat.wav (22050 Hz, 11.4 s)
	CLIP_B_NOITEMS, // Characters/Bully/B_NoItems.wav (22050 Hz, 13.7 s)
	CLIP_B_TAKECANDY, // Characters/Bully/B_TakeCandy.wav (22050 Hz, 11.5 s)
	CLIP_B_TAKETHAT, // Characters/Bully/B_TakeThat.wav (22050 Hz, 12.5 s)
	CLIP_GREAT, // Characters/Filename2/great.wav (8000 Hz, 10.1 s)
	CLIP_RECORDING, // Characters/Filename2/recording.wav (8000 Hz, 144.1 s)
	CLIP_GS_GOTTASWEEP, // Characters/GottaSweep/GS_GottaSweep.wav (22050 Hz, 2.0 s)
	CLIP_GS_INTRO, // Characters/GottaSweep/GS_Intro.wav (22050 Hz, 3.1 s)
	CLIP_PT_1, // Characters/Playtime/Numbers/PT_1.wav (8000 Hz, 1.2 s)
	CLIP_PT_2, // Characters/Playtime/Numbers/PT_2.wav (8000 Hz, 1.1 s)
	CLIP_PT_3, // Characters/Playtime/Numbers/PT_3.wav (8000 Hz, 1.1 s)
	CLIP_PT_4, // Characters/Playtime/Numbers/PT_4.wav (8000 Hz, 1.5 s)
	CLIP_PT_5, // Characters/Playtime/Numbers/PT_5.wav (8000 Hz, 1.3 s)
	CLIP_PT_10, // Characters/Playtime/Numbers/Unused/PT_10.wav (8000 Hz, 1.3 s)
	CLIP_PT_6, // Characters/Playtime/Numbers/Unused/PT_6.wav (8000 Hz, 1.6 s)
	CLIP_PT_7, // Characters/Playtime/Numbers/Unused/PT_7.wav (8000 Hz, 1.4 s)
	CLIP_PT_8, // Characters/Playtime/Numbers/Unused/PT_8.wav (8000 Hz, 1.1 s)
	CLIP_PT_9, // Characters/Playtime/Numbers/Unused/PT_9.wav (8000 Hz, 1.5 s)
	CLIP_PT_CONGRATS, // Characters/Playtime/PT_Congrats.wav (8000 Hz, 8.0 s)
	CLIP_PT_LAUGH, // Characters/Playtime/PT_Laugh.wav (8000 Hz, 1.7 s)
	CLIP_PT_LETSPLAY, // Characters/Playtime/PT_LetsPlay.wav (8000 Hz, 2.0 s)
	CLIP_PT_OOPS, // Characters/Playtime/PT_Oops.wav (8000 Hz, 8.3 s)
	CLIP_PT_READYGO, // Characters/Playtime/PT_ReadyGo.wav (8000 Hz, 2.2 s)
	CLIP_PT_SAD, // Characters/Playtime/PT_Sad.wav (8000 Hz, 3.9 s)
	CLIP_PT_WANNAPLAY, // Characters/Playtime/PT_WannaPlay.wav (8000 Hz, 2.6 s)
	CLIP_PT_INSTRUCTIONS, // Characters/Playtime/Unused/PT_Instructions.wav (8000 Hz, 7.3 s)
	CLIP_PRI_DETENTIONFORYOU, // Characters/Principal/PRI_DetentionForYou.wav (22050 Hz, 1.7 s)
	CLIP_PRI_WHISTLE, // Characters/Principal/PRI_Whistle.wav (22050 Hz, 4.1 s)
	CLIP_PRI_NOBULLYING, // Characters/Principal/RuleBroke/PRI_NoBullying.wav (22050 Hz, 2.6 s)
	CLIP_PRI_NODRINKING, // Characters/Principal/RuleBroke/PRI_NoDrinking.wav (22050 Hz, 2.6 s)
	CLIP_PRI_NOESCAPING, // Characters/Principal/RuleBroke/PRI_NoEscaping.wav (22050 Hz, 2.8 s)
	CLIP_PRI_NOFACULTY, // Characters/Principal/RuleBroke/PRI_NoFaculty.wav (22050 Hz, 3.6 s)
	CLIP_PRI_NORUNNING, // Characters/Principal/RuleBroke/PRI_NoRunning.wav (22050 Hz, 1.8 s)
	CLIP_PRI_NOEATING, // Characters/Principal/RuleBroke/Unused/PRI_NoEating.wav (22050 Hz, 2.2 s)
	CLIP_PRI_NOLOCKERS, // Characters/Principal/RuleBroke/Unused/PRI_NoLockers.wav (22050 Hz, 3.2 s)
	CLIP_PRI_NOSTABBING, // Characters/Principal/RuleBroke/Unused/PRI_NoStabbing.wav (22050 Hz, 2.6 s)
	CLIP_PRI_KNOWBETTER, // Characters/Principal/Scolds/PRI_KnowBetter.wav (22050 Hz, 1.8 s)
	CLIP_PRI_WHENLEARN, // Characters/Principal/Scolds/PRI_WhenLearn.wav (22050 Hz, 2.5 s)
	CLIP_PRI_YOURPARENTS, // Characters/Principal/Scolds/PRI_YourParents.wav (22050 Hz, 2.5 s)
	CLIP_PRI_15SEC, // Characters/Principal/Seconds/PRI_15Sec.wav (22050 Hz, 1.6 s)
	CLIP_PRI_30SEC, // Characters/Principal/Seconds/PRI_30Sec.wav (22050 Hz, 1.5 s)
	CLIP_PRI_45SEC, // Characters/Principal/Seconds/PRI_45Sec.wav (22050 Hz, 1.8 s)
	CLIP_PRI_60SEC, // Characters/Principal/Seconds/PRI_60Sec.wav (22050 Hz, 1.9 s)
	CLIP_PRI_99SEC, // Characters/Principal/Seconds/PRI_99Sec.wav (22050 Hz, 2.0 s)
	CLIP_MUS_HANG, // Music/mus_hang.wav (22050 Hz, 3.6 s)
	CLIP_MUS_INTRO, // Music/mus_Intro.wav (22050 Hz, 5.2 s)
	CLIP_MUS_LEARN, // Music/mus_Learn.wav (22050 Hz, 2.0 s)
	CLIP_MUS_PLAYTIME, // Music/mus_Playtime.wav (22050 Hz, 14.7 s)
	CLIP_MUS_SCHOOL, // Music/mus_School.wav (22050 Hz, 17.0 s)
	CLIP_AMBIENCE, // Sounds/Ambiences/ambience.wav (11025 Hz, 72.5 s)
	CLIP_CREEPY_SOUND, // Sounds/Ambiences/creepy sound.wav (11025 Hz, 15.7 s)
	CLIP_DULCIMER, // Sounds/Ambiences/dulcimer.wav (11025 Hz, 5.4 s)
	CLIP_FRET, // Sounds/Ambiences/fret.wav (11025 Hz, 1.0 s)
	CLIP_NOISE, // Sounds/Ambiences/noise.wav (11025 Hz, 6.6 s)
	CLIP_TONE, // Sounds/Ambiences/tone.wav (11025 Hz, 17.7 s)
	CLIP_BUZZ, // Sounds/Buzz.wav (22050 Hz, 0.0 s)
	CLIP_DELAY, // Sounds/delay.wav (22050 Hz, 0.2 s)
	CLIP_DOOR_CLOSE, // Sounds/Doors/door_close.wav (22050 Hz, 0.9 s)
	CLIP_DOOR_OPEN, // Sounds/Doors/door_open.wav (22050 Hz, 0.7 s)
	CLIP_SWINGDOOR_OPEN, // Sounds/Doors/swingdoor_open.wav (22050 Hz, 1.4 s)
	CLIP_LOUD_NOISE_3, // Sounds/FinalMode/Loud noise 3.wav (11025 Hz, 113.2 s)
	CLIP_LOUD_NOISE_3_LOOP, // Sounds/FinalMode/Loud noise 3_Loop.wav (11025 Hz, 9.0 s)
	CLIP_LOUDNOISEINTROLOOP, // Sounds/FinalMode/LoudNoiseIntroLoop.wav (11025 Hz, 10.0 s)
	CLIP_QUIET_NOISE_LOOP, // Sounds/FinalMode/quiet noise loop.wav (11025 Hz, 26.9 s)
	CLIP_ANTIHEARING, // Sounds/Items/AntiHearing.wav (22050 Hz, 30.0 s)
	CLIP_BELL, // Sounds/Items/bell.wav (22050 Hz, 3.3 s)
	CLIP_CAN_SPRAY, // Sounds/Items/can_spray.wav (22050 Hz, 0.7 s)
	CLIP_CLOCKTICK, // Sounds/Items/clocktick.wav (8000 Hz, 4.0 s)
	CLIP_RESPAWN, // Sounds/Items/respawn.wav (22050 Hz, 1.5 s)
	CLIP_SODA_SPRAY, // Sounds/Items/soda_spray.wav (22050 Hz, 0.6 s)
	CLIP_TELEPORT, // Sounds/Items/Teleport.wav (22050 Hz, 3.5 s)
	CLIP_MEC_SLINGSHOT, // Sounds/MEC_SLINGSHOT.wav (22050 Hz, 0.7 s)
	CLIP_OHNO, // Sounds/ohno.wav (22050 Hz, 4.3 s)
	CLIP_TEST, // Test.wav (22050 Hz, 1.8 s)
	CLIP_COUNT
};

static const char* const kClipFiles[CLIP_COUNT] = {
	"romfs:/audio/1pr_amcoming.pcm",
	"romfs:/audio/1pr_amlooking.pcm",
	"romfs:/audio/1pr_beenprogrammed.pcm",
	"romfs:/audio/1pr_havelost.pcm",
	"romfs:/audio/1pr_ihug.pcm",
	"romfs:/audio/1pr_iseeyou.pcm",
	"romfs:/audio/1pr_marry.pcm",
	"romfs:/audio/1pr_ohno.pcm",
	"romfs:/audio/1pr_motor.pcm",
	"romfs:/audio/bang.pcm",
	"romfs:/audio/cft_intro.pcm",
	"romfs:/audio/cft_loop.pcm",
	"romfs:/audio/bal_allnotebooks.pcm",
	"romfs:/audio/bal_mainmenu.pcm",
	"romfs:/audio/bal_door.pcm",
	"romfs:/audio/bal_getprize.pcm",
	"romfs:/audio/bal_getprize_mobile.pcm",
	"romfs:/audio/bal_hi.pcm",
	"romfs:/audio/bal_math_equals.pcm",
	"romfs:/audio/bal_math_minus.pcm",
	"romfs:/audio/bal_math_plus.pcm",
	"romfs:/audio/bal_math_times.pcm",
	"romfs:/audio/bal_general_howto.pcm",
	"romfs:/audio/bal_math_intro.pcm",
	"romfs:/audio/bal_math_0.pcm",
	"romfs:/audio/bal_math_1.pcm",
	"romfs:/audio/bal_math_2.pcm",
	"romfs:/audio/bal_math_3.pcm",
	"romfs:/audio/bal_math_4.pcm",
	"romfs:/audio/bal_math_5.pcm",
	"romfs:/audio/bal_math_6.pcm",
	"romfs:/audio/bal_math_7.pcm",
	"romfs:/audio/bal_math_8.pcm",
	"romfs:/audio/bal_math_9.pcm",
	"romfs:/audio/bal_praise1.pcm",
	"romfs:/audio/bal_praise2.pcm",
	"romfs:/audio/bal_praise3.pcm",
	"romfs:/audio/bal_praise4.pcm",
	"romfs:/audio/bal_praise5.pcm",
	"romfs:/audio/bal_general_problem1.pcm",
	"romfs:/audio/bal_general_problem2.pcm",
	"romfs:/audio/bal_general_problem3.pcm",
	"romfs:/audio/bal_math_divided.pcm",
	"romfs:/audio/bal_screech.pcm",
	"romfs:/audio/bal_slap.pcm",
	"romfs:/audio/b_donation.pcm",
	"romfs:/audio/b_givegreat.pcm",
	"romfs:/audio/b_noitems.pcm",
	"romfs:/audio/b_takecandy.pcm",
	"romfs:/audio/b_takethat.pcm",
	"romfs:/audio/great.pcm",
	"romfs:/audio/recording.pcm",
	"romfs:/audio/gs_gottasweep.pcm",
	"romfs:/audio/gs_intro.pcm",
	"romfs:/audio/pt_1.pcm",
	"romfs:/audio/pt_2.pcm",
	"romfs:/audio/pt_3.pcm",
	"romfs:/audio/pt_4.pcm",
	"romfs:/audio/pt_5.pcm",
	"romfs:/audio/pt_10.pcm",
	"romfs:/audio/pt_6.pcm",
	"romfs:/audio/pt_7.pcm",
	"romfs:/audio/pt_8.pcm",
	"romfs:/audio/pt_9.pcm",
	"romfs:/audio/pt_congrats.pcm",
	"romfs:/audio/pt_laugh.pcm",
	"romfs:/audio/pt_letsplay.pcm",
	"romfs:/audio/pt_oops.pcm",
	"romfs:/audio/pt_readygo.pcm",
	"romfs:/audio/pt_sad.pcm",
	"romfs:/audio/pt_wannaplay.pcm",
	"romfs:/audio/pt_instructions.pcm",
	"romfs:/audio/pri_detentionforyou.pcm",
	"romfs:/audio/pri_whistle.pcm",
	"romfs:/audio/pri_nobullying.pcm",
	"romfs:/audio/pri_nodrinking.pcm",
	"romfs:/audio/pri_noescaping.pcm",
	"romfs:/audio/pri_nofaculty.pcm",
	"romfs:/audio/pri_norunning.pcm",
	"romfs:/audio/pri_noeating.pcm",
	"romfs:/audio/pri_nolockers.pcm",
	"romfs:/audio/pri_nostabbing.pcm",
	"romfs:/audio/pri_knowbetter.pcm",
	"romfs:/audio/pri_whenlearn.pcm",
	"romfs:/audio/pri_yourparents.pcm",
	"romfs:/audio/pri_15sec.pcm",
	"romfs:/audio/pri_30sec.pcm",
	"romfs:/audio/pri_45sec.pcm",
	"romfs:/audio/pri_60sec.pcm",
	"romfs:/audio/pri_99sec.pcm",
	"romfs:/audio/mus_hang.pcm",
	"romfs:/audio/mus_intro.pcm",
	"romfs:/audio/mus_learn.pcm",
	"romfs:/audio/mus_playtime.pcm",
	"romfs:/audio/mus_school.pcm",
	"romfs:/audio/ambience.pcm",
	"romfs:/audio/creepy_sound.pcm",
	"romfs:/audio/dulcimer.pcm",
	"romfs:/audio/fret.pcm",
	"romfs:/audio/noise.pcm",
	"romfs:/audio/tone.pcm",
	"romfs:/audio/buzz.pcm",
	"romfs:/audio/delay.pcm",
	"romfs:/audio/door_close.pcm",
	"romfs:/audio/door_open.pcm",
	"romfs:/audio/swingdoor_open.pcm",
	"romfs:/audio/loud_noise_3.pcm",
	"romfs:/audio/loud_noise_3_loop.pcm",
	"romfs:/audio/loudnoiseintroloop.pcm",
	"romfs:/audio/quiet_noise_loop.pcm",
	"romfs:/audio/antihearing.pcm",
	"romfs:/audio/bell.pcm",
	"romfs:/audio/can_spray.pcm",
	"romfs:/audio/clocktick.pcm",
	"romfs:/audio/respawn.pcm",
	"romfs:/audio/soda_spray.pcm",
	"romfs:/audio/teleport.pcm",
	"romfs:/audio/mec_slingshot.pcm",
	"romfs:/audio/ohno.pcm",
	"romfs:/audio/test.pcm",
};

} // namespace bb
