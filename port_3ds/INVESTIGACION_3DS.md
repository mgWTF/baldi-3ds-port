# Investigación técnica: 3DS como destino del port

Fuentes: documentación oficial de devkitPro (libctru, citro3d, citro2d, tex3ds, 3ds-examples), 3dbrew, GBAtemp Wiki/foros, GameBrew, Nintendo Developer Portal y el postmortem de `hypnotize.works/gdx-3ds`.

---

## 1. Corrección importante de hardware

| | 3DS original (Old) | New 3DS |
|---|---|---|
| CPU | 2× ARM11 @ 268 MHz, **sin L2**, L1-I 16 KB | 4× hasta 804 MHz, 2 MB L2 |
| **RAM de aplicación** | **64 MB** (heap grant típico ~24 MiB) | **124 MB** |
| VRAM | 6 MB | 6 MB |
| GPU | PICA200: 4 vertex processors, ~16 Mtri/s, 3 unidades de textura | igual |

> Corrige mi estimación anterior: dije 128 MB para la 3DS original. Es **64 MB de RAM de aplicación**. Con **93.4 MB de WAV** en el proyecto, cargar audio crudo en memoria es **imposible** incluso en New 3DS. Audio por streaming desde SD es obligatorio.

Otras restricciones duras:
- Textura máxima: **1024×1024**.
- El **fragment stage no es programable** (solo vertex shader). Los efectos de Unity hechos con pixel shader hay que simplificarlos o hacerlos con texcombiners.
- El **stride del vértice debe coincidir exactamente** con el tamaño real del struct, o el PICA se cuelga (pitfall documentado).
- Texturas de 4 bits en TEXUNIT1 pueden dar inestabilidad.

---

## 2. Render: decisiones

### Geometría → citro3d

```c
typedef struct { float position[3]; float texcoord[2]; float normal[3]; } vertex;

AttrInfo_AddLoader(attrInfo, 0, GPU_FLOAT, 3); // position
AttrInfo_AddLoader(attrInfo, 1, GPU_FLOAT, 2); // texcoord
AttrInfo_AddLoader(attrInfo, 2, GPU_FLOAT, 3); // normal

C3D_BufInfo* bufInfo = C3D_GetBufInfo();
BufInfo_Init(bufInfo);
BufInfo_Add(bufInfo, vbo_data, sizeof(vertex), 3, 0x210);

C3D_TexBind(0, &tex);
C3D_TexEnvSrc(env, C3D_Both, GPU_TEXTURE0, GPU_PRIMARY_COLOR, 0);
C3D_TexEnvFunc(env, C3D_Both, GPU_MODULATE);
C3D_DrawArrays(GPU_TRIANGLES, 0, vertex_count);
```

Primitivas: `GPU_TRIANGLES`, `GPU_TRIANGLE_STRIP`, `GPU_TRIANGLE_FAN`, `GPU_GEOMETRY_PRIM`.
Estado fijo: `C3D_CullFace`, `C3D_DepthTest`, `C3D_AlphaTest`, `C3D_AlphaBlend`, `C3D_StencilTest`.

### Billboards de personajes → citro3d (no citro2d)

Baldi usa cámara en primera persona y el 3DS tiene **paralaje estereoscópico**: un sprite dibujado en espacio de pantalla (citro2d) se verá plano y "pegado" al cristal. Los NPCs deben ser **quads con orientación a cámara en citro3d**, calculando `right`/`up` desde la matriz de vista y enviando 4 vértices en `GPU_TRIANGLE_STRIP`.

**citro2d se reserva para el HUD**: inventario, contador de cuadernos, barra de stamina, menús, pantalla de mate y textos.

```c
C2D_SpriteFromSheet(&spr, sheet, index);
C2D_SpriteSetCenter(&spr, 0.5f, 0.5f);
C2D_SpriteSetPos(&spr, x, y);
C2D_SpriteSetRotation(&spr, C3D_Angle(rad));
C2D_DrawSprite(&spr);
```

`C2D_DEFAULT_MAX_OBJECTS` = 4096; el example `gpusprites` mueve 768 sprites sin lag.

---

## 3. Pipeline de texturas

`tex3ds` (en `C:\devkitPro\tools\bin`):

```
--atlas -f rgba -z auto
baldi.png
notebook.png
chalk.png
```

```bash
tex3ds -i sprites.t3s -o sprites.t3x
```

Opciones útiles: `-f rgba5551|rgba4|etc1|etc1a4|l8|a8|auto-l8`, `-m` mipmaps, `-q low|medium|high`, `-z none|huff|lzss|lz11|rle`.

Carga:

```c
C2D_SpriteSheet sheet = C2D_SpriteSheetLoad("romfs:/sprites.t3x");
C2D_Image img = C2D_SpriteSheetGetImage(sheet, index);
```

Estrategia: `rgba5551`/`rgba4` o `etc1a4` para sprites; `rgba8888` solo para el HUD. Con 6 MB de VRAM, cargar por escena (MainMenu, School, GameOver) en vez de todo junto.

---

## 4. Audio: restricciones y conversión

**NDSP**: 24 canales (0..23), DSP CEVA TeakLite ~134 MHz.

