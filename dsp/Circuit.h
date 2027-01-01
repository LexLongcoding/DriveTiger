// Circuit.h - a small real-time circuit simulator.
//
// A pedal is described as a netlist (resistors, capacitors, pots, op-amps, diodes, transistors) using
// node names, exactly as you would read it off a schematic. The solver turns that netlist into the
// "nodal DK" state-space form once, whenever a pot moves. Per sample it only does a small matrix-vector
// product plus a Newton solve over the nonlinear parts, so the whole pedal is solved as ONE circuit:
// every stage loads the previous one, and pots interact with their neighbours as they do on the board.
//
// Conventions: volts, ohms, farads. Node "0" is ground, "in" is the guitar, "out" goes to the amp.
// Nothing here allocates after the netlist has been built, so it is safe on the audio thread.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

struct DiodeModel { const char* name; double Is, N; };
struct OpAmpModel { const char* name; double gbw, a0, dropHigh, dropLow; };   // drops: how far the output stays from each rail
struct JfetModel  { const char* name; double beta, vto, lambda; };
struct BjtModel   { const char* name; double Is, bf, br; };

enum class Taper { Lin, Log, RevLog };

class Circuit {
public:
    static constexpr int MaxUnknowns = 72, MaxStates = 32, MaxPorts = 12, MaxCols = MaxStates + 2 + MaxPorts;
    static constexpr int Slots = 8;                       // pot positions 0..1, or switch states

    // ---------------------------------------------------------------- netlist
    void R(const char* a, const char* b, double ohms)            { if (node(a) != node(b)) res.push_back({node(a), node(b), 1 / ohms, -1, 0, 0, Taper::Lin}); }
    void C(const char* a, const char* b, double farads)          { cap.push_back({node(a), node(b), farads, 1.0, -1}); }
    void V(const char* a, double volts)                          { vsrc.push_back({node(a), volts}); }
    void load(const char* a, double amps)                        { isrc.push_back({node(a), amps}); }    // steady current drawn from a node

    // Three-lug pot. Turning it up raises the resistance from lug1 to the wiper.
    // For a pot wired as a variable resistor give the wiper the same node as the lug it is tied to.
    void pot(const char* lug1, const char* wiper, const char* lug3, double ohms, Taper t, int slot) {
        const int a = node(lug1), w = node(wiper), b = node(lug3);
        if (a != w) res.push_back({a, w, 0, slot, ohms, +1, t});
        if (w != b) res.push_back({w, b, 0, slot, ohms, -1, t});
    }
    // A capacitor that is only connected while a switch is on, or while a multi-position switch points at `position` (0..positions-1).
    void switchedC(const char* a, const char* b, double farads, int slot, int position = 1, int positions = 2) { cap.push_back({node(a), node(b), farads, 1.0, slot, position, positions}); }

    // nForward diodes in series pointing a -> b, and nReverse in series pointing b -> a (0 = none).
    // With a slot they are only connected while that switch points at `position`.
    void diodes(const char* a, const char* b, const DiodeModel& d, int nForward, int nReverse, int slot = -1, int position = 1, int positions = 2) {
        Port p; p.slot = slot; p.pos = position; p.of = positions; p.kind = Port::Diode; p.a = node(a); p.b = node(b);
        p.If = nForward ? d.Is : 0; p.af = d.N * Vt * std::max(1, nForward);
        p.Ir = nReverse ? d.Is : 0; p.ar = d.N * Vt * std::max(1, nReverse); p.nf = nForward; p.nr = nReverse; p.dm = &d;
        port.push_back(p);
    }
    // Single-pole op-amp (gain-bandwidth and open-loop gain) whose output cannot pass the supply rails.
    void opamp(const char* plus, const char* minus, const char* output, const OpAmpModel& m, double vPos, double vNeg = 0) {
        const std::string x = std::string("x_") + output; const int nx = node(x.c_str());
        const double gm = 1e-3;
        oa.push_back({node(plus), node(minus), nx, node(output), gm});
        res.push_back({nx, -1, gm / m.a0, -1, 0, 0, Taper::Lin});
        cap.push_back({nx, -1, gm / (2 * M_PI * m.gbw), 2.0 / 3.0, -1});      // slightly damped integration keeps the fast pole from ringing
        Port p; p.kind = Port::Clamp; p.a = nx; p.b = -1; p.hi = vPos - m.dropHigh; p.lo = vNeg + m.dropLow;
        port.push_back(p);
    }
    void njf(const char* drain, const char* gate, const char* source, const JfetModel& m) {
        Port g; g.kind = Port::JfetGS; g.a = node(gate); g.b = node(source); g.jm = &m; port.push_back(g);
        Port d; d.kind = Port::Second; d.a = node(drain); d.b = node(source); port.push_back(d);
    }
    void npn(const char* collector, const char* base, const char* emitter, const BjtModel& m) {
        Port e; e.kind = Port::BjtBE; e.a = node(base); e.b = node(emitter); e.bm = &m; port.push_back(e);
        Port c; c.kind = Port::Second; c.a = node(base); c.b = node(collector); port.push_back(c);
    }

