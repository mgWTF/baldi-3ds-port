#pragma once

#include <3ds.h>
#include <citro3d.h>
#include <tex3ds.h>

#include "vertex.h"
#include "notebooks.h"
#include "items.h"
#include "bully.h"
#include "crafters.h"
#include "sweep.h"
#include "playtime.h"
#include "prize.h"
#include "principal.h"

namespace bb {

// Sprites decorativos del mapa (plantas, globos, libretas, lapices, papeles,
// bandejas, carteles de salida). Reproduce Billboard.cs: cada sprite queda
// paralelo al plano de la camara, asi que "sigue" la mirada del jugador.
class Billboards {
public:
	void Init();
	void Exit();

	// Usa el shader de la escuela (pos, color, uv). Llamar despues de
	// SchoolRender(): reconfigura textura, texenv y alpha test.
	// Tambien dibuja los cuadernos que siguen en su sitio (mismo atlas y
	// mismo comportamiento Billboard.cs), flotando con PickupAnimationScript.
	void Render(shaderProgram_s* program, int uProjection, int uModelView,
	            const C3D_Mtx& projection, const C3D_Mtx& view, float camYaw,
	            const Notebooks& notebooks, const Items& items,
	            const Bully& bully, const Crafters& crafters, const Sweep& sweep,
	            const Playtime& playtime, const Prize& prize, const Principal& principal,
	            float camX, float camZ);

private:
	C3D_Tex m_tex;
	Tex3DS_Texture m_t3x;
	SchoolVertex* m_vbo;
	float (*m_uv)[4][2];   // UV del atlas por sprite (fijas)
	float (*m_nbUv)[4][2]; // UV de cada cuaderno
	float (*m_pkUv)[4][2]; // UV de cada pickup
	float (*m_texUv)[4][2];// UV de cada subtextura del atlas (objetos dinamicos)

	// Quad vertical centrado en (cx, cy, cz), eje horizontal (rx, 0, rz).
	size_t EmitQuad(size_t n, float cx, float cy, float cz, float halfW, float halfH,
	                float rx, float rz, int tex);
};

} // namespace bb
