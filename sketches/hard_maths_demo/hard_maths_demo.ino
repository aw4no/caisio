// Arduino: ESP32S3 Dev Module, USB CDC On Boot: Enabled.
// Ten live maths and physics screens on the Casio display. BOOT button = next screen.
// Everything is calculated on the ESP32 while you watch; nothing is a stored picture.
#include <SPI.h>
#include <CasioST75256.h>
#include <math.h>
#include "driver/gpio.h"

SPIClass lcdSpi(FSPI);
CasioST75256 lcd(10, 9, 8, 12, 11, &lcdSpi);   // CS, A0, RSTB, CLK, SDA
const float PI_F = 3.14159265f;
const uint32_t SCENE_MS = 11000;

// ---------- text with maths symbols ----------
// \1 theta  \2 mu  \3 pi  \4 Sigma  \5 omega  \6 infinity  \7 plus-minus  \10 degree    ^c raised, _c lowered
const uint8_t SYM[8][5] = {
  {0x3E,0x49,0x49,0x49,0x3E}, {0xFC,0x40,0x40,0x20,0x7C}, {0x04,0x7C,0x04,0x7C,0x04}, {0x63,0x55,0x49,0x41,0x63},
  {0x38,0x40,0x30,0x40,0x38}, {0x18,0x24,0x18,0x24,0x18}, {0x44,0x44,0x5F,0x44,0x44}, {0x06,0x09,0x09,0x06,0x00}};
const char TINY_C[] = "0123456789-+.xytnkABRi";
const uint8_t TINY[][3] = {                     // 3x5, bit 0 = top
  {31,17,31},{18,31,16},{29,21,23},{21,21,31},{7,4,31},{23,21,29},{31,21,29},{1,1,31},{31,21,31},{23,21,31},
  {4,4,4},{4,14,4},{0,16,0},{27,4,27},{19,12,3},{2,31,18},{30,2,28},{31,4,27},{30,5,30},{31,21,10},{31,5,26},{0,29,0}};

int tiny(int x, int y, char c, uint8_t col = 3) {
  const char *p = strchr(TINY_C, c);
  if (p && c) for (int i = 0; i < 3; i++) for (int j = 0; j < 5; j++) if (TINY[p - TINY_C][i] >> j & 1) lcd.drawPixel(x + i, y + j, col);
  return 4;
}
int text(int x, int y, const char *s, uint8_t col = 3) {
  for (; *s; s++) {
    uint8_t c = *s;
    if (c == '^' && s[1]) x += tiny(x, y - 2, *++s, col);
    else if (c == '_' && s[1]) x += tiny(x, y + 4, *++s, col);
    else if (c >= 1 && c <= 8) {
      for (int i = 0; i < 5; i++) for (int j = 0; j < 8; j++) if (SYM[c - 1][i] >> j & 1) lcd.drawPixel(x + i, y + j, col);
      x += 6;
    } else { lcd.drawChar(x, y, c, col, -1, 1); x += 6; }
  }
  return x;
}
int textf(int x, int y, const char *f, ...) {
  char b[48]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a);
  return text(x, y, b);
}
void integralSign(int x, int y, int h) {
  lcd.drawFastVLine(x + 3, y + 2, h - 4); lcd.drawPixel(x + 4, y + 1); lcd.drawPixel(x + 5, y); lcd.drawPixel(x + 6, y + 1);
  lcd.drawPixel(x + 2, y + h - 2); lcd.drawPixel(x + 1, y + h - 1); lcd.drawPixel(x, y + h - 2);
}
void arrow(float x0, float y0, float x1, float y1, uint8_t col = 3) {
  lcd.drawLine(lroundf(x0), lroundf(y0), lroundf(x1), lroundf(y1), col);
  float a = atan2f(y1 - y0, x1 - x0);
  for (float d : {2.6f, -2.6f}) lcd.drawLine(lroundf(x1), lroundf(y1), lroundf(x1 + 4 * cosf(a + d)), lroundf(y1 + 4 * sinf(a + d)), col);
}
template <class F> void rk4(float *y, int n, float h, F f) {
  float k1[4], k2[4], k3[4], k4[4], t[4];
  f(y, k1); for (int i = 0; i < n; i++) t[i] = y[i] + h / 2 * k1[i];
  f(t, k2); for (int i = 0; i < n; i++) t[i] = y[i] + h / 2 * k2[i];
  f(t, k3); for (int i = 0; i < n; i++) t[i] = y[i] + h * k3[i];
  f(t, k4); for (int i = 0; i < n; i++) y[i] += h / 6 * (k1[i] + 2 * k2[i] + 2 * k3[i] + k4[i]);
}

