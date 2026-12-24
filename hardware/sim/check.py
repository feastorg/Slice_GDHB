#!/usr/bin/env python3
"""Check the half-bridge dead time against expect.toml.

Reads Rdead1 and the gate resistors R1-R4 from the driver sheet, works out the A4957's
shortest and longest dead time, and simulates one leg at the shortest one in ngspice: both
edges, both directions of motor current, for each corner in expect.toml. Also checks the
FET model's gate charge. Exits 1 when a measure is outside its limits.

Usage: python3 hardware/sim/check.py   (needs ngspice on PATH)
"""

from __future__ import annotations

import re
import subprocess
import sys
import tempfile
import tomllib
from pathlib import Path

SIM = Path(__file__).resolve().parent
SHEET = SIM.parent / "A4957_driver.kicad_sch"
FET = "VDMOS(NCHAN Vto={vto} Kp={kp} Rs=0.3m Rd=0.5m Cgs={cgs}n Cgdmax={cgdmax}n Cgdmin={cgdmin}n a=0.5 Cjo=1.2n Is=1e-10 Rb=2m Rg={rgi})"
START = 1000  # ns, when the first gate turns off


def ohms(text: str) -> float:
    m = re.fullmatch(r"([\d.]+)\s*([kKMR]?)\s*(?:\d+\s*%)?", text.strip())
    if not m:
        raise ValueError(f"cannot read a resistance from {text!r}")
    return float(m[1]) * {"k": 1e3, "K": 1e3, "M": 1e6}.get(m[2], 1.0)


def value(sheet: str, ref: str) -> str:
    for block in re.findall(r"\n\t\(symbol\n.*?\n\t\)", sheet, re.S):
        if f'"Reference" "{ref}"' in block:
            return re.search(r'"Value" "([^"]*)"', block)[1]
    raise KeyError(f"{ref} is not on {SHEET.name}")


def dead_time(rdead: float) -> tuple[float, float]:
    """Shortest and longest dead time in ns (A4957-DS p. 9, with the p. 4 limits at 30 k)."""
    if not 3e3 <= rdead <= 240e3:
        raise ValueError(f"Rdead1 = {rdead:g} ohm is outside the formula's 3 k to 240 k")
    nominal = 50 + 7200 / (1.2 + 200e3 / rdead)
    at_30k = 50 + 7200 / (1.2 + 200 / 30)
    return nominal * 815 / at_30k, nominal * 1150 / at_30k


def model(name: str, p: dict) -> str:
    caps = {"cgs": 5.2 * p["q"], "cgdmax": 1.6 * p["q"], "cgdmin": 0.25 * p["q"]}
    return f".model {name} {FET.format(**p, **caps)}"


def leg(n: str, c: dict, board: dict, rg: float, amps: float, high_first: bool, on_at: float) -> str:
    """One leg: the "off" FET turns off at START, the other one's gate rises at on_at."""
    off, on, vreg = c["off"], c["on"], c["vreg"]
    high, low = ("FOFF", "FON") if high_first else ("FON", "FOFF")
    g_off, g_on = (f"v(gh{n},sw{n})", f"v(gl{n})") if high_first else (f"v(gl{n})", f"v(gh{n},sw{n})")
    n_off, n_on = (f"sw{n} gh{n}", f"0 gl{n}") if high_first else (f"0 gl{n}", f"sw{n} gh{n}")
    return f"""
Vs{n} vb d{n} 0
Ls{n} d{n} dh{n} {board['loop']}
Rs{n} d{n} dh{n} 5
Mh{n} dh{n} gh{n} sw{n} {high}_{c['name']}
Ml{n} sw{n} gl{n} 0 {low}_{c['name']}
Im{n} sw{n} 0 {amps}
Va{n} a{n} 0 PWL(0 0 {START}n 0 {START + 2}n 1)
Vb{n} b{n} 0 PWL(0 0 {on_at}n 0 {on_at + 2}n 1)
Boff{n} {n_off} I=(1-v(a{n}))*({vreg}-{g_off})/{on['rup'] + rg}-v(a{n})*{g_off}/{off['rdn'] + rg}
Bon{n} {n_on} I=v(b{n})*({vreg}-{g_on})/{on['rup'] + rg}-(1-v(b{n}))*{g_on}/{off['rdn'] + rg}
Rgh{n} gh{n} sw{n} 100k
Rgl{n} gl{n} 0 100k"""