    // ---------------------------------------------------------------- running
    // Call once after the netlist is complete. Returns false (with a message on stderr) if it is too large or has no output.
    bool finish() {
        nIn = node("in"); nOut = node("out");
        nn = (int)names.size(); ns = (int)cap.size(); np = (int)port.size();
        nu = nn + 1 + (int)vsrc.size() + (int)oa.size();
        if (nu > MaxUnknowns || ns > MaxStates || np > MaxPorts) { std::fprintf(stderr, "Circuit too large: %d unknowns, %d capacitors, %d nonlinear ports\n", nu, ns, np); return ok = false; }
        return ok = true;
    }
    // Sample rate and all control positions. Solves the bias point, so it starts silent and settled.
    void reset(double sampleRate, const double* positions) {
        fs = sampleRate; std::memcpy(x, positions, sizeof x);
        build(true); std::fill(v, v + MaxPorts, 0.0); std::fill(s, s + MaxStates, 0.0);
        solve(0.0, 400);                                                     // bias point: capacitors open
        double vc[MaxStates]; for (int k = 0; k < ns; k++) { vc[k] = 0; const double z[2] = {0, 1};
            for (int j = 0; j < 2; j++) vc[k] += Vc[ns + j][k] * z[j];
            for (int j = 0; j < np; j++) vc[k] += Vc[ns + 2 + j][k] * i[j]; }
        build(false); for (int k = 0; k < ns; k++) s[k] = gc[k] * vc[k];
    }
    // Move controls while running. Capacitor charge carries over, as in the real circuit.
    void setControls(const double* positions) { if (std::memcmp(x, positions, sizeof x)) { std::memcpy(x, positions, sizeof x); build(false); } }

    // Copy a running circuit of the same pedal without allocating.
    void copyRunning(const Circuit& o) {
        fs = o.fs; std::memcpy(x, o.x, sizeof x); std::memcpy(S, o.S, sizeof S); std::memcpy(P, o.P, sizeof P); std::memcpy(Vc, o.Vc, sizeof Vc);
        std::memcpy(O, o.O, sizeof O); std::memcpy(gc, o.gc, sizeof gc); std::memcpy(s, o.s, sizeof s); std::memcpy(v, o.v, sizeof v); std::memcpy(i, o.i, sizeof i);
    }

    inline double process(double in) {
        solve(in, 40);
        double z[MaxStates] = {}, y = 0;
        auto add = [&](int col, double q) { const double* c = S[col]; for (int k = 0; k < ns; k++) z[k] += c[k] * q; y += O[col] * q; };
        for (int j = 0; j < ns; j++) add(j, s[j]);
        add(ns, in); add(ns + 1, 1.0);
        for (int j = 0; j < np; j++) if (i[j] != 0) add(ns + 2 + j, i[j]);
        std::memcpy(s, z, sizeof(double) * ns);
        return y;
    }

