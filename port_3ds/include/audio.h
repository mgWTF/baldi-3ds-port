#pragma once

#include "audio_clips.h"

namespace bb {

// Audio del port sobre NDSP (libctru). Reproduce el comportamiento de los
// AudioSource de Unity que usa el juego:
//   * 2D (spatialBlend 0): volumen fijo, sin paneo.
//   * 3D (spatialBlend 1): atenuacion por distancia al AudioListener (la
//     camara) con rolloff logaritmico (min/d) o lineal, y paneo estereo segun
//     la direccion del sonido respecto a la camara.
// Los clips (romfs:/audio/*.pcm, ver tools/make_audio.py) se cargan la
// primera vez que suenan y se quedan en cache.
// Si NDSP no arranca (falta sdmc:/3ds/dspfirm.cdc) todo funciona en silencio.
namespace Audio {

struct Spatial {
	float x, z;          // posicion del AudioSource
	float minDistance;
	float maxDistance;
	bool  linear;        // rolloffMode 1 (lineal); 0 = logaritmico
};

bool Init();
void Exit();
bool Available();

// Devuelven un identificador de voz (0 = no se pudo reproducir).
unsigned Play(ClipId clip, float volume = 1.0f, bool loop = false);
unsigned Play3D(ClipId clip, const Spatial& src, float volume = 1.0f, bool loop = false);

void Stop(unsigned voice);
bool IsPlaying(unsigned voice);
void SetPosition(unsigned voice, float x, float z);
// AudioSource.pitch (1 = normal): cambia la velocidad de reproduccion.
void SetPitch(unsigned voice, float pitch);
void StopAll();

// Carga anticipada (evita el tiron de leer la SD la primera vez).
void Preload(ClipId clip);

// AudioListener (camara) y actualizacion de las voces 3D. Una vez por frame.
// rolled: camara girada 180 en Z (Fliparoo): su eje derecho apunta a la
// izquierda y Unity cambia los canales.
void SetListener(float x, float z, float yaw, bool rolled = false);
void Update();

} // namespace Audio
} // namespace bb
