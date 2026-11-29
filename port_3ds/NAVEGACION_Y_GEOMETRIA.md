# Navegación y geometría extraída de `School.unity`

Datos leídos directamente del YAML de la escena (400.110 líneas, 21.448 bloques, 10.8 MB). No se modificó el proyecto Unity.

---

## 1. El selector de destinos (`AILocationSelectorScript`)

GUID `94be19c98584ba840be7c78ffaea8d42`. Bloque `&21190` en línea 328710, GameObject `AI_LocationSelector`.

```csharp
public Transform[] newLocation = new Transform[29];

public void GetNewTarget() {
    id = Mathf.RoundToInt(Random.Range(0f, 28f));
    transform.position = newLocation[id].position;
    ambience.PlayAudio();
}
public void GetNewTargetHallway() { id = Mathf.RoundToInt(Random.Range(0f, 15f)); ... }
public void QuarterExclusive()    { id = Mathf.RoundToInt(Random.Range(1f, 15f)); ... }
```

- **0..15 = pasillos, 16..28 = habitaciones.**
- No evita repeticiones: el mismo punto puede salir seguido.
- `RoundToInt(Range(0,28))` sesga levemente los extremos 0 y 28.
- **8 consumidores** del selector (líneas 328826, 329966, 330644, 330686, 330806, 330961, 331396, 331639).

### Los 29 waypoints (posición mundial; los offsets de la jerarquía se cancelan)

| idx | Nombre | x | z | tipo |
|---:|---|---:|---:|---|
| 0 | AI_WanderPoint (0) | 5 | 5 | hall |
| 1 | AI_WanderPoint (1) | -105 | 5 | hall |
| 2 | AI_WanderPoint (2) | -105 | 345 | hall |
| 3 | AI_WanderPoint (3) | 115 | 335 | hall |
| 4 | AI_WanderPoint (4) | 115 | 5 | hall |
| 5 | AI_WanderPoint (5) | 65 | 15 | hall |
| 6 | AI_WanderPoint (6) | 65 | 135 | hall |
| 7 | AI_WanderPoint (7) | 45 | 135 | hall |
| 8 | AI_WanderPoint (8) | -5 | 135 | hall |
| 9 | AI_WanderPoint (9) | -35 | 135 | hall |
| 10 | AI_WanderPoint (10) | -105 | 145 | hall |
| 11 | AI_WanderPoint (11) | -95 | 245 | hall |
| 12 | AI_WanderPoint (12) | -55 | 245 | hall |
| 13 | AI_WanderPoint (13) | -40 | 195 | hall |
| 14 | AI_WanderPoint (14) | 35 | 235 | hall |
| 15 | AI_WanderPoint (15) | 115 | 185 | hall |
| 16 | AI_WanderPoint_Room (0) | 75 | 165 | room |
| 17 | AI_WanderPoint_Room (1) | 75 | 235 | room |
| 18 | AI_WanderPoint_Room (2) | 75 | 305 | room |
| 19 | AI_WanderPoint_Room (3) | 10 | 295 | room |
| 20 | AI_WanderPoint_Room (4) | -80 | 295 | room |
| 21 | AI_WanderPoint_Room (5) | -135 | 275 | room |
| 22 | AI_WanderPoint_Room (6) | -65 | 165 | room |
| 23 | AI_WanderPoint_Room (7) | -75 | 45 | room |
| 24 | AI_WanderPoint_Room (8) | -25 | 95 | room |
| 25 | AI_WanderPoint_Room (9) | -25 | 30 | room |
| 26 | AI_WanderPoint_Room (10) | 35 | 30 | room |
| 27 | AI_WanderPoint_Room (11) | 35 | 105 | room |
| 28 | AI_WanderPoint_Room (12) | -35 | 220 | room |

---

## 2. Agentes y spawns

`NavMeshSettings` reales: `agentRadius 0.1`, `agentHeight 4`, `cellSize 0.03333334`, `tileSize 256`.

| NPC | Agent | Velocidad serialized | Spawn (x, y, z) |
|---|---:|---:|---|
| Baldi | 20561 | 0 | (5, 1.617255, 125) |
| Principal | 20564 | 30 | (10, 2.017255, 170) |
| Gotta Sweep | 20563 | 50 | (80, 2.017255, 35) |
| Playtime | 20559 | 20 | (-105, 2.017255, 143.3) |
| Arts and Crafters | 20560 | 30 | (-5, 2.017255, 300) |
| 1st Prize | 20565 | 0 | (-65, 2.017255, 195) |
| TestEnemy | 20562 | 20 | (-105, 2.017255, 6) |

Player: GO 1076 en (5, 4, -5). Punto de warp de Baldi: (5, 0, 125).

Velocidades en runtime confirmadas: Playtime 15 vagar / 20 perseguir; Crafters `speed += 60*dt` (acelera hasta 60).

### API de NavMesh que hay que emular

| Método Unity | Sustituto en C++ |
|---|---|
| `SetDestination(p)` | calcular ruta A* y guardar `path[]` |
| `agent.speed` | `float speed` (0 = parado) |
| `agent.velocity` | derivar de `deltaPos / dt` |
| `agent.steeringTarget` | `path[currentWaypoint]` (lo usa 1st Prize) |
| `Warp(p)` | teleport + reset de ruta (Principal, Playtime, Crafters) |
| `isStopped` | flag que congela laruta (detención del Principal) |
| `autoBraking`, `destination` | Campos del wrapper |

**69 usos de NavMeshAgent** en 10 scripts. Conviene una única clase `NavAgent` en C++ para no repetir.

> Ojo: `Hear(pos, priority)` no siempre apunta a un waypoint. Baldi recibe posiciones arbitrarias (puertas, jugador, alarma). El A* debe aceptar **cualquier punto XZ**: resolver al rectángulo caminable más cercano y enrutar hasta él.

