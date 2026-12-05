#pragma once

// Generado por tools/make_yctp_split.py. NO EDITAR A MANO.

// yctp_bg.t3x: 0 = aparato (pantalla alta), 1 = panel del teclado (baja).
// Rectangulos { x, y, w, h } en pixeles de su pantalla.
struct YctpRect { float x, y, w, h; };
static const YctpRect kYctpDevice = { 65.9f, 5.0f, 248.0f, 200.0f };
static const YctpRect kYctpResultHoles[3] = { { 125.2f, 76.6f, 22.6f, 15.6f }, { 124.5f, 101.5f, 19.2f, 13.5f }, { 123.9f, 126.8f, 18.0f, 12.6f } };
static const YctpRect kYctpTextHole = { 159.7f, 76.6f, 125.7f, 56.5f };
static const YctpRect kYctpFeedHole = { 119.1f, 149.1f, 52.6f, 38.2f };
static const YctpRect kYctpAnswerHole = { 183.2f, 149.4f, 102.3f, 37.9f };
static const float kYctpCableTopY = 204.7f;   // donde sale el cable (x = 200)
static const YctpRect kYctpKeyPanel = { 10.0f, 30.0f, 300.0f, 204.0f };
