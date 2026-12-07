// instruments.h - everything that draws the round display pages.
// Nothing in here talks to the hardware: it draws into the off-screen buffer 'cv',
// and display.ino sends that buffer to the screen.
#pragma once
#include <Adafruit_GFX.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>

// Everything is drawn into an 8-bit off-screen buffer (57.6 KB) and then sent to the display
// in one go, so there is no flicker. Each byte is an index into the colour table below.

enum : uint8_t { C_BLACK, C_WHITE, C_GREY, C_DGREY, C_FACE, C_SKY, C_GROUND, C_YELLOW,
                 C_ORANGE, C_RED, C_GREEN, C_BLUE, C_COUNT };
#define RGB565(r, g, b) (uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3))
const uint16_t PALETTE[C_COUNT] = {
  RGB565(0, 0, 0),       RGB565(255, 255, 255), RGB565(150, 150, 150), RGB565(70, 70, 70),
  RGB565(22, 22, 26),    RGB565(35, 120, 215),  RGB565(135, 85, 40),   RGB565(255, 215, 0),
  RGB565(255, 140, 0),   RGB565(225, 35, 35),   RGB565(40, 200, 70),   RGB565(60, 130, 255)
};

enum Page : uint8_t { P_ATTITUDE, P_ALTIMETER, P_VSI, P_SPEED, P_HEADING, P_TEMP, P_GMETER, P_STATUS, P_COUNT };
enum Phase : uint8_t { PH_LOGGING, PH_UPLOAD, PH_ZEROING };   // PH_UPLOAD = logging stopped, flight ready to download
// GPS module state: NODATA = nothing from the module (wiring/power), GARBLED = bytes but no valid
// sentences (baud rate or a bad wire), SEARCH = working but no fix yet, FIX = position fix
enum : uint8_t { GPS_NODATA, GPS_GARBLED, GPS_SEARCH, GPS_FIX };

// Snapshot of everything the display needs. The sensor loop fills it, the display task copies it.
struct Telem {
  float alt = 0, vs = 0, pres = 0, temp = 0, groundP = 1013.25f;   // m, m/s, hPa, C, hPa
  float pitch = 0, roll = 0, g = 1, gMin = 1, gMax = 1;            // deg, deg, g
  float spd = 0, spdMax = 0, hdg = 0;                              // km/h, km/h, deg
  double lat = 0, lon = 0;
  int sats = 0;
  bool fix = false, hdgValid = false, airborne = false;
  bool bmpOk = false, mpuOk = false, logOk = false, onSD = false;   // logOk = log file is being written
  uint32_t rows = 0, logSecs = 0;
  float flashPct = 0, holdFrac = 0;                                 // flashPct only used when logging to flash
  char logName[16] = "";
  uint8_t phase = PH_LOGGING;
  uint32_t sent = 0, total = 0;
  char msg[32] = "";
  bool online = false;            // a phone or laptop is on the plane's WiFi
  uint8_t gps = GPS_SEARCH;       // GPS_NODATA ... GPS_FIX
};

// Colour of the GPS dot for each GPS state: red = module fault, yellow = searching, green = fix
const uint8_t GPS_COLOUR[] = { C_RED, C_RED, C_YELLOW, C_GREEN };

struct Band { float v0, v1; uint8_t c; };
struct Dial {
  float vmin, vmax;          // value range
  float a0, a1;              // angles (deg, 0 = 12 o'clock, clockwise) for vmin and vmax
  float minor, major, labelStep, labelScale;
  bool absLabels;            // print |value| (used by the VSI)
  const char *title, *units;
  const Band *bands; uint8_t nBands;
};