// ---------- 1. free body diagram: block sliding down a rough slope ----------
void sceneIncline(float t, bool) {
  const float m = 2, mu = 0.2f, g = 9.81f, th = PI_F / 6;
  const float N = m * g * cosf(th), f = mu * N, a = g * (sinf(th) - mu * cosf(th));
  lcd.drawLine(3, 60, 95, 60 - lroundf(92 * tanf(th))); lcd.drawFastHLine(3, 60, 92);
  for (int x = 6; x < 95; x += 6) lcd.drawLine(x, 60, x - 2, 62, 1);
  lcd.drawArc(3, 60, 19, -30, 0); text(25, 51, "\1");
  float tt = fmodf(t, 3.2f), s = tt < 0.7f ? 0 : 0.5f * a * (tt - 0.7f) * (tt - 0.7f) * 2.2f;   // slides with the real a
  if (s > 21) s = 21;
  float ux = cosf(th), uy = -sinf(th), nx = -sinf(th), ny = -cosf(th);      // up the slope, away from the slope
  float bx = 68 - s * ux, by = 60 - (68 - 3) * tanf(th) - s * uy, w = 7, h = 9;
  float cx = bx + nx * h / 2, cy = by + ny * h / 2;
  int px[4], py[4]; const int sx[4] = {-1, 1, 1, -1}, sy[4] = {0, 0, 1, 1};
  for (int i = 0; i < 4; i++) { px[i] = lroundf(bx + sx[i] * w * ux + sy[i] * h * nx); py[i] = lroundf(by + sx[i] * w * uy + sy[i] * h * ny); }
  lcd.fillTriangle(px[0], py[0], px[1], py[1], px[2], py[2], 1); lcd.fillTriangle(px[0], py[0], px[2], py[2], px[3], py[3], 1);
  for (int i = 0; i < 4; i++) lcd.drawLine(px[i], py[i], px[(i + 1) % 4], py[(i + 1) % 4]);
  const float k = 0.95f;
  arrow(cx, cy, cx, cy + m * g * k); text(cx + 3, cy + m * g * k - 6, "mg");
  arrow(cx, cy, cx + nx * N * k, cy + ny * N * k); text(cx + nx * N * k - 8, max(0.0f, cy + ny * N * k - 2), "N");
  arrow(cx + w * ux, cy + w * uy, cx + (w + 11) * ux, cy + (w + 11) * uy); text(cx + (w + 11) * ux + 2, cy + (w + 11) * uy - 5, "f");
  text(101, 1, "m=2kg \1=30\10");
  if (t > 1) textf(101, 13, "N=mg cos\1");
  if (t > 1) textf(101, 22, " =%.1f N", N);
  if (t > 2.5f) textf(101, 33, "f=\2N=%.1f N", f);
  if (t > 4) { text(101, 44, "\4F=ma gives"); lcd.drawRect(100, 52, 84, 11); textf(103, 54, "a=%.2f m/s", a); tiny(170, 54, '2'); }
}

// ---------- 2. beam: load, shear and bending moment ----------
void sceneBeam(float t, bool) {
  const float L = 6, P = 12, A = 0.5f + 5 * (0.5f - 0.5f * cosf(t * 0.55f)), Ra = P * (L - A) / L, Rb = P - Ra;
  auto X = [&](float x) { return 14 + x * 17; };
  const int y0 = 14;
  lcd.fillRect(X(0), y0, 103, 3); arrow(X(A), 1, X(A), y0 - 1); text(A < 3 ? X(A) + 4 : X(A) - 28, 1, "12kN");
  lcd.fillTriangle(X(0), y0 + 3, X(0) - 4, y0 + 8, X(0) + 4, y0 + 8); lcd.drawCircle(X(L), y0 + 6, 3);
  text(0, 28, "V"); text(0, 50, "M");
  const int yv = 33, ym = 45;
  lcd.drawFastHLine(X(0), yv, 103, 2); lcd.drawFastHLine(X(0), ym, 103, 2);
  for (int i = 0; i <= 102; i++) {
    float x = i / 17.0f, V = x < A ? Ra : -Rb, M = x < A ? Ra * x : Rb * (L - x);
    int v = lroundf(yv - V * 0.62f), b = lroundf(ym + M * 0.93f);
    lcd.drawFastVLine(X(0) + i, min(yv, v), abs(v - yv) + 1, 1); lcd.drawPixel(X(0) + i, v);
    lcd.drawFastVLine(X(0) + i, ym, b - ym + 1, 1); lcd.drawPixel(X(0) + i, b);
  }
  lcd.drawLine(X(A), yv - Ra * 0.62f, X(A), yv + Rb * 0.62f);
  textf(127, 1, "a=%.1f m", A);
  textf(127, 15, "R_A=%.1fkN", Ra); textf(127, 27, "R_B=%.1fkN", Rb);
  text(127, 40, "Mmax=Pab/L"); textf(127, 51, "=%.1f kNm", P * A * (L - A) / L);
}