---

## 3. La rejilla de la escuela

- Módulos de **10×10 unidades**. X: `-155 … 105`, Z: `15 … 335`, paso 10.
- 365 nodos `Room_*Wall` / `Room_Corner` → 365 posiciones de rejilla.
- 11 habitaciones raíz: Geology (65,155), Geography (65,295), History (-115,295), Math (-5,45), Science (15,95), Spelling (15,15), y 6 `FacultyRoom1`.
- 685 suelos + 685 techos (Quad de 10×10, techo con escala Y negativa).
- 164 GameObjects bajo `AIPath`: 137 superficies `__AIPath_*` con malla, 26 marcadores.

Ejemplos de AABB caminables (XZ):

| Nombre | X | Z |
|---|---|---|
| `__AIPath_Walk (0)` | [-105, 115] | [4, 6] |
| `__AIPath_Walk (4)` | [-106, -104] | [4, 356] |
| `__AIPath_Walk (1)` | [-105, 65] | [134, 136] |
| `__AIPath_Walk (6)` | [34, 36] | [136, 336] |
| `__AIPath_Walk_Room (4)` | [-6, 26] | [144, 186] |

### Puertas

15 `DoorScript` (GUID `3e03bb9b92817464d9b3c48091b4270e`), todos en `_DoorOut`, con `openingDistance = 15`:

`(-22.5,130)`, `(-72.5,0)`, `(67.5,30)`, `(7.5,30)`, `(37.5,160)`, `(-112.5,40)`, `(27.5,130)`, `(117.5,300)`, `(7.5,20)`, `(-102.5,270)`, `(37.5,230)`, `(117.5,160)`, `(-102.5,160)`, `(-22.5,240)`, `(117.5,90)`.

Cada una tiene un `barrier` (`_DoorIn`) y un `invisibleBarrier` (`_Barrier`) que cambian la_connectividad cuando se abre/cierra.

253 `NavMeshObstacle`: Chair 115, StudentDesk 65, Desk 40, LunchTable 13, Cube 12, other 8.

---

## 4. NavMesh.asset: no es parseable como texto

`Assets/Scene/School/NavMesh.asset`: 239.016 bytes, Unity SerializedFile binario.

```text
metadataSize 4301 | fileSize 239016 | version 17 | unityVersion 2018.3.9f1
offset 4380: "NavMesh\0"
offset 4388: int32 LE tileCount = 923
desde 4392: [tileSize][bloque "VAND"] ...
```

923 tiles `VAND`, versión 16, X `-19..13`, Y `0..41`, userId/area 1..6, tamaño típico 212 bytes. Con `cellSize=0.03333334` y `tileSize=256`, cada tile ≈ 8.53 unidades → cobertura x ∈ [-162,111], z ∈ [0,350].

**No merece la pena parserlo.** El grafo de 29 nodos + rectángulos caminables + rejilla de muros da un resultado equivalente y es mucho más barato en 3DS. Solo con Unity Editor se podría exportar `NavMesh.CalculateTriangulation()` a JSON.

---

## 5. Renderer: el problema real

```text
MeshRenderer        3599     MeshFilter      3453
MeshCollider        3453     BoxCollider      529
SpriteRenderer       131     Billboard        131
NavMeshAgent           7     NavMeshObstacle  253
GameObject          5207
```

Mallas builtin (GUID `0000000000000000e000000000000000`):

| fileID | Usos | Qué es |
|---:|---:|---|
| `10210` | **5245** | Quad (suelos, techos, AIPath, barreras) |
| `10202` | 42 | Cube |
| `10206` | 33 | Plane |

`Billboard.cs` (GUID `64dfcf1d5ad3fe647be6669a9ce07a20`) **no mira hacia la cámara**: `LateUpdate()` hace `transform.LookAt(transform.position + m_Camera.transform.rotation * Vector3.forward)`, es decir **copia la rotación de la cámara**. En 3DS se sustituye por un quad con la matriz de vista (solo yaw, ya que el jugador no inclina).

Los 131 sprites: Notebooks 19, ItemSprite 16, Lunch 13, Papers 13, Pencils 13, GlobeSprite 8, PlantSprite 8, BaldiSprite, PlaytimeSprite, PrizeSprite, PrincipalSprite, CraftersSprite, BullySprite…

### Implicación para el port

Con 3599 MeshRenderers, un draw call por objeto es **inviable** (10.9 µs por draw call en Old 3DS → 3599 × 10.9 µs ≈ 39 ms solo en llamadas). Hay que **pre-mergear** toda la geometría estática por material en unos pocos VBOs en tiempo de exportación. Los 131 billboards se agrupan en un solo buffer dinámico de quads por frame.

---

## 6. Formato de export previsto

`port_3ds/data/school_graph.json` con:
- `meta`: `units_per_tile=10`, `agent_radius=0.1`, `agent_height=4`, `vision_mask=769`.
- `nodes[29]`: id, nombre, kind (`hall`/`room`), x, z.
- `walkable_rects[137]`: AABB XZ desde `__AIPath_*`.
- `walls[365]`: celdas 10×10.
- `doors[15]`: posición, escala, barreras, distancia de apertura.
- `spawns[8]`: Baldi, NPCs, Player.
- `edges`: se generan en C++ por visibilidad (406 pares como máximo), coste `sqrt(dx²+dz²)`.

Una arista es válida si el segmento no cruza muros ni puertas cerradas y está cubierto por algún `walkable_rect`. `DoorScript.DoorLocked` / `bDoorOpen` cambian la conectividad en runtime.

Notas del parser: float con punto decimal, `id` en `uint8_t`, `go_id` en `uint16_t`, ignorar Y para A* (escuela plana en XZ).
