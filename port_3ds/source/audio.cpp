#include "audio.h"

#include <3ds.h>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace bb {
namespace Audio {

namespace {

const int kVoices = 24;                       // canales de NDSP
const size_t kCacheBudget = 20u * 1024u * 1024u;   // tope (New 3DS)
const size_t kLinearReserve = 512u * 1024u;       // memoria lineal que no toca el audio

struct Clip {
	s16*   data;       // linearAlloc
	u32    samples;
	u32    rate;
	u32    lastUse;
	bool   failed;
};

struct Voice {
	bool        active;
	unsigned    id;
	ClipId      clip;
	float       volume;
	bool        spatial;
	Spatial     src;
	ndspWaveBuf buf;
};

bool  s_ok = false;
Clip  s_clips[CLIP_COUNT];
Voice s_voices[kVoices];
size_t s_cacheBytes = 0;
u32   s_useClock = 1;
unsigned s_nextId = 1;
float s_lx = 0.0f, s_lz = 0.0f, s_lyaw = 0.0f;
bool  s_lrolled = false;

bool ClipBusy(int clip)
{
	for (int i = 0; i < kVoices; ++i)
		if (s_voices[i].active && s_voices[i].clip == clip) return true;
	return false;
}

// Libera clips poco usados hasta que quepa 'need' en el presupuesto.
void Evict(size_t need)
{
	while (s_cacheBytes + need > kCacheBudget) {
		int victim = -1;
		for (int c = 0; c < CLIP_COUNT; ++c) {
			if (!s_clips[c].data || ClipBusy(c)) continue;
			if (victim < 0 || s_clips[c].lastUse < s_clips[victim].lastUse) victim = c;
		}
		if (victim < 0) return;
		linearFree(s_clips[victim].data);
		s_cacheBytes -= s_clips[victim].samples * sizeof(s16);
		s_clips[victim].data = 0;
	}
}

// Libera el clip menos usado que no este sonando. false si no queda ninguno.
bool EvictOne()
{
	int victim = -1;
	for (int c = 0; c < CLIP_COUNT; ++c) {
		if (!s_clips[c].data || ClipBusy(c)) continue;
		if (victim < 0 || s_clips[c].lastUse < s_clips[victim].lastUse) victim = c;
	}
	if (victim < 0) return false;
	linearFree(s_clips[victim].data);
	s_cacheBytes -= s_clips[victim].samples * sizeof(s16);
	s_clips[victim].data = 0;
	return true;
}

// Memoria lineal para un clip. En la 3DS original queda mucha menos que en
// la New 3DS (o en Azahar, que emula una New 3DS): si no cabe, se vacia la
// cache hasta que quepa, dejando kLinearReserve para el resto del juego.
s16* AllocClip(size_t bytes)
{
	for (;;) {
		if (linearSpaceFree() >= bytes + kLinearReserve) {
			s16* p = (s16*)linearAlloc(bytes);
			if (p) return p;
		}
		if (!EvictOne()) return 0;
	}
}

Clip* Load(ClipId id)
{
	if (id < 0 || id >= CLIP_COUNT) return 0;
	Clip& c = s_clips[id];
	c.lastUse = s_useClock++;
	if (c.data) return &c;
	if (c.failed) return 0;   // solo si el fichero falta o esta roto (no por memoria)
	FILE* f = std::fopen(kClipFiles[id], "rb");
	if (!f) { c.failed = true; return 0; }
	char magic[4];
	u32 hdr[2];
	if (std::fread(magic, 1, 4, f) != 4 || std::memcmp(magic, "BBAU", 4) != 0 ||
	    std::fread(hdr, sizeof(u32), 2, f) != 2 || hdr[1] == 0) {
		std::fclose(f);
		c.failed = true;
		return 0;
	}
	const size_t bytes = hdr[1] * sizeof(s16);
	Evict(bytes);
	c.data = AllocClip(bytes);
	if (!c.data) { std::fclose(f); return 0; }   // no cabe ni vaciando la cache: se reintenta luego
	if (std::fread(c.data, 1, bytes, f) != bytes) {
		std::fclose(f);
		linearFree(c.data);
		c.data = 0;
		c.failed = true;
		return 0;
	}
	std::fclose(f);
	DSP_FlushDataCache(c.data, bytes);
	c.rate = hdr[0];
	c.samples = hdr[1];
	s_cacheBytes += bytes;
	return &c;
}

// Ganancia y paneo de Unity para una fuente 3D respecto al listener.
void Mix(const Voice& v, float* outL, float* outR)
{
	float gain = v.volume;
	float pan = 0.0f;
	if (v.spatial) {
		const float dx = v.src.x - s_lx, dz = v.src.z - s_lz;
		const float d = std::sqrt(dx * dx + dz * dz);
		const float mn = v.src.minDistance > 0.01f ? v.src.minDistance : 0.01f;
		const float mx = v.src.maxDistance > mn ? v.src.maxDistance : mn + 0.01f;
		float att;
		if (v.src.linear) {
			att = d <= mn ? 1.0f : d >= mx ? 0.0f : 1.0f - (d - mn) / (mx - mn);
		} else {
			// Logaritmico de Unity: min/d hasta maxDistance y plano despues.
			const float dd = d < mn ? mn : d > mx ? mx : d;
			att = mn / dd;
		}
		gain *= att;
		if (d > 0.001f) {
			// Eje derecho de la camara: (cos yaw, -sin yaw).
			pan = (dx * std::cos(s_lyaw) - dz * std::sin(s_lyaw)) / d;
			if (s_lrolled) pan = -pan;
		}
	}
	// Balance estereo como el de Unity: en el centro los dos canales a
	// volumen completo (los sonidos 2D suenan igual que en el original) y al
	// girar se atenua el canal contrario.
	*outL = gain * (pan > 0.0f ? 1.0f - pan : 1.0f);
	*outR = gain * (pan < 0.0f ? 1.0f + pan : 1.0f);
}

void ApplyMix(int ch)
{
	float mix[12];
	std::memset(mix, 0, sizeof(mix));
	Mix(s_voices[ch], &mix[0], &mix[1]);
	ndspChnSetMix(ch, mix);
}

int FindVoice(unsigned id)
{
	if (!id) return -1;
	for (int i = 0; i < kVoices; ++i)
		if (s_voices[i].active && s_voices[i].id == id) return i;
	return -1;
}

unsigned Start(ClipId clipId, const Spatial* src, float volume, bool loop)
{
	if (!s_ok) return 0;
	Clip* c = Load(clipId);
	if (!c) return 0;

	// Canal libre; si no hay, se roba la voz no-bucle mas antigua.
	int ch = -1;
	for (int i = 0; i < kVoices; ++i) if (!s_voices[i].active) { ch = i; break; }
	if (ch < 0) {
		unsigned oldest = 0xFFFFFFFFu;
		for (int i = 0; i < kVoices; ++i)
			if (!s_voices[i].buf.looping && s_voices[i].id < oldest) { oldest = s_voices[i].id; ch = i; }
		if (ch < 0) return 0;
		ndspChnWaveBufClear(ch);
	}

	Voice& v = s_voices[ch];
	v.active = true;
	v.id = s_nextId++;
	if (s_nextId == 0) s_nextId = 1;
	v.clip = clipId;
	v.volume = volume;
	v.spatial = src != 0;
	if (src) v.src = *src;

	ndspChnReset(ch);
	ndspChnSetInterp(ch, NDSP_INTERP_LINEAR);
	ndspChnSetRate(ch, (float)c->rate);
	ndspChnSetFormat(ch, NDSP_FORMAT_MONO_PCM16);
	ApplyMix(ch);

	std::memset(&v.buf, 0, sizeof(v.buf));
	v.buf.data_vaddr = c->data;
	v.buf.nsamples = c->samples;
	v.buf.looping = loop;
	ndspChnWaveBufAdd(ch, &v.buf);
	return v.id;
}

} // namespace

bool Init()
{
	std::memset(s_clips, 0, sizeof(s_clips));
	std::memset(s_voices, 0, sizeof(s_voices));
	s_ok = R_SUCCEEDED(ndspInit());
	if (s_ok) {
		ndspSetOutputMode(NDSP_OUTPUT_STEREO);
		ndspSetOutputCount(1);
		ndspSetMasterVol(1.0f);
	}
	return s_ok;
}

void Exit()
{
	if (!s_ok) return;
	StopAll();
	for (int c = 0; c < CLIP_COUNT; ++c)
		if (s_clips[c].data) linearFree(s_clips[c].data);
	std::memset(s_clips, 0, sizeof(s_clips));
	ndspExit();
	s_ok = false;
}

bool Available() { return s_ok; }

unsigned Play(ClipId clip, float volume, bool loop)
{
	return Start(clip, 0, volume, loop);
}

unsigned Play3D(ClipId clip, const Spatial& src, float volume, bool loop)
{
	return Start(clip, &src, volume, loop);
}

void Stop(unsigned voice)
{
	const int ch = FindVoice(voice);
	if (ch < 0) return;
	ndspChnWaveBufClear(ch);
	s_voices[ch].active = false;
}

bool IsPlaying(unsigned voice)
{
	return FindVoice(voice) >= 0;
}

void SetPosition(unsigned voice, float x, float z)
{
	const int ch = FindVoice(voice);
	if (ch < 0 || !s_voices[ch].spatial) return;
	s_voices[ch].src.x = x;
	s_voices[ch].src.z = z;
}

void SetPitch(unsigned voice, float pitch)
{
	// AudioSource.pitch: Unity lo limita a [-3, 3]; aqui sin marcha atras.
	const int ch = FindVoice(voice);
	if (ch < 0) return;
	if (pitch < 0.01f) pitch = 0.01f;
	if (pitch > 3.0f) pitch = 3.0f;
	ndspChnSetRate(ch, (float)s_clips[s_voices[ch].clip].rate * pitch);
}

void StopAll()
{
	if (!s_ok) return;
	for (int i = 0; i < kVoices; ++i) {
		if (!s_voices[i].active) continue;
		ndspChnWaveBufClear(i);
		s_voices[i].active = false;
	}
}

void Preload(ClipId clip)
{
	if (s_ok) Load(clip);
}

void SetListener(float x, float z, float yaw, bool rolled)
{
	s_lx = x; s_lz = z; s_lyaw = yaw; s_lrolled = rolled;
}

void Update()
{
	if (!s_ok) return;
	for (int i = 0; i < kVoices; ++i) {
		Voice& v = s_voices[i];
		if (!v.active) continue;
		if (v.buf.status == NDSP_WBUF_DONE) { v.active = false; continue; }
		if (v.spatial) ApplyMix(i);
	}
}

} // namespace Audio
} // namespace bb