// ---------- 3. damped oscillator ----------
void sceneOscillator(float t, bool) {
  const float c = 0.4f, k = 4, s = c / 2, w = sqrtf(k - s * s);
  auto x = [&](float u) { return expf(-s * u) * (cosf(w * u) + s / w * sinf(w * u)); };
  const float span = 10; float now = min(t * 1.1f, span);
  text(38, 1, "x\"+0.4x'+4x=0"); text(127, 1, "r=-.2\7" "1.99i");
  int my = 36 + lroundf(15 * -x(now));                                      // spring and mass
  lcd.drawFastHLine(4, 1, 26); for (int i = 6; i < 30; i += 4) lcd.drawLine(i, 1, i + 2, -1);
  int lx = 17, ly = 2;
  for (int i = 1; i <= 9; i++) { int ny = 2 + (my - 7) * i / 9, nx = i == 9 ? 17 : (i & 1 ? 23 : 11); lcd.drawLine(lx, ly, nx, ny); lx = nx; ly = ny; }
  lcd.fillRect(9, my - 5, 17, 11, 2); lcd.drawRect(9, my - 5, 17, 11); text(15, my - 3, "m");
  const int X0 = 38, Y0 = 37; lcd.drawFastHLine(X0, Y0, 152, 2); lcd.drawFastVLine(X0, 12, 50, 2);
  int py = 0;
  for (int i = 0; i <= 150; i++) {
    float u = i * span / 150; int e = lroundf(23 * expf(-s * u));
    if (i % 3 == 0) { lcd.drawPixel(X0 + i, Y0 - e, 2); lcd.drawPixel(X0 + i, Y0 + e, 2); }
    if (u > now) continue;
    int y = Y0 - lroundf(23 * x(u)); if (i) lcd.drawLine(X0 + i - 1, py, X0 + i, y); py = y;
  }
  lcd.fillCircle(X0 + now * 150 / span, Y0 - lroundf(23 * x(now)), 2);
  textf(140, 54, "x=%+.2f", x(now));
}

// ---------- 4. slope field with RK4 solutions ----------
void sceneSlope(float t, bool) {
  auto X = [](float x) { return lroundf(60 + x * 20); }; auto Y = [](float y) { return lroundf(31 - y * 20); };
  for (float x = -2.8f; x < 3; x += 0.4f) for (float y = -1.4f; y < 1.6f; y += 0.4f) {
    float a = atanf(x - y), dx = 3 * cosf(a), dy = 3 * sinf(a);
    lcd.drawLine(lroundf(X(x) - dx), lroundf(Y(y) + dy), lroundf(X(x) + dx), lroundf(Y(y) - dy), 1);
  }
  lcd.drawFastHLine(0, 31, 121, 2); lcd.drawFastVLine(60, 0, 63, 2);
  lcd.setClipRect(0, 0, 121, 63);
  float reach = -3 + t * 1.1f;
  for (float y0 : {1.6f, 0.2f, -1.6f, -3.2f, -3.7f, -4.3f}) {
    float y = y0; int px = X(-3), py = Y(y);
    for (float x = -3; x < 3 && x < reach; x += 0.05f) {
      float s[2] = {y, x};
      rk4(s, 2, 0.05f, [](const float *u, float *d) { d[0] = u[1] - u[0]; d[1] = 1; });
      y = s[0]; int nx = X(x + 0.05f), ny = constrain((int)Y(y), -200, 200);
      lcd.drawLine(px, py, nx, ny); px = nx; py = ny;
    }
  }
  lcd.clearClipRect(); lcd.drawFastVLine(121, 0, 63);
  text(126, 2, "dy"); lcd.drawFastHLine(125, 11, 14); text(126, 13, "dx"); text(143, 8, "= x-y");
  text(126, 28, "RK4 solver");
  if (t > 5.5f) { text(126, 42, "y=x-1"); text(132, 53, "+Ce^-^x"); }
}

