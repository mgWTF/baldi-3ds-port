#pragma once

// Generado por tools/export_billboards.py desde School.unity. NO EDITAR A MANO.
// Sprites decorativos con Billboard.cs: siempre paralelos al plano de la camara.

struct BillboardDef {
	float x, y, z;        // centro en el mundo (pivot 0.5, 0.5)
	float halfW, halfH;   // medio tamano en unidades (m_Size * escala)
	int   tex;            // subtextura de billboards.t3x
	bool  flipX;
	int   entrance;       // salida a la que pertenece (se mueve con ella), -1 = ninguna
};

static const int kBillboardTextures_count = 58;
static const int kBillboards_count = 85;
static const BillboardDef kBillboards[85] = {
	{ -105.000f, 8.700f, 195.000f, 1.280f, 1.280f, 32, false, 1 }, // ExitSignSprite
	{ -35.000f, 8.700f, 335.000f, 1.280f, 1.280f, 32, false, 2 }, // ExitSignSprite
	{ 5.000f, 8.700f, 5.000f, 1.280f, 1.280f, 32, false, 0 }, // ExitSignSprite
	{ 90.000f, 8.740f, 109.750f, 1.280f, 1.280f, 32, false, -1 }, // ExitSignSprite
	{ 115.000f, 8.700f, 185.000f, 1.280f, 1.280f, 32, false, 3 }, // ExitSignSprite
	{ 2.000f, 4.800f, 149.500f, 0.960f, 1.635f, 34, false, -1 }, // GlobeSprite
	{ 2.000f, 4.800f, 187.500f, 0.960f, 1.635f, 34, false, -1 }, // GlobeSprite
	{ 2.000f, 4.801f, 176.500f, 0.960f, 1.635f, 34, false, -1 }, // GlobeSprite
	{ 6.040f, 4.800f, 182.500f, 0.960f, 1.635f, 34, false, -1 }, // GlobeSprite
	{ 15.000f, 4.800f, 170.500f, 0.960f, 1.635f, 34, false, -1 }, // GlobeSprite
	{ 20.000f, 4.800f, 149.500f, 0.960f, 1.635f, 34, false, -1 }, // GlobeSprite
	{ 27.000f, 4.800f, 176.500f, 0.960f, 1.635f, 34, false, -1 }, // GlobeSprite
	{ 90.000f, 1.000f, 109.750f, 3.168f, 5.396f, 34, false, -1 }, // GlobeSprite
	{ -82.200f, 4.200f, 309.600f, 1.280f, 0.990f, 33, false, -1 }, // Lunch
	{ -74.000f, 4.200f, 309.400f, 1.280f, 0.990f, 33, false, -1 }, // Lunch
	{ -73.600f, 4.200f, 275.100f, 1.280f, 0.990f, 33, false, -1 }, // Lunch
	{ -49.300f, 4.200f, 304.200f, 1.280f, 0.990f, 33, false, -1 }, // Lunch
	{ -49.200f, 4.200f, 278.100f, 1.280f, 0.990f, 33, false, -1 }, // Lunch
	{ -49.200f, 4.200f, 282.100f, 1.280f, 0.990f, 33, false, -1 }, // Lunch
	{ -49.200f, 4.200f, 287.100f, 1.280f, 0.990f, 33, false, -1 }, // Lunch
	{ -49.200f, 4.200f, 291.100f, 1.280f, 0.990f, 33, false, -1 }, // Lunch
	{ -29.100f, 4.200f, 277.200f, 1.280f, 0.990f, 33, false, -1 }, // Lunch
	{ -28.920f, 4.200f, 284.450f, 1.280f, 0.990f, 33, false, -1 }, // Lunch
	{ -10.800f, 4.200f, 298.600f, 1.280f, 0.990f, 33, false, -1 }, // Lunch
	{ 1.900f, 4.200f, 310.700f, 1.280f, 0.990f, 33, false, -1 }, // Lunch
	{ 19.000f, 4.200f, 263.000f, 1.280f, 0.990f, 33, false, -1 }, // Lunch
	{ -138.000f, 4.400f, 270.000f, 0.960f, 0.570f, 45, false, -1 }, // Notebooks
	{ -70.000f, 4.400f, 71.000f, 0.960f, 0.570f, 45, false, -1 }, // Notebooks
	{ -58.000f, 4.400f, 47.000f, 0.960f, 0.570f, 45, false, -1 }, // Notebooks
	{ -40.000f, 4.400f, 211.000f, 0.960f, 0.570f, 45, false, -1 }, // Notebooks
	{ -40.000f, 4.400f, 220.000f, 0.960f, 0.570f, 45, false, -1 }, // Notebooks
	{ -32.000f, 4.400f, 86.000f, 0.960f, 0.570f, 45, false, -1 }, // Notebooks
	{ -32.000f, 4.400f, 221.000f, 0.960f, 0.570f, 45, false, -1 }, // Notebooks
	{ -31.000f, 4.400f, 25.000f, 0.960f, 0.570f, 45, false, -1 }, // Notebooks
	{ -22.000f, 4.400f, 34.000f, 0.960f, 0.570f, 45, false, -1 }, // Notebooks
	{ 26.000f, 4.400f, 91.000f, 0.960f, 0.570f, 45, false, -1 }, // Notebooks
	{ 32.950f, 4.400f, 15.000f, 0.960f, 0.570f, 45, false, -1 }, // Notebooks
	{ 34.000f, 4.400f, 109.000f, 0.960f, 0.570f, 45, false, -1 }, // Notebooks
	{ 34.000f, 4.400f, 117.000f, 0.960f, 0.570f, 45, false, -1 }, // Notebooks
	{ 56.000f, 4.400f, 169.000f, 0.960f, 0.570f, 45, false, -1 }, // Notebooks
	{ 64.000f, 4.400f, 169.000f, 0.960f, 0.570f, 45, false, -1 }, // Notebooks
	{ 64.000f, 4.400f, 179.000f, 0.960f, 0.570f, 45, false, -1 }, // Notebooks
	{ 75.000f, 4.400f, 160.000f, 0.960f, 0.570f, 45, false, -1 }, // Notebooks
	{ 83.000f, 4.400f, 170.000f, 0.960f, 0.570f, 45, false, -1 }, // Notebooks
	{ 88.000f, 4.400f, 230.000f, 0.960f, 0.570f, 45, false, -1 }, // Notebooks
	{ -139.000f, 4.400f, 268.000f, 1.920f, 1.920f, 46, false, -1 }, // Papers
	{ -54.000f, 4.400f, 217.000f, 1.920f, 1.920f, 46, false, -1 }, // Papers
	{ -43.000f, 4.400f, 159.000f, 1.920f, 1.920f, 46, false, -1 }, // Papers
	{ -16.000f, 4.400f, 68.000f, 1.920f, 1.920f, 46, false, -1 }, // Papers
	{ -16.000f, 4.400f, 70.000f, 1.920f, 1.920f, 46, false, -1 }, // Papers
	{ -16.000f, 4.400f, 72.000f, 1.920f, 1.920f, 46, false, -1 }, // Papers
	{ -14.000f, 4.400f, 39.000f, 1.920f, 1.920f, 46, false, -1 }, // Papers
	{ 26.000f, 4.400f, 100.000f, 1.920f, 1.920f, 46, false, -1 }, // Papers
	{ 53.000f, 4.400f, 32.000f, 1.920f, 1.920f, 46, false, -1 }, // Papers
	{ 64.000f, 4.400f, 152.000f, 1.920f, 1.920f, 46, false, -1 }, // Papers
	{ 65.000f, 4.400f, 161.000f, 1.920f, 1.920f, 46, false, -1 }, // Papers
	{ 74.000f, 4.400f, 168.000f, 1.920f, 1.920f, 46, false, -1 }, // Papers
	{ 82.000f, 4.400f, 179.000f, 1.920f, 1.920f, 46, false, -1 }, // Papers
	{ -138.000f, 4.400f, 266.000f, 0.960f, 0.915f, 47, false, -1 }, // Pencils
	{ -45.000f, 4.400f, 171.000f, 0.960f, 0.915f, 47, false, -1 }, // Pencils
	{ -32.000f, 4.400f, 212.000f, 0.960f, 0.915f, 47, false, -1 }, // Pencils
	{ -22.000f, 4.400f, 216.000f, 0.960f, 0.915f, 47, false, -1 }, // Pencils
	{ -21.000f, 4.400f, 112.000f, 0.960f, 0.915f, 47, false, -1 }, // Pencils
	{ -13.000f, 4.400f, 30.000f, 0.960f, 0.915f, 47, false, -1 }, // Pencils
	{ -12.000f, 4.400f, 19.000f, 0.960f, 0.915f, 47, false, -1 }, // Pencils
	{ 21.000f, 4.400f, 39.000f, 0.960f, 0.915f, 47, false, -1 }, // Pencils
	{ 34.000f, 4.400f, 91.000f, 0.960f, 0.915f, 47, false, -1 }, // Pencils
	{ 41.000f, 4.400f, 40.000f, 0.960f, 0.915f, 47, false, -1 }, // Pencils
	{ 57.000f, 4.400f, 152.000f, 0.960f, 0.915f, 47, false, -1 }, // Pencils
	{ 82.000f, 4.400f, 152.000f, 0.960f, 0.915f, 47, false, -1 }, // Pencils
	{ 89.000f, 4.400f, 169.000f, 0.960f, 0.915f, 47, false, -1 }, // Pencils
	{ -93.000f, 5.000f, 247.000f, 2.560f, 5.120f, 49, false, -1 }, // Plant
	{ -87.000f, 5.000f, 247.000f, 2.560f, 5.120f, 49, false, -1 }, // Plant
	{ -87.000f, 5.000f, 252.000f, 2.560f, 5.120f, 49, false, -1 }, // Plant
	{ -34.000f, 5.000f, 145.000f, 2.560f, 5.120f, 49, false, -1 }, // Plant
	{ -13.000f, 5.000f, 237.000f, 2.560f, 5.120f, 49, false, -1 }, // Plant
	{ -7.000f, 5.000f, 65.000f, 2.560f, 5.120f, 49, false, -1 }, // Plant
	{ -117.000f, 5.000f, 184.000f, 2.560f, 5.120f, 49, false, 1 }, // PlantSprite
	{ -117.000f, 5.000f, 206.000f, 2.560f, 5.120f, 49, false, 1 }, // PlantSprite
	{ -46.000f, 5.000f, 347.000f, 2.560f, 5.120f, 49, false, 2 }, // PlantSprite
	{ -24.000f, 5.000f, 347.000f, 2.560f, 5.120f, 49, false, 2 }, // PlantSprite
	{ -6.000f, 5.000f, -7.000f, 2.560f, 5.120f, 49, false, 0 }, // PlantSprite
	{ 16.000f, 5.000f, -7.000f, 2.560f, 5.120f, 49, false, 0 }, // PlantSprite
	{ 127.000f, 5.000f, 196.000f, 2.560f, 5.120f, 49, false, 3 }, // PlantSprite
	{ 127.000f, 5.000f, 174.000f, 2.560f, 5.120f, 49, false, 3 }, // PlantSprite
};

