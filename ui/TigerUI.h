// TigerUI.h - the pedal face. The panel is a picture (ui/gen_art.py); everything that moves is drawn here.
// The layout follows PedalDef::controls, so a new pedal gets its knobs and switches without any UI code.
#pragma once
#include "NanoVG.hpp"
#include "Assets.h"
#include "../dsp/Params.h"
#include <cctype>
USE_NAMESPACE_DGL

struct TigerHost { virtual ~TigerHost() {} virtual void uiBegin(int) = 0; virtual void uiSet(int, float) = 0; virtual void uiEnd(int) = 0; };

struct TigerUI {
    static constexpr float W = 560, H = 800;
    TigerHost& host; float v[pCount]; double now = 0; bool fine = false; int drag = -1;
    explicit TigerUI(TigerHost& h) : host(h) { for (int i = 0; i < pCount; i++) v[i] = kParams[i].def; }

    // ---------------------------------------------------------------- layout
    struct Item { int param; const char* label; float x, y, r; bool sw; const std::vector<const char*>* steps; };
    std::vector<Item> items() const {
        std::vector<Item> out; const auto& c = kPedals[pedalIndex(v[pModel])]->controls; const int n = (int)c.size();
        const bool one = n <= 3; const int top = one ? n : (n + 1) / 2 + (n == 4 ? 1 : 0);
        for (int i = 0; i < n; i++) { const bool first = i < top; const int row = first ? top : n - top, k = first ? i : i - top; const float r = one ? 66 : 58, gap = row > 2 ? 152 : 170;
            const bool sw = c[i].slot >= Switch1;
            out.push_back({sw ? pSwitch1 + c[i].slot - Switch1 : pKnob + c[i].slot, c[i].label, W / 2 + (k - (row - 1) * .5f) * gap, one ? 372.f : first ? 300.f : 474.f, r, sw, &c[i].steps}); }
        return out;
    }
    static constexpr float bx = 92, by = 146, bw = W - 184, bh = 44, footX = W / 2, footY = 690, footR = 46;
    float rowH() const { return std::min(46.f, (H - 40 - by - bh) / kNumPedals); }

    // ---------------------------------------------------------------- input (window pixels)
    void mouse(bool press, double px, double py) {
        point(px, py);
        if (!press) { if (drag >= 0) { host.uiEnd(drag); drag = -1; } return; }
        if (open) { const int k = rowAt(); open = false; if (k >= 0) once(pModel, (float)k); return; }
        if (inBox()) { open = true; return; }
        if (std::hypot(mx - footX, my - footY) < footR) { once(pBypass, v[pBypass] > .5f ? 0 : 1); return; }
        for (const Item& i : items()) if (hit(i)) {
            if (i.sw) { once(i.param, i.steps->size() == 3 ? (my < i.y - 11 ? 1.f : my > i.y + 11 ? 0.f : .5f) : v[i.param] > .5f ? 0 : 1); return; }      // three-way: click the position you want
            if (lastHit == i.param && now - lastTime < .35) { once(i.param, kParams[i.param].def); lastHit = -1; return; }   // double-click resets
            lastHit = i.param; lastTime = now; drag = i.param; dragValue = v[drag]; dragY = my; dragX = mx; host.uiBegin(drag); return; }
        lastHit = -1;
    }
    void motion(double px, double py) {
        point(px, py); if (drag < 0) return;
        const float span = kParams[drag].max - kParams[drag].min; dragValue += ((dragY - my) + (mx - dragX) * .5f) / (fine ? 1400 : 210) * span; dragY = my; dragX = mx;
        dragValue = clamp(drag, dragValue); set(drag, dragValue);
    }
    void wheel(double px, double py, double d) {
        point(px, py); if (open || drag >= 0) return;
        for (const Item& i : items()) if (!i.sw && hit(i)) { const float span = kParams[i.param].max - kParams[i.param].min; once(i.param, clamp(i.param, v[i.param] + (float)(d > 0 ? 1 : -1) * span * (fine ? .005f : .025f))); touched = i.param; touchTime = now; return; }
    }
    bool key(int k) { if (open && k == 27) { open = false; return true; } return false; }

