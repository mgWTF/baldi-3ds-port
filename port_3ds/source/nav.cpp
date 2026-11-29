#include "nav.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

#include "collision_data.h"
#include "door_data.h"

namespace bb {

namespace {

const float kCell        = 1.0f;   // tamano de celda
const float kAgentRadius = 0.5f;   // NavMeshAgent.radius de Baldi
const float kWallMargin  = 0.25f;  // holgura extra contra muros (grosor 0)
const int   kMaxExpand   = 90000;  // tope de nodos por busqueda

inline float Octile(int ax, int az, int bx, int bz)
{
	const int dx = std::abs(ax - bx), dz = std::abs(az - bz);
	const int mn = dx < dz ? dx : dz, mx = dx < dz ? dz : dx;
	return (float)(mx - mn) + 1.41421356f * (float)mn;
}

} // namespace

NavGrid::NavGrid()
	: m_w(0), m_h(0), m_x0(0.0f), m_z0(0.0f), m_walk(0), m_door(0),
	  m_g(0), m_parent(0), m_stamp(0), m_closed(0), m_heap(0), m_heapF(0), m_search(0),
	  m_heapN(0), m_start(-1), m_goal(-1), m_expanded(0), m_fromX(0.0f), m_fromZ(0.0f),
	  m_goalX(0.0f), m_goalZ(0.0f), m_destX(0.0f), m_destZ(0.0f), m_doors(0), m_pendingOut(0), m_queued(0)
{
}

NavGrid::~NavGrid()
{
	std::free(m_walk); std::free(m_door); std::free(m_g); std::free(m_parent);
	std::free(m_stamp); std::free(m_closed); std::free(m_heap); std::free(m_heapF);
}

void NavGrid::Build()
{
	if (m_walk) return;
	float minX = 1e9f, maxX = -1e9f, minZ = 1e9f, maxZ = -1e9f;
	for (int i = 0; i < kWallBoxes_count; ++i) {
		const WallBox& b = kWallBoxes[i];
		if (b.minX < minX) minX = b.minX;
		if (b.maxX > maxX) maxX = b.maxX;
		if (b.minZ < minZ) minZ = b.minZ;
		if (b.maxZ > maxZ) maxZ = b.maxZ;
	}
	m_x0 = std::floor(minX) - 4.0f;
	m_z0 = std::floor(minZ) - 4.0f;
	m_w = (int)std::ceil((maxX - m_x0 + 4.0f) / kCell);
	m_h = (int)std::ceil((maxZ - m_z0 + 4.0f) / kCell);
	const int n = m_w * m_h;

	m_walk   = (unsigned char*)std::malloc((size_t)n);
	m_door   = (signed char*)std::malloc((size_t)n);
	m_g      = (float*)std::malloc((size_t)n * sizeof(float));
	m_parent = (int*)std::malloc((size_t)n * sizeof(int));
	m_stamp  = (unsigned short*)std::calloc((size_t)n, sizeof(unsigned short));
	m_closed = (unsigned char*)std::malloc((size_t)n);
	m_heap   = (int*)std::malloc((size_t)n * sizeof(int));
	m_heapF  = (float*)std::malloc((size_t)n * sizeof(float));
	std::memset(m_walk, 1, (size_t)n);
	std::memset(m_door, -1, (size_t)n);

	// Celdas cuyo centro cae dentro de un obstaculo ampliado con el radio
	// del agente (asi el centro de Baldi nunca roza un muro).
	// Grupo 2: muros de las salidas tal y como se horneo el NavMesh (salidas
	// subidas: la puerta del fondo y los muros del tramo, no los WallEntrance
	// guardados encima del techo). Al bajarlas el NavMesh no cambia: los NPC
	// no chocan con colliders, solo el jugador.
	const int groups = 3;
	for (int gIdx = 0; gIdx < groups; ++gIdx) {
		const WallBox* boxes = gIdx == 0 ? kWallBoxes : kPropBoxes;
		const int count = gIdx == 0 ? kWallBoxes_count : gIdx == 1 ? kPropBoxes_count : kEntranceBoxes_count;
		const float pad = kAgentRadius + (gIdx != 1 ? kWallMargin : 0.0f);
		for (int i = 0; i < count; ++i) {
			WallBox b;
			if (gIdx == 2) {
				const EntranceBox& e = kEntranceBoxes[i];
				if (e.y <= 0.0f || e.y >= 10.0f) continue;
				b.minX = e.minX; b.maxX = e.maxX; b.minZ = e.minZ; b.maxZ = e.maxZ;
			} else {
				b = boxes[i];
			}
			const int ix0 = (int)std::floor((b.minX - pad - m_x0) / kCell);
			const int ix1 = (int)std::floor((b.maxX + pad - m_x0) / kCell);
			const int iz0 = (int)std::floor((b.minZ - pad - m_z0) / kCell);
			const int iz1 = (int)std::floor((b.maxZ + pad - m_z0) / kCell);
			for (int iz = iz0; iz <= iz1; ++iz) {
				if (iz < 0 || iz >= m_h) continue;
				const float cz = m_z0 + (iz + 0.5f) * kCell;
				if (cz < b.minZ - pad || cz > b.maxZ + pad) continue;
				for (int ix = ix0; ix <= ix1; ++ix) {
					if (ix < 0 || ix >= m_w) continue;
					const float cx = m_x0 + (ix + 0.5f) * kCell;
					if (cx < b.minX - pad || cx > b.maxX + pad) continue;
					m_walk[iz * m_w + ix] = 0;
				}
			}
		}
	}

	// Huecos de las puertas amarillas (SwingingDoorScript.obstacle).
	for (int d = 0; d < kDoors_count; ++d) {
		const DoorEntry& e = kDoorEntries[d];
		if (!e.swinging) continue;
		const float ext = e.halfWidth + 1.0f;
		for (int iz = (int)((e.z - ext - m_z0) / kCell); iz <= (int)((e.z + ext - m_z0) / kCell); ++iz) {
			for (int ix = (int)((e.x - ext - m_x0) / kCell); ix <= (int)((e.x + ext - m_x0) / kCell); ++ix) {
				if (ix < 0 || iz < 0 || ix >= m_w || iz >= m_h) continue;
				const float cx = m_x0 + (ix + 0.5f) * kCell - e.x;
				const float cz = m_z0 + (iz + 0.5f) * kCell - e.z;
				const float lat = cx * e.right[0] + cz * e.right[1];
				const float dep = cx * e.normal[0] + cz * e.normal[1];
				if (std::fabs(lat) <= e.halfWidth && std::fabs(dep) <= 1.0f)
					m_door[iz * m_w + ix] = (signed char)d;
			}
		}
	}
}

int NavGrid::Index(float x, float z) const
{
	const int ix = (int)std::floor((x - m_x0) / kCell);
	const int iz = (int)std::floor((z - m_z0) / kCell);
	if (ix < 0 || iz < 0 || ix >= m_w || iz >= m_h) return -1;
	return iz * m_w + ix;
}

bool NavGrid::Walkable(int idx, const bool* doorBlocked) const
{
	if (idx < 0 || !m_walk[idx]) return false;
	if (doorBlocked && m_door[idx] >= 0 && doorBlocked[(int)m_door[idx]]) return false;
	return true;
}

int NavGrid::Nearest(float x, float z, const bool* doorBlocked) const
{
	const int idx = Index(x, z);
	if (Walkable(idx, doorBlocked)) return idx;
	const int ix = (int)std::floor((x - m_x0) / kCell);
	const int iz = (int)std::floor((z - m_z0) / kCell);
	for (int r = 1; r <= 8; ++r) {
		int best = -1;
		float bestD = 1e9f;
		for (int dz = -r; dz <= r; ++dz)
			for (int dx = -r; dx <= r; ++dx) {
				if (std::abs(dx) != r && std::abs(dz) != r) continue;
				const int jx = ix + dx, jz = iz + dz;
				if (jx < 0 || jz < 0 || jx >= m_w || jz >= m_h) continue;
				const int j = jz * m_w + jx;
				if (!Walkable(j, doorBlocked)) continue;
				const float d = (float)(dx * dx + dz * dz);
				if (d < bestD) { bestD = d; best = j; }
			}
		if (best >= 0) return best;
	}
	return -1;
}

bool NavGrid::Clear(float x0, float z0, float x1, float z1, const bool* doorBlocked) const
{
	const float dx = x1 - x0, dz = z1 - z0;
	const float len = std::sqrt(dx * dx + dz * dz);
	const int steps = (int)(len / (kCell * 0.5f)) + 1;
	for (int i = 0; i <= steps; ++i) {
		const float t = (float)i / (float)steps;
		if (!Walkable(Index(x0 + dx * t, z0 + dz * t), doorBlocked)) return false;
	}
	return true;
}

bool NavGrid::Start(float fromX, float fromZ, float toX, float toZ,
                    const bool* doorBlocked, NavPath* out) const
{
	m_pendingOut = 0;
	m_destX = toX;
	m_destZ = toZ;
	if (!m_walk) { out->valid = false; out->count = out->pos = 0; return true; }

	const int start = Nearest(fromX, fromZ, doorBlocked);
	const int goal = Nearest(toX, toZ, doorBlocked);
	if (start < 0 || goal < 0) {
		out->valid = false; out->count = out->pos = 0;
		out->destX = toX; out->destZ = toZ;
		return true;
	}

	// Destino exacto si es transitable; si no, el centro de la celda valida
	// mas cercana (el NavMesh tambien proyecta el destino sobre la malla).
	float gx = toX, gz = toZ;
	if (!Walkable(Index(toX, toZ), doorBlocked)) {
		gx = m_x0 + ((goal % m_w) + 0.5f) * kCell;
		gz = m_z0 + ((goal / m_w) + 0.5f) * kCell;
	}

	// Linea recta libre: no hace falta A* (caso tipico persiguiendo al jugador).
	if (Clear(fromX, fromZ, gx, gz, doorBlocked)) {
		out->x[0] = gx; out->z[0] = gz;
		out->count = 1;
		out->pos = 0;
		out->destX = toX; out->destZ = toZ;
		out->valid = true;
		return true;
	}

	if (++m_search == 0) {                 // desbordamiento del sello
		std::memset(m_stamp, 0, (size_t)m_w * m_h * sizeof(unsigned short));
		m_search = 1;
	}
	m_start = start;
	m_goal = goal;
	m_goalX = gx;
	m_goalZ = gz;
	m_fromX = fromX;
	m_fromZ = fromZ;
	m_doors = doorBlocked;
	m_expanded = 0;
	m_heapN = 0;
	m_stamp[start] = m_search;
	m_g[start] = 0.0f;
	m_parent[start] = -1;
	m_closed[start] = 0;
	m_heap[0] = start;
	m_heapF[0] = Octile(start % m_w, start / m_w, goal % m_w, goal / m_w);
	m_heapN = 1;
	m_pendingOut = out;
	return false;
}

int NavGrid::Run(int budget) const
{
	const unsigned short s = m_search;
	const int gxI = m_goal % m_w, gzI = m_goal / m_w;
	static const int ddx[8] = { 1, -1, 0, 0, 1, 1, -1, -1 };
	static const int ddz[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
	int done = 0;
	while (m_heapN > 0) {
		if (done >= budget) return 0;
		// pop
		const int cur = m_heap[0];
		--m_heapN;
		{
			const int last = m_heap[m_heapN];
			const float lf = m_heapF[m_heapN];
			int i = 0;
			while (true) {
				int c = 2 * i + 1;
				if (c >= m_heapN) break;
				if (c + 1 < m_heapN && m_heapF[c + 1] < m_heapF[c]) ++c;
				if (m_heapF[c] >= lf) break;
				m_heap[i] = m_heap[c]; m_heapF[i] = m_heapF[c];
				i = c;
			}
			m_heap[i] = last; m_heapF[i] = lf;
		}
		if (m_closed[cur]) continue;
		m_closed[cur] = 1;
		if (cur == m_goal) return 1;
		++done;
		if (++m_expanded > kMaxExpand) return -1;
		const int cx = cur % m_w, cz = cur / m_w;
		for (int k = 0; k < 8; ++k) {
			const int nx = cx + ddx[k], nz = cz + ddz[k];
			if (nx < 0 || nz < 0 || nx >= m_w || nz >= m_h) continue;
			const int nb = nz * m_w + nx;
			if (!Walkable(nb, m_doors)) continue;
			if (k >= 4) {   // diagonal: sin cortar esquinas
				if (!Walkable(cz * m_w + nx, m_doors) || !Walkable(nz * m_w + cx, m_doors))
					continue;
			}
			const float ng = m_g[cur] + (k >= 4 ? 1.41421356f : 1.0f);
			if (m_stamp[nb] == s) {
				if (m_closed[nb] || ng >= m_g[nb]) continue;
			} else {
				m_stamp[nb] = s;
				m_closed[nb] = 0;
			}
			m_g[nb] = ng;
			m_parent[nb] = cur;
			// push
			const float f = ng + Octile(nx, nz, gxI, gzI);
			int i = m_heapN++;
			while (i > 0) {
				const int pi = (i - 1) >> 1;
				if (m_heapF[pi] <= f) break;
				m_heap[i] = m_heap[pi]; m_heapF[i] = m_heapF[pi];
				i = pi;
			}
			m_heap[i] = nb; m_heapF[i] = f;
		}
	}
	return -1;
}

void NavGrid::Finish(NavPath* out) const
{
	const float gx = m_goalX, gz = m_goalZ;
	const bool* doorBlocked = m_doors;
	out->count = 0;
	out->pos = 0;
	out->destX = m_destX;
	out->destZ = m_destZ;

	// Reconstruir (de la meta al origen) en un buffer temporal de celdas.
	static int cells[4096];
	int nc = 0;
	for (int c = m_goal; c >= 0 && nc < 4096; c = m_parent[c]) cells[nc++] = c;

	// Suavizado voraz (string pulling): desde el punto actual se avanza por
	// las celdas de la ruta mientras sigan siendo visibles en linea recta.
	float px = m_fromX, pz = m_fromZ;
	int i = nc - 1;                  // cells[nc-1] = celda de inicio
	while (i > 0 && out->count < NAV_MAX_PATH - 1) {
		int j = i - 1;
		while (j > 0) {
			const float tx = (j - 1 == 0) ? gx : m_x0 + ((cells[j - 1] % m_w) + 0.5f) * kCell;
			const float tz = (j - 1 == 0) ? gz : m_z0 + ((cells[j - 1] / m_w) + 0.5f) * kCell;
			if (!Clear(px, pz, tx, tz, doorBlocked)) break;
			--j;
		}
		const float tx = (j == 0) ? gx : m_x0 + ((cells[j] % m_w) + 0.5f) * kCell;
		const float tz = (j == 0) ? gz : m_z0 + ((cells[j] / m_w) + 0.5f) * kCell;
		out->x[out->count] = tx;
		out->z[out->count] = tz;
		++out->count;
		px = tx; pz = tz;
		i = j;
	}
	if (out->count == 0 || out->x[out->count - 1] != gx || out->z[out->count - 1] != gz) {
		out->x[out->count] = gx;
		out->z[out->count] = gz;
		++out->count;
	}
	out->valid = true;
}

bool NavGrid::FindPath(float fromX, float fromZ, float toX, float toZ,
                       const bool* doorBlocked, NavPath* out) const
{
	if (Start(fromX, fromZ, toX, toZ, doorBlocked, out)) return out->valid;
	const int r = Run(0x7fffffff);
	m_pendingOut = 0;
	if (r <= 0) { out->valid = false; out->count = out->pos = 0; return false; }
	Finish(out);
	return true;
}

void NavGrid::RequestPath(float fromX, float fromZ, float toX, float toZ,
                          const bool* doorBlocked, NavPath* out) const
{
	// La ruta anterior sigue en 'out' hasta que esta termine.
	// Una peticion nueva sustituye a la que el mismo agente tuviera en cola.
	for (int i = 0; i < m_queued; ++i) {
		if (m_queue[i].out != out) continue;
		for (int j = i + 1; j < m_queued; ++j) m_queue[j - 1] = m_queue[j];
		--m_queued;
		break;
	}
	if (m_pendingOut && m_pendingOut != out) {
		// Otro agente tiene un A* a medias. Si hay linea recta libre la ruta
		// sale ya (sin tocar el estado de esa busqueda); si no, a la cola.
		const int ti = Index(toX, toZ);
		if (m_walk && ti >= 0 && Walkable(ti, doorBlocked) && Clear(fromX, fromZ, toX, toZ, doorBlocked)) {
			out->x[0] = toX; out->z[0] = toZ;
			out->count = 1;
			out->pos = 0;
			out->destX = toX; out->destZ = toZ;
			out->valid = true;
			return;
		}
		if (m_queued < kMaxQueued) {
			const Request r = { fromX, fromZ, toX, toZ, doorBlocked, out };
			m_queue[m_queued++] = r;
		}
		return;
	}
	Start(fromX, fromZ, toX, toZ, doorBlocked, out);
}

void NavGrid::Continue(int budget) const
{
	// Arranca las peticiones en cola (las de linea recta se resuelven ya).
	while (!m_pendingOut && m_queued > 0) {
		const Request r = m_queue[0];
		for (int j = 1; j < m_queued; ++j) m_queue[j - 1] = m_queue[j];
		--m_queued;
		Start(r.fromX, r.fromZ, r.toX, r.toZ, r.doors, r.out);
	}
	if (!m_pendingOut) return;
	const int r = Run(budget);
	if (r == 0) return;
	NavPath* out = m_pendingOut;
	m_pendingOut = 0;
	if (r > 0) Finish(out);
	// Sin ruta: Unity deja al agente con su ruta anterior; aqui igual.
}

bool NavGrid::Step(NavPath* path, float dist, float* x, float* z)
{
	if (!path->valid || path->pos >= path->count) return false;
	while (dist > 0.0f && path->pos < path->count) {
		const float tx = path->x[path->pos], tz = path->z[path->pos];
		const float dx = tx - *x, dz = tz - *z;
		const float d = std::sqrt(dx * dx + dz * dz);
		if (d <= dist) {
			*x = tx; *z = tz;
			dist -= d;
			++path->pos;
		} else {
			*x += dx / d * dist;
			*z += dz / d * dist;
			dist = 0.0f;
		}
	}
	return true;
}

} // namespace bb
