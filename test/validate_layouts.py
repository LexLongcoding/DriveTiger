#!/usr/bin/env python3
"""Rebuild each stripboard's connections from hole coordinates and check that the plugin's netlist is the same circuit.
Holes are (column, row), counted from 1 at the top left. Cuts split a strip, links join two."""
import re, subprocess, sys
from collections import Counter
CHECK = sys.argv[1] if len(sys.argv) > 1 else "/tmp/check"
def ic(name, l, r, top): return {f"{name}{p}": ((l, top + p - 1) if p < 5 else (r, top + 8 - p)) for p in range(1, 9)}
def L(s): return ord(s) - 64
BOARDS = {
 0: dict(name="High Roller OD", size=(17, 13), printed=(13, 4),
   cuts=[(5,1),(7,2),(13,2),(9,4),(9,5),(9,6),(6,7),(10,7),(4,8),(14,8),(9,9),(6,11),(6,12)],
   links=[((9,2),(9,7)),((9,7),(9,13)),((10,4),(10,8)),((15,3),(15,5))],
   R=[(1500,(7,1),(7,4)),(47e3,(13,3),(13,6)),(1e3,(16,2),(16,8)),(10e3,(14,4),(14,10)),(10e3,(15,6),(15,9)),(1e6,(5,6),(5,10)),(3300,(6,5),(6,9)),(4700,(7,5),(7,12)),(1e6,(3,8),(3,13)),(12e3,(6,10),(6,13)),(10,(11,8),(11,11))],
   C=[(100e-12,(5,4),(5,5)),(47e-9,(2,6),(2,8)),(47e-12,(12,5),(12,6)),(10e-9,(12,7),(12,10)),(22e-9,(8,9),(8,10)),(100e-6,(12,2),(12,4)),(1e-6,(14,2),(14,3)),(1e-6,(10,9),(10,10)),(1e-6,(2,10),(2,12)),(100e-6,(15,10),(15,13))],
   D=[((2,1),(2,4)),((3,7),(3,1)),((6,4),(6,2)),((4,2),(4,11))], ics=ic("a",8,11,4),            # diodes: anode, cathode
   wires=dict(gain23=(1,4),sym2=(1,5),sym1=(1,7),IN=(1,8),bass12=(1,9),sym3=(1,11),bass3=(1,12),GND=(1,13),treb23=(17,1),treb1=(17,7),vol3=(17,8),VCC=(17,11),gain1=(17,12),vol1=(17,13)),
   pots=[("gain1","gain23","gain23",1e6),("bass12","bass12","bass3",50e3),("sym1","sym2","sym3",5e3),("treb1","treb23","treb23",50e3),("vol1","OUT","vol3",50e3)], amps=[("a",)], skip=[]),
 1: dict(name="OD - '79", size=(19, 15), printed=(19, 9),
   cuts=[(14,1),(4,2),(14,2),(5,3),(9,3),(14,3),(10,4),(10,5),(10,6),(6,9),(13,9),(5,10),(5,11),(9,11),(9,12),(9,13),(10,14),(9,15),(16,15)],
   links=[((6,3),(6,4)),((18,2),(18,4)),((10,3),(10,11)),((9,6),(9,10)),((9,10),(9,14)),((19,7),(19,8)),((6,11),(6,12)),((12,9),(12,14)),((10,12),(10,15))],
   R=[(10e3,(2,2),(2,6)),(1e3,(5,2),(5,9)),(220,(7,1),(7,4)),(100e3,(7,5),(7,8)),(100e3,(2,7),(2,10)),(510e3,(4,7),(4,13)),(1e3,(2,11),(2,15)),(10e3,(12,3),(12,7)),(10e3,(11,7),(11,10)),(1e3,(15,2),(15,5)),(100,(16,3),(16,10)),(1e3,(14,6),(14,12)),(10e3,(18,6),(18,8)),(4700,(18,9),(18,13)),(10e3,(13,7),(13,14)),(51e3,(17,12),(17,15))],
   C=[(4.7e-6,(3,1),(3,2)),(1e-6,(4,3),(4,5)),(10e-6,(3,6),(3,7)),(1e-6,(3,10),(3,12)),(1e-6,(7,9),(7,11)),(1e-6,(6,13),(6,15)),(1e-6,(13,2),(13,4)),(220e-9,(17,1),(17,3)),(220e-9,(17,6),(17,10)),(47e-9,(15,7),(15,9)),(47e-6,(15,10),(15,11)),(50e-12,(16,12),(16,13))],
   D=[((14,15),(14,13)),((15,13),(15,15))], ics={**ic("a",8,11,3),**ic("b",8,11,11)},
   wires=dict(OUT=(1,2),bal2=(1,3),bal1=(1,7),bal3=(1,9),IN=(1,11),tone2=(19,1),tone3=(19,5),tone1=(19,6),GND=(19,10),VCC=(19,11),od23=(19,13),od1=(19,15)),
   pots=[("od1","od23","od23",500e3),("tone1","tone2","tone3",20e3),("bal1","bal2","bal3",100e3)], amps=[("a",),("b",)],
   skip=[("R",100e3,(2,10)),("C",1e-6,(3,10)),("C",47e-6,(15,10))]),            # dead-end branch, and the supply capacitor straight across the 9 V source
 2: dict(name="Infinity Drive", size=(15, 11), printed=(11, 4),
   cuts=[(4,1),(11,1),(8,3),(7,4),(7,5),(8,6),(7,7),(11,7),(12,8),(4,9),(7,10)],
   links=[((7,1),(7,6)),((7,6),(7,11)),((5,2),(5,3)),((8,5),(8,7))],
   R=[(10e3,(3,4),(3,9)),(1e6,(4,5),(4,8)),(1e3,(5,4),(5,10)),(1e6,(6,7),(6,11)),(1e3,(10,4),(10,7)),(10e3,(11,3),(11,8)),(390,(13,3),(13,7)),(1e3,(14,2),(14,6)),(10e3,(10,8),(10,11)),(470,(13,8),(13,11))],
   C=[(55e-9,(2,5),(2,7)),(220e-9,(2,8),(2,10)),(47e-6,(10,1),(10,3)),(22e-6,(12,1),(12,4)),(47e-6,(8,8),(8,11)),(150e-9,(12,6),(12,11)),(150e-9,(14,8),(14,10))],
   D=[((2,4),(2,1)),((3,1),(3,3)),((4,2),(4,4))], ics=ic("a",6,9,3),
   wires=dict(d1=(1,3),IN=(1,7),d23=(1,9),GND=(1,11),vol3=(15,1),tone3=(15,5),tone1=(15,6),VCC=(15,7),tone2=(15,10),vol1=(15,11)),
   pots=[("d1","d23","d23",100e3),("tone1","tone2","tone3",5e3),("vol1","OUT","vol3",100e3)], amps=[("a",)], skip=[]),
}
def refine(parts, fixed):
    """Colour nets by what they connect to until stable; two circuits match when their coloured part lists match."""
    nets = {n for _, _, ns in parts for _, n in ns}; col = {n: fixed.get(n, "net") for n in nets}
    for _ in range(14):
        near = {n: [] for n in nets}
        for kind, val, ns in parts:
            for role, n in ns: near[n].append((kind, val, role, tuple(sorted((r, col[m]) for r, m in ns if (r, m) != (role, n)))))
        col = {n: fixed.get(n) or str(hash((col[n], tuple(sorted(near[n]))))) for n in nets}
    return Counter((k, v, tuple(sorted((r, col[n]) for r, n in ns))) for k, v, ns in parts)
