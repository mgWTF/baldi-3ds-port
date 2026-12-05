# Baldi's Basics 3DS — esqueleto del port

Fan port **no comercial** de *Baldi's Basics in Education and Learning* Classic 1.4.3.
Código y assets originales: **mystman12 / Basically Games** (Open Source Baldi License).

## Estado actual

Mapa + Baldi (tutor, IA original y game over) + **puertas** + **props** en pantalla alta (citro3d, cámara en
primera persona, A*) y **You Can Think Pad** en pantalla baja (citro2d). La
escuela, las puertas y los props usan las texturas originales de `School.unity`
(suelos, paredes, techos, pósters/chalkboards, puertas normales y amarillas,
**taquillas, mesas, sillas y máquinas expendedoras**). El jugador ya no atraviesa
ni muros ni puertas cerradas ni props: hay colisión 2D con 876 muros y 472
cajas de props (todas las taquillas, mesas, sillas y expendedoras activas).

Las puertas normales se abren al pulsar **A** mirando hacia ellas; Baldi las oye
(prioridad 1) y se cierran solas a los 3 s. Las 8 puertas amarillas
(`SwingingDoorScript`) se abren automáticamente al acercarse **sin pulsar ningún
botón**, pero solo después de recoger 2 cuadernos; se cierran a los 2 s.
Mientras faltan cuadernos están bloqueadas pero con su textura normal, sin
candado: como en `SwingingDoorScript.Start()`, el material `locked` solo lo pone
`LockDoor()`, es decir, el cerrojo amarillo.

El minijuego usa la lógica exacta de `mathgame.cpp` y los sprites originales del
prefab `MathGame.prefab`: fondo negro, textura `YCTP2_NoButtons.png`, panel blanco,
retrato de Baldi, teclado numérico y marcas de acierto/error.

**Cuadernos.** Los 7 cuadernos de la escena (uno por aula: Math, Spelling,
English, History, Geography, Geology y Science) los exporta
`export_billboards.py` a `kNotebooks` (`billboard_data.h`), con su sprite
`_nb*.png`. `source/notebooks.cpp` reproduce `NotebookScript` y
`PickupAnimationScript`:
- el sprite flota a `1 + sin(frame°)/2` sobre el objeto y mira a la cámara;
- **A** lanza el rayo del centro de la pantalla contra la cápsula trigger
  (radio 1,5). Si no hay un muro delante y el cuaderno está a menos de
  `openingDistance` (10), lo recoge y abre el YCTP;
- en modo infinito reaparece a los 120 s, contando solo mientras el jugador
  está a más de 60 unidades.

Si A no da con un cuaderno, abre la puerta que tengas delante.

**HUD in-game (pantalla baja fuera del YCTP).** Fondo: pizarra `wow.png` del
original, recortada a 240×180 alrededor del marco (`tools/make_hud_assets.ps1`
→ `gfx/hud.t3s`) y escalada a 320×240. Elementos del canvas `Hud` original:
- contador de cuadernos arriba a la izquierda (`N/7 Notebooks`, en tiza blanca);
- barra de estamina abajo en el centro (fondo rojo, relleno verde);
- aviso `YOU NEED REST!` en rojo cuando la estamina es < 0.

**Inventario** (arriba a la derecha, `ItemBG`/`ItemSelect`/`ItemSlots`/`ItemText`
del original a escala 1:1). Se elige hueco **tocándolo** con el lápiz o con
**D-pad ← / →**; **X** usa el ítem seleccionado. `Game::CollectItem` copia el original: primer hueco
libre o, si están todos ocupados, sustituye el seleccionado.

**Ítems y pickups** (`source/items.cpp`, datos en `include/item_data.h`
generados por `export_billboards.py`):
- los 16 `Pickup_*` flotan como los cuadernos y se cogen con **A** apuntando
  (< 10 u, sin muro delante);
- la moneda de `QuarterSpawnScript` aparece en un punto de pasillo aleatorio
  (`newLocation[1..15]`);
- la moneda **premio** de (6, 12) aparece al terminar el primer cuaderno sin
  fallos (`DeactivateLearningGame`, que además pone la estamina a 100);
- efectos implementados (`Items::UseSelected`):
  - **Quarter**: en una máquina BSODA (−68, 131) o (−11, 339) → BSODA; en
    la Zesty (60, 211) → Zesty Bar; en el teléfono (−105, 355) → 30 s de
    anti-oído (el teléfono pasa a mostrar el `closedSprite`, el radiocasete
    cerrado, como en el original);
  - **Zesty Bar**: estamina ×2;
  - **Yellow Door Lock**: bloquea 15 s la puerta amarilla apuntada;
  - **Principal's Keys**: abre una puerta normal bloqueada (la del despacho
    tras una detención). Como `UnlockDoor()`, no detiene la cuenta atrás;
  - **BSODA**: spray (trigger r=5, velocidad 20, 30 s, atraviesa paredes)
    que arrastra a Baldi mientras lo toca;
  - **Tape**: en el radiocasete (11; 181,65) → 30 s de anti-oído;
  - **Alarm Clock**: se deja en el suelo, a los 30 s suena (Baldi lo oye con
    prioridad 8) y desaparece a los 35 s;
  - **WD-NoSquee**: las 4 próximas aperturas de la puerta apuntada no hacen
    ruido;
  - **Big Ol' Boots**: 15 s de `bootsActive` y la animación de las botas en
    la pantalla alta;
  - **Teleporter**: 12–15 saltos a puntos aleatorios del mapa, cada vez más
    espaciados (0,2 s × 1,1), sin poder andar mientras dura.

  Las **Safety Scissors** cortan la comba de Playtime o, apuntando a 1st
  Prize, le hacen girar sin control 15 s.

En la pantalla alta se dibuja la `Reticle` original: un punto negro de 2×2 en
el centro. Marca el rayo de *Interact* con el que se cogen los cuadernos y se
abren las puertas (`HudRenderReticle`).

La interfaz se dibuja en el mismo orden que la jerarquía del prefab:
YCTPBG negro → paneles blancos (`ResultBG`, `TextBG`, `InputField`) y su
contenido → `BaldiFeed` → marco `YCTP2_NoButtons` (con huecos transparentes)
→ botones. Cada `RectTransform` se convierte con `PrefabRect()` (canvas
800×600 → 320×240). `Result1/2/3` son hijos de `ResultBG`, así que su
posición es relativa a él: así caen en las tres casillas del marco. Los
enunciados copian el `string.Concat` original (`7+9=`, y en el modo imposible
floats con 7 cifras y `a+(bXc=`). Los tres textos se superponen en el mismo
rectángulo y las palabras más largas que la línea se parten por caracteres,
como hace TextMeshPro.

## Compilar

El toolchain está en `C:\devkitPro`. Desde PowerShell:

```powershell
$env:DEVKITPRO='C:/devkitPro'
$env:DEVKITARM='C:/devkitPro/devkitARM'
$env:PATH='C:\devkitPro\tools\bin;C:\devkitPro\devkitARM\bin;C:\devkitPro\msys2\usr\bin;'+$env:PATH
& 'C:\devkitPro\msys2\usr\bin\make.exe' -C 'port_3ds' -j2
```

Salida: `port_3ds/baldi3ds.3dsx`, `baldi3ds.elf`, `baldi3ds.smdh`.

### CIA instalable (`make cia`)

```powershell
python tools/make_cia_assets.py             # solo si cambian los recursos
& 'C:\devkitPro\msys2\usr\bin\make.exe' -C 'port_3ds' -j1 cia
```

Salida: `port_3ds/baldi3ds.cia` (~30 MB). Se instala con FBI (o cualquier
instalador de CIA) y aparece en el menú HOME.