#if AVIATION_UNITS
const float ALT_K = 3.28084f,  ALT_PER_REV = 1000;  const char *ALT_UNIT = "FT", *ALT_SCALE = "100 FT";
const float VS_K  = 196.85f;   // m/s -> ft/min
const float SPD_K = 0.539957f; // km/h -> knots
const Dial VSI_DIAL = { -2000, 2000, -250, 70, 100, 500, 500, 100, true, "CLIMB", "x100 FT/MIN", nullptr, 0 };
const Dial SPD_DIAL = { 0, 70, 10, 340, 2, 10, 10, 1, false, "SPEED", "GPS KNOTS", nullptr, 0 };
#else
const float ALT_K = 1.0f,      ALT_PER_REV = 100;   const char *ALT_UNIT = "M",  *ALT_SCALE = "10 M";
const float VS_K  = 1.0f;
const float SPD_K = 1.0f;
const Dial VSI_DIAL = { -10, 10, -250, 70, 0.5f, 1, 2, 1, true, "CLIMB", "M/S", nullptr, 0 };
const Dial SPD_DIAL = { 0, 120, 10, 340, 5, 10, 20, 1, false, "SPEED", "GPS KM/H", nullptr, 0 };
#endif
const Band TEMP_BANDS[] = { { -20, 0, C_BLUE }, { 45, 60, C_RED } };
const Dial TEMP_DIAL = { -20, 60, -135, 135, 2, 10, 10, 1, false, "TEMP", "DEG C", TEMP_BANDS, 2 };
const Band G_BANDS[] = { { -3, -1, C_RED }, { 5, 7, C_RED } };
const Dial G_DIAL = { -3, 7, -180, 120, 0.5f, 1, 1, 1, false, "G LOAD", "G", G_BANDS, 2 };

const int CX = 120, CY = 120, RFACE = 119;
GFXcanvas8 *cv = nullptr;

inline float px(float a, float r) { return CX + r * sinf(a * DEG_TO_RAD); }
inline float py(float a, float r) { return CY - r * cosf(a * DEG_TO_RAD); }
inline int16_t rnd(float v) { return (int16_t)lroundf(v); }

void tri(float x0, float y0, float x1, float y1, float x2, float y2, uint8_t c) {
  cv->fillTriangle(rnd(x0), rnd(y0), rnd(x1), rnd(y1), rnd(x2), rnd(y2), c);
}

void thickLine(float x0, float y0, float x1, float y1, float w, uint8_t c) {
  float dx = x1 - x0, dy = y1 - y0, len = sqrtf(dx * dx + dy * dy);
  if (len < 0.5f) return;
  if (w <= 1.2f) { cv->drawLine(rnd(x0), rnd(y0), rnd(x1), rnd(y1), c); return; }
  float nx = -dy / len * w * 0.5f, ny = dx / len * w * 0.5f;
  tri(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, c);
  tri(x0 + nx, y0 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c);
}

void tick(float a, float r0, float r1, float w, uint8_t c) {
  thickLine(px(a, r0), py(a, r0), px(a, r1), py(a, r1), w, c);
}

// Filled ring segment from angle a0 to a1 between radius r0 and r1
void ringArc(float a0, float a1, float r0, float r1, uint8_t c) {
  if (a1 < a0) { float t = a0; a0 = a1; a1 = t; }
  int n = (int)ceilf((a1 - a0) / 3.0f); if (n < 1) n = 1;
  float step = (a1 - a0) / n;
  for (int i = 0; i < n; i++) {
    float a = a0 + i * step, b = a + step;
    tri(px(a, r0), py(a, r0), px(a, r1), py(a, r1), px(b, r1), py(b, r1), c);
    tri(px(a, r0), py(a, r0), px(b, r1), py(b, r1), px(b, r0), py(b, r0), c);
  }
}

// Tapered pointer from the centre: 'len' long, 'tail' behind the hub, 'w' wide
void needle(float a, float len, float tail, float w, uint8_t c) {
  float s = sinf(a * DEG_TO_RAD), k = cosf(a * DEG_TO_RAD);
  float hx = k * w * 0.5f, hy = s * w * 0.5f;              // half-width, perpendicular to the needle
  float bx = CX - s * tail, by = CY + k * tail;            // tail end
  float mx = CX + s * len * 0.82f, my = CY - k * len * 0.82f;
  float tx = CX + s * len, ty = CY - k * len;              // tip
  tri(bx + hx, by + hy, mx + hx, my + hy, mx - hx, my - hy, c);
  tri(bx + hx, by + hy, mx - hx, my - hy, bx - hx, by - hy, c);
  tri(mx + hx, my + hy, tx, ty, mx - hx, my - hy, c);
}

