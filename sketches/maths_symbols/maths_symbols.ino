// University maths on the calculator screen: every page is LaTeX, drawn by MathText.h.
// First the symbols, then formulas from each subject. Pages change by themselves. BOOT button: tap = next, hold = back.
// Arduino: ESP32S3 Dev Module, USB CDC On Boot: Enabled.
#include <SPI.h>
#include <CasioST75256.h>
#include <math.h>
#include "driver/gpio.h"
#include "MathText.h"
#ifdef SET_LOOP_TASK_STACK_SIZE
SET_LOOP_TASK_STACK_SIZE(16 * 1024);            // deeply nested formulas need more room than the usual 8 KB
#endif

SPIClass lcdSpi(FSPI);
CasioST75256 lcd(10, 9, 8, 12, 11, &lcdSpi);    // CS, A0, RSTB, CLK, SDA
MathText m(lcd);

const int SECONDS = 7;                          // time on each page

// Symbol pages: title, then up to four rows.
struct Chart { const char *title, *row[4]; };
const Chart CHARTS[] = {
  {"Greek: small", {"α β γ δ ε ϵ ζ η θ ϑ ι κ", "λ μ ν ξ π ϖ ρ ϱ σ ς τ", "υ φ ϕ χ ψ ω", "x^{αβγδθλμπσφω}"}},
  {"Greek: capital", {"Γ Δ Θ Λ Ξ Π Σ Υ Φ Ψ Ω", "∂ ∇ ℏ ℓ ℘ ℵ ∞ ∅", "Å ° ′ ″ ‰ µ ℧ Ω", "ℝ ℂ ℤ ℕ ℚ ℙ ℒ ℱ ℋ"}},
  {"Operators", {"± ∓ × ÷ · ∗ ∘ √ ∛ ∜", "⊕ ⊖ ⊗ ⊘ ⊙ ⊞ ⊠ † ‡", "∫ ∬ ∭ ∮ ∯ ∰ ∑ ∏ ∐", "⌊x⌋ ⌈x⌉ |x| ‖x‖ ⟨x⟩"}},
  {"Relations", {"= ≠ ≈ ≡ ≢ ∼ ≃ ≅ ∝ ≜ ≔", "< > ≤ ≥ ≪ ≫ ≲ ≳ ≺ ≻", "∥ ∦ ⊥ ∠ ∡ △ □ ○ ◇", "∣ ∤ ≍ ≐ ≟ ≮ ≯ ≰ ≱"}},
  {"Sets and logic", {"∈ ∉ ∋ ⊂ ⊃ ⊆ ⊇ ⊊ ⊄ ∅", "∪ ∩ ∖ ⊎ ∁ ∀ ∃ ∄", "¬ ∧ ∨ ⊻ ⊼ ⊽ ⊤ ⊥", "⊢ ⊨ ∴ ∵ ∎ ✓"}},
  {"Arrows", {"→ ← ↑ ↓ ↔ ↕ ↦ ↪ ↩", "⇒ ⇐ ⇑ ⇓ ⇔ ⇕ ⇏ ↛", "↗ ↘ ↙ ↖ ⇀ ⇁ ⇌ ⇋ ⇄", "↺ ↻ ↶ ↷ ⇝ ↠ ⏚ ⌀"}},
};