- Codificaciones: `NDSP_ENCODING_PCM8`, `PCM16`, **`ADPCM` = DSP-ADPCM** (el de GameCube/Wii, **no** IMA-ADPCM).
- Formatos: `NDSP_FORMAT_MONO_PCM8/PCM16/ADPCM`, `NDSP_FORMAT_STEREO_PCM8/PCM16`.
- **Frecuencia máxima: 32728 Hz.** Nuestros WAV son 8k/22.05k/44.1k/48k → hay que **remuestrear todo** (22050 Hz mono es el objetivo recomendado).
- `ndspWaveBuf.nsamples` se cuenta en muestras para PCM8, en halfwords para PCM16 y en nibbles (sin headers) para ADPCM.

Inicialización mínima:

```c
ndspInit();
ndspSetOutputMode(NDSP_OUTPUT_STEREO);
ndspChnSetInterp(0, NDSP_INTERP_LINEAR);
ndspChnSetRate(0, 22050);
ndspChnSetFormat(0, NDSP_FORMAT_STEREO_PCM16);
float mix[12] = {0}; mix[0] = 1.0f; mix[1] = 1.0f;
ndspChnSetMix(0, mix);
DSP_FlushDataCache(buf, size);
ndspChnWaveBufAdd(0, &waveBuf[0]);
```

**Requisito de hardware:** `sdmc:/3ds/dspfirm.cdc`, volcado con Luma3DS → *Miscellaneous options → Dump DSP firmware*. En Azahar/Citra basta un archivo de 0 bytes (HLE).

**Conversión:**
- Opción simple: `ffmpeg -i in.wav -ar 22050 -ac 1 -c:a pcm_s16le out.wav` → PCM16 directo.
- Opción compacta: DSP-ADPCM con `jackoalan/gc-dspadpcm-encode` o `DSPADPCM` de hcs64 (requiere mono 16-bit PCM).

Dado que `ambience.wav` solo pesa 6.1 MB y el total es 93.4 MB, **streaming desde RomFS/SD con buffers dobles** no es opcional.

---

## 5. Rendimiento: reglas del postmortem

Mediciones reales en Old 3DS:
- 10.9 µs por draw call limpio de citro3d; ~14 Mtri/s.
- **43.6 % de los ciclos en stalls de instruction-fetch** — el cuello es la CPU, no la GPU.
- Clif de I-cache: 16 KB de código caliente → CPI 1.06; 24 KB → 4.10; 32 KB → 5.62.
- Un port 3D logró 59.7 fps con **una sola submission GX** por frame.

Reglas para nuestro código:
1. **Hot loops < 16 KB** de código compilado (critical para Old 3DS).
2. **Batching agresivo**: un `C3D_DrawArrays` por material, no por objeto.
3. Meshes en `linearAlloc`, nunca reconstruirlos por frame.
4. Arenas de memoria propias (la fragmentación de heap es problema documentado).
5. Bajo CIA, los framebuffers LCD **no** pueden ir en VRAM (es solo-lectura en ese modo).

---

## 6. Empaquetado y depuración

```bash
bannertool makesmdh -s "Baldi 3DS" -l "Classic port" -p "TuNombre" -i icon.png -o baldi.smdh
bannertool makebanner -i banner.png -a banner.wav -o banner.bin
arm-none-eabi-strip baldi.elf
makerom -f cia -o baldi.cia -rsf cia.rsf -target t -exefslogo \
  -elf baldi.elf -icon baldi.smdh -banner banner.bin
```

- `makerom`: `github.com/profi200/Project_CTR`
- `bannertool`: `github.com/Epicpkmn11/bannertool`
- Iteración rápida: `.3dsx`. Distribución: `.cia`.

**Azahar** (`azahar-emu.org`, fork actual de Citra): `File > Install CIA`. Tiene GDB stub en la pestaña Debug; depurar con `arm-none-eabi-gdb` → `target remote localhost:PUERTO`.

---

## 7. Reutilización de C# y precedentes

- **ReSharp3DS v2.3.6** (GPL-3.0, 20/10/2026) corre C# en 3DS vía **nanoCLR/nanoFramework**. Es un subconjunto embebido: sin `UnityEngine`, sin IL2CPP, sin `Reflection.Emit`. **No sirve para reutilizar el código descompilado.**
- Unity oficial para New 3DS (2016) era **IL2CPP exclusivamente**, y Nintendo ya terminó la distribución (*"Distribution of Unity for Wii U and New Nintendo 3DS has ended."*). No aplica a homebrew.
- **Conclusión: reescritura en C++ inevitable.** El C# descompilado queda como especificación.

Precedentes:
- PS Vita: `github.com/BasHeemskerk/Baldi-Basics-Vita`
- Wii U: hilo GBAtemp de port en desarrollo
- Switch: `baldi_nx` (2026)
- 3DS: hilo GBAtemp "Is it possible to port Baldi's Basics into 3DS?" — respuesta: existe el port de Vita, haría falta el código fuente. **Nadie lo ha hecho aún.**

Licencia: fanmade decompile, **uso estrictamente no comercial**, créditos a mystman12 / Basically Games, sin ads ni microtransacciones.

---

## Checklist de decisiones

| Área | Decisión |
|---|---|
| Render 3D | citro3d + VBO, una submission por frame |
| NPCs | quads billboard en citro3d (perspectiva/3D real) |
| HUD | citro2d |
| Texturas | `tex3ds --atlas`, 5551/4444/ETC1, carga por escena |
| Audio | remuestrear a 22050 Hz, streaming NDSP, `dspfirm.cdc` |
| Rendimiento | hot code <16 KB, batching, arenas fijas |
| Iteración | `.3dsx` en Azahar → `.cia` al final |
| Legal | no comercial + créditos |