void hub() { cv->fillCircle(CX, CY, 8, C_DGREY); cv->fillCircle(CX, CY, 3, C_BLACK); }

// Centred text. font = nullptr uses the small built-in font. Returns the text width.
int textC(const char *s, float x, float y, const GFXfont *f, uint8_t c, uint8_t size) {
  int16_t x1, y1; uint16_t w, h;
  cv->setFont(f); cv->setTextSize(size); cv->setTextColor(c);
  cv->getTextBounds(s, 0, 0, &x1, &y1, &w, &h);
  cv->setCursor(rnd(x) - (int)w / 2 - x1, rnd(y) - (int)h / 2 - y1);
  cv->print(s);
  return w;
}

// Text placed at angle a so that its box just touches radius rEdge (keeps labels clear of ticks)
void textRadial(const char *s, float a, float rEdge, const GFXfont *f, uint8_t c) {
  int16_t x1, y1; uint16_t w, h;
  cv->setFont(f); cv->setTextSize(1);
  cv->getTextBounds(s, 0, 0, &x1, &y1, &w, &h);
  float r = rEdge - (w * 0.5f * fabsf(sinf(a * DEG_TO_RAD)) + h * 0.5f * fabsf(cosf(a * DEG_TO_RAD)));
  textC(s, px(a, r), py(a, r), f, c, 1);
}

void readout(int x, int y, int w, int h, const char *s, const GFXfont *f, uint8_t c) {
  cv->fillRoundRect(x - w / 2, y - h / 2, w, h, 5, C_BLACK);
  cv->drawRoundRect(x - w / 2, y - h / 2, w, h, 5, C_GREY);
  textC(s, x, y, f, c, 1);
}

// Readout box with a small degree circle after the number
void readoutDeg(int x, int y, int w, int h, const char *s, uint8_t c) {
  cv->fillRoundRect(x - w / 2, y - h / 2, w, h, 5, C_BLACK);
  cv->drawRoundRect(x - w / 2, y - h / 2, w, h, 5, C_GREY);
  int tw = textC(s, x - 4, y, &FreeSansBold12pt7b, c, 1);
  cv->drawCircle(x - 4 + tw / 2 + 5, y - 6, 3, c);
}

void face() {
  cv->fillScreen(C_BLACK);
  cv->fillCircle(CX, CY, RFACE, C_FACE);
  cv->drawCircle(CX, CY, RFACE, C_DGREY);
  cv->drawCircle(CX, CY, RFACE - 1, C_DGREY);
}

bool isMultiple(float v, float step) { float q = v / step; return fabsf(q - roundf(q)) < 0.001f; }

float dialAngle(const Dial &d, float v) {
  if (v < d.vmin) v = d.vmin;
  if (v > d.vmax) v = d.vmax;
  return d.a0 + (v - d.vmin) / (d.vmax - d.vmin) * (d.a1 - d.a0);
}

void drawDial(const Dial &d) {
  face();
  for (uint8_t i = 0; i < d.nBands; i++)
    ringArc(dialAngle(d, d.bands[i].v0), dialAngle(d, d.bands[i].v1), 105, 115, d.bands[i].c);
  int n = (int)lroundf((d.vmax - d.vmin) / d.minor);
  for (int i = 0; i <= n; i++) {
    float v = d.vmin + i * d.minor, a = dialAngle(d, v);
    bool maj = isMultiple(v, d.major);
    tick(a, maj ? 97 : 106, 115, maj ? 3.0f : 1.5f, C_WHITE);
    if (isMultiple(v, d.labelStep)) {
      char b[8]; float lv = v / d.labelScale;
      snprintf(b, sizeof b, "%d", (int)lroundf(d.absLabels ? fabsf(lv) : lv));
      textRadial(b, a, 93, &FreeSansBold12pt7b, C_WHITE);
    }
  }
  if (d.title) textC(d.title, CX, CY - 46, &FreeSansBold9pt7b, C_GREY, 1);
  if (d.units) textC(d.units, CX, CY - 28, nullptr, C_GREY, 1);
}

void dialNeedle(const Dial &d, float v) { needle(dialAngle(d, v), 100, 20, 7, C_WHITE); hub(); }
void dialPeak(const Dial &d, float v, uint8_t c) { needle(dialAngle(d, v), 104, 0, 3, c); }