    // ---------------------------------------------------------------- inspection (tests, documentation)
    int  numStates() const { return ns; }  int numPorts() const { return np; }  int numUnknowns() const { return nu; }
    int  worstIterations = 0;  long misses = 0;
    double potOhms(size_t k) const { return 1 / conduct(res[k]); }
    // The same circuit as an ngspice deck, so an independent simulator can check this one.
    std::string spice() const {
        std::string t; char b[512]; auto n = [&](int k) { return k < 0 ? std::string("0") : "n_" + names[k]; };
        auto put = [&](const char* f, auto... a) { std::snprintf(b, sizeof b, f, a...); t += b; };
        for (size_t k = 0; k < res.size(); k++) put("R%zu %s %s %.9g\n", k, n(res[k].a).c_str(), n(res[k].b).c_str(), 1 / conduct(res[k]));
        for (size_t k = 0; k < cap.size(); k++) if (enabled(cap[k])) put("C%zu %s %s %.9g\n", k, n(cap[k].a).c_str(), n(cap[k].b).c_str(), cap[k].c);
        for (size_t k = 0; k < vsrc.size(); k++) put("V%zu %s 0 %.9g\n", k, n(vsrc[k].a).c_str(), vsrc[k].v);
        for (size_t k = 0; k < isrc.size(); k++) put("I%zu %s 0 %.9g\n", k, n(isrc[k].a).c_str(), isrc[k].v);
        for (size_t k = 0; k < oa.size(); k++) { put("G%zu 0 %s %s %s %.9g\n", k, n(oa[k].x).c_str(), n(oa[k].p).c_str(), n(oa[k].m).c_str(), oa[k].gm); put("E%zu %s 0 %s 0 1\n", k, n(oa[k].o).c_str(), n(oa[k].x).c_str()); }
        for (size_t k = 0; k < port.size(); k++) { const Port& p = port[k]; const std::string a = n(p.a), c = n(p.b);
            if (p.kind == Port::Diode) { if (!enabled(p)) continue;
                if (p.nf) put("DF%zu %s %s MF%zu\n.model MF%zu D(IS=%.9g N=%.9g)\n", k, a.c_str(), c.c_str(), k, k, p.If, p.af / Vt);
                if (p.nr) put("DR%zu %s %s MR%zu\n.model MR%zu D(IS=%.9g N=%.9g)\n", k, c.c_str(), a.c_str(), k, k, p.Ir, p.ar / Vt); }
            else if (p.kind == Port::Clamp) put("VH%zu h%zu 0 %.9g\nVL%zu l%zu 0 %.9g\nDH%zu %s h%zu MC%zu\nDL%zu l%zu %s MC%zu\n.model MC%zu D(IS=%g N=%.9g)\n", k, k, p.hi, k, k, p.lo, k, a.c_str(), k, k, k, k, a.c_str(), k, k, ClampI, ClampV / Vt);
            else if (p.kind == Port::JfetGS) put("J%zu %s %s %s MJ%zu\n.model MJ%zu NJF(BETA=%g VTO=%g LAMBDA=%g IS=1e-14)\n", k, n(port[k + 1].a).c_str(), a.c_str(), c.c_str(), k, k, p.jm->beta, p.jm->vto, p.jm->lambda);
            else if (p.kind == Port::BjtBE) put("Q%zu %s %s %s MQ%zu\n.model MQ%zu NPN(IS=%g BF=%g BR=%g)\n", k, n(port[k + 1].b).c_str(), a.c_str(), c.c_str(), k, k, p.bm->Is, p.bm->bf, p.bm->br); }
        return t;
    }

    static double taper(Taper t, double p) {
        p = std::min(1.0, std::max(0.0, p));
        if (t == Taper::Log)    return (std::pow(81.0, p) - 1) / 80;         // a 10 % (audio) taper at the half-way point
        if (t == Taper::RevLog) return 1 - (std::pow(81.0, 1 - p) - 1) / 80;
        return p;
    }

private:
    static constexpr double Vt = 0.025852, ClampI = 2e-5, ClampV = 0.05;
    struct Res { int a, b; double g; int slot; double ohms; int dir; Taper t; };
    struct Cap { int a, b; double c, memory; int slot, pos = 1, of = 2; };                    // memory 1 = trapezoidal
    struct Src { int a; double v; };
    struct Amp { int p, m, x, o; double gm; };
    struct Port { enum Kind { Diode, Clamp, JfetGS, BjtBE, Second } kind = Diode; int a = -1, b = -1; double If = 0, af = 1, Ir = 0, ar = 1, hi = 0, lo = 0;
                  int nf = 0, nr = 0, slot = -1, pos = 1, of = 2; const DiodeModel* dm = nullptr; const JfetModel* jm = nullptr; const BjtModel* bm = nullptr; };

