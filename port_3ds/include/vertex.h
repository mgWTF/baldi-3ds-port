#pragma once

// Layout de vertices compartido por la escuela y las puertas. El orden debe
// coincidir con los loaders v0/v1/v2 y la permutacion 0x210 de BufInfo_Add.
struct SchoolVertex {
	float pos[3];
	float color[4];
	float uv[2];
};