// ---- 1. Attitude indicator ----
void pageAttitude(const Telem &t) {
  const float K = 3.0f;                              // pixels per degree of pitch
  float rr = t.roll * DEG_TO_RAD, sn = sinf(rr), cs = cosf(rr);
  float nx = -sn, ny = -cs;                          // unit vector pointing to the sky
  float dx = cs,  dy = -sn;                          // unit vector along the horizon
  float p = fmaxf(-60, fminf(60, t.pitch));
  float hx = CX - nx * p * K, hy = CY - ny * p * K;  // centre of the horizon line

  cv->fillScreen(C_BLACK);
  uint8_t *buf = cv->getBuffer();
  for (int y = 0; y < 240; y++) {
    int dyc = y - CY;
    float s2 = RFACE * RFACE - dyc * dyc;
    if (s2 < 0) continue;
    int span = (int)sqrtf(s2);
    float base = (y - hy) * ny - hx * nx;
    uint8_t *row = buf + y * 240;
    int x0 = CX - span < 0 ? 0 : CX - span, x1 = CX + span > 239 ? 239 : CX + span;
    for (int x = x0; x <= x1; x++) row[x] = (x * nx + base > 0) ? C_SKY : C_GROUND;
  }
  thickLine(hx - dx * 170, hy - dy * 170, hx + dx * 170, hy + dy * 170, 2, C_WHITE);

  // pitch ladder
  char b[8];
  for (int P = -60; P <= 60; P += 5) {
    if (P == 0 || fabsf(P - p) > 21) continue;
    float lx = hx + nx * P * K, ly = hy + ny * P * K;
    bool ten = (P % 10 == 0);
    float hl = ten ? 24 : 11;
    thickLine(lx - dx * hl, ly - dy * hl, lx + dx * hl, ly + dy * hl, ten ? 2 : 1, C_WHITE);
    if (ten) {
      snprintf(b, sizeof b, "%d", abs(P));
      textC(b, lx - dx * (hl + 11), ly - dy * (hl + 11), nullptr, C_WHITE, 1);
      textC(b, lx + dx * (hl + 11), ly + dy * (hl + 11), nullptr, C_WHITE, 1);
    }
  }

  // roll scale (fixed) and sky pointer (moves with the horizon)
  ringArc(-60, 60, 99, 101, C_WHITE);
  const int marks[] = { 10, 20, 30, 45, 60 };
  for (int m : marks) {
    bool big = (m == 30 || m == 60);
    tick(m, 101, big ? 116 : 109, big ? 3.0f : 2.0f, C_WHITE);
    tick(-m, 101, big ? 116 : 109, big ? 3.0f : 2.0f, C_WHITE);
  }
  tri(CX, CY - 102, CX - 7, CY - 115, CX + 7, CY - 115, C_WHITE);
  float pa = -t.roll, ts = sinf(pa * DEG_TO_RAD), tc = cosf(pa * DEG_TO_RAD);
  tri(px(pa, 97), py(pa, 97), px(pa, 85) + tc * 7, py(pa, 85) + ts * 7,
      px(pa, 85) - tc * 7, py(pa, 85) - ts * 7, C_YELLOW);

  // fixed aircraft symbol
  for (int pass = 0; pass < 2; pass++) {
    float w = pass ? 4 : 8; uint8_t c = pass ? C_YELLOW : C_BLACK;
    thickLine(CX - 76, CY, CX - 28, CY, w, c);  thickLine(CX - 28, CY - (pass ? 0 : 2), CX - 28, CY + 11, w, c);
    thickLine(CX + 28, CY, CX + 76, CY, w, c);  thickLine(CX + 28, CY - (pass ? 0 : 2), CX + 28, CY + 11, w, c);
  }
  cv->fillRect(CX - 4, CY - 4, 9, 9, C_BLACK);
  cv->fillRect(CX - 2, CY - 2, 5, 5, C_YELLOW);

  snprintf(b, sizeof b, "%+d", (int)lroundf(t.pitch));
  char s[24]; snprintf(s, sizeof s, "P%s  R%+d", b, (int)lroundf(t.roll));
  readout(CX, CY + 76, 112, 22, s, &FreeSansBold9pt7b, C_WHITE);
}