// ---------- 5. Gaussian integral ----------
void sceneGauss(float t, bool) {
  int n = min(60, 2 + (int)(t * t * 1.4f)); float h = 6.0f / n, sum = 0;
  auto X = [](float x) { return lroundf(56 + x * 18); }; auto Y = [](float y) { return lroundf(59 - y * 50); };
  for (int i = 0; i < n; i++) {
    float x = -3 + (i + 0.5f) * h, y = expf(-x * x); sum += y * h;
    int a = X(x - h / 2), b = X(x + h / 2), top = Y(y);
    lcd.fillRect(a, top, b - a, 60 - top, 1); if (b - a > 3) lcd.drawRect(a, top, b - a + 1, 60 - top, 2);
  }
  for (int i = 0; i < 108; i++) lcd.drawLine(X(-3) + i, Y(expf(-sq(-3 + i / 18.0f))), X(-3) + i + 1, Y(expf(-sq(-3 + (i + 1) / 18.0f))));
  lcd.drawFastHLine(0, 60, 112); lcd.drawFastVLine(56, 2, 60, 2);
  integralSign(118, 5, 20); text(125, 0, "\6"); text(121, 26, "-\6"); text(131, 12, "e"); tiny(137, 7, '-'); tiny(141, 7, 'x'); tiny(145, 4, '2');
  text(151, 12, "dx=");
  lcd.drawLine(170, 15, 172, 19); lcd.drawLine(172, 19, 175, 9); lcd.drawFastHLine(175, 9, 9); text(177, 12, "\3");
  textf(118, 39, "n=%d", n); lcd.drawRect(116, 49, 75, 12); textf(119, 52, "sum=%.5f", sum);
}

// ---------- 6. Fourier series of a square wave ----------
void sceneFourier(float t, bool) {
  int terms = min(16, 1 + (int)(t * 1.7f)), py = 0; const int Y0 = 39;
  lcd.drawFastHLine(0, Y0, 192, 1);
  for (int i = 0; i < 192; i++) {
    float x = i * 4 * PI_F / 192, y = 0;
    int q = sinf(x) >= 0 ? 1 : -1; lcd.drawPixel(i, Y0 - q * 17, 2);
    for (int k = 0; k < terms; k++) y += sinf((2 * k + 1) * x) / (2 * k + 1);
    int yy = Y0 - lroundf(17 * 4 / PI_F * y); if (i) lcd.drawLine(i - 1, py, i, yy); py = yy;
  }
  text(1, 4, "f(x)="); text(33, 0, "4"); lcd.drawFastHLine(32, 8, 8); text(33, 10, "\3");
  text(43, 4, "\4"); text(53, 0, "sin kx"); lcd.drawFastHLine(52, 8, 38); text(68, 10, "k");
  textf(105, 4, "k=1,3..%d", 2 * terms - 1);
}