def deck(spec: dict, rg: float, dead: float) -> str:
    board = spec["board"]
    on_at = START + dead
    lines = ["dead time of one leg", ".options reltol=2e-3 method=gear abstol=1e-6 vntol=1e-4 gmin=1e-9", f"Vbb vb 0 {board['vbb']}"]
    control = []
    for name, c in spec["corner"].items():
        c["name"] = name
        lines += [model(f"FOFF_{name}", c["off"]), model(f"FON_{name}", c["on"])]
        for i, (amps, high_first) in enumerate(((1, True), (-1, True), (1, False), (-1, False))):
            n = f"{name}{i}"
            lines.append(leg(n, c, board, rg, amps * board["current"], high_first, on_at))
            window = f"from={on_at - 5}n to={on_at + 1200}n"
            gate = f"v(gh{n},sw{n})" if high_first else f"v(gl{n})"
            control += [f"let i_{n} = i(Vs{n})", f"let g_{n} = {gate}",
                        f"meas tran peak_{n} max i_{n} {window}", f"meas tran vgs_{n} find g_{n} at={on_at}n"]
    typical = {"vto": 2.4, "kp": 330, "rgi": 1.0, "q": 1.0}
    lines += [model("FQ", typical), "Vq q0 0 20", "Rq q0 q 0.66", "Mq q qg 0 FQ", "Iq 0 qg PWL(0 0 100n 0 101n 100m)", "Rqg qg 0 1e6",
              "Dq qg qz DZ", "Vz qz 0 12", ".model DZ D(Is=1e-9)"]
    control += ["meas tran t_4v5 when v(qg)=4.5", "meas tran t_10v when v(qg)=10"]
    return "\n".join([*lines, f".tran 1n {on_at + 1500}n 0 1n", ".control", "run", *control, "quit", ".endc", ".end", ""])


def results(log: str, spec: dict, longest: float) -> dict[str, float]:
    found = {k.lower(): float(v) for k, v in re.findall(r"^(\w+)\s*=\s*([-+.\deE]+)", log, re.M)}
    board, out = spec["board"], {}
    out["qg_4v5"], out["qg_10v"] = ((found[t] - 100.5e-9) * 0.1 * 1e9 for t in ("t_4v5", "t_10v"))
    for name in spec["corner"]:
        out[f"peak_{name}"] = max(found[f"peak_{name}{i}"] for i in range(4))
        out[f"vgs_{name}"] = max(found[f"vgs_{name}{i}"] for i in range(4))
    out["diode_loss"] = board["current"] * 1.0 * 2 * longest * 1e-9 * board["pwm"]
    out["duty_lost"] = 100 * longest * 1e-9 * board["pwm"]
    return out


def judge(spec: dict, got: dict[str, float]) -> int:
    failed = 0
    for m in spec["measure"]:
        lo, hi, v = m.get("min", float("-inf")), m.get("max", float("inf")), got[m["name"]]
        ok = lo <= v <= hi
        failed += not ok
        print(f"{m['name']} = {v:.4g} (within [{lo:g}, {hi:g}]) {'ok' if ok else 'FAIL'}")
    return failed


def main() -> int:
    spec = tomllib.loads((SIM / "expect.toml").read_text(encoding="utf-8"))
    sheet = SHEET.read_text(encoding="utf-8")
    rdead, gates = ohms(value(sheet, "Rdead1")), {ohms(value(sheet, f"R{i}")) for i in range(1, 5)}
    shortest, longest = dead_time(rdead)
    print(f"Rdead1 {rdead:g} ohm: dead time {shortest:.0f} to {longest:.0f} ns; R1-R4 {sorted(gates)} ohm")
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / "leg.cir"
        path.write_text(deck(spec, max(gates), shortest), encoding="utf-8")
        run = subprocess.run(["ngspice", "-b", str(path)], capture_output=True, text=True, cwd=tmp)
    if run.returncode != 0:
        print(run.stdout + run.stderr, file=sys.stderr)
        return 1
    return 1 if judge(spec, results(run.stdout, spec, longest)) else 0


if __name__ == "__main__":
    sys.exit(main())