// ---- 2. Altimeter ----
void pageAltimeter(const Telem &t) {
  face();
  for (int i = 0; i < 50; i++) {
    bool maj = (i % 5 == 0);
    tick(i * 7.2f, maj ? 98 : 107, 116, maj ? 3.5f : 1.5f, C_WHITE);
  }
  char b[12];
  for (int i = 0; i < 10; i++) { snprintf(b, sizeof b, "%d", i); textRadial(b, i * 36, 96, &FreeSansBold18pt7b, C_WHITE); }
  textC("ALT", CX, CY - 44, &FreeSansBold9pt7b, C_WHITE, 1);
  textC(ALT_SCALE, CX, CY + 34, nullptr, C_GREY, 1);

  textC(ALT_UNIT, CX - 46, CY + 18, nullptr, C_GREY, 1);
  textC("HPA", CX + 46, CY + 18, nullptr, C_GREY, 1);

  float a = t.alt * ALT_K;
  float aShort = fmodf(a, ALT_PER_REV * 10) / (ALT_PER_REV * 10) * 360;
  float aLong  = fmodf(a, ALT_PER_REV) / ALT_PER_REV * 360;
  needle(aShort, 60, 12, 13, C_WHITE);
  needle(aLong, 104, 22, 7, C_WHITE);
  hub();
  snprintf(b, sizeof b, "%ld", (long)lroundf(a));
  readout(CX - 46, CY, 50, 22, b, &FreeSansBold9pt7b, C_WHITE);       // digital altitude
  snprintf(b, sizeof b, "%d", (int)lroundf(t.groundP));
  readout(CX + 46, CY, 50, 22, b, &FreeSansBold9pt7b, C_GREEN);       // pressure setting (QFE)
}

// ---- 3. Vertical speed ----
void pageVSI(const Telem &t) {
  drawDial(VSI_DIAL);
  textC("UP", CX - 52, CY - 22, &FreeSansBold9pt7b, C_GREY, 1);
  textC("DN", CX - 52, CY + 24, &FreeSansBold9pt7b, C_GREY, 1);
  float v = t.vs * VS_K;
  char b[12];
  if (AVIATION_UNITS) snprintf(b, sizeof b, "%+d", (int)lroundf(v / 10) * 10);
  else snprintf(b, sizeof b, "%+.1f", v);
  dialNeedle(VSI_DIAL, v);
  readout(CX, CY + 50, 76, 26, b, &FreeSansBold12pt7b, C_WHITE);
}

// ---- 4. Ground speed ----
void pageSpeed(const Telem &t) {
  drawDial(SPD_DIAL);
  float v = t.spd * SPD_K;
  char b[12];
  if (t.fix) snprintf(b, sizeof b, "%d", (int)lroundf(v)); else strcpy(b, "---");
  if (t.spdMax > 1) dialPeak(SPD_DIAL, t.spdMax * SPD_K, C_ORANGE);
  dialNeedle(SPD_DIAL, v);
  readout(CX, CY + 50, 64, 26, b, &FreeSansBold12pt7b, t.fix ? C_WHITE : C_GREY);
}

// ---- 5. Heading (GPS track, rotating compass card) ----
void pageHeading(const Telem &t) {
  static float lastHdg = 0;
  if (t.hdgValid) lastHdg = t.hdg;
  float h = lastHdg;
  face();
  for (int d = 0; d < 360; d += 5) {
    bool maj = (d % 10 == 0);
    tick(d - h, maj ? 100 : 107, 116, maj ? 2.5f : 1.5f, C_WHITE);
  }
  char b[8];
  for (int d = 0; d < 360; d += 30) {
    const char *lab = b;
    switch (d) {
      case 0: lab = "N"; break;   case 90: lab = "E"; break;
      case 180: lab = "S"; break; case 270: lab = "W"; break;
      default: snprintf(b, sizeof b, "%d", d / 10);
    }
    textRadial(lab, d - h, 97, (d % 90 == 0) ? &FreeSansBold12pt7b : &FreeSansBold9pt7b,
               d == 0 ? C_ORANGE : C_WHITE);
  }
  tri(CX, CY - 98, CX - 8, CY - 118, CX + 8, CY - 118, C_ORANGE);   // lubber line
  thickLine(CX, CY - 28, CX, CY + 26, 4, C_ORANGE);                  // aircraft (top view)
  thickLine(CX - 32, CY - 6, CX + 32, CY - 6, 4, C_ORANGE);
  thickLine(CX - 12, CY + 22, CX + 12, CY + 22, 3, C_ORANGE);
  textC("GPS TRACK", CX, CY - 46, nullptr, C_GREY, 1);
  if (t.hdgValid) {
    snprintf(b, sizeof b, "%03d", ((int)lroundf(h)) % 360);
    readoutDeg(CX, CY + 52, 72, 26, b, C_WHITE);
  } else {
    readout(CX, CY + 52, 72, 26, "---", &FreeSansBold12pt7b, C_GREY);
  }
}