    std::vector<std::string> names; std::vector<Res> res; std::vector<Cap> cap; std::vector<Src> vsrc, isrc; std::vector<Amp> oa; std::vector<Port> port;
    int nn = 0, nu = 0, ns = 0, np = 0, nIn = -1, nOut = -1; bool ok = false; double fs = 192000;
    double x[Slots] = {};
    alignas(32) double S[MaxCols][MaxStates] = {};    // [state | input | 1 | port current] -> next state
    alignas(32) double P[MaxCols][MaxPorts] = {};     //                                    -> port voltage
    double Vc[MaxCols][MaxStates] = {}, O[MaxCols] = {}, gc[MaxStates] = {};
    double s[MaxStates] = {}, v[MaxPorts] = {}, i[MaxPorts] = {};

    int node(const char* name) {
        if (!std::strcmp(name, "0")) return -1;
        for (size_t k = 0; k < names.size(); k++) if (names[k] == name) return (int)k;
        names.push_back(name); return (int)names.size() - 1;
    }
    template <class T> bool enabled(const T& q) const { return q.slot < 0 || (q.of == 2 ? x[q.slot] > .5 : (int)(x[q.slot] * (q.of - 1) + .5)) == q.pos; }
    double conduct(const Res& r) const {
        if (r.slot < 0) return r.g;
        const double t = taper(r.t, x[r.slot]); return 1 / (r.ohms * (r.dir > 0 ? t : 1 - t) + 2.0);     // 2 ohms of contact resistance at the end stops
    }

    // Stamp the modified nodal matrix, eliminate it, and keep only the rows the audio loop needs.
    void build(bool bias) {
        double A[MaxUnknowns][MaxUnknowns + MaxCols]; const int w = nu + ns + 2 + np;
        for (int r = 0; r < nu; r++) std::fill(A[r], A[r] + w, 0.0);
        auto g2 = [&](int a, int b, double g) { if (a >= 0) A[a][a] += g; if (b >= 0) A[b][b] += g; if (a >= 0 && b >= 0) { A[a][b] -= g; A[b][a] -= g; } };
        for (int k = 0; k < nn; k++) A[k][k] += 1e-12;
        for (const Res& r : res) g2(r.a, r.b, conduct(r));
        for (int k = 0; k < ns; k++) { const Cap& c = cap[k]; const bool on = enabled(c);
            gc[k] = bias || !on ? 1e-12 : (1 + c.memory) * c.c * fs; g2(c.a, c.b, gc[k]);
            if (c.a >= 0) A[c.a][nu + k] += 1; if (c.b >= 0) A[c.b][nu + k] -= 1; }
        int row = nn; const int U = nu + ns, K = U + 1, I = U + 2;
        A[row][nIn] = A[nIn][row] = 1; A[row][U] = 1; row++;
        for (const Src& q : vsrc) { A[row][q.a] = A[q.a][row] = 1; A[row][K] = q.v; row++; }
        for (const Src& q : isrc) A[q.a][K] -= q.v;
        for (const Amp& q : oa) { if (q.p >= 0) A[q.x][q.p] -= q.gm; if (q.m >= 0) A[q.x][q.m] += q.gm;
            A[q.o][row] = 1; A[row][q.o] = 1; A[row][q.x] = -1; row++; }
        for (int j = 0; j < np; j++) { if (port[j].a >= 0) A[port[j].a][I + j] -= 1; if (port[j].b >= 0) A[port[j].b][I + j] += 1; }

        int perm[MaxUnknowns]; for (int r = 0; r < nu; r++) perm[r] = r;
        for (int c = 0; c < nu; c++) {
            int b = c; for (int r = c + 1; r < nu; r++) if (std::fabs(A[perm[r]][c]) > std::fabs(A[perm[b]][c])) b = r;
            std::swap(perm[c], perm[b]); double* pr = A[perm[c]]; const double inv = 1 / pr[c];
            for (int r = c + 1; r < nu; r++) { double* q = A[perm[r]]; const double f = q[c] * inv; if (f != 0) for (int k = c; k < w; k++) q[k] -= f * pr[k]; }
        }
        for (int c = nu - 1; c >= 0; c--) { double* pr = A[perm[c]]; const double inv = 1 / pr[c];
            for (int k = nu; k < w; k++) pr[k] *= inv;
            for (int r = 0; r < c; r++) { double* q = A[perm[r]]; const double f = q[c]; if (f != 0) for (int k = nu; k < w; k++) q[k] -= f * pr[k]; } }
        auto at = [&](int n, int col) { return n < 0 ? 0.0 : A[perm[n]][nu + col]; };
        const int cols = ns + 2 + np;
        for (int c = 0; c < cols; c++) {
            for (int k = 0; k < ns; k++) { const double m = cap[k].memory; Vc[c][k] = at(cap[k].a, c) - at(cap[k].b, c);
                S[c][k] = gc[k] * (1 + m) * Vc[c][k] - (c == k ? m : 0); }
            for (int j = 0; j < np; j++) P[c][j] = at(port[j].a, c) - at(port[j].b, c);
            O[c] = at(nOut, c);
        }
    }