    // ---------------------------------------------------------------- drawing
    void draw(NanoVG& g, float w, float h, double t) {
        now = t; if (!g.getContext()) return;
        if (!ready) { g.createFontFromMemory("ui", kFontTtf, sizeof kFontTtf, false); panel = g.createImageFromMemory(kPanelPng, sizeof kPanelPng, NanoVG::IMAGE_GENERATE_MIPMAPS);
            knob = g.createImageFromMemory(kKnobPng, sizeof kKnobPng, NanoVG::IMAGE_GENERATE_MIPMAPS); foot = g.createImageFromMemory(kFootPng, sizeof kFootPng, NanoVG::IMAGE_GENERATE_MIPMAPS); ready = true; }
        sc = std::min(w / W, h / H); ox = (w - W * sc) / 2; oy = (h - H * sc) / 2;
        g.beginPath(); g.rect(0, 0, w, h); g.fillColor(Color(0, 0, 0)); g.fill();
        g.save(); g.translate(ox, oy); g.scale(sc, sc); g.fontFace("ui");
        image(g, panel, 0, 0, W, H);
        const PedalDef& p = *kPedals[pedalIndex(v[pModel])]; const bool on = v[pBypass] < .5f;
        for (const Item& i : items()) i.sw ? drawSwitch(g, i) : drawKnob(g, i);
        // footswitch and lamp
        if (on) { g.beginPath(); g.circle(footX, 604, 34); g.fillPaint(g.radialGradient(footX, 604, 4, 34, Color(255, 130, 20, .55f), Color(255, 110, 0, 0.f))); g.fill(); }
        g.beginPath(); g.circle(footX, 604, 9); g.fillColor(Color(150, 150, 150)); g.fill();
        g.beginPath(); g.circle(footX, 604, 6.5f); g.fillPaint(on ? g.radialGradient(footX - 1, 602, 0, 8, Color(255, 236, 190), Color(255, 128, 10)) : g.radialGradient(footX - 1, 602, 0, 8, Color(92, 48, 24), Color(38, 18, 8))); g.fill();
        image(g, foot, footX - footR * 1.12f, footY - footR * 1.12f, footR * 2.24f, footR * 2.24f);
        text(g, on ? "ON" : "BYPASSED", footX, 756, 16, on ? cream : dim, 1.5f);
        // drop-down
        const bool over = inBox() && !open;
        box(g, bx, by, bw, bh, open || over ? Color(255, 140, 40) : Color(172, 172, 172));
        text(g, p.name, W / 2, by + bh / 2 + 1, 26, cream, .4f);
        const float cx = bx + bw - 26, cy = by + bh / 2 + (open ? 3 : -3), d = open ? -6 : 6; g.beginPath(); g.moveTo(cx - 7, cy); g.lineTo(cx, cy + d); g.lineTo(cx + 7, cy); g.strokeColor(over || open ? Color(255, 140, 40) : Color(200, 200, 200)); g.strokeWidth(2.4f); g.stroke();
        if (!open) text(g, p.info, W / 2, by + bh + 21, 16, dim, .3f);
        else { const float rh = rowH(), y0 = by + bh + 6; const int hot = rowAt(), cur = pedalIndex(v[pModel]);
            g.beginPath(); g.rect(bx - 24, y0 - 10, bw + 48, rh * kNumPedals + 50); g.fillPaint(g.boxGradient(bx, y0 + 6, bw, rh * kNumPedals, 8, 24, Color(0, 0, 0, .9f), Color(0, 0, 0, 0.f))); g.fill();
            box(g, bx, y0, bw, rh * kNumPedals, Color(172, 172, 172));
            for (int k = 0; k < kNumPedals; k++) { const float y = y0 + k * rh; if (k == hot) { g.beginPath(); g.roundedRect(bx + 4, y + 3, bw - 8, rh - 6, 4); g.fillColor(Color(240, 118, 20)); g.fill(); }
                if (k == cur) { g.beginPath(); g.circle(bx + 22, y + rh / 2, 4); g.fillColor(k == hot ? Color(20, 14, 8) : Color(255, 140, 40)); g.fill(); }
                text(g, kPedals[k]->name, W / 2, y + rh / 2 + 1, std::min(23.f, rh * .6f), k == hot ? Color(20, 14, 8) : cream, .3f); } }
        g.restore();
    }

    bool open = false;
private:
    const Color cream{244, 236, 222}, dim{158, 152, 144};
    NanoImage panel, knob, foot; bool ready = false; float sc = 1, ox = 0, oy = 0, mx = -1, my = -1, dragValue = 0, dragY = 0, dragX = 0; int lastHit = -1, touched = -1; double lastTime = -9, touchTime = -9;

    void point(double x, double y) { mx = (float)((x - ox) / sc); my = (float)((y - oy) / sc); }
    bool inBox() const { return mx > bx && mx < bx + bw && my > by && my < by + bh; }
    int rowAt() const { const float y0 = by + bh + 6; if (!open || mx < bx || mx > bx + bw || my < y0) return -1; const int k = (int)((my - y0) / rowH()); return k < kNumPedals ? k : -1; }
    static bool isHit(const Item& i, float x, float y) { return std::hypot(x - i.x, y - i.y) < i.r; }
    bool hit(const Item& i) const { return isHit(i, mx, my); }
    static float clamp(int p, float x) { return std::min(kParams[p].max, std::max(kParams[p].min, x)); }
    void set(int p, float x) { v[p] = x; host.uiSet(p, x); }
    void once(int p, float x) { host.uiBegin(p); set(p, x); host.uiEnd(p); }