// Cuadernos (NotebookScript). (x,y,z) = objeto padre; el sprite flota
// en y + 1 + sin(frame)/2 (PickupAnimationScript).
struct NotebookDef {
	float x, y, z;
	float halfW, halfH;
	int   tex;
	float openingDistance;  // NotebookScript.openingDistance
	float radius;           // CapsuleCollider (trigger) que golpea el raycast
};

static const int kNotebooks_count = 7;
static const NotebookDef kNotebooks[7] = {
	{ -55.000f, 4.000f, 220.000f, 1.010f, 1.280f, 19, 10.0f, 1.50f }, // EnglishNotebook
	{ 50.000f, 4.000f, 305.000f, 1.010f, 1.280f, 22, 10.0f, 1.50f }, // GeographyNotebook
	{ 45.000f, 4.000f, 165.000f, 1.010f, 1.280f, 18, 10.0f, 1.50f }, // GeologyNotebook
	{ -155.000f, 4.000f, 275.000f, 1.010f, 1.280f, 20, 10.0f, 1.50f }, // HistoryNotebook
	{ -37.000f, 4.000f, 30.000f, 1.010f, 1.280f, 21, 10.0f, 1.50f }, // MathNotebook
	{ 46.000f, 4.000f, 107.000f, 1.010f, 1.280f, 16, 10.0f, 1.50f }, // ScienceNotebook
	{ 53.000f, 4.000f, 30.000f, 1.010f, 1.280f, 17, 10.0f, 1.50f }, // SpellingNotebook
};
