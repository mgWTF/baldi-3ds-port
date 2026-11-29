#pragma once

// Generado por tools/make_secret_assets.py desde Secret.unity. NO EDITAR A MANO.

namespace bb {

// Billboard con padre girado y escalado: esquina (u, v, 0) del sprite (en
// unidades, ya con su escala local) -> centro + K * Rcamara * (u, v, 0).
struct SecretSprite { float x, y, z, w, h; float k[9]; int tex; };
static const int kSecretSprites_count = 3;
static const SecretSprite kSecretSprites[3] = {
	{ 13.651f, 3.033f, 140.398f, 2.120f, 5.120f, { 16.8804f, 3.9963f, -7.5595f, 3.9963f, 5.2032f, -3.5527f, -7.5595f, -3.5527f, 8.9164f }, 0 }, // BaldiSprite (Baldi_Slap0024.png)
	{ 7.060f, 6.830f, 174.320f, 3.200f, 3.200f, { 1.0000f, 0.0000f, 0.0000f, 0.0000f, 1.0000f, 0.0000f, 0.0000f, 0.0000f, 1.0000f }, 1 }, // Banana (Banana.png)
	{ 9.820f, 4.000f, 178.270f, 9.195f, 8.700f, { 1.0000f, 0.0000f, 0.0000f, 0.0000f, 1.0000f, 0.0000f, 0.0000f, 0.0000f, 1.0000f }, 2 }, // Sprite (filename2.png)
};
static const float kSecretPlayerX = 5.000f, kSecretPlayerZ = 60.000f, kSecretPlayerYaw = 3.1416f;
// filename2: CapsuleCollider trigger y Script.cs (recording.wav, log 10..500).
static const float kFilename2X = 9.820f, kFilename2Z = 178.270f, kFilename2Radius = 30.0f;
static const float kSecretDoorOpeningDistance = 15.0f;

} // namespace bb