// ---- 6. Temperature ----
void pageTemp(const Telem &t) {
  drawDial(TEMP_DIAL);
  char b[16];
  snprintf(b, sizeof b, "%.1f HPA", t.pres);
  textC(b, CX, CY + 80, &FreeSansBold9pt7b, C_GREY, 1);
  dialNeedle(TEMP_DIAL, t.temp);
  snprintf(b, sizeof b, "%.1f", t.temp);
  readoutDeg(CX, CY + 30, 76, 26, b, C_WHITE);
}

// ---- 7. G-meter ----
void pageG(const Telem &t) {
  drawDial(G_DIAL);
  char b[16];
  snprintf(b, sizeof b, "MAX %+.1f", t.gMax);
  textC(b, CX + 40, CY + 78, nullptr, C_ORANGE, 1);
  snprintf(b, sizeof b, "MIN %+.1f", t.gMin);
  textC(b, CX + 40, CY + 90, nullptr, C_BLUE, 1);
  dialPeak(G_DIAL, t.gMin, C_BLUE);
  dialPeak(G_DIAL, t.gMax, C_ORANGE);
  dialNeedle(G_DIAL, t.g);
  snprintf(b, sizeof b, "%.1f", t.g);
  readout(CX, CY + 48, 64, 26, b, &FreeSansBold12pt7b, C_WHITE);
}

// ---- 8. Status ----
void statusLine(int y, const char *label, const char *val, uint8_t c) {
  cv->setFont(&FreeSansBold9pt7b); cv->setTextSize(1);
  cv->setTextColor(C_GREY); cv->setCursor(34, y); cv->print(label);
  cv->setTextColor(c);      cv->setCursor(104, y); cv->print(val);
}

// "BARO IMU SD" (or "... FLASH" when there's no card), each word green if it works, red if not
void sensorFlags(int y, const Telem &t) {
  const char *store = t.onSD ? "SD" : "FLASH";
  char all[24]; snprintf(all, sizeof all, "BARO IMU %s", store);
  int16_t x1, y1; uint16_t w, h;
  cv->setFont(&FreeSansBold9pt7b); cv->setTextSize(1);
  cv->getTextBounds(all, 0, 0, &x1, &y1, &w, &h);
  cv->setCursor(CX - (int)w / 2 - x1, y);
  cv->setTextColor(t.bmpOk ? C_GREEN : C_RED); cv->print("BARO ");
  cv->setTextColor(t.mpuOk ? C_GREEN : C_RED); cv->print("IMU ");
  cv->setTextColor(t.logOk ? C_GREEN : C_RED); cv->print(store);
}