    static void image(NanoVG& g, const NanoImage& im, float x, float y, float w, float h) { g.beginPath(); g.rect(x, y, w, h); g.fillPaint(g.imagePattern(x, y, w, h, 0, im, 1)); g.fill(); }
    static void text(NanoVG& g, const char* s, float x, float y, float size, const Color& c, float spacing) { g.fontSize(size); g.textLetterSpacing(spacing); g.textAlign(NanoVG::ALIGN_CENTER | NanoVG::ALIGN_MIDDLE); g.fillColor(c); g.text(x + spacing / 2, y, s, nullptr); }
    static void box(NanoVG& g, float x, float y, float w, float h, const Color& edge) { g.beginPath(); g.roundedRect(x, y, w, h, 7); g.fillColor(Color(9, 9, 9)); g.fill(); g.strokeColor(edge); g.strokeWidth(1.5f); g.stroke(); }

    void drawKnob(NanoVG& g, const Item& i) {
        const ParamInfo& q = kParams[i.param]; const float t = (v[i.param] - q.min) / (q.max - q.min), pi = 3.14159265f; const int N = 10;
        for (int k = 0; k <= N; k++) { const float a = (-.75f + 1.5f * k / N) * pi, s = std::sin(a), c = -std::cos(a), r0 = i.r + 2, r1 = i.r + (k % 5 ? 6 : 9);
            g.beginPath(); g.moveTo(i.x + s * r0, i.y + c * r0); g.lineTo(i.x + s * r1, i.y + c * r1); g.strokeColor(k % 5 ? Color(120, 116, 110) : Color(205, 200, 190)); g.strokeWidth(k % 5 ? 1.2f : 2.f); g.stroke(); }
        image(g, knob, i.x - i.r, i.y - i.r, i.r * 2, i.r * 2);
        g.save(); g.translate(i.x, i.y); g.rotate((-.75f + 1.5f * t) * pi); const float r = i.r;       // black triangle engraved near the rim
        g.beginPath(); g.moveTo(0, -r * .52f); g.lineTo(r * .11f, -r * .32f); g.lineTo(-r * .11f, -r * .32f); g.closePath(); g.fillColor(Color(14, 14, 14)); g.fill();
        g.beginPath(); g.moveTo(0, -r * .88f); g.lineTo(0, -r * .76f); g.strokeColor(Color(14, 14, 14)); g.strokeWidth(std::max(1.8f, r * .05f)); g.stroke(); g.restore();
        const bool show = drag == i.param || (touched == i.param && now - touchTime < 1.0) || (drag < 0 && !open && hit(i)); char b[24];
        if (show) std::snprintf(b, sizeof b, "%.1f", v[i.param]);
        text(g, show ? b : i.label, i.x, i.y + i.r + 25, 21, show ? Color(255, 150, 50) : cream, 1.2f);
    }
    void drawSwitch(NanoVG& g, const Item& i) {       // chrome bat toggle, on/off or three-way
        const bool three = i.steps->size() == 3; const float y = i.y, pos = three ? switchPosition(v[i.param]) : v[i.param] > .5f ? 1.f : 0.f, d = (1 - 2 * pos) * 24;
        g.beginPath(); g.circle(i.x, y, 21); g.fillPaint(g.linearGradient(i.x - 14, y - 20, i.x + 14, y + 20, Color(228, 228, 226), Color(92, 92, 92))); g.fill();
        g.beginPath(); g.circle(i.x, y, 13); g.fillColor(Color(26, 26, 26)); g.fill();
        if (d) { g.lineCap(NanoVG::ROUND); g.beginPath(); g.moveTo(i.x, y); g.lineTo(i.x, y + d); g.strokeWidth(12); g.strokeColor(Color(120, 120, 120)); g.stroke();
            g.beginPath(); g.moveTo(i.x - 1.5f, y); g.lineTo(i.x - 1.5f, y + d); g.strokeWidth(6); g.strokeColor(Color(236, 236, 234)); g.stroke(); g.lineCap(NanoVG::BUTT); }
        else { g.beginPath(); g.circle(i.x, y, 8.5f); g.fillPaint(g.radialGradient(i.x - 2, y - 3, 1, 9, Color(250, 250, 248), Color(128, 128, 128))); g.fill(); }      // the bat points at you
        const Color lit(255, 150, 50);
        if (three) for (int k = 0; k < 3; k++) { const bool on = pos == k / 2.f; g.fontSize(16); g.textLetterSpacing(.8f); g.textAlign(NanoVG::ALIGN_LEFT | NanoVG::ALIGN_MIDDLE); g.fillColor(on ? lit : dim); g.text(i.x + 28, y + 22 - 22 * k, (*i.steps)[k], nullptr); }
        else { text(g, "ON", i.x + 40, y - 20, 16, pos > 0 ? lit : dim, .8f); text(g, "OFF", i.x + 40, y + 20, 16, pos > 0 ? dim : cream, .8f); }
        text(g, i.label, i.x, y + 56, 21, cream, 1.2f);
    }
};