// Formula pages: title and LaTeX, centred. A second formula, if there is one, goes underneath.
struct Formula { const char *title, *a, *b; };
const Formula FORMULAS[] = {
  {"Limit", R"(\lim_{x \to 0} \frac{\sin x}{x} = 1)", nullptr},
  {"Derivative", R"(f'(x) = \lim_{h \to 0} \frac{f(x+h) - f(x)}{h})", nullptr},
  {"Integral", R"(\int_{-\infty}^{\infty} e^{-x^2}\,dx = \sqrt{\pi})", nullptr},
  {"Taylor series", R"(f(x) = \sum_{n=0}^{\infty} \frac{f^{(n)}(a)}{n!}(x-a)^n)", nullptr},
  {"Quadratic and nth root", R"(x = \frac{-b \pm \sqrt{b^2-4ac}}{2a})", R"(\sqrt[n]{a^m} = a^{m/n})"},
  {"Nested fraction", R"(\cfrac{1}{1 + \cfrac{1}{1 + \cfrac{1}{x}}} = \frac{x+1}{2x+1})", nullptr},
  {"Gradient, div, curl", R"(\nabla f = \frac{\partial f}{\partial x}\hat{i} + \frac{\partial f}{\partial y}\hat{j} + \frac{\partial f}{\partial z}\hat{k})", R"(\nabla\cdot\vec{F} \quad \nabla\times\vec{F} \quad \nabla^2 f)"},
  {"Stokes", R"(\oint_C \vec{F}\cdot d\vec{r} = \iint_S (\nabla\times\vec{F})\cdot d\vec{S})", nullptr},
  {"Divergence theorem", R"(\oiint_S \vec{F}\cdot\hat{n}\,dS = \iiint_V \nabla\cdot\vec{F}\,dV)", nullptr},
  {"Linear algebra", R"(A = \begin{bmatrix} 2 & -1 & 0 \\ -1 & 2 & -1 \\ 0 & -1 & 2 \end{bmatrix} \quad A\vec{v} = \lambda\vec{v})", nullptr},
  {"Determinant", R"(\begin{vmatrix} a & b \\ c & d \end{vmatrix} = ad - bc)", R"(\det(A - \lambda I) = 0)"},
  {"Augmented matrix", R"(\left[\begin{array}{ccc|c} 1 & 2 & 3 & 4 \\ 0 & 1 & 5 & 6 \\ 0 & 0 & 1 & 7 \end{array}\right])", nullptr},
  {"Differential equation", R"(\frac{d^2y}{dx^2} + p(x)\frac{dy}{dx} + q(x)y = 0)", nullptr},
  {"Laplace transform", R"(\mathcal{L}\{f\} = \int_0^{\infty} f(t)e^{-st}\,dt)", nullptr},
  {"Fourier series", R"(a_n = \frac{2}{L}\int_0^L f(x)\cos\frac{n\pi x}{L}\,dx)", nullptr},
  {"Piecewise", R"(u(t) = \begin{cases} 0 & t < 0 \\ 1 & t \geq 0 \end{cases})", nullptr},
  {"Discrete maths", R"(\forall \varepsilon > 0\ \exists \delta > 0 : P \implies Q)", R"(\binom{n}{k} = \frac{n!}{k!(n-k)!})"},
  {"Number theory", R"(a \equiv b \pmod{n} \iff n \mid a-b)", R"(\overline{A \cup B} = \overline{A} \cap \overline{B})"},
  {"Normal distribution", R"(f(x) = \frac{1}{\sigma\sqrt{2\pi}} e^{-\frac{(x-\mu)^2}{2\sigma^2}})", nullptr},
  {"Bayes", R"(P(A_i \mid B) = \frac{P(B \mid A_i)P(A_i)}{\sum_j P(B \mid A_j)P(A_j)})", nullptr},
  {"Statistics", R"(\bar{x} \pm z_{\alpha/2}\frac{\sigma}{\sqrt{n}})", R"(s^2 = \frac{1}{n-1}\sum_{i=1}^{n}(x_i-\bar{x})^2)"},
  {"Statics", R"(\sum \vec{F} = \vec{0} \quad \sum \vec{M}_O = \vec{r}\times\vec{F})", R"(\sum F_x = 0 \quad \sum F_y = 0)"},
  {"Solids", R"(\sigma = \frac{My}{I} \quad \tau = \frac{VQ}{It} \quad \delta = \frac{PL}{AE})", R"(\tau = \frac{T\rho}{J})"},
  {"Dynamics", R"(\vec{a} = (\ddot{r} - r\dot{\theta}^2)\hat{e}_r + (r\ddot{\theta} + 2\dot{r}\dot{\theta})\hat{e}_\theta)", R"(m\ddot{x} + c\dot{x} + kx = F_0\cos\omega t)"},
  {"Lagrange", R"(\frac{d}{dt}\left(\frac{\partial L}{\partial \dot{q}_i}\right) - \frac{\partial L}{\partial q_i} = Q_i)", nullptr},
  {"Maxwell 1", R"(\nabla\cdot\vec{E} = \frac{\rho}{\varepsilon_0} \qquad \nabla\cdot\vec{B} = 0)", R"(\nabla\times\vec{E} = -\frac{\partial\vec{B}}{\partial t})"},
  {"Maxwell 2", R"(\nabla\times\vec{B} = \mu_0\vec{J} + \mu_0\varepsilon_0\frac{\partial\vec{E}}{\partial t})", nullptr},
  {"Biot-Savart", R"(\vec{B} = \frac{\mu_0}{4\pi}\int \frac{I\,d\vec{l}\times\hat{r}}{r^2})", nullptr},
  {"Circuits", R"(\tilde{Z} = R + j\left(\omega L - \frac{1}{\omega C}\right))", R"(R_1 \parallel R_2 \quad 5\,\Omega \quad 10\,\mu F \quad V\angle 30^\circ)"},
  {"Quantum", R"(i\hbar\frac{\partial\Psi}{\partial t} = -\frac{\hbar^2}{2m}\nabla^2\Psi + V\Psi)", R"(\Delta x\,\Delta p \geq \frac{\hbar}{2} \quad \langle\psi|\hat{H}|\psi\rangle)"},
  {"Thermodynamics", R"(\oint \frac{\delta Q}{T} \leq 0 \quad \eta = 1 - \frac{T_C}{T_H})", R"(\dot{Q} = -kA\frac{dT}{dx})"},
  {"Fluids: Navier-Stokes", R"(\rho\left(\frac{\partial\vec{v}}{\partial t} + \vec{v}\cdot\nabla\vec{v}\right) = -\nabla p + \mu\nabla^2\vec{v})", nullptr},
  {"Relativity", R"(\gamma = \frac{1}{\sqrt{1 - \frac{v^2}{c^2}}})", nullptr},
  {"Control", R"(G(s) = \frac{\omega_n^2}{s^2 + 2\zeta\omega_n s + \omega_n^2})", nullptr},
  {"Chemistry", R"(\ce{2H2 + O2 -> 2H2O})", R"(K_c = \frac{[C]^c[D]^d}{[A]^a[B]^b} \quad A \rightleftharpoons B)"},
};
const int CHART_COUNT = sizeof CHARTS / sizeof CHARTS[0], COUNT = CHART_COUNT + sizeof FORMULAS / sizeof FORMULAS[0];

