#pragma once

// Generado por tools/make_jumprope_assets.py. NO EDITAR A MANO.
// JumpRope.anim: clave k en t = (k + 1) / 15 s; antes de la primera, la
// primera. (x, y, w, h) en la imagen reducida a 320x240; sheet -1 = vacia.

namespace bb {

struct RopeFrame { int sheet; short x, y, w, h; };
static const int kRopeFrames_count = 15;
static const float kRopeAnimLength = 1.0000f;
static const RopeFrame kRopeFrames[15] = {
	{ -1, 0, 0, 0, 0 }, // t 0.067 Rope0031.png
	{ 0, 0, 0, 320, 16 }, // t 0.133 Rope0032.png
	{ 1, 0, 0, 320, 34 }, // t 0.200 Rope0033.png
	{ 2, 0, 30, 320, 19 }, // t 0.267 Rope0034.png
	{ 3, 0, 44, 320, 27 }, // t 0.333 Rope0035.png
	{ 4, 0, 56, 320, 41 }, // t 0.400 Rope0036.png
	{ 5, 0, 67, 320, 55 }, // t 0.467 Rope0037.png
	{ 6, 0, 79, 320, 68 }, // t 0.533 Rope0038.png
	{ 7, 0, 90, 320, 82 }, // t 0.600 Rope0039.png
	{ 8, 0, 102, 320, 95 }, // t 0.667 Rope0040.png
	{ 9, 0, 116, 320, 108 }, // t 0.733 Rope0041.png
	{ 10, 0, 133, 320, 107 }, // t 0.800 Rope0042.png
	{ 11, 0, 154, 320, 86 }, // t 0.867 Rope0043.png
	{ 12, 0, 176, 320, 64 }, // t 0.933 Rope0044.png
	{ 13, 0, 231, 6, 9 }, // t 1.000 Rope0046.png
};

} // namespace bb