def g(v): return f"{v:.3g}"
def merge_diodes(parts):
    """Series diodes with nothing else on the middle net become one n-diode string."""
    while True:
        use = Counter(n for _, _, ns in parts for _, n in ns); ds = [p for p in parts if p[0] == "D"]
        for a in ds:
            for b in ds:
                if a is not b and a[2][1][1] == b[2][0][1] and use[a[2][1][1]] == 2:
                    parts = [p for p in parts if p is not a and p is not b] + [("D", a[1] + b[1], [("a", a[2][0][1]), ("k", b[2][1][1])])]; break
            else: continue
            break
        else: return parts
bad = 0
for k, b in BOARDS.items():
    cols, rows = b["size"]; assert (len(b["cuts"]), len(b["links"])) == b["printed"], b["name"] + ": cut/link count differs from the layout"
    par = {}
    def find(a):
        while par.setdefault(a, a) != a: a = par[a]
        return a
    def seg(h): c, r = h; assert h not in b["cuts"], f"part in a cut hole {h}"; return (r, sum(1 for q in b["cuts"] if q[1] == r and q[0] < c))
    for p, q in b["links"]: par[find(seg(p))] = find(seg(q))
    if "OUT" not in b["wires"]: par.setdefault("OUT", "OUT")
    net = lambda h: find(seg(h)); wire = lambda w: find(seg(b["wires"][w])) if w in b["wires"] else "OUT"
    skip = lambda t, v, h: any(s[0] == t and s[1] == v and s[2] == h for s in b["skip"])
    P = [("R", g(v), [("x", net(p)), ("x", net(q))]) for v, p, q in b["R"] if not skip("R", v, q) and not skip("R", v, p)]
    P += [("C", g(v), [("x", net(p)), ("x", net(q))]) for v, p, q in b["C"] if not skip("C", v, p)]
    P += [("D", 1, [("a", net(p)), ("k", net(q))]) for p, q in b["D"]]
    for a, w, c, v in b["pots"]:
        if a != w: P.append(("P", g(v), [("x", wire(a)), ("x", wire(w))]))
        if w != c: P.append(("P", g(v), [("x", wire(w)), ("x", wire(c))]))
    I = b["ics"]
    for (u,) in b["amps"]:
        assert net(I[u + "4"]) == wire("GND"), "op-amp ground pin"
        for o, m, p in ((1, 2, 3), (7, 6, 5)): P.append(("A", "", [("+", net(I[f"{u}{p}"])), ("-", net(I[f"{u}{m}"])), ("o", net(I[f"{u}{o}"]))]))
    fixed = {wire("GND"): "GND", wire("VCC"): "9V", wire("IN"): "in", wire("OUT"): "out"}
    board = refine(merge_diodes(P), fixed)

    # the plugin's netlist, read back from its ngspice deck; pot halves carry their full value via a marker run
    def deck(pos): return subprocess.run([CHECK, "spice", str(k), "192000", "0", "1", "0"] + [str(pos)] * 8, capture_output=True, text=True).stdout
    lo, hi = deck(0), deck(1); Q, G, E, model = [], {}, {}, {}
    for l in lo.splitlines() + hi.splitlines():
        m = re.match(r"\.model (\S+) D\(IS=\S+ N=(\S+)\)", l)
        if m: model[m[1]] = float(m[2])
    for x, y in zip(lo.splitlines(), hi.splitlines()):
        t, u = x.split(), y.split(); c = t[0][0]
        if c == "R":
            if "x_" in t[1] or float(t[3]) == 1e6 and {t[1], t[2]} == {"n_out", "0"}: continue
            if x != y: Q.append(("P", g(max(float(t[3]), float(u[3])) - 2), [("x", t[1]), ("x", t[2])]))
            else: Q.append(("R", g(float(t[3])), [("x", t[1]), ("x", t[2])]))
        elif c == "C" and "x_" not in t[1]: Q.append(("C", g(float(t[3])), [("x", t[1]), ("x", t[2])]))
        elif t[0][:2] in ("DF", "DR"): Q.append(("D", round(model[t[3]] / 1.752), [("a", t[1]), ("k", t[2])]))
        elif c == "G": G[t[2]] = (t[3], t[4])
        elif c == "E": E[t[3]] = t[1]
    for x, (p, m) in G.items(): Q.append(("A", "", [("+", p), ("-", m), ("o", E[x])]))
    mine = refine(Q, {"0": "GND", "n_9V": "9V", "n_in": "in", "n_out": "out"})
    same = board == mine; bad += not same
    print(f"{b['name']:20s} {len(P)} parts on the board, {sum(mine.values())} in the plugin: {'IDENTICAL circuit' if same else 'DIFFERENT'}")
    if not same: print("  only on the board:", [x[:2] for x in board - mine]); print("  only in the plugin:", [x[:2] for x in mine - board])
sys.exit(bad)