void draw(int p) {
  lcd.clear();
  if (p < CHART_COUNT) {
    m.title(CHARTS[p].title, p + 1, COUNT);
    for (int i = 0; i < 4; i++) m.text(4, 14 + 13 * i, CHARTS[p].row[i]);
    return;
  }
  const Formula &f = FORMULAS[p - CHART_COUNT];
  m.title(f.title, p + 1, COUNT);
  if (!f.b) { m.mathCentered(37, f.a); return; }
  MathText::Box a = m.mathBox(f.a), b = m.mathBox(f.b);
  int ha = a.up + a.dn + 1, hb = b.up + b.dn + 1, gap = (52 - ha - hb) / 3;     // share the 52 rows under the title evenly
  if (gap < 0) gap = 0;
  m.mathCentered(11 + gap + ha / 2, f.a); m.mathCentered(11 + 2 * gap + ha + hb / 2, f.b);
}

int page = 0, drawn = -1, repeats = 0; uint32_t started = 0, pressed = 0, lastFull = 0; bool wasDown = false, held = false;
void turn(int d) { page = (page + d + COUNT) % COUNT; started = millis(); }

void setup() {
  digitalWrite(7, LOW); pinMode(7, OUTPUT); digitalWrite(7, LOW);        // calculator's own chip off, always first
  delay(200);
  for (int p : {13, 14}) { pinMode(p, OUTPUT); digitalWrite(p, HIGH); }  // optional screen power wire
  pinMode(0, INPUT_PULLUP);
  delay(200);
  lcd.begin(250000);                                                     // slow, gentle signals suit long wires
  for (int p : {8, 9, 10, 11, 12}) gpio_set_drive_capability((gpio_num_t)p, GPIO_DRIVE_CAP_0);
  started = millis();
}

void loop() {
  uint32_t now = millis();
  bool down = digitalRead(0) == LOW;
  if (down && !wasDown) { pressed = now; held = false; }
  if (down && !held && now - pressed > 600) { held = true; turn(-1); }
  if (!down && wasDown && !held && now - pressed > 20) turn(1);
  wasDown = down;
  if (!down && millis() - started > SECONDS * 1000UL) turn(1);
  if (page != drawn) { drawn = page; repeats = 2; draw(page); }
  if (repeats > 0 || now - lastFull > 1000) { lastFull = now; if (repeats) repeats--; lcd.display(true); }   // resend to repair lost data
  delay(20);
}
