// MathPage - shows an ordinary AI answer (Markdown with LaTeX) as clean pages on the 192 x 63 screen. MIT licence.
//
//   MathPage doc(lcd, m);
//   int pages = doc.open(text);     // text must stay in memory
//   doc.draw(0);                    // clears the screen and draws one page
//
// Understands: # headings (each starts a page), paragraphs, - and 1. lists, simple tables, $inline$ and \(inline\) maths,
// $$display$$ and \[display\] maths, align and gather. Long lines wrap, long formulas break at = or +, tall pages split.
#pragma once
#include "MathText.h"

class MathPage {
 public:
  MathPage(CasioST75256 &screen, MathText &maths) : lcd(screen), m(maths) {}
  int open(const char *text) { md = text; want = -1; layout(); total = page + 1; if (total > MAX_PAGES) total = MAX_PAGES; return total; }
  void draw(int p) { lcd.clear(); want = p; layout(); }
  int pages() const { return total; }

 private:
  static const int MAX_PAGES = 99, MAX_TOKENS = 40, WIDTH = 186, SIZE = 600;
  struct Token { const char *s; int16_t len, w; uint8_t math, gap; };
  CasioST75256 &lcd; MathText &m;
  const char *md = ""; int want = -1, page = 0, total = 0, y = 0, count = 0, indent = 0;
  uint8_t used[MAX_PAGES] = {0}, lines[MAX_PAGES] = {0};   // rows and lines on each page, to spread them evenly
  Token tok[MAX_TOKENS]; int n = 0, lineW = 0;
  char title[48] = "", buf[SIZE], scan[SIZE];

