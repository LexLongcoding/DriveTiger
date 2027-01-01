#!/usr/bin/env python3
"""Compare every pedal with ngspice running the same netlist. Usage: validate_spice.py path/to/check"""
import subprocess, sys, tempfile, numpy as np
CHECK = sys.argv[1] if len(sys.argv) > 1 else "/tmp/check"
NAMES = ["High Roller OD", "OD - '79", "Infinity Drive", "Klone", "Daisy Drive", "Cyan Screamer", "Nephrite", "Euphony"]
#        drive tone vol  k4  k5  k6 sw1 sw2   volts  Hz
CASES = [((.5, .5, .5, .5, .5, .5, 0, 0), .1, 220), ((1, .8, .7, .8, .2, .5, 0, 0), .3, 110),
         ((.1, .2, .9, .2, .8, .5, 1, 0), .5, 1000), ((1, 1, 1, 1, 1, .5, 0, 0), .02, 3000), ((.7, 0, .5, 0, 0, .5, 1, 0), 1.0, 82)]
TOGGLES = {"Nephrite": [((.7, .6, .6, .5, .5, .5, a, b), .15, 220) for a in (0, .5, 1) for b in (0, .5, 1)]}      # every toggle position
FS, T0 = 192000, .6; worst = -200
for k, name in enumerate(NAMES):
    for x, A, f in CASES + TOGGLES.get(name, []):
        T = T0 + max(.02, 3 / f); args = [str(k), str(FS), str(A), str(f), str(T)] + [str(v) for v in x]
        deck = subprocess.run([CHECK, "spice"] + args, capture_output=True, text=True).stdout
        mine = np.array(subprocess.run([CHECK, "run"] + args, capture_output=True, text=True).stdout.split(), float)
        with tempfile.TemporaryDirectory() as d:
            open(d + "/a.cir", "w").write(f"* {name}\nVin n_in 0 SIN(0 {A} {f})\n{deck}.options reltol=1e-5 vntol=1e-8 abstol=1e-13 temp=26.85 method=trap\n"
                f".control\ntran 4u {T} {T0-.001} 4u\nlinearize v(n_out)\nwrdata {d}/o.txt v(n_out)\n.endc\n.end\n")
            r = subprocess.run(["ngspice", "-b", d + "/a.cir"], capture_output=True, text=True)
            try: s = np.loadtxt(d + "/o.txt")
            except OSError: print(name, x, "ngspice failed:", (r.stdout + r.stderr)[-400:]); continue
        t = np.arange(len(mine)) / FS; w = (t > T0) & (t < T - .0005); ref = np.interp(t[w], s[:, 0], s[:, 1]); y = mine[w]
        e = 10 * np.log10(((y - y.mean() - ref + ref.mean()) ** 2).mean() / ((ref - ref.mean()) ** 2).mean()); worst = max(worst, e)
        print(f"{name:22s} drive {x[0]:.1f} tone {x[1]:.1f}  {A:4.2f} V {f:5d} Hz   ngspice {np.ptp(ref):7.4f} Vpp   plugin {np.ptp(y):7.4f} Vpp   error {e:6.1f} dB", flush=True)
print(f"worst error {worst:.1f} dB"); sys.exit(int(worst > -40))