    static double limit(double from, double to, double a, double crit) {     // classic SPICE junction step limiting
        if (to > crit && std::fabs(to - from) > 2 * a) { if (from > 0) { const double q = 1 + (to - from) / a; return q > 0 ? from + a * std::log(q) : crit; } return a * std::log(to / a); }
        return to;
    }
    static double limitDrain(double from, double to) {                       // SPICE's rule for the drain of a FET: no wild swings, and through zero in small steps
        if (from >= 3.5) return to > from ? std::min(to, 3 * from + 2) : to < 3.5 ? std::max(to, 2.0) : to;
        return to > from ? std::min(to, 4.0) : std::max(to, -.5);
    }
    static double expo(double q) { return std::exp(std::min(q, 80.0)); }

    // Newton solve for the voltages across, and currents through, every nonlinear part.
    inline void solve(double in, int maxIter) {
        double p[MaxPorts];
        for (int j = 0; j < np; j++) p[j] = P[ns][j] * in + P[ns + 1][j];
        for (int k = 0; k < ns; k++) { const double q = s[k]; const double* c = P[k]; for (int j = 0; j < np; j++) p[j] += c[j] * q; }
        const double (*K)[MaxPorts] = P + ns + 2;                            // K[j][m]: volts at port m per amp in port j
        int it = 0;
        for (;; it++) {
            double g[MaxPorts], cr[MaxPorts];                                // slope, and cross-slope to the partner port
            for (int j = 0; j < np; j++) { const Port& q = port[j]; cr[j] = 0;
                switch (q.kind) {
                case Port::Diode: { if (!enabled(q)) { i[j] = g[j] = 0; break; } const double f = q.If ? q.If * expo(v[j] / q.af) : 0, r = q.Ir ? q.Ir * expo(-v[j] / q.ar) : 0;
                    i[j] = f - q.If - r + q.Ir; g[j] = f / q.af + r / q.ar + 1e-13; break; }
                case Port::Clamp: if (v[j] < q.hi - 1 && v[j] > q.lo + 1) { i[j] = g[j] = 0; break; }
                    { const double f = ClampI * expo((v[j] - q.hi) / ClampV), r = ClampI * expo((q.lo - v[j]) / ClampV); i[j] = f - r; g[j] = (f + r) / ClampV; } break;
                case Port::JfetGS: { const JfetModel& m = *q.jm; double vds = v[j + 1], vgs = v[j]; const bool rev = vds < 0; if (rev) { vgs -= vds; vds = -vds; }
                    const double ov = vgs - m.vto, l = 1 + m.lambda * vds; double id = 0, gm = 0, gd = 0;
                    if (ov > 0) { if (vds >= ov) { id = m.beta * ov * ov * l; gm = 2 * m.beta * ov * l; gd = m.beta * ov * ov * m.lambda; }
                                  else { const double h = vds * (2 * ov - vds); id = m.beta * h * l; gm = 2 * m.beta * vds * l; gd = m.beta * (2 * (ov - vds) * l + h * m.lambda); } }
                    const double e = 1e-14 * expo(v[j] / Vt); i[j] = e - 1e-14; g[j] = e / Vt + 1e-13; cr[j] = 0;             // d(gate)/d(vds) = 0
                    if (rev) { i[j + 1] = -id; cr[j + 1] = -gm; g[j + 1] = gm + gd; } else { i[j + 1] = id; cr[j + 1] = gm; g[j + 1] = gd; }
                    g[j + 1] += 1e-12; j++; break; }
                case Port::BjtBE: { const BjtModel& m = *q.bm; const double f = m.Is * expo(v[j] / Vt), r = m.Is * expo(v[j + 1] / Vt), ff = f - m.Is, rr = r - m.Is;
                    i[j] = ff / m.bf + ff - rr; i[j + 1] = rr / m.br - ff + rr; g[j] = f / Vt * (1 + 1 / m.bf) + 1e-13; cr[j] = -r / Vt; g[j + 1] = r / Vt * (1 + 1 / m.br) + 1e-13; cr[j + 1] = -f / Vt; j++; break; }
                case Port::Second: g[j] = 0; break; }
            }
            // residual, and the Jacobian over the parts that are actually conducting
            double r[MaxPorts], J[MaxPorts][MaxPorts + 1]; int act[MaxPorts], na = 0;
            for (int m = 0; m < np; m++) r[m] = p[m] - v[m];
            for (int j = 0; j < np; j++) { if (i[j] != 0) for (int m = 0; m < np; m++) r[m] += K[j][m] * i[j]; if (g[j] != 0) act[na++] = j; }
            auto kg = [&](int m, int j) { double q = K[j][m] * g[j]; const Port::Kind k = port[j].kind;
                if (k == Port::JfetGS || k == Port::BjtBE) q += K[j + 1][m] * cr[j + 1]; else if (k == Port::Second) q += K[j - 1][m] * cr[j - 1]; return q; };
            for (int a = 0; a < na; a++) { for (int b = 0; b < na; b++) J[a][b] = (a == b ? 1 : 0) - kg(act[a], act[b]); J[a][na] = r[act[a]]; }
            for (int c = 0; c < na; c++) { int b = c; for (int q = c + 1; q < na; q++) if (std::fabs(J[q][c]) > std::fabs(J[b][c])) b = q;
                if (b != c) for (int k = c; k <= na; k++) std::swap(J[b][k], J[c][k]);
                for (int q = c + 1; q < na; q++) { const double f = J[q][c] / J[c][c]; for (int k = c; k <= na; k++) J[q][k] -= f * J[c][k]; } }
            double d[MaxPorts] = {};
            for (int c = na - 1; c >= 0; c--) { double q = J[c][na]; for (int k = c + 1; k < na; k++) q -= J[c][k] * d[act[k]]; d[act[c]] = q / J[c][c]; }
            for (int m = 0; m < np; m++) if (g[m] == 0) { double q = r[m]; for (int a = 0; a < na; a++) q += kg(m, act[a]) * d[act[a]]; d[m] = q; }

            double err = 0; bool limited = false;
            for (int j = 0; j < np; j++) { const Port& q = port[j]; double t = v[j] + d[j];
                const double want = t;
                switch (q.kind) {
                case Port::Diode: if (!enabled(q)) { v[j] = d[j] = 0; continue; }          // disconnected: nothing to wait for, and it starts from rest when it is switched in
                                  if (t > 0 && q.If) t = limit(v[j], t, q.af, critical(q.af, q.If)); else if (t < 0 && q.Ir) t = -limit(-v[j], -t, q.ar, critical(q.ar, q.Ir)); break;
                case Port::Clamp: if (t > q.hi) t = v[j] < q.hi ? std::min(t, q.hi + 2 * ClampV) : std::min(t, v[j] + 2 * ClampV); else if (t < q.lo) t = v[j] > q.lo ? std::max(t, q.lo - 2 * ClampV) : std::max(t, v[j] - 2 * ClampV); break;
                case Port::JfetGS: t = limit(v[j], t, Vt, .5); break;
                case Port::BjtBE: t = limit(v[j], t, Vt, critical(Vt, q.bm->Is)); break;
                case Port::Second: if (port[j - 1].kind == Port::JfetGS) t = v[j] < 0 ? -limitDrain(-v[j], -t) : limitDrain(v[j], t);
                                   else t = limit(v[j], t, Vt, critical(Vt, port[j - 1].bm->Is)); break; }
                if (t != want) limited = true; err = std::max(err, std::fabs(t - v[j])); d[j] = t - v[j]; v[j] = t; }
            // carry the last step into the currents, so they match the final voltages to second order
            if ((err < 1e-5 && !limited) || it + 1 >= maxIter) {
                for (int j = 0; j < np; j++) { double q = g[j] * d[j]; const Port::Kind k = port[j].kind;
                    if (k == Port::JfetGS || k == Port::BjtBE) q += cr[j] * d[j + 1]; else if (k == Port::Second) q += cr[j] * d[j - 1]; i[j] += q; }
                if (it + 1 >= maxIter) misses++;
                break;
            }
        }
        worstIterations = std::max(worstIterations, it + 1);
    }
    static double critical(double a, double Is) { return a * std::max(2.0, std::log(a * 1e-6 / Is)); }      // never below 2a, where the step limit would stall (germanium)
};