void pageStatus(const Telem &t) {
  face();
  textC("STATUS", CX, 32, &FreeSansBold9pt7b, C_WHITE, 1);
  char b[24];
  if (t.gps == GPS_NODATA)       strcpy(b, "NO DATA");
  else if (t.gps == GPS_GARBLED) strcpy(b, "BAD DATA");
  else snprintf(b, sizeof b, "%d SAT %s", t.sats, t.gps == GPS_FIX ? "FIX" : "NO FIX");
  statusLine(66, "GPS", b, GPS_COLOUR[t.gps]);
  snprintf(b, sizeof b, "%.5f", t.lat); statusLine(88, "LAT", b, C_WHITE);
  snprintf(b, sizeof b, "%.5f", t.lon); statusLine(110, "LON", b, C_WHITE);
  snprintf(b, sizeof b, "%lu s  %lu", (unsigned long)t.logSecs, (unsigned long)t.rows);
  statusLine(132, "LOG", b, t.logOk ? C_WHITE : C_RED);
  if (t.onSD) {
    statusLine(154, "SD", t.logName, t.logOk ? C_GREEN : C_RED);
  } else {
    snprintf(b, sizeof b, "%.0f %% used", t.flashPct);
    statusLine(154, "FLASH", b, t.flashPct > 85 ? C_RED : C_WHITE);
  }
  sensorFlags(180, t);
  textC(t.airborne ? "AIRBORNE" : "ON GROUND", CX, 206, &FreeSansBold9pt7b, t.airborne ? C_ORANGE : C_GREY, 1);
}

// ---- Upload screen (shown once logging stops): where to get the flight, and download progress ----
void pageUpload(const Telem &t) {
  face();
  ringArc(0, 360, 108, 116, C_DGREY);
  if (t.total) ringArc(0, 360.0f * t.sent / t.total, 108, 116, t.sent >= t.total ? C_GREEN : C_ORANGE);
  textC("FLIGHT SAVED", CX, 50, &FreeSansBold9pt7b, C_WHITE, 1);
  textC(t.logName, CX, 70, nullptr, C_GREY, 1);
  textC("JOIN WIFI", CX, CY - 22, nullptr, C_GREY, 1);
  textC(AP_SSID, CX, CY, &FreeSansBold12pt7b, C_WHITE, 1);
  textC("THEN OPEN", CX, CY + 24, nullptr, C_GREY, 1);
  textC("192.168.4.1", CX, CY + 42, &FreeSansBold9pt7b, C_WHITE, 1);
  textC(t.msg, CX, CY + 68, &FreeSansBold9pt7b, t.online ? C_GREEN : C_ORANGE, 1);
}

// "Hold to upload" ring while BOOT is held down
void overlayHold(float f) {
  ringArc(0, 360 * f, 112, 119, C_ORANGE);
  readout(CX, CY - 78, 148, 24, "HOLD: UPLOAD", &FreeSansBold9pt7b, C_ORANGE);
}

// Two dots at the bottom of every page: GPS (green / yellow / red) and, when a phone or laptop
// is on the plane's WiFi, a blue one
void statusDots(const Telem &t, int y = 229) {
  cv->fillCircle(CX - 9, y, 5, C_BLACK);
  cv->fillCircle(CX - 9, y, 4, GPS_COLOUR[t.gps]);
  if (t.online) { cv->fillCircle(CX + 9, y, 5, C_BLACK); cv->fillCircle(CX + 9, y, 4, C_BLUE); }
}

void drawSplash(const Telem &t, const char *msg);

void renderFrame(const Telem &t, uint8_t page) {
  if (t.phase == PH_ZEROING) { drawSplash(t, "Keep still..."); return; }   // "New log" from the dashboard
  if (t.phase == PH_UPLOAD) { pageUpload(t); statusDots(t, 208); return; }   // above the progress ring
  switch (page) {
    case P_ATTITUDE:  pageAttitude(t);  break;
    case P_ALTIMETER: pageAltimeter(t); break;
    case P_VSI:       pageVSI(t);       break;
    case P_SPEED:     pageSpeed(t);     break;
    case P_HEADING:   pageHeading(t);   break;
    case P_TEMP:      pageTemp(t);      break;
    case P_GMETER:    pageG(t);         break;
    default:          pageStatus(t);    break;
  }
  statusDots(t);
  if (t.holdFrac > 0) overlayHold(t.holdFrac);
}

void drawSplash(const Telem &t, const char *msg) {
  face();
  textC("RC FLIGHT", CX, 62, &FreeSansBold12pt7b, C_WHITE, 1);
  textC("LOGGER", CX, 88, &FreeSansBold12pt7b, C_WHITE, 1);
  sensorFlags(132, t);
  textC(msg, CX, 170, &FreeSansBold9pt7b, C_ORANGE, 1);
}