  static int imin(int a, int b) { return a < b ? a : b; }
  static int imax(int a, int b) { return a > b ? a : b; }
  static bool is(const char *s, const char *end, const char *w) { size_t k = strlen(w); return (size_t)(end - s) >= k && !strncmp(s, w, k); }
  static bool blank(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }
  static bool alpha(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
  const char *copy(const char *s, int len) {
    while (len && blank(*s)) { s++; len--; }
    while (len && blank(s[len - 1])) len--;
    len = imin(len, SIZE - 1); memcpy(buf, s, len); buf[len] = 0; return buf;
  }

  // ---------- pages ----------
  int top() const { return title[0] ? 13 : 1; }
  void newPage() { if (count) { page++; count = 0; } y = top(); }
  int place(int h) {                                 // finds room for a line of height h, returns its first row
    if (count && y + h > 63) newPage();
    int extra = 0;
    if (page < MAX_PAGES) {
      if (want < 0) { used[page] = imin(255, y + h - top()); lines[page] = count + 1; }
      else { int spare = 63 - top() - used[page], k = lines[page] + 1; extra = spare > 0 ? imin(4, spare / k) * (count + 1) : 0; if (lines[page] == 1) extra = imax(0, spare / 2); }
    }
    if (!count && want == page && title[0]) m.title(title, page + 1, total);
    int row = y + extra; y += h + 3; count++; return row;
  }

  // ---------- running text ----------
  void flush() {
    if (!n) return;
    int up = 6, dn = 0;
    for (int i = 0; i < n; i++) if (tok[i].math) { MathText::Box b = m.mathBox(copy(tok[i].s, tok[i].len)); up = imax(up, b.up); dn = imax(dn, b.dn); } else dn = imax(dn, 1);
    int row = place(up + dn + 1), x = 3 + indent;
    if (want == page) for (int i = 0; i < n; i++) {
      x += i ? tok[i].gap : 0; copy(tok[i].s, tok[i].len);
      if (tok[i].math == 1) m.math(x, row + up - 6, buf); else if (tok[i].math == 2) m.text(x, row + up - 6, buf); else m.raw(x, row + up - 6, buf);
      x += tok[i].w;
    }
    n = 0; lineW = 0;
  }
  void add(const char *s, int len, uint8_t math, bool space) {
    if (len <= 0) return;
    int w; copy(s, len);
    if (math == 1) {
      MathText::Box b = m.mathBox(buf); w = b.w;
      if (w > WIDTH - indent || b.up + b.dn > 48) { flush(); formula(s, len); return; }
    } else {
      if (strchr(buf, '^') || (buf[0] && buf[1] == '_' && buf[2])) math = 2;             // x^2 typed without $
      w = math ? m.width(buf) : m.raw(0, 0, buf, 0, false);
      if (w > WIDTH - indent && len > 24) {                                                // one endless word
        int cut = 24; while (cut > 1 && (s[cut] & 0xC0) == 0x80) cut--;
        add(s, cut, 0, space); add(s + cut, len - cut, 0, false); return;
      }
    }
    bool glue = !space && !math && len <= 2 && n;                                          // comma or full stop stays with its word
    int gap = n && space ? 5 : 0;
    if (n == MAX_TOKENS || (n && !glue && lineW + gap + w > WIDTH - indent)) { flush(); gap = 0; }
    tok[n++] = {s, (int16_t)len, (int16_t)w, math, (uint8_t)gap}; lineW += gap + w;
  }
  static const char *closing(const char *s, const char *end, const char *mark) {
    for (; s < end; s++) { if (is(s, end, mark)) return s; if (*s == '\\' && s + 1 < end) s++; }
    return nullptr;
  }
  void words(const char *s, const char *end) {
    bool space = false;
    while (s < end) {
      if (blank(*s)) { space = true; s++; continue; }
      if (is(s, end, "**") || is(s, end, "__")) { s += 2; continue; }                       // bold marks
      if (*s == '`' || (*s == '*' && (s + 1 == end || !blank(s[1]) || !space))) { s++; continue; }
      if (is(s, end, "$$") || is(s, end, "\\[")) {
        const char *z = closing(s + 2, end, *s == '$' ? "$$" : "\\]"); if (z) { flush(); display(s + 2, z); s = z + 2; space = false; continue; }
      }
      if (is(s, end, "\\(")) { const char *z = closing(s + 2, end, "\\)"); if (z) { add(s + 2, z - s - 2, 1, space); s = z + 2; space = false; continue; } }
      if (*s == '$' && s + 1 < end && !blank(s[1])) {
        const char *z = closing(s + 1, end, "$");
        if (z && !blank(z[-1]) && !(z + 1 < end && z[1] >= '0' && z[1] <= '9')) { add(s + 1, z - s - 1, 1, space); s = z + 1; space = false; continue; }
      }
      if ((uint8_t)*s >= 0xF0) { s += imin(4, end - s); continue; }                          // emoji
      if (is(s, end, "\xEF\xB8\x8F") || is(s, end, "\xE2\x80\x8B")) { s += 3; continue; }
      if (*s == '\\' && s + 1 < end && !alpha(s[1])) s++;                                 // \* \_ \#
      const char *z = s + 1;
      while (z < end && !blank(*z) && *z != '$' && *z != '`' && *z != '*' && !is(z, end, "\\(") && !is(z, end, "\\[") && !is(z, end, "__") && (uint8_t)*z < 0xF0) z++;
      add(s, z - s, 0, space); s = z; space = false;
    }
  }

  // ---------- display maths ----------
  static const char *skipGroup(const char *s, const char *end) {   // s at {
    int d = 0; for (; s < end; s++) { if (*s == '\\') { s++; continue; } if (*s == '{') d++; else if (*s == '}' && !--d) return s + 1; } return end;
  }
  void display(const char *s, const char *end) {
    while (s < end && blank(*s)) s++;
    while (end > s && blank(end[-1])) end--;
    if (is(s, end, "\\begin{")) {
      const char *name = s + 7;
      if (is(name, end, "align") || is(name, end, "gather") || is(name, end, "split") || is(name, end, "equation") || is(name, end, "eqnarray")) {
        const char *in = skipGroup(s + 6, end), *z = end; int d = 1;                      // matching \end
        for (const char *p = in; p < end; p++) { if (is(p, end, "\\begin{")) d++; if (is(p, end, "\\end{") && !--d) { z = p; break; } }
        display(in, z); if (z < end) { const char *after = skipGroup(z + 4, end); if (after < end) display(after, end); }
        return;
      }
    }
    int d = 0;                                                                             // split at \\ outside groups
    for (const char *p = s; p < end; p++) {
      if (*p == '{') d++; else if (*p == '}') d--;
      else if (is(p, end, "\\begin{")) { d++; p += 5; } else if (is(p, end, "\\end{")) { d--; p += 3; }
      else if (is(p, end, "\\\\")) { if (!d) { formula(s, p - s); display(p + 2, end); return; } p++; }
      else if (*p == '\\') p++;
    }
    formula(s, end - s);
  }
  // Copies a formula, dropping & signs that line up equations.
  int clean(const char *s, int len, char *out) {
    int k = 0, d = 0; const char *end = s + len;
    while (s < end && k < SIZE - 1) {
      if (is(s, end, "\\begin{")) d++; else if (is(s, end, "\\end{")) d--;
      if (*s == '\\' && s + 1 < end) { out[k++] = *s++; if (k < SIZE - 1) out[k++] = *s++; continue; }
      if (*s == '&' && !d) { s++; continue; }
      out[k++] = blank(*s) ? ' ' : *s; s++;
    }
    while (k && blank(out[k - 1])) k--;
    out[k] = 0; return k;
  }
  void formula(const char *s, int len) {
    flush(); int k = clean(s, len, scan); char *p = scan;
    while (*p) {
      while (blank(*p)) p++;
      if (!*p) break;
      MathText::Box b = m.mathBox(p); int small = 0, cut = 0;
      bool tall = b.up + b.dn + 1 > 63 - top();
      if (b.w > 190 && !(cut = breakAt(p, false)) && !(m.mathBox(p, 1).w <= 190)) cut = breakAt(p, true);
      char keep = 0; if (cut) { keep = p[cut]; p[cut] = 0; b = m.mathBox(p); tall = b.up + b.dn + 1 > 63 - top(); }
      if (tall || b.w > 190) { small = 1; b = m.mathBox(p, 1); }
      if (b.w > 0) {
        int row = place(b.up + b.dn + 1);
        if (want == page) { int x = imax(0, (192 - b.w) / 2); if (small) m.mathSmall(x, row + b.up - 4, p); else m.math(x, row + b.up - 6, p); }
      }
      if (!cut) break;
      p[cut] = keep; p += cut;
    }
    (void)k;
  }
  // The last place where the formula can be cut and still fit: before = and similar, or else before + and -.
  int breakAt(char *s, bool insideBrackets) {
    int d = 0, par = 0, arrow = 0, rel = 0, bin = 0; char last = '=';
    for (int i = 0; s[i]; i++) {
      char c = s[i]; int kind = 0;
      if (c == '\\') {
        int j = i + 1; while (alpha(s[j])) j++;
        if (j == i + 1) { i++; last = 'x'; continue; }
        char w[14]; int k = imin(j - i - 1, 13); memcpy(w, s + i + 1, k); w[k] = 0;
        char key[18]; snprintf(key, sizeof key, " %s ", w);
        if (strstr(" implies iff Rightarrow Leftrightarrow Longrightarrow quad qquad ", key) && !d && !par) kind = 3;
        else if (!strcmp(w, "left") || !strcmp(w, "begin")) d++;
        else if (!strcmp(w, "right") || !strcmp(w, "end")) d--;
        else if (strstr(" le leq ge geq neq ne approx equiv sim simeq to rightarrow propto longrightarrow ", key)) kind = 2;
        else if (strstr(" cdot times pm mp cup cap ", key)) kind = 1;
        if (kind && (d || (par && !insideBrackets))) kind = 0;
        if (kind && i) try_(s, i, kind == 3 ? arrow : kind == 2 ? rel : bin);
        last = kind ? '=' : 'x'; i = j - 1; continue;
      }
      if (c == '{') d++; else if (c == '}') d--;
      else if (c == '(' || c == '[') par++; else if (c == ')' || c == ']') par--;
      if (blank(c)) continue;
      if (!d && (!par || insideBrackets) && i) {
        if (c == '=' || c == '<' || c == '>') try_(s, i, rel);
        else if ((c == '+' || c == '-') && !strchr("=<>+-([{,^_", last)) try_(s, i, bin);
      }
      last = c;
    }
    if (arrow && arrow > imax(rel, bin) / 3) return arrow;
    return rel > 0 && (rel > bin / 2) ? rel : imax(imax(bin, rel), arrow);
  }
  void try_(char *s, int i, int &best) { char c = s[i]; s[i] = 0; if (m.mathBox(s).w <= 190) best = i; s[i] = c; }

  // ---------- Markdown ----------
  void heading(const char *s, const char *end) {
    flush(); newPage(); int k = 0;
    while (s < end && k < (int)sizeof title - 8) {
      if (*s == '*' || *s == '$' || *s == '`' || *s == '#') { s++; continue; }
      if (*s == '\\') { s++; if (s < end && !alpha(*s)) s++; continue; }
      if ((uint8_t)*s >= 0xF0) { s += imin(4, end - s); continue; }
      title[k++] = *s++;
    }
    title[k] = 0; while (k && blank(title[k - 1])) title[--k] = 0;
    char *t = title; while (blank(*t)) t++; memmove(title, t, strlen(t) + 1);
    if (s < end || m.raw(0, 0, title, 0, false) > 162) {                                   // too long: end at a whole word
      while (title[0] && m.raw(0, 0, title, 0, false) > 156) { int e = strlen(title) - 1; while (e > 0 && (title[e] & 0xC0) == 0x80) e--; title[e] = 0; }
      while (title[0] && (title[strlen(title) - 1] & 0x80)) title[strlen(title) - 1] = 0;
      char *sp = strrchr(title, ' '); if (sp && sp - title > 8) *sp = 0;
      strcat(title, "…");
    }
    y = top();
  }
  void layout() {
    page = count = n = lineW = indent = 0; title[0] = 0; y = 1; if (want < 0) { memset(used, 0, sizeof used); memset(lines, 0, sizeof lines); }
    const char *s = md, *para = nullptr, *end = md + strlen(md); 
    auto finish = [&](const char *z) { if (para) { words(para, z); flush(); para = nullptr; } };
    while (s < end) {
      const char *e = strchr(s, '\n'), *a = s; if (!e) e = end;
      while (a < e && blank(*a)) a++;
      const char *z = e; while (z > a && blank(z[-1])) z--;
      const char *nextLine = e < end ? e + 1 : end;
      const char *mark = is(a, z, "$$") ? "$$" : is(a, z, "\\[") ? "\\]" : nullptr;
      if (a == z) { finish(s); indent = 0; }
      else if (mark && (closing(a + 2, end, mark))) {                                      // may run over many lines
        finish(s); const char *c = closing(a + 2, end, mark); display(a + 2, c);
        c += 2; while (c < end && (*c == '.' || *c == ',')) c++;
        nextLine = c;
      } else if (is(a, z, "\\begin{")) {                                                    // bare align
        finish(s); int d = 0; const char *c = a;
        for (; c < end; c++) { if (is(c, end, "\\begin{")) d++; if (is(c, end, "\\end{") && !--d) { c = skipGroup(c + 4, end); break; } }
        display(a, c); nextLine = c;
      } else if (*a == '#') { finish(s); indent = 0; heading(a, z); }
      else if (is(a, z, "```")) finish(s);
      else if (z - a >= 3 && strspn(a, "-*_= ") >= (size_t)(z - a)) { finish(s); indent = 0; newPage(); }
      else if (z - a > 4 && z - a < 48 && is(a, z, "**") && (is(z - 2, z, "**") || is(z - 3, z, "**:")) && closing(a + 2, z, "**") >= z - 3) { finish(s); indent = 0; heading(a, z); }
      else if (*a == '|') {                                                                // table row
        finish(s); bool rule = strspn(a, "|-: ") >= (size_t)(z - a);
        if (!rule) { int cols = 0; for (const char *p = a; p < z - 1; p++) if (*p == '|') cols++;
          const char *c = a + 1; bool first = true;
          while (c < z) { const char *q = c; while (q < z && *q != '|') { if (*q == '\\') q++; q++; } if (q > z) q = z; if (!first) add("|", 1, 0, true); words(c, q); first = false; c = q + 1; }
          flush(); (void)cols; }
      } else {
        bool bullet = z - a > 2 && strchr("-*+", *a) && blank(a[1]); int digits = strspn(a, "0123456789");
        bool number = digits && digits < 3 && a + digits + 1 < z && strchr(".)", a[digits]) && blank(a[digits + 1]);
        if (bullet || number) { finish(s); indent = 0; if (bullet) { add("•", 3, 0, false); words(a + 1, z); } else words(a, z); flush(); }
        else { if (!para) para = a; }
        if (*a == '>') para = a + 1;
      }
      s = nextLine;
    }
    finish(end); flush(); if (!count && page) page--;
  }
};
