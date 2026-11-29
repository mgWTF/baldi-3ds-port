#pragma once

namespace bb {

static const int NAV_MAX_PATH = 64;

// Ruta de un agente: puntos XZ de origen a destino (ya suavizada).
struct NavPath {
	float x[NAV_MAX_PATH];
	float z[NAV_MAX_PATH];
	int   count;
	int   pos;          // punto hacia el que se avanza
	float destX, destZ; // destino pedido (SetDestination)
	bool  valid;
};

// Sustituye al NavMesh de Unity (NavMeshAgent radio 0.5). Rejilla de 1x1 u
// construida con los mismos muros y BoxCollider de muebles que la colision del
// jugador, mas los huecos de las puertas amarillas, que solo bloquean cuando
// tienen puesto el cerrojo (SwingingDoorScript.obstacle). A* 8-conexo sin
// cortar esquinas y ruta suavizada por linea de vision. Antes era un grafo de
// 29 puntos unidos en linea recta: Baldi atravesaba las paredes.
class NavGrid {
public:
	NavGrid();
	~NavGrid();

	void Build();

	// doorBlocked: kDoors_count booleanos (NULL = ninguna bloqueada).
	// Busqueda completa en el acto (herramientas y pruebas).
	bool FindPath(float fromX, float fromZ, float toX, float toZ,
	              const bool* doorBlocked, NavPath* out) const;

	// SetDestination asincrono (NavMeshAgent.pathPending): si hay linea recta
	// libre la ruta queda lista ya; si no, se lanza un A* que Continue() va
	// avanzando unos miles de nodos por frame. 'out' conserva la ruta anterior
	// hasta que la nueva esta lista. Una peticion nueva del mismo agente
	// ('out') cancela la anterior; las de otros agentes esperan en cola.
	// Continue() se llama una vez por frame para todos los agentes.
	void RequestPath(float fromX, float fromZ, float toX, float toZ,
	                 const bool* doorBlocked, NavPath* out) const;
	void Continue(int budget) const;
	bool Pending() const { return m_pendingOut != 0; }

	// Linea recta transitable para el agente (sin muros, muebles ni puertas
	// bloqueadas): permite ir directo sin A*.
	bool Clear(float x0, float z0, float x1, float z1, const bool* doorBlocked) const;

	// Avanza 'dist' unidades por la ruta. Devuelve false si ya habia llegado.
	static bool Step(NavPath* path, float dist, float* x, float* z);

private:
	int   Index(float x, float z) const;
	bool  Walkable(int idx, const bool* doorBlocked) const;
	int   Nearest(float x, float z, const bool* doorBlocked) const;
	bool  Start(float fromX, float fromZ, float toX, float toZ,
	            const bool* doorBlocked, NavPath* out) const;  // true = ya resuelta
	int   Run(int budget) const;   // 1 = encontrada, -1 = sin ruta, 0 = sigue
	void  Finish(NavPath* out) const;

	int   m_w, m_h;
	float m_x0, m_z0;
	unsigned char* m_walk;     // 1 = transitable
	signed char*   m_door;     // puerta amarilla que ocupa la celda (-1 = ninguna)

	// Memoria de trabajo del A* (reutilizada; 'stamp' evita limpiar).
	mutable float*          m_g;
	mutable int*            m_parent;
	mutable unsigned short* m_stamp;
	mutable unsigned char*  m_closed;
	mutable int*            m_heap;
	mutable float*          m_heapF;
	mutable unsigned short  m_search;

	// Estado de la busqueda en curso.
	mutable int         m_heapN;
	mutable int         m_start, m_goal, m_expanded;
	mutable float       m_fromX, m_fromZ, m_goalX, m_goalZ, m_destX, m_destZ;
	mutable const bool* m_doors;
	mutable NavPath*    m_pendingOut;

	// Peticiones de otros agentes esperando a que acabe la busqueda en curso.
	struct Request { float fromX, fromZ, toX, toZ; const bool* doors; NavPath* out; };
	static const int kMaxQueued = 8;
	mutable Request m_queue[kMaxQueued];
	mutable int     m_queued;
};

} // namespace bb