| Parte | Recurso original | Notas |
|---|---|---|
| Icono 48×48 (y 24×24) | `Texture2D/Miscellaneous/GameIcon.png` | Icono del juego en Windows (64×64). También es el icono del `.3dsx` (`ICON` en el Makefile). |
| Banner 3D | `banner model/scene.gltf` (junto a `Assets/`) | Modelo 3D de Baldi: "Baldi's Basics - Baldi" por [funrecreations](https://sketchfab.com/funrecreations), [Sketchfab](https://sketchfab.com/3d-models/baldis-basics-baldi-c6dcdd0f36db4d3e9735262e92a8fc15), licencia CC-BY-4.0. |
| Banner plano 256×128 | `Texture2D/MenuTextures/title_final.png` | Solo si no hay `cia/banner.cgfx`: portada del menú principal recortada a 2:1. |
| Sonido del banner | `cia/wow.mp3` | Baldi diciendo "wow" (de otra versión del juego, no está en el decompilado de la 1.4.3). Se corta la cola (por debajo del 6 % del pico: 3,05 s → 2,21 s), con fundido de 0,15 s y normalizado. Para leer el MP3 hace falta `pip install miniaudio`. Va en **estéreo a 44.100 Hz** (PCM16 de bannertool), como el banner de FBI, que suena bien en la consola: en mono (PCM16 o DSP-ADPCM) el menú HOME solo daba un pitido estridente. |

- `tools/make_cia_assets.py` deja `cia/icon.png`, `cia/banner.png` y `cia/banner.wav`.
- `cia/baldi3ds.rsf`: título `CTR-P-BALD`, UniqueId `0xFBA1D` (rango de
  homebrew), 64 MB en la 3DS original y 124 MB en la New 3DS.
- Pantalla de inicio de la CIA: `Logo: Nintendo` en el RSF (el logo de
  Nintendo 3DS en vez del de Homebrew; makerom también admite `Licensed`,
  `Distributed` y `None`). El `.3dsx` no tiene: lo abre el Homebrew Launcher.
- El `.rsf` debe declarar `IORegisterMapping: 1ff00000-1ff7ffff` (memoria
  del DSP) y `MemoryMapping: 1f000000-1f5fffff:r` (VRAM). Sin ellas `ndspInit`
  escribe en memoria sin mapear y la consola muestra una excepción de Luma nada
  más abrir la CIA. El `.3dsx` no lo necesita porque el Homebrew Launcher ya
  tiene esa memoria.
- Memoria: como CIA, libctru reparte la memoria libre a medias entre el heap
  y la memoria lineal. En la 3DS original eso dejaba unos 21 MB de memoria
  lineal, las texturas la llenaban (quedaban 27 KB) y el audio, que carga cada
  clip ahí, sonaba en silencio. `main.cpp` fija `__ctru_heap_size` en 8 MB (el
  juego usa ~2,2 MB, medido jugando) y el resto va a la memoria lineal: ahora
  quedan ~12 MB libres en el menú y ~9 MB jugando. El `.3dsx` no cambia: ahí el
  reparto lo decide el Homebrew Launcher.
- Para el sonido, la consola necesita `sdmc:/3ds/dspfirm.cdc` (se vuelca una
  vez con DSP1). Sin él el juego funciona en silencio.
- Prueba en modo 3DS original sin tocar la configuración normal de Azahar: una
  copia portátil (carpeta `user/` junto a `azahar.exe`) con `is_new_3ds=false`.
  Azahar no se cuelga con accesos inválidos, pero los anota en
  `user/log/azahar_log.txt` (`UnmappedAccess`); hay que mirar ahí.
- Herramientas en `tools/ctr/`: `makerom.exe` v0.19.0 (3DSGuy/Project_CTR) y
  `bannertool.exe` v1.2.0 (fork de diasurgical; el repositorio original ya no existe).
- Banner 3D (`cia/banner.cgfx`; si existe, el Makefile lo pasa a bannertool
  con `-ci` y pone `extendedbanner` en la SMDH, sin el que el menú HOME no lo
  trata como banner 3D). Sigue la guía de GBAtemp "How to Make a 3D Banner
  Like an Official Nintendo 3DS Game" y el banner de
  [ClouDS Music FA](https://github.com/Epic0522/ClouDS-Music-FA), probado en
  consola:
  1. `python tools/make_banner_model.py`: hornea la pose de T del modelo en
     una malla rígida (sin huesos ni pesos: con skinning el menú HOME se
     cuelga) y monta la escena:
     ```
     COMMON          raíz
     ├── world       lo que gira el menú HOME (sin animación propia)
     │   └── Baldi   malla opaca
     └── name        el título: recorte por alfa (MASK 0.5), transform
                     identidad y la posición en los vértices
     ```
     El título sale de `cia/title.svg` (vectorial, fondo transparente): el
     script lo exporta a `cia/title.png` con Inkscape (1024 px) y lo reduce a
     una textura de 256x64.
  2. `python tools/convert_banner.py`: pycgfx
     ([skyfloogle/pycgfx](https://github.com/skyfloogle/pycgfx), MIT, en
     `tools/pycgfx/`; necesita `pip install gltflib pillow`) más los parches
     de la referencia: `name` en billboard YAxial (5) para que el logo mire
     siempre a la cámara, `mesh_node_name` en cada malla, comprobación de que
     no queda skinning, materiales mate (sin la etapa especular, que con la luz
     del menú HOME lo deja casi blanco) y menos de 512 KiB (403 KB).
  - El material `doubleSided` hace que pycgfx duplique la malla, así que va
    de una cara.
  - El menú HOME guarda los banners en caché: si tras reinstalar se ve el
    anterior, reiniciar la consola o desinstalar y volver a instalar.
  - Azahar no tiene menú HOME: el banner solo se ve en la consola.
- Version del titulo 1.4.3 (`CIA_VER` en el Makefile). makerom 0.19 pierde el
  "minor" (`-minor` cae en otro campo y `-ver` lo borra: saldria 1.0.3), asi
  que `tools/set_cia_version.py` la escribe en la TMD y el ticket de la CIA.
- **Hashes de la Release:** `python tools/make_checksums.py` calcula el SHA-256
  de `baldi3ds.cia` y `baldi3ds.3dsx`, escribe `SHA256SUMS.txt` (se sube a la
  Release junto a ellos) y actualiza la tabla de la web (`docs/index.html`).
  La CIA no sale igual en cada compilación (makerom mete datos que cambian),
  así que hay que ejecutarlo con los archivos exactos que se suben, y no
  recompilar después. El `.3dsx` sí es reproducible.
- Para probar en Azahar sin instalar nada: `makerom -f cxi` con los mismos
  argumentos y abrir el `.cxi`.

Los glifos se generan desde `COMIC.ttf` con `tools/make_yctp_assets.ps1` y se
empaquetan en `gfx/yctp_ui.t3x`.

### Cambios tras la primera crítica (Megalist)

- **You Can Think Pad en las dos pantallas:** arriba, el YCTP antiguo
  (`YCTP.webp` en la raíz, el de `Old/YCTP.png`, sin la tapa del teclado)
  con el título azul del YCTP actual en lugar del morado con ™; por sus
  huecos se ven las marcas, el enunciado, Baldi y la respuesta. De su parte
  baja sale un cable que sigue en la pantalla baja (x = 200 arriba y 160
  abajo: en la consola las dos pantallas están centradas) hasta un panel
  verde con la textura de la tapa del YCTP actual y el teclado: teclas de
  44 px y OK de 104, en el orden del original. `tools/make_yctp_split.py`
  genera las dos imágenes (`gfx/yctp_bg.t3s`) y `include/yctp_layout.h`
  con los huecos; `hud.cpp` dibuja arriba (`HudRenderMathTop`) y abajo.
- **Pósteres a más resolución:** la escuela va en un único atlas de 1024x1024
  (el máximo de la GPU) y todo se reduce a 128 px. Los 21 pósteres (originales
  de 256) van ahora a 200x200 en su propio atlas (`gfx/posters.t3s`, RGB565,
  2 MB; a 256 solo cabrían 16), generado por `tools/make_poster_atlas.py`, que
  deja en `school_tex` una versión de 8x8 para no cambiar los índices. El
  atlas de la escuela baja así a 1024x512 (1 MB). En la escuela, la unidad de
  textura 1 lleva los pósteres y el alfa de cada vértice elige atlas (1 =
  escuela, 0 = póster; el alfa del material no se usaba): una sola llamada de
  dibujo, con la etapa 0 del texenv en `GPU_INTERPOLATE` y el color del
  material en la etapa 1 (el rojo de la final pasa a la 2). En total el juego
  usa 0,5 MB menos de memoria lineal que antes (escuela 1 MB + pósteres
  2 MB + YCTP 0,5 MB, frente a 2 + 2).
- **HUD como el original, repartido en las dos pantallas:** la barra de
  estamina y "YOU NEED REST!" van arriba en el centro de la pantalla alta
  (`HudRenderStamina`, StaminaSlider a escala 0.8). La pantalla baja tiene de
  fondo la pared de ladrillo blanco del colegio en mosaico
  (`tools/make_hud_assets.ps1`, antes la pizarra "wow"), el contador de
  cuadernos arriba a la izquierda, el inventario en la esquina superior
  derecha y el nombre del objeto debajo, en negro, alineado a la derecha
  como en el original (ItemText (-10, -65) 200x50) pero a 15 px (9 en el
  original a escala 0.5).

Los assets se regeneran en este orden (importante: `export_geometry.py` lee
`door_data.h` para dejar huecos en los muros donde hay puertas):

```powershell
python tools/export_doors.py                # desde port_3ds
powershell -ExecutionPolicy Bypass -File tools\make_door_textures.ps1
python tools/export_geometry.py
powershell -ExecutionPolicy Bypass -File tools\make_school_textures.ps1
python tools/make_poster_atlas.py         # posteres a 200x200 (despues del anterior)
python tools/make_yctp_split.py           # YCTP: aparato arriba, teclado abajo
python tools/export_billboards.py
powershell -ExecutionPolicy Bypass -File tools\make_school_textures.ps1 -Manifest billboard_textures.tsv
python tools/make_jumprope_assets.py
python tools/make_menu_assets.py
python tools/export_geometry.py --scene Secret
powershell -ExecutionPolicy Bypass -File tools\make_school_textures.ps1 -Manifest secret_textures.tsv
python tools/make_secret_assets.py
python tools/make_testroom_assets.py
python tools/make_yctp_baldi.py
python tools/make_audio.py
make -j1
```

(`-j1` si se acaban de regenerar cabeceras: con `-j2` a veces se compila un
`.cpp` antes de que exista el `.h` del atlas.)

`export_doors.py` lee los 15 `DoorScript` y los 8 `SwingingDoorScript` de
`School.unity`, extrae centro/orientación/materiales y escribe
`include/door_data.h` (108 quads: por cada estado, cerrado/abierto/bloqueado,
las **dos caras** `inside`/`outside` del `DoorScript`, cada una con su
material y su orientación; se dibujan con back-face culling, así que el
número y el pomo se ven igual por delante y por detrás, sin espejar),
`gfx/doors.t3s` y `tools/door_textures.tsv`. `make_door_textures.ps1` crea los
PNG en `gfx/school_tex/` y tex3ds genera `build/doors.t3x` (7 subtexturas).
`source/doors.cpp` mantiene el estado de cada puerta, las dibuja con el mismo
shader/atlas que la escuela justo después de `SchoolRender()` y resuelve la
colisión del jugador contra las puertas cerradas/bloqueadas (barrera 2D circular
de radio 1.2 u con 0.6 u de grosor). Si una puerta se cierra mientras el jugador
está en el hueco, sale por el lado por el que entró. Las puertas abiertas no
bloquean.

`export_geometry.py` lee `_MainTex`, `_Color`, `m_Scale` y `m_Offset` de cada
material, divide en teselas las repeticiones (`scale=2` → 4 subquads) y escribe
`include/school_geometry.h`, `include/collision_data.h`, `gfx/school.t3s` y
`tools/school_textures.tsv`. Dentro del mismo proceso llama a
`export_props.py`, que decodifica las mallas combinadas de `Assets/Mesh/*.asset`
(posición, normal, tangente, UV e índices), convierte cada par de triángulos en
un quad y aplica la matriz mundo de cada objeto. Los UV de cada vértice se
multiplican por el `scale/offset` del material y cada polígono se recorta en
las líneas enteras de UV (la madera `Desk` repite ×2), porque el atlas no
admite `GPU_REPEAT`. Así se generan **9.061 polígonos de props → 15.325 quads**
que comparten atlas y shader con la escuela (21.922 quads en total).

Ambos exportadores **ignoran los objetos inactivos** (`m_IsActive: 0` en el
propio objeto o en un padre) y los `MeshRenderer` desactivados: School.unity
conserva restos como `Old/PrototypeStuff/CafHallwayOld` (muros, suelos y 15
taquillas) que no existen en el juego. Las colisiones de props aceptan también
los duplicados con sufijo (`Locker (27)`, `Chair (3)`…).
`collision_data.h` contiene los **876 AABB en XZ** de los quads llamados `Wall`
más **472 AABB** de los `BoxCollider` de taquillas, mesas, sillas y expendedoras;
los dos muros que Unity dejaba cruzando huecos de puertas amarillas se descartan
usando `door_data.h`. `make_school_textures.ps1` reduce las imágenes a 128×128
(el `maxTextureSize` original), las aplana sobre blanco y tex3ds genera
`gfx/school_tex/*.png` → `build/school.t3x` (atlas de **39 subtexturas**,
1024×1024 RGBA5551). `source/walls.cpp` aplica esos AABB con el mismo radio de
jugador (1.2 u) y 0.5 u de grosor de muro/caja.

### Baldi (BaldiScript, TutorBaldi y game over)

- **Antes del modo spoop** solo se ve el **Baldi tutor** (`TutorBaldi`), quieto
  en (3,4; 10). Hace una vez el saludo `BaldiWave` (100 fotogramas, `Animator`
  a 0,5 → 3,3 s) y se queda en el último fotograma. El Baldi que persigue está
  inactivo hasta que fallas una pregunta (`ActivateSpoopMode`). Entonces el
  tutor desaparece y arranca `BaldiScript.Start()`: `timeToMove = 3` y
  `Wander()`.
- **IA** (`Game::UpdateBaldi` / `FixedBaldi`), copia de `BaldiScript`:
  - **movimiento a golpes de regla:** espera `timeToMove`; `Move()` avanza 10
    FixedUpdate (50 Hz) a velocidad 75 (15 u por golpe) y lanza la animación
    `Baldi_Slap` (5 fotogramas a 0,5 de velocidad);
  - **espera entre golpes:** `baldiWait − tempAnger`, con
    `baldiWait = −3·ira/(ira + 2/0,65) + 3`;
  - **visión:** raycast hacia el jugador en cada FixedUpdate (lo tapan muros y
    puertas cerradas o amarillas bloqueadas; los muebles no) → `TargetPlayer`;
  - **oído:** `Hear(pos, prioridad)` si no hay anti-oído y la prioridad es ≥ la
    actual;
  - **deambular:** si está parado y `coolDown < 0`, va a
    `newLocation[RoundToInt(Random.Range(0, 28))]`.
- **Navegación sin atravesar paredes** (`source/nav.cpp`): sustituye al grafo
  de 29 puntos con aristas rectas, que cruzaba muros.
  - Rejilla de 1×1 u con los muros y `BoxCollider` de muebles ampliados con
    el radio del `NavMeshAgent` (0,5). Las puertas amarillas solo bloquean con
    el cerrojo puesto (`obstacle`).
  - A* 8-conexo sin cortar esquinas, línea recta directa si hay visión, y
    ruta suavizada.
  - La búsqueda se reparte entre frames (4 000 nodos/frame, como
    `pathPending`).
  - Test nativo: 930 rutas entre todos los puntos del mapa, **ningún tramo
    cruza un muro** y la más larga termina en 17 frames.
  - Baldi abre las puertas normales al pasar (trigger de NPC).
- **Game over:** te atrapa a 2,5 u (trigger de Baldi r 0,5 + jugador r 2).
  1. La cámara se pone delante de él (`BaldiOffset` 0, 5, 2) con el cielo
     negro y el `farClipPlane` encogiendo 1 s.
  2. Una de las 5 pantallas de `GameOver.unity` durante 5 s (2 % la rara,
     que a los 5 s se agranda en rojo).
  3. Nueva partida.
- Recursos: `tools/make_baldi_assets.ps1` → `gfx/baldi.t3s` (bofetada),
  `gfx/baldi_wave.t3s` (saludo, a media resolución) y `gfx/gameover.t3s`.

### Audio

`tools/make_audio.py` toma solo los `AudioClip` que referencia el juego
(`School.unity`, `GameOver.unity` y los prefabs `MathGame`, `AlarmClockDrop` y
`BSODA_Spray`): 115 clips, también los de los NPC que aún no existen. Los
mezcla a mono, los baja a 22050 Hz como mucho y los guarda como PCM16 en
`romfs/audio/*.pcm` (cabecera `BBAU`, ~21,7 MB). Los ambientes de fondo y los
ruidos de la final (`Sounds/Ambiences`, `Sounds/FinalMode`) van a 11025 Hz,
porque son muy largos. Antes de escribir borra los `.pcm` viejos. Genera además
`include/audio_clips.h` (`enum ClipId` con `CLIP_<NOMBRE>`).

`source/audio.cpp` (`bb::Audio`) imita los `AudioSource` de Unity sobre NDSP:

- 24 voces (canales NDSP). Si no queda ninguna libre, se roba la no-bucle
  más antigua.
- `Play()` es 2D (`spatialBlend 0`). `Play3D()` atenúa por distancia a la
  cámara (`AudioListener`) con rolloff logarítmico (`min/d`) o lineal y panea
  según hacia dónde mira la cámara. `SetPosition()` mueve una fuente (el
  *slap* sigue a Baldi).
- Los clips se leen del romfs la primera vez que suenan y quedan en caché.
  `Preload()` adelanta la carga.
- **Memoria lineal:** tras cargar texturas y VBO solo quedan unos 14 MB libres
  (medido en Azahar), y los clips suman 21,7 MB.
  - Si un clip no cabe, se descartan los menos usados que no estén sonando
    hasta que quepa, dejando 512 KB de reserva.
  - Antes había un presupuesto fijo de 20 MB que nunca se alcanzaba: al
    llenarse la memoria real los clips nuevos dejaban de sonar. En la consola
    pasaba en partidas largas.
  - Probado con lastre dejando solo 5 MB libres: la música sigue sonando y la
    caché va liberando clips.

Para nuevos NPC o ítems: buscar sus `AudioSource` (volumen, min/max, rolloff,
2D/3D) en la escena y llamar a `Audio::Play`/`Play3D` donde el script
original hace `Play()`/`PlayOneShot()`. Si el clip no está en
`audio_clips.h`, añadir su prefab a `SOURCES` en `make_audio.py`.

Sonidos ya enganchados (con los parámetros de la escena):

| Origen | Sonido |
|---|---|
| `GameControllerScript` | `mus_School` 2D 0,7 en bucle; `mus_Learn` en el YCTP (si no es spoop); `mus_hang` al pasar a spoop (corta las otras); `BAL_AllNotebooks` 0,8 con 7 cuadernos; `BAL_Screech` cada frame en el game over |
| `TutorBaldi` | `BAL_Hi` al empezar (log 20..100), se corta al abrir el YCTP; `BAL_GetPrize` con el primer cuaderno |
| `BaldiScript` | `BAL_Slap` en cada `Move()` (lineal 5..200) |
| `MathGameScript` | cola de voz: intro y *how to* (1er cuaderno), problema, números, más/menos, igual; chillidos en los imposibles; felicitación al acertar; calla en spoop |
| `DoorScript` | `door_open` / `door_close` (log 5..125), también cuando abre Baldi; WD-NoSquee los silencia |
| `SwingingDoorScript` | `swingdoor_open` al cruzar (jugador con 2+ cuadernos, o Baldi) |
| `NeedMoreScript` | `BAL_Door` 2D al llegar a una puerta amarilla con menos de 2 cuadernos |
| `AmbienceScript` | 1/50 al elegir destino (Baldi o teletransporte): fret, dulcimer, noise, creepy sound o tone (lineal 1..200) |
| Escena | `ambience` del comedor (lineal 49,5..50) y `Buzz` en bucle en (-25, 195) (lineal 10..50) |
| Ítems | `soda_spray` (BSODA), `can_spray` (WD-NoSquee), `Teleport` en cada salto, `AntiHearing` en cinta/teléfono (log 10..500), `clocktick` en bucle y `bell` del despertador (log 50..500) |
| `NotebookScript` | `respawn` al reaparecer (modo endless, log 10..500) |
| `GameOverScript` | `ohno` con la imagen rara |

### Bully (BullyScript, 'Its a Bully')

`source/bully.cpp` reproduce `BullyScript.cs`:

- El objeto está desactivado hasta el modo spoop. Entonces espera
  `Random.Range(60, 120)` s.
- Aparece en un punto de pasillo (`GetNewTargetHallway`: `newLocation[0..15]`,
  que también dispara el `AmbienceScript`) a 5 de altura. Repite el sorteo si
  queda a menos de 20 del jugador.
- Si ve al jugador (sin muros ni puertas cerradas en medio, a ≤ 30) suelta una
  burla una sola vez (`B_TakeCandy` / `B_GiveGreat`) y su culpa queda en 10 s.
  Con esa culpa, si el director le ve, va a por él.
- **Trigger** 10×10 (`OnTriggerEnter` del jugador):
  - Sin ítems: `B_NoItems` y se queda.
  - Con ítems: quita uno al azar (`LoseItem`), dice `B_TakeThat` /
    `B_Donation` y se va con otra espera de 60..120 s.
- **BullyBlocker:** caja sólida de 8,1×8,1 que el jugador no atraviesa (el
  NavMesh de Baldi no la ve). Sin ítems te corta el pasillo.
- Se va solo si lleva 180 s en el mapa y el jugador está a ≥ 120.
- Audio 3D lineal 1..100. Sprite `bully_final.png` (256 px a escala 4, es
  decir 10,24 u) en el atlas de billboards (`kBullyTex`, `kBullyHalf` en
  `item_data.h`).

### Arts and Crafters (CraftersScript)

`source/crafters.cpp` reproduce `CraftersScript.cs` y `CraftersTriggerScript.cs`:

- Se activa con el modo spoop en (-5, 300), quieto y con el sprite oculto.
- **8 CraftersTrigger** (cajas en el suelo; datos en `item_data.h`): al entrar
  el jugador lo mandan a `goTarget`; al salir, a `fleeTarget` y se deja ver
  3 s (`forceShowTime`). Se mueve con el NavMesh a 30 u/s.
- **Solo se deja ver** cerca de su destino (≤ 20) y con el jugador a ≥ 60, o
  mientras huye.
- **Con 7 cuadernos:** si le ves (raycast sin muros ni puertas, sprite
  visible y dentro del campo de visión de la cámara, como
  `renderer.isVisible`), se enfada en 1 s:
  - Cambia a `Crafters_Ohno` y suena `CFT_Intro` y luego `CFT_Loop`.
  - Te persigue acelerando 60 u/s².
  - Al tocarte te lleva a `Player_WarpPoint` (5, 80), lleva a Baldi a
    `Baldi_WarpPoint` (5, 125) y desaparece para siempre.
- El BSODA también lo empuja (`BsodaEffectScript`). Abre las puertas al pasar
  como Baldi (`Doors::SetNpc`).
- Audio 3D lineal 20..600.
- `NavGrid` admite ahora varios agentes: si otro tiene un A* a medias, la
  petición espera en cola (o se resuelve al momento si hay línea recta).

### Gotta Sweep (SweepScript)

`source/sweep.cpp` reproduce `SweepScript.cs`:

- Se activa con el modo spoop en su armario (80, 35). Espera
  `Random.Range(120, 180)` s.
- **Ronda:** suena `GS_Intro` y recorre puntos de pasillo
  (`GetNewTargetHallway`, que también dispara el `AmbienceScript`) a 50 u/s.
  Elige otro cada vez que se para (con 1 s de `coolDown`). Al llegar a 5
  vuelve a casa y espera otra vez (como en el original, la quinta ronda se
  sustituye en el acto por la vuelta).
- **Trigger** (cápsula r 6):
  - Al entrar el jugador, Baldi o el calcetín suena `GS_GottaSweep`.
  - **Jugador** (`PlayerScript.sweeping`): se mueve con la velocidad del
    Sweep más el 30 % de la suya, y correr no da culpa. Las botas lo anulan.
  - **Baldi y el calcetín** (`BsodaEffectScript`): velocidad = la del Sweep
    más `forward * speed * 0.1`. A Baldi le anula el golpe de regla, como el
    BSODA.
- Abre puertas al pasar. Audio 3D logarítmico 25..500.
- `export_billboards.py` cambia los espacios de los nombres de textura por
  `_` (tex3ds no los admite en el `.t3s`).

### Playtime (PlaytimeScript + JumpRopeScript)

`source/playtime.cpp` reproduce `PlaytimeScript.cs`, `JumpRopeScript.cs` y el
salto de `CameraScript.cs`:

- Se activa con el modo spoop en (-105, 143.3). Lleva `mus_Playtime` en bucle
  (3D lineal 10..70) y su voz es 3D lineal 1..80.
- **Deambula** por los pasillos a 15 u/s (`GetNewTargetHallway` + ambiente).
  Si no está hablando dice al azar la risa o "Wanna play?".
- **Persigue** a 20 u/s si ve al jugador a ≤ 80 sin muros ni puertas en
  medio y sin `playCool`. La primera vez dice "Let's play!".
- **Comba:** al tocar al jugador (cápsula r 2) empieza el minijuego. Ella se
  aparta 10 unidades hacia atrás. Mientras dura, `playCool` se mantiene en
  15 s. Al acabar le quedan 15 s sin volver a jugar.
  - El jugador no puede moverse ni mirar atrás, pero sí girar. **A** (mantenido)
    salta con la cámara (`initVelocity` 5, `gravity` 10).
  - "Ready? Go!". Tras 1 s pasa la cuerda (`JumpRope.anim`, 1 s). Si al
    pasar la cámara está a > 0.2 de altura, ella cuenta el salto ("One!"…).
    Si no, "Oops!", vuelta a 0 y 2 s de espera. A los 5 saltos, "Congrats" y
    se acaba.
  - Si algo mueve al jugador ≥ 1 unidad (el Sweep, el calcetín, el
    teletransportador…) la comba se corta sin más.
  - Las **tijeras** cortan la comba y Playtime se pone triste
    (`PlaytimeSad`, "Sad") hasta que acaba su `playCool`.
- El BSODA y el Sweep también la empujan (`BsodaEffectScript`). El Sweep
  dice su frase al tocarla. Abre puertas al pasar.
- **Recursos:**
  - Sprite animado: `Playtime.anim`, 7 claves cada 1/12 s, en el atlas de
    billboards.
  - Cuerda: `tools/make_jumprope_assets.py` reduce los 15 fotogramas de
    640x480 a la mitad, los recorta y los pone en `gfx/jumprope.t3s`
    (rgba4).
  - Pantalla: se pinta en la pantalla alta igual que el canvas de 800x600,
    con la cuerda recortada 30 px arriba y abajo, "Time to jump rope!" y la
    cuenta "n/5".

### 1st Prize (FirstPrizeScript + FirstPrizeSpriteScript)

`source/prize.cpp` reproduce `FirstPrizeScript.cs`, `FirstPrizeSpriteScript.cs`
y el abrazo de `PlayerScript`:

- Se activa con el modo spoop en (-65, 195). Su motor (`1PR_Motor`, bucle 3D
  lineal 1..80) sube de tono con la velocidad (`pitch = v + 1`, máximo 3).
  Las voces son 3D lineal 5..120.
- **Física del `NavMeshAgent`:**
  - La velocidad se acerca a la deseada a 10 u/s² (`acceleration`), así que
    arranca despacio, derrapa y se pasa de las esquinas.
  - Si el siguiente punto de la ruta está a más de 5° de su frente, el
    script pone `speed` a 0 y gira a 15°/s. Si no, lo encara y va a
    `currentSpeed`.
  - Con `autoBraking` frena para parar en el destino (se desactiva 1 s
    tras abrazar).
  - Sin ruta mira hacia `atan2(0, 0) = 0`, como en el original.
  - Resbala por el borde del NavMesh y, si se sale de la ruta, la
    recalcula.
- **Deambula** a 5 u/s. Al pedir destino hay 1/18 de probabilidad de una
  frase al azar.
- **Persigue** a 100 u/s si ve al jugador, a cualquier distancia, sin muros
  ni puertas en medio. Dice "I'm coming"/"I see you" al verle y "I have
  lost"/"Oh no" al perderle.
- **Abrazo:**
  - Su trigger es una caja de 5×5 que gira con él.
  - Al entrar el jugador dice "I hug you"/"Marry me". Si va a más de 5 u/s
    activa `hugging`.
  - Al jugador le coloca en `pos + round(forward) * 3 + v * 1.2 * dt`, por
    pasos cortos que chocan con los muros, como `cc.Move`. No puede moverse
    y correr no le da culpa.
  - Las botas y el Sweep mandan sobre el abrazo.
- **Tijeras** (`GoCrazy`): el rayo del centro de la cámara contra su caja,
  sin muro delante. Gira a 180°/s durante 15 s con el motor parado.
- El BSODA y el Sweep le empujan (`BsodaEffectScript` fija su
  `agent.velocity`). El Sweep dice su frase al tocarle. Abre puertas.
- **Sprites:** 16, cada 22,5°. Índice = `round((atan2(cam - cuerpo) +
  yaw) / 22.5)`. No hay animación de ruedas.
- `Audio::SetPitch` es nuevo (cambia el `rate` del canal NDSP).

### Principal of the Thing (PrincipalScript)

`source/principal.cpp` reproduce `PrincipalScript.cs`, su `AudioQueueScript` y
las partes de `PlayerScript` que le sirven.

- **Activación:** se activa con el modo spoop en su despacho (10, 170) y va a
  30 u/s. Su voz es 3D lineal 25..410; el silbato va por otra fuente,
  logarítmica 20..150.
- **Deambula** por los 29 puntos (`GetNewTarget`, también aulas). Al pedir
  destino tiene un 10 % de probabilidad de tocar el silbato.
- **Culpa del jugador** (`guilt`, que baja 1 por segundo):
  - "running": correr moviéndose (0,1 s);
  - "drink": beber BSODA (1 s);
  - "faculty": estar en una de las 5 zonas de profesores
    (`FacultyTrigger`, 1 s);
  - "escape": salir del despacho (`Office Trigger`) con la puerta aún
    bloqueada; dura lo que le queda al bloqueo.
- **Te pilla:** si te ve, sin límite de distancia y sin muros ni puertas
  cerradas en medio, con culpa durante 0,5 s y él fuera de su despacho:
  - Se enfada y te persigue.
  - Dice la regla rota: "No running in the halls", "No drinking", "No
    faculty only rooms" o "No escaping detention".
- **Detención** (al tocarte enfadado):
  - Te lleva a (10, 160) y él vuelve a (10, 170).
  - Dice "delay" + "15/30/45/60/99 seconds" + "detention for you" + una
    regañina al azar.
  - Bloquea la puerta del despacho (`_DoorOut`) 15/30/45/60/99 s según el
    número de detenciones.
  - Baldi lo oye con prioridad 8.
  - Se queda quieto 5 s y luego vuelve a deambular.
  - `principalBugFixer = 0` anula el abrazo de 1st Prize hasta entonces.
- **Texto en el HUD** (`DetentionTextScript`): en rojo en la pantalla alta,
  "You have detention! N seconds remain!".
- **Bully:** si ve al Bully con culpa va a por él ("No bullying in the
  halls"), y al tocarle el Bully se va (`BullyScript.Reset`).
- **Empujones:** el BSODA y el Sweep le empujan, y el Sweep dice su frase al
  tocarle. Abre las puertas al pasar.
- **Puertas normales bloqueadas:** no cortan el NavMesh. En el original solo
  las amarillas tienen `NavMeshObstacle`: el director sale del despacho
  aunque la puerta siga bloqueada para el jugador.
- `export_billboards.py` exporta su sprite (`Principal.png`), el despacho,
  las zonas de profesores, la puerta del despacho y los `WarpPoint` de la
  detención.

### Aviso y menú principal (Warning.unity y MainMenu.unity)

`source/menu.cpp` reproduce las dos escenas. La pantalla de cada canvas va
arriba y sus botones abajo. Los fondos son los de cada canvas en las dos
pantallas: blancos, salvo el aviso y Credits, que son negros (Credits usa
`Back_White`).

- **Aviso** (`WarningScreenScript`): el aviso original de mystman12,
  `WarningScreen.png` ("WARNING! … YOU HAVE BEEN WARNED"), sobre negro.
  `Warning.unity` del decompilado muestra en su lugar `OpenSourceAgreement.png`,
  el aviso de los autores del decompilado; se usa el original.
  - Aparece en cuanto hay gráficos y, mientras se ve, se carga el resto
    (escuela, puertas, sprites, HUD).
  - Después cualquier botón o toque pasa al menú.
- **MainMenu:** el título arriba; abajo START, MENU y la X de salir
  (`Application.Quit`). Al entrar suenan `mus_Intro` y `BAL_MainMenu`, los
  dos `AudioSource` con `PlayOnAwake`.
- **PlayMenu** (START): abajo los iconos Story y Endless y BACK. Arriba los
  textos de cada modo, con el récord de Endless (`HighBooks`). El modo
  seleccionado se subraya (`TextUnderliner`).
  - Al elegir modo sale la `LoadScreen` (cabeza y "LOAD") y empieza la
    partida con ese modo.
- **MenuMenu** (MENU): How to play (`Story_0.png` arriba), Options, Credits
  (`Credits_0.png` sobre negro) y BACK, con los destinos de los `onClick`
  originales.
- **Options:** solo lo que tiene sentido en la 3DS:
  - *Turn Sensitivity* (`TurnSlider` 0,1..10, por defecto 2): escala el giro
    respecto a 2.
  - *Analog Movement* (`sensitivityActive`, activado por defecto): andando, la
    velocidad sigue la inclinación del circle pad. Desactivado, siempre la
    completa.
  - Rumble no se incluye: la 3DS no vibra.
- **Secciones (cambio del port):** en Menu, How to play, Options, Controls y
  Credits la pantalla alta muestra solo el nombre de la sección en grande
  (pixelado como el resto del juego: COMIC sin suavizado a 1/3 y ampliado x3) y
  la baja todo su contenido (How to play: `Story_0` entera con el Back encima,
  como en su canvas). MainMenu sigue con la portada arriba.
- **Controls (pantalla nueva del port):** botón CONTROLS en Menu, entre
  Options y Credits (los botones pasan de ir cada 50 px a cada 40). Dos
  páginas solo de consulta con los botones de la 3DS: en el colegio, y
  cuaderno/pausa/menús/New 3DS. No se pueden cambiar.
- **Credits rehecho:** el texto de `Credits_0.png` reescrito con COMIC.ttf
  para que se lea en la pantalla baja (blanco sobre negro, como el título
  CREDITS de la pantalla alta; con su
  "orignally"), y una segunda página con los créditos del port (incluido el
  modelo 3D del banner, que su licencia CC-BY obliga a acreditar).
- Páginas: D-pad ←/→ o L/R, tocar las flechas `<` `>` o el cursor encima y A.
  Arriba, bajo el título, la página actual (1/2).
- Todo eso lo genera `tools/make_menu_pages.py` (títulos, páginas y el botón
  CONTROLS imitando a `Credits.png`: COMIC a 30 px, y el `_Selected`
  subrayado). Atlas `menu_pages.t3s` en `l4` (gris, 512 KB). Hay que
  ejecutarlo antes de `make_menu_assets.py`, que mete el botón en `menu_ui`.
- **Manejo:** como en el PC, con ratón o con mando:
  - **Táctil:** toca un botón para pulsarlo, o arrastra la barra del
    deslizador.
  - **Cursor** (`PlayerSettings.defaultCursor`: la mano de Baldi,
    `CursorSprite.png` con el punto activo en 10,2):
    - El **circle pad** lo mueve por la pantalla baja; cuanto más inclinado,
      más rápido (hasta 240 px/s).
    - Lo que tiene debajo se resalta, como al pasar el ratón: sprite
      `_Selected`, texto subrayado o cabeza animada en la pausa.
    - **A** hace clic; mantenido sobre la barra de Options arrastra el
      deslizador.
  - **D-pad + A:** selección de botones como con mando en Unity. El D-pad
    oculta el cursor (`UIController` hace lo mismo al pasar del ratón al
    mando), y el circle pad lo vuelve a mostrar donde estaba.
  - **B** = BACK.
- **PlayerPrefs:** `sdmc:/3ds/baldi3ds/settings.txt` guarda `turn`,
  `analog` y `highbooks`.
  - Las opciones se guardan al salir de Options.
  - El récord de Endless se guarda al pasar al game over (`GameControllerScript`).
- **Menú de pausa** (`PauseMenu` de School.unity, `GameControllerScript.PauseGame`):
  - **START** pausa o reanuda la partida, salvo en el YCTP y en el game over.
    Como `Time.timeScale = 0`, todo se congela pero el audio sigue sonando.
  - Arriba, "GAME PAUSE" (el texto del original) sobre la escena congelada.
  - Abajo, sobre la pared de ladrillo blanco del colegio (`WhiteBrickWall`
    en mosaico, para distinguirla de la pizarra del HUD), "ARE YOU SURE YOU
    WANT TO QUIT?" y las dos cabezas de Baldi:
    - la que asiente es YES (`ExitGame`: vuelta a MainMenu);
    - la que niega es NO (`UnpauseGame`).
    - Se eligen con el táctil, con el cursor (circle pad + A) o con D-pad
      ←/→ + A (empieza seleccionado NO).
    - Las teclas Y/N del original son aquí **Y** = YES y **B** = NO.
  - La cabeza seleccionada se anima en bucle (`Bald_Nod` / `Baldi_Shake`,
    estado Highlighted de su Animator); la otra queda en su primer
    fotograma.
  - Las animaciones van en `gfx/pause_heads.t3s`: 24 de los 48 fotogramas
    de cada una, al 75 %.
- **Fin del game over** (`GameOverScript`): a los 5 s vuelve a MainMenu. La
  imagen rara cierra el juego a los 10 s, como el original.
- **Recursos:** `tools/make_menu_assets.py` genera:
  - `gfx/menu_top.t3s` (rgb565): las imágenes de 640x480 a 320x240, enteras
    en la pantalla alta;
  - `gfx/menu_ui.t3s` (rgba4): botones recortados a su contenido;
  - `include/menu_data.h`: los recortes.
- `make_audio.py` lee también `MainMenu.unity` (`mus_Intro` y
  `BAL_MainMenu`).

### Salidas (EntranceScript y NearExitTriggerScript)

Cada una de las 4 salidas (`entrance_0..3`: South, West, North, East) es un
tramo de pasillo con:

- suelo, techo y muros;
- la puerta amarilla fija del fondo (`EntranceDoor`: un quad con el material
  `SwingDoor0` y sin script, así que nunca se abre ni lleva candado);
- los muros `WallEntrance`, guardados 10 u por encima del techo;
- el cartel EXIT, las plantas y la hierba y la valla de fuera.

`EntranceScript.Lower()`/`Raise()` mueven todo el tramo 10 u en Y:

- **Al empezar:** subidas. El jugador aparece dentro de la salida sur, con
  la puerta a la espalda.
- **Modo spoop** (al fallar el YCTP): `Lower()` en las cuatro. Los
  `WallEntrance` tapan la boca y el resto, cartel incluido, queda bajo el
  suelo.
- **Final (7 cuadernos):** `Raise()` en las cuatro.
- **`NearExitTriggerScript`:** en la final, con menos de 3 salidas
  alcanzadas, al entrar en él suma `ExitReached()`, baja esa salida y Baldi
  lo oye (prioridad 8). Como `finaleMode` está activo, `Lower()` pone en el
  muro el póster del mapa de esa salida ("You are here").
- **`GameControllerScript.ExitReached`**, efectos de cada salida alcanzada:
  1. `RenderSettings.ambientLight = Color.red`. Escuela, props y puertas usan
     `Legacy Shaders/Diffuse` y la escena no tiene luces, así que solo
     conservan el canal rojo. En el port es una etapa más del texenv:
     anterior × rojo. Los sprites (`Sprites-Default`) y el cielo no cambian.
     Además suena `MEC_SLINGSHOT` (0,8) y en bucle `quiet noise loop`.
  2. `audioDevice.volume = 0.8` y en bucle `LoudNoiseIntroLoop`.
  3. `Loud noise 3` una vez y, cuando acaba, `Loud noise 3_Loop` en bucle
     (el `Update` de `GameControllerScript`).
- **`ExitTriggerScript`** (franja junto a la puerta del fondo; baja con su
  salida, así que solo cuenta la cuarta, que sigue abierta): con 7
  cuadernos carga Results.
  - **Results:** `win.png` ("CONGRATULATIONS!!!! YOU WON!") sobre blanco y
    `great.wav`. A los 10 s `YouWonScript` cierra el juego
    (`Application.Quit`).
  - Con los 7 cuadernos fallados carga Secret (ver "Final secreto").

Detalles del port:

- `export_geometry.py` exporta estas piezas aparte:
  - `kEntranceQuads`, con rangos por salida para el muro normal y el del
    mapa;
  - `kEntranceBoxes`: muros sólidos con su altura;
  - `kNearExits`.
- `main.cpp` dibuja cada tramo con su desplazamiento. `Walls` solo choca con
  los muros cuyo centro desplazado queda entre el suelo y el techo.
- El NavMesh no cambia al bajarlas: en el original los agentes no chocan con
  colliders.
- `export_billboards.py` marca los sprites de cada salida para moverlos con
  ella.
- `kExitTriggers` (también de `export_geometry.py`) son las franjas del
  `ExitTriggerScript`. `make_audio.py` lee `Results.unity` (`great.wav`) y
  `make_menu_assets.py` añade `win.png` a `menu_top`.

### Final secreto (Secret.unity)

`source/secret.cpp` (`SecretLevel`) carga el nivel aparte que el original
abre al llegar a la salida con los 7 cuadernos fallados.

- **El nivel:** un pasillo, una puerta "Baldi's Office" (`DoorScript`: A a
  menos de 15, 3 s abierta, `door_open`/`door_close`) y una sala con un
  pupitre, una silla, un plátano, la pizarra de Baldi (`ChalkWall`), un
  Baldi quieto y "filename2".
  - Empiezas en (5, 60) mirando al sur, de espaldas a la sala, como en el
    original. Delante tienes la foto falsa, `Wall (2)` con
    `secretwall.png`: "You Won! There's room for improvement though... Go
    see Baldi in his office for some tips!".
  - En Unity su fondo, (249,250,243) × `_Color` 0.96, da (239,240,233), el
    mismo color que los paneles lisos de `White.mat`, así que la foto se
    funde con la pared. Para conservarlo:
    - El atlas `secret.t3s` va en RGB8; el RGBA5551 del colegio cambiaba el
      tono.
    - `make_school_textures.ps1` reduce con bordes `TileFlipXY`; antes, GDI
      dejaba un marco claro.
    - `secret.cpp` mete las UV medio texel hacia dentro, para que el filtro
      no mezcle el texel vecino del atlas.
  - La puerta abierta sale "buggeada", como en el original: `BaldiDoorOpen`
    usa `Legacy Shaders/Diffuse` (opaco) con una textura con alfa. Unity
    ignora el alfa y pinta el RGB que hay debajo: ladrillos alrededor de la
    hoja y un blanco borroso en el hueco. En el manifiesto va como `raw`:
    `make_school_textures.ps1` pone el alfa a 255 conservando ese RGB. Las
    dos caras llevan la textura tal cual.
  - Encima de la puerta hay dos techos con la malla `Plane` de Unity
    (`fileID 10209`, 10×10 celdas) en el mismo sitio y girados 90° entre sí:
    en el original se pelean por la profundidad (z-fighting) y se ven las dos
    texturas mezcladas. `export_geometry.py` exporta los `Plane` como rejilla
    y desplaza sus vértices interiores unas milésimas, distinto en cada
    plano, para que se crucen a trozos también en la 3DS. Con un test de
    profundidad estricto ganaría siempre el primero.
  - El Baldi no se mueve: su `BaldiScript` no tiene `wanderer`.
  - Su padre está girado y escalado 3×5×23. `Billboard.cs` gira el sprite
    hacia la cámara, pero Unity aplica la escala del padre sobre esa
    rotación, así que sale torcido y cambia según desde dónde se mire.
    `make_secret_assets.py` exporta K = matriz del padre × inv(rotación del
    padre), y el port dibuja cada esquina como centro + K × Rcámara ×
    (u, v, 0).
  - Muchos objetos del nivel se llaman `Wall (1)` o `Wall (2)` (duplicados
    de Unity). `export_geometry.py` quita ese sufijo; al colegio no le
    afecta, porque no tiene ninguno.
- **filename2:** su trigger (cápsula r 30) lanza `recording.wav`
  (logarítmico 10..500) al entrar.
  - Suena dos veces a la vez: el objeto y su sprite llevan cada uno
    `Script.cs` con su `AudioSource`.
  - Cuando acaba (144 s), `Application.Quit`.
- **Lo que no hay:**
  - HUD en pantalla: el canvas del nivel está en el mundo, en el origen, y
    no se ve. La pantalla baja queda en negro.
  - Música: `schoolMusic` es una fuente con volumen 0.
  - El canvas `Debugger` está desactivado.
  - La pausa (START) funciona igual.
- **Geometría:** `export_geometry.py --scene Secret` genera
  `secret_geometry.h`, `secret_collision.h` y `gfx/secret.t3s`. Los
  símbolos llevan el prefijo `kSecret…` y las texturas `sc_…`. También
  exporta las caras de su puerta, cerrada y abierta.
  - `Walls::SetSecretLevel()` cambia los muros activos y añade la barrera de
    la puerta mientras está cerrada.
  - `tools/make_secret_assets.py` genera los tres sprites y
    `secret_data.h` (posiciones, el jugador, el trigger).
  - `make_audio.py` lee también `Secret.unity` (`recording.wav`).

### Baldi del YCTP (BaldiFeed.controller)

El Animator va en tiempo sin escalar, así que se mueve aunque el juego esté
parado durante el YCTP.

- **Baldi_Idle** (`Bald_Frown0000`) mientras no habla.
- **Baldi_Talk** mientras suena su voz: `talking = baldiAudio.isPlaying`.
  Son 24 fotogramas a 60 fps en bucle.
- **Baldi_Frown** al primer fallo: el trigger `angry`, solo fuera del modo
  spoop. Son 71 fotogramas a velocidad 0.5 (2,4 s); se queda en el último y
  de ahí ya no sale.
- En los YCTP siguientes (ya en modo spoop), `Start()` lo saca de la
  pantalla, así que su recuadro queda en negro.

`tools/make_yctp_baldi.py` genera los 96 fotogramas a 48×48 (en pantalla mide
44×44) en `gfx/yctp_baldi.t3s`.

### Códigos secretos del YCTP (MathGameScript)

Se escriben como respuesta y se confirman con OK. El texto se queda fijo en la
pizarra durante el resto del YCTP, como hace `CheatText`, y la respuesta se
corrige como cualquier otra (normalmente cuenta como fallo).

- **53045009** ("USE THESE TO STICK TO THE CEILING!"): `Fliparoo()`.
  - El jugador pasa a height 6 con la cámara girada 180° en Z. Los ojos
    siguen a 5, así que la escuela se ve boca abajo.
  - Se invierten el giro (flipaturn) y el desplazamiento lateral, y también
    los canales del audio.
  - Las distancias 3D que usan la altura del jugador salen de
    `Game::PlayerY()`.
- **31718** ("THIS IS WHERE IT ALL BEGAN"): carga `TestRoom.unity`. Lo
  generan `tools/make_testroom_assets.py` y `source/testroom.cpp`.
  - La sala usa la textura TITLE_BG ("Place the holder") y tiene dos caras
    PlaceFace. Una persigue al jugador (AgentTest) si lo ve.
  - El jugador usa `PlayerMovement`: anda a 10, corre a 16 y tiene su
    propia estamina.
  - No hay interfaz. Test.wav suena al azar (1 de cada 98 veces que el
    enemigo vuelve al Cube).
  - La pausa (START) es un añadido del port: el original no tenía forma de
    salir.
  - El giro usa la misma velocidad que en la escuela. En el original
    `PlayerMovement` multiplica el ratón por deltaTime y gira muchísimo más
    lento.

### Sprites decorativos (billboards)

`tools/export_billboards.py` lee los `SpriteRenderer` con `Billboard.cs` de
`School.unity`. Escribe `include/billboard_data.h` (85 sprites: plantas,
globos, libretas, lápices, papeles, bandejas de comida y carteles de salida),
`gfx/billboards.t3s` y `tools/billboard_textures.tsv`. El tamaño es
`m_Size × escala del mundo` (pivot centrado). Quedan fuera los NPC, cuadernos,
ítems, teléfono y radiocasete: son usables y los llevará su propio módulo.
Las texturas se generan con alfa recortado:

```powershell
python tools/export_billboards.py
powershell -ExecutionPolicy Bypass -File tools\make_school_textures.ps1 -Manifest billboard_textures.tsv
```

`source/billboards.cpp` reproduce `Billboard.cs`
(`LookAt(pos + camRot * forward)`): cada frame rehace los quads paralelos al
plano de la cámara (eje derecha de la cámara + Y). Así siguen la mirada como
en el original. Se dibujan con el shader de la escuela, alpha test y sin
culling. Baldi usa el mismo tipo de billboard y ahora tiene su altura real
(~8 unidades: `BaldiSprite` escala 2 dentro de `Baldi` escala 1.6, sprites de
106×256 px a 100 px/unidad).

### Transparencias, exterior y cielo

- Los materiales **Standard Cutout** de Unity (`_ALPHATEST_ON`, `_Cutoff 0.5`):
  `Window`, `fence`, puertas abiertas (`Door_80`, `FacultyDoor_80`) y puertas
  amarillas. `export_geometry.py` marca su textura como `cutout` en
  `school_textures.tsv`; `make_school_textures.ps1` y
  `make_door_textures.ps1` las guardan con alfa 0/255 (RGBA5551) en vez de
  aplanarlas sobre blanco. La escuela y las puertas se dibujan con
  `C3D_AlphaTest(true, GPU_GREATER, 0x7F)` y el alfa sale solo de la
  textura. Las texturas opacas tienen alfa 1, así que no cambian.
- El exterior (`Grass` ×80 y `Fence` ×60, quads builtin) se exporta igual que
  los muros, porque se ve por las ventanas y las salidas.
- **Skybox**: `RenderSettings.m_SkyboxMaterial` es un *Skybox/6 Sided*
  (`sky_0/90/180/270/UP/DOWN.png`). Se exporta como `kSkyQuads` (cubo unidad)
  en `school_geometry.h` y comparte VBO y atlas. `SchoolRender()` lo dibuja
  primero, con solo la rotación de la cámara y sin test ni escritura de
  profundidad.
- ⚠️ No indexar los arrays de geometría con un desplazamiento combinado
  (`kSkyQuads[q - kSchoolQuads_count]`): GCC emite un puntero literal por
  debajo de la base del 3DSX y Azahar falla con *Failed to load ROM*.
- El Makefile solo reconstruye un `.t3x` si cambia su `.t3s`. Si regeneras
  los PNG de las puertas sin tocar `doors.t3s`, actualiza su fecha (o borra
  `build/doors.t3x`) para que se vuelva a empaquetar.

### Notas de render (ya resueltas)

- **No llamar a `gfxFlushBuffers()`/`gfxSwapBuffers()`** cuando se usa un
  `C3D_RenderTarget` propio: pisan la transferencia al LCD y la pantalla queda negra.
- PICA200 usa **profundidad invertida**: `C3D_DepthTest(true, GPU_GREATER, ...)`
  con el depth buffer limpiado a 0. Comprobado: con `GPU_LESS` y limpieza a
  `0xFFFFFF` la valla del exterior se pinta por encima de los muros.
- **Back-face culling** (`GPU_CULL_BACK_CCW`) en la escuela, como en Unity: cada
  muro entre dos zonas son dos quads espalda con espalda en el mismo plano
  (pared normal/oscura, póster/ladrillo…) y sin culling parpadeaban.
  `export_geometry.py` orienta todas las caras con el mismo convenio (frontal
  hacia `-cross(p1-p0, p2-p0)`): invierte los quads con escala negativa
  (techos con `scale.x = -10`) y ordena los polígonos de props según la
  normal de la malla. Las puertas usan el mismo culling con sus dos caras;
  el cielo y Baldi se dibujan sin culling.
  También se eliminan los quads duplicados exactos (72) que trae la escena.
  Quedan pequeños solapes coplanares dentro de las mallas de sillas y bancos
  del comedor; vienen así en el original.
- El texcombiner es estado global: `BaldiRender()` deja `TEXTURE0 * PRIMARY`, y
  `SchoolRender()` debe religar el atlas y volver a poner `GPU_MODULATE`; si se
  deja en `GPU_REPLACE` con `PRIMARY_COLOR`, la escuela sale plana y sin textura.
- Con varios shaders hay que religar el programa **y** el `AttrInfo`/`BufInfo` en
  cada `Render()`; si no, el segundo dibujo usa el layout del primero. El VBO de
  la escuela es `pos, color, uv` y usa permutación `0x210`; cambiar ese orden
  deja la pantalla alta negra aunque el atlas se haya cargado bien.
- Los PNG de sprites tienen el personaje en una esquina y los píxeles
  transparentes guardan colores de degradado. `tools/crop_sprite.py` recorta a la
  bbox alfa y pone RGB=0 en el padding antes de pasarlos a `tex3ds`.
- Las UV de un `.t3x` no son 0..1: usar siempre `Tex3DS_SubTexture*()` (respeta
  la rotación de la región del atlas).

Desde **MSYS2** (menú de inicio → devkitPro → MSYS2) es más simple:

```bash
cd /ruta/al/proyecto/port_3ds
make -j2
```

## Probar en Azahar

Azahar 2127.0 instalado: `C:\Program Files\Azahar\azahar.exe`

- Arranca Azahar y haz **File → Load File...** (o arrastra el archivo).
- Selecciona `port_3ds\baldi3ds.3dsx`.
- **Audio:** NDSP (libctru 2.7.1) solo arranca si existe
  `sdmc:/3ds/dspfirm.cdc`; sin él el juego funciona en silencio. Azahar emula
  el DSP en HLE y no usa su contenido, así que en
  `%APPDATA%\Azahar\sdmc\3ds\dspfirm.cdc` hay un archivo provisional de 1 KB.
  En una 3DS real hay que volcar el firmware de verdad con **DSP1**.
- Con Azahar 2126.2 el juego con audio bajaba a ~10 FPS; con 2127.0 va a 60.

## Controles de la prueba

| Tecla | Acción |
|---|---|
Pensados para la 3DS original (sin ZL/ZR ni C-stick). En la New 3DS esos
botones funcionan además como alternativa.

| Tecla | Acción |
|---|---|
| Circle pad | moverse y desplazarse lateralmente (analógico, como `PlayerScript`) |
| D-pad ↑ / ↓ | avanzar / retroceder |
| L / R | girar (≈150°/s con rampa corta; toques = ajuste fino) |
| B (mantener) | correr (gasta stamina; se recupera estando quieto) |
| Y (mantener) | mirar atrás (`LookBehind`) |
| A | **interactuar**: cuaderno, ítem del suelo o puerta normal que tengas delante. En la comba de Playtime, **saltar** (mantenido) |
| X | usar el ítem seleccionado (`UseItem`) |
| D-pad ← / → | hueco anterior / siguiente del inventario (la rueda del ratón, con vuelta) |
| Táctil | elegir hueco del inventario |
| ZR / ZL / C-stick (New 3DS) | correr / mirar atrás / girar |
| START | pausa (`PauseGame`): Y = salir al menú, B = seguir |

Con el cuaderno abierto, la pantalla táctil usa los botones originales. Atajos:
**A** = OK, **B** = C (borrar), **X** = `-`, **Y** = `0`. Durante el cuaderno el
movimiento queda bloqueado.

Ya no hay atajos de depuración (teletransporte junto a Baldi, cinta
anti-oído con X, volver al inicio con ZL + ZR).

## Documentación del análisis

- `ANALISIS_ESTADOS.md` — estados globales, Baldi, player, items y constantes exactas.
- `NAVEGACION_Y_GEOMETRIA.md` — análisis inicial (29 waypoints, spawns, puertas, NavMesh). La navegación actual es la rejilla A* de `source/nav.cpp`.
- `INVESTIGACION_3DS.md` — capacidades de PICA200, NDSP, tex3ds, límites de memoria y empaquetado.