// ---------- 7. rotating 3D surface ----------
void sceneSurface(float t, bool) {
  const int N = 17; static int16_t sx[N][N], sy[N][N]; static float depth[N][N];
  float a = t * 0.5f, ca = cosf(a), sa = sinf(a), wave = t * 1.6f;
  for (int i = 0; i < N; i++) for (int j = 0; j < N; j++) {
    float x = (i - 8) * 1.15f, y = (j - 8) * 1.15f, r = sqrtf(x * x + y * y) + 0.001f, z = 7.5f * sinf(r) / r + 0.35f * sinf(r - wave);
    float u = x * ca - y * sa, v = x * sa + y * ca;
    sx[i][j] = lroundf(82 + u * 6.2f); sy[i][j] = lroundf(41 + v * 1.75f - z * 4.0f); depth[i][j] = v;
  }
  static uint16_t order[(N - 1) * (N - 1)]; int n = 0;
  auto dep = [&](int q) { int i = q / N, j = q % N; return depth[i][j] + depth[i + 1][j + 1]; };
  for (int i = 0; i < N - 1; i++) for (int j = 0; j < N - 1; j++) order[n++] = i * N + j;
  for (int g = n / 2; g; g /= 2) for (int i = g; i < n; i++) { uint16_t v = order[i]; float d = dep(v); int j = i; for (; j >= g && dep(order[j - g]) > d; j -= g) order[j] = order[j - g]; order[j] = v; }
  for (int q = 0; q < n; q++) {
    int i = order[q] / N, j = order[q] % N;
    int X[4] = {sx[i][j], sx[i + 1][j], sx[i + 1][j + 1], sx[i][j + 1]}, Y[4] = {sy[i][j], sy[i + 1][j], sy[i + 1][j + 1], sy[i][j + 1]};
    lcd.fillTriangle(X[0], Y[0], X[1], Y[1], X[2], Y[2], 0); lcd.fillTriangle(X[0], Y[0], X[2], Y[2], X[3], Y[3], 0);
    for (int k = 0; k < 4; k++) lcd.drawLine(X[k], Y[k], X[(k + 1) % 4], Y[(k + 1) % 4], 3);
  }
  text(150, 2, "z ="); text(153, 13, "sin r"); lcd.drawFastHLine(152, 22, 32); text(165, 25, "r");
}

// ---------- 8. Lorenz attractor ----------
void sceneLorenz(float t, bool first) {
  const int M = 1100; static float px[M], py[M], pz[M], s[3]; static int n;
  if (first) { n = 0; s[0] = 1; s[1] = 1; s[2] = 20; }
  for (int k = 0; k < 14; k++) {
    rk4(s, 3, 0.008f, [](const float *u, float *d) { d[0] = 10 * (u[1] - u[0]); d[1] = u[0] * (28 - u[2]) - u[1]; d[2] = u[0] * u[1] - 8.0f / 3 * u[2]; });
    if (n == M) { memmove(px, px + 1, (M - 1) * 4); memmove(py, py + 1, (M - 1) * 4); memmove(pz, pz + 1, (M - 1) * 4); n--; }
    px[n] = s[0]; py[n] = s[1]; pz[n++] = s[2];
  }
  float a = 0.5f + t * 0.25f, ca = cosf(a), sa = sinf(a); int lx = 0, ly = 0;
  for (int i = 0; i < n; i++) {
    int x = lroundf(55 + (px[i] * ca - py[i] * sa) * 1.95f), y = lroundf(62 - pz[i] * 1.22f);
    if (i) lcd.drawLine(lx, ly, x, y, i > n - 250 ? 3 : i > n / 2 ? 2 : 1);
    lx = x; ly = y;
  }
  lcd.fillCircle(lx, ly, 2);
  text(116, 1, "Chaos:"); text(116, 14, "x'=10(y-x)"); text(116, 26, "y'=x(28-z)-y"); text(116, 38, "z'=xy-8z/3"); textf(116, 53, "x=%.2f", s[0]);
}

// ---------- 9. double pendulum ----------
void scenePendulum(float t, bool first) {
  const int M = 260; static float s[4]; static int16_t tx[M], ty[M]; static int n; static float last;
  if (first) { s[0] = 2.2f; s[1] = 2.6f; s[2] = s[3] = 0; n = 0; last = t; }
  int steps = constrain((int)((t - last) / 0.004f), 1, 40); last = t;
  for (int k = 0; k < steps; k++) rk4(s, 4, 0.004f, [](const float *u, float *d) {        // m1 = m2 = 1 kg, l1 = l2 = 1 m
    float D = u[0] - u[1], g = 9.81f, q = 3 - cosf(2 * D);
    d[0] = u[2]; d[1] = u[3];
    d[2] = (-3 * g * sinf(u[0]) - g * sinf(u[0] - 2 * u[1]) - 2 * sinf(D) * (u[3] * u[3] + u[2] * u[2] * cosf(D))) / q;
    d[3] = 2 * sinf(D) * (2 * u[2] * u[2] + 2 * g * cosf(u[0]) + u[3] * u[3] * cosf(D)) / q;
  });
  const int cx = 55, cy = 31, l = 15;
  float x1 = cx + l * sinf(s[0]), y1 = cy + l * cosf(s[0]), x2 = x1 + l * sinf(s[1]), y2 = y1 + l * cosf(s[1]);
  if (n == M) { memmove(tx, tx + 1, (M - 1) * 2); memmove(ty, ty + 1, (M - 1) * 2); n--; }
  tx[n] = lroundf(x2); ty[n++] = lroundf(y2);
  for (int i = 1; i < n; i++) lcd.drawLine(tx[i - 1], ty[i - 1], tx[i], ty[i], i > n - 60 ? 2 : 1);
  lcd.drawThickLine(cx, cy, lroundf(x1), lroundf(y1), 2); lcd.drawThickLine(lroundf(x1), lroundf(y1), lroundf(x2), lroundf(y2), 2);
  lcd.fillCircle(lroundf(x1), lroundf(y1), 3); lcd.fillCircle(lroundf(x2), lroundf(y2), 3); lcd.drawCircle(cx, cy, 2);
  float E = s[2] * s[2] + 0.5f * s[3] * s[3] + s[2] * s[3] * cosf(s[0] - s[1]) - 9.81f * (2 * cosf(s[0]) + cosf(s[1]));
  text(108, 1, "Double"); text(108, 10, "pendulum"); textf(108, 24, "\1_1=%.0f\10", fmodf(s[0] * 57.2958f, 360)); textf(108, 37, "\1_2=%.0f\10", fmodf(s[1] * 57.2958f, 360));
  textf(108, 52, "E=%.2f J", E);
}

// ---------- 10. Mandelbrot zoom ----------
void sceneMandelbrot(float t, bool) {
  float z = powf(2.0f, -t * 0.85f), half = 1.35f * z; const float cx = -0.743643f, cy = 0.131826f; int maxIt = 40 + t * 9;
  float ox = cx - 0.0f, st = half / 31.5f;
  for (int j = 0; j < 63; j++) for (int i = 0; i < 192; i++) {
    float a = ox + (i - 96) * st, b = cy - (j - 31) * st, x = 0, y = 0, x2 = 0, y2 = 0; int k = 0;
    while (k < maxIt && x2 + y2 < 16) { y = 2 * x * y + b; x = x2 - y2 + a; x2 = x * x; y2 = y * y; k++; }
    lcd.drawPixel(i, j, k == maxIt ? 3 : (k / 2) % 3);
  }
  lcd.fillRect(0, 53, 85, 10, 0); text(2, 55, "z=z^2+c"); textf(50, 55, "x%.0f", 1 / z);
}

typedef void (*Scene)(float, bool);
const Scene SCENES[] = {sceneIncline, sceneBeam, sceneOscillator, sceneSlope, sceneGauss, sceneFourier, sceneSurface, sceneLorenz, scenePendulum, sceneMandelbrot};
const int COUNT = sizeof SCENES / sizeof SCENES[0];
int current = 0; uint32_t started = 0; bool fresh = true, wasDown = false;

// Sends the picture. The screen cannot report lost data, so a new page is sent whole twice, then again every second.
void show(int page) {
  static int last = -1, repeats = 0; static uint32_t lastFull = 0;
  if (page != last) { last = page; repeats = 2; }
  bool full = repeats > 0 || millis() - lastFull > 1000;
  if (full) { lastFull = millis(); if (repeats) repeats--; }
  lcd.display(full);
}

void setup() {
  digitalWrite(7, LOW); pinMode(7, OUTPUT); digitalWrite(7, LOW);     // Casio chip off
  delay(200);
  for (int p : {13, 14}) { pinMode(p, OUTPUT); digitalWrite(p, HIGH); }  // same as the test that worked
  pinMode(0, INPUT_PULLUP);
  delay(200);
  lcd.begin(250000);                                                     // slow, gentle signals suit long wires
  for (int p : {8, 9, 10, 11, 12}) gpio_set_drive_capability((gpio_num_t)p, GPIO_DRIVE_CAP_0);
}

void loop() {
  uint32_t now = millis();
  bool down = digitalRead(0) == LOW, next = (down && !wasDown) || (!fresh && now - started > SCENE_MS);
  wasDown = down;
  if (next) { current = (current + 1) % COUNT; fresh = true; }
  bool first = fresh; if (first) { started = now; fresh = false; }
  lcd.clear();
  SCENES[current]((now - started) / 1000.0f, first);
  show(current);
}
