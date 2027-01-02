#!/usr/bin/env python3
"""Shop32 Rev F copper audit, specific to this KiCad 10 positive X2 export.

Requires Python 3.9+ and GEOS C 3.11+ (libgeos_c, e.g. Homebrew geos or libgeos-c1v5).
First export checks/Shop32.xml following the instructions in the hardware README.
Then run python3 checks/RevF-audit.py path-to-fab-ZIP.
With no argument this reads fabrication-review/. It never modifies the inputs.
A normal run uses one short-lived process. Do not run with Python optimizations.
"""
from pathlib import Path
from zipfile import ZipFile
from xml.etree import ElementTree as ET
from collections import defaultdict, Counter
import ctypes as C
from ctypes.util import find_library
import hashlib
import math
import re
import sys

HOME = Path(__file__).resolve().parent
if not __debug__:
    sys.exit("Enable Python assertions for this audit.")
libname = find_library("geos_c")
if not libname:
    sys.exit("This optional copper audit requires GEOS C (libgeos_c).")
lib = C.CDLL(libname)
P, I, D = C.c_void_p, C.c_int, C.c_double


def bind(name, result, *args):
    f = getattr(lib, name)
    f.restype, f.argtypes = result, args
    return f


bind("initGEOS", None, P, P)(None, None)
from_wkt = bind("GEOSGeomFromWKT", P, C.c_char_p)
rectangle = bind("GEOSGeom_createRectangle", P, D, D, D, D)
point = bind("GEOSGeom_createPointFromXY", P, D, D)
buffer = bind("GEOSBuffer", P, P, D, I)
collection = bind("GEOSGeom_createCollection", P, I, C.POINTER(P), C.c_uint)
unary_union = bind("GEOSUnaryUnion", P, P)
difference = bind("GEOSDifference", P, P, P)
lengeo = bind("GEOSGetNumGeometries", I, P)
part = bind("GEOSGetGeometryN", P, P, I)
typeid = bind("GEOSGeomTypeId", I, P)
prepare = bind("GEOSPrepare", P, P)
rawdistance = bind("GEOSPreparedDistance", I, P, P, C.POINTER(D))
intersects = bind("GEOSIntersects", C.c_byte, P, P)
valid = bind("GEOSisValid", C.c_byte, P)
QUADRANT = 72


def distance(a, b):
    d = D()
    assert rawdistance(a, b, C.byref(d)) == 1
    return d.value


def combine(geoms):
    assert geoms and all(geoms)
    united = unary_union(collection(7, (P * len(geoms))(*geoms), len(geoms)))
    assert united and valid(united) == 1
    return united


def segment(a, b, r):
    line = from_wkt(f"LINESTRING ({a[0]} {a[1]}, {b[0]} {b[1]})".encode())
    return buffer(line, r, QUADRANT)


def fill(xy):
    # KiCad contours may use retraced cuts for holes. A zero buffer removes cuts.
    assert len(xy) >= 3
    if xy[-1] != xy[0]:
        xy.append(xy[0])
    s = ", ".join(f"{x} {y}" for x, y in xy)
    shape = from_wkt(f"POLYGON (({s}))".encode())
    assert shape
    cleaned = buffer(shape, 0, QUADRANT)
    assert cleaned and valid(cleaned) == 1
    return cleaned


def flash(at, w, h, r):
    x, y = at
    dx, dy = w / 2 - r, h / 2 - r
    if dx == dy == 0:
        return buffer(point(x, y), r, QUADRANT)
    if min(abs(dx), abs(dy)) < 1e-7:
        return segment((x - dx, y - dy), (x + dx, y + dy), r)
    base = rectangle(x - dx, y - dy, x + dx, y + dy)
    return buffer(base, r, QUADRANT) if r else base


def gerber(s):
    assert "%MOMM*%" in s and "%FSLAX46Y46*%" in s and "%LPD*%" in s
    assert s.strip().endswith("M02*")
    copper, pads, apertures, regions = [], {}, {}, 0
    pin = net = previous = contour = None
    body = False
    for line in s.splitlines():
        if line.startswith("%ADD"):
            number, name, fields = re.fullmatch(r"%ADD(\d+)(C|R|O|RoundRect),([-\dX.]+)\*%", line).groups()
            v = list(map(float, fields.split("X")))
            if name == "C":
                w = h = v[0]
                r = w / 2
            elif name == "O":
                w, h = v
                r = min(v) / 2
            elif name == "R":
                w, h = v
                r = 0
            else:
                assert len(v) == 10 and v[-1] == 0
                r = v[0]
                dx, dy = max(v[1:9:2]), max(v[2:9:2])
                assert set(zip(v[1:9:2], v[2:9:2])) == {(i * dx, j * dy) for i in (-1, 1) for j in (-1, 1)}
                w, h = 2 * (r + dx), 2 * (r + dy)
            apertures[number] = w, h, r
        elif line == "G04 APERTURE END LIST*":
            body = True
        elif line.startswith(("%LPC", "%SR", "%LM", "%LR", "%LS", "G02", "G03")):
            raise ValueError(line)
        elif not body:
            continue
        elif line.startswith("%TO.P,"):
            pin = ".".join(line[6:-2].split(",")[:2])
        elif line.startswith("%TO.N,"):
            net = line[6:-2]
        elif line.startswith("%TD*"):
            pin = net = None
        elif line.startswith("D"):
            w, h, r = apertures[line[1:-1]]
        elif line == "G36*":
            assert contour is None
            contour = []
        elif line == "G37*":
            copper.append(fill(contour))
            contour = None
            regions += 1
        elif line.startswith("X"):
            x, y, op = re.fullmatch(r"X(-?\d+)Y(-?\d+)D0([123])\*", line).groups()
            pos = (int(x) / 1e6, int(y) / 1e6)
            if contour is not None:
                assert (op == "2" and not contour) or (op == "1" and contour)
                contour.append(pos)
            elif op == "3":
                assert pos not in pads
                copper.append(flash(pos, w, h, r))
                pads[pos] = pin, net, w, h
            elif op == "1":
                assert previous and w == h == 2 * r
                copper.append(segment(previous, pos, r))
            previous = pos
        elif line not in ("G01*", "M02*", "") and not line.startswith(("G04", "%TO.", "%TA.", "%TD")):
            raise ValueError("Unsupported Gerber operation " + line)
    assert body and pads and contour is None
    return combine(copper), pads, regions


def drills(s):
    assert "\nMETRIC\n" in s and "\nG90\n" in s
    diam, holes = {}, {}
    for line in s.splitlines():
        if line.startswith("T") and "C" in line:
            tool, d = line.split("C")
            diam[tool] = float(d)
        elif line in diam:
            size = diam[line]
        elif line.startswith("X"):
            xy = tuple(map(float, line[1:].split("Y")))
            assert len(xy) == 2 and xy not in holes
            holes[xy] = size
        elif line.startswith(("Y", "G85", "R")):
            raise ValueError(line)
    return holes


def contract():
    spec = [
        "J11.23 J11.28 J11.33 J11.38 J9.1 J10.1 J12.1 J13.1 C1.2 C2.2 Q1.2 R34.2 X9.1 TP1.1 C3.2 J15.1 J14.2 SW2.3 SW2.4 C4.2 C5.2 C6.2 U1.2 U2.4",
        "J9.2 J10.2 J12.2 J13.2 C1.1 C2.1 R33.1 TP2.1 JP4.1 J15.2 C6.1 U1.3 U2.1",
        "J11.36 J14.3 R35.1 R37.1 R38.1 TP9.1 C5.1 U2.5 U2.8",
        "J11.31 J14.4 TP10.1 R37.2 U2.6", "J11.34 J14.5 TP11.1 R38.2 U2.7",
        "SW1.5 " + " ".join(f"R{i}.1" for i in range(1, 17)),
        "SW1.2 " + " ".join(f"R{i}.1" for i in range(17, 33)),
        "JP4.2 SW1.1 SW1.6", "SW1.3", "SW1.4", "SW2.1 SW2.2 R36.2", "R36.1 R35.2 J11.29", "JP2.2 J14.1",
        "U2.3 J9.3 J10.3 J12.3 J13.3 TP3.1 J15.4",
        "U2.2 J9.4 J10.4 J12.4 J13.4 TP4.1 J15.3",
        "Q1.3 R33.2 J9.5 J10.5 J12.5 J13.5 TP5.1",
        "J11.32 Q1.1 R34.1 J14.6",
        "X9.2 F1.1", "F1.2 D33.2", "D33.1 JP1.1 JP3.3", "JP1.2 J11.39 TP7.1 C3.1 JP2.1",
        "J11.40 F2.1", "F2.2 JP3.1", "JP3.2 U1.1 C4.1 TP8.1"
    ]
    for n in range(1, 33):
        band, i = divmod(n - 1, 4)
        spec.extend([
            f"OC{n}.1 R{n}.2",
            f"OC{n}.2 J{band + 1}.{i + 1}" + (" TP6.1" if n == 1 else ""),
            f"OC{n}.4 D{n}.1 X{band + 1}.{2 * i + 1}",
            f"OC{n}.3 D{n}.2 X{band + 1}.{2 * i + 2}"
        ])
    spec.extend(f"J11.{i}" for i in range(1, 41) if i not in (23, 28, 29, 31, 32, 33, 34, 36, 38, 39, 40))
    return {frozenset(s.split()) for s in spec}


def read_inputs(folder, source):
    layers = {"GTL": "F_Cu", "GBL": "B_Cu", "GKO": "Edge_Cuts", "GTS": "F_Mask", "GBS": "B_Mask"}
    if source.is_dir():
        print("Source  KiCad copper, outline and drill exports in", source.name)
        inputs = {k: (source / f"Shop32-{v}.gbr").read_text() for k, v in layers.items()}
        for k in ("PTH", "NPTH"):
            inputs[k] = (source / f"Shop32-{k}.drl").read_text()
    else:
        print("Source ", source.name, "SHA-256", hashlib.sha256(source.read_bytes()).hexdigest())
        with ZipFile(source) as z:
            inputs = {}
            for k in list(layers) + ["PTH", "NPTH"]:
                suffix = "-" + k + ".drl" if k.endswith("TH") else "." + k
                name, = [n for n in z.namelist() if n.endswith(suffix)]
                inputs[k] = z.read(name).decode()
    root = ET.parse(folder / "Shop32.xml")
    names = {}
    nets = set()
    for n in root.findall("nets/net"):
        pins = [f"{p.get('ref')}.{p.get('pin')}" for p in n.findall("node")]
        assert not names.keys() & set(pins) and len(pins) == len(set(pins)) and pins
        names.update(dict.fromkeys(pins, n.get("name")))
        nets.add(frozenset(pins))
    return inputs, names, nets


def audit(inputs, names, nets):
    vertices = [(0, 0), (0, 150), (200, 150), (200, 0)]
    edges = re.findall(r"X(\d+)Y(\d+)D02\*\nX(\d+)Y(\d+)D01\*", inputs["GKO"])
    assert len(edges) == 4
    actual = {frozenset(((int(x)/1e6, int(y)/1e6), (int(u)/1e6, int(v)/1e6))) for x, y, u, v in edges}
    assert actual == {frozenset((p, vertices[i-1])) for i, p in enumerate(vertices)}
    assert all("%TF.FilePolarity,Positive*%" in inputs[side] for side in ("GTL", "GBL"))
    front, top, nr1 = gerber(inputs["GTL"])
    back, bottom, nr2 = gerber(inputs["GBL"])
    print(f"PASS    200 x 150 mm rectangular outline. Copper regions F/B = {nr1}/{nr2}.")
    pin_numbers = [p for p, *_ in top.values() if p]
    assert len(pin_numbers) == len(set(pin_numbers)) == len(names)
    assert {p: n for p, n, *_ in top.values() if p} == names
    assert all(top[pos] == pad for pos, pad in bottom.items())
    assert all(p or pos in bottom for pos, (p, *_) in top.items())
    assert nr1 == 0 and nr2 > 0, "Expected back-layer ground fill"
    print(f"PASS    {len(names)} X2 pad identities and {len(nets)} XML nets including unconnected header pins.")
    pth = drills(inputs["PTH"])
    npth = drills(inputs["NPTH"])
    expected = {(x, y) for x in (5.5, 194.5) for y in (5.5, 144.5)}
    expected.update((x, y) for x in (87, 143) for y in (42, 66, 84, 108))
    assert set(npth) == expected and set(npth.values()) == {3.2}
    masks = {}
    for name, pads in (("GTS", top), ("GBS", bottom)):
        assert "%TF.FilePolarity,Negative*%" in inputs[name]
        openings, mask, nr = gerber(inputs[name])
        assert nr == 0, "Expected solder mask flashes only"
        masks[name] = prepare(openings)
        active = {xy for xy, (pin, *_) in pads.items() if pin}
        assert set(mask) == active | set(npth), name
        assert all(mask[xy][2:] == pads[xy][2:] for xy in active)
    print("PASS    Solder mask centering and nominal opening dimensions match pads on both sides.")
    assert len(bottom) == len(pth)
    barrels = {}
    via_gaps = defaultdict(list)
    for pos, (pin, net, w, h) in bottom.items():
        matches = [q for q in pth if max(abs(pos[i] - q[i]) for i in (0, 1)) <= 0.000502]
        assert len(matches) == 1 and matches[0] not in barrels, (pos, pin)
        drill = matches[0]
        barrels[drill] = pos
        if pin and pin.startswith("X"):
            assert pth[drill] == 1.2 and w == h == 2.0, (pin, pth[drill], w, h)
        elif pin and pin.startswith("OC"):
            assert pth[drill] == 0.8
        elif pin and pin.startswith(("SW1.","SW2.","J14.")):
            assert pth[drill] == {"SW1":.90,"SW2":1.00,"J14":.95}[pin.split(".")[0]]
        elif pin and pin.startswith("J"):
            assert pth[drill] == (1 if pin.split(".")[0] in ("J12", "J13", "JP1", "JP2", "JP3", "JP4", "J15") else 1.04)
        elif pin and pin.startswith("U1."):
            assert pth[drill] == 1.35 and min(w,h) >= 1.95, (pin, pth[drill], w, h)
        elif not pin:
            assert pth[drill] == 0.35 and w == h == 0.75, (pos, pth[drill], w, h)
            # Negative mask plots describe openings. Check both the circular via
            # land at the artwork position and the actual rounded drill hit.
            for layer, apertures in masks.items():
                land_gap = distance(apertures, point(*pos)) - w/2
                hole_gap = distance(apertures, point(*drill)) - pth[drill]/2
                assert min(land_gap, hole_gap) > 0, (layer, pos, land_gap, hole_gap)
                via_gaps[layer].append((land_gap, hole_gap))
        else:
            raise ValueError(pin)
    print(f"PASS    {len(pth)} plated drills aligned on both layers, 12 unplated M3 mounting holes at expected centers.")
    print("        Plated schedule", ", ".join(f"{d:.2f} mm x {qty}" for d, qty in sorted(Counter(pth.values()).items())))
    for layer, gaps in via_gaps.items():
        print(f"CHECK   {layer} minimum via land and hole edge gaps to mask openings over {len(gaps)} vias "
              f"= {min(g[0] for g in gaps):.4f} mm and {min(g[1] for g in gaps):.4f} mm.")
    coords = {pin: pos for pos, (pin, *_) in top.items() if pin}
    count = 0
    for x in range(1, 10):
        for i in range(1, 3 if x == 9 else 9):
            pos = coords[f"X{x}.{i}"]
            if i > 1:
                assert abs(math.dist(prev, pos) - 3.81) < 0.00001
            if x != 9:
                px = 50.665 + 34 * ((x - 1) % 4) + 3.81 * (i - 1)
                exp = (px, 4.71) if x < 5 else (230-px, 145.29)
                assert math.dist(pos, exp) < 0.00001
            prev = pos
            count += 1
    assert math.dist(coords["X9.1"], (4.71, 134)) < 0.0001
    assert math.dist(coords["X9.2"], (4.71, 130.19)) < 0.0001
    assert names["X9.1"] == "/GND" and names["X9.2"] == "/+5V_IN"
    assert names["J11.39"] == "/VSYS_5V" and names["J11.40"] == names["F2.1"]
    assert names["J11.40"] != names["J11.39"]
    assert names["U1.1"] == names["JP3.2"] and names["U1.3"] != names["J11.36"]
    print("PASS    X9 upper pin 1 GND and lower pin 2 +5 V. Host pin 40 to F2 and pin 39 to VSYS.")
    for ref in ("U1", "JP3"):
        p1,p2,p3 = [coords[f"{ref}.{k}"] for k in (1,2,3)]
        for a,b,pitch in ((p1,p2,2.54),(p2,p3,2.54),(p1,p3,5.08)):
            assert abs(math.dist(a,b)-pitch)<1e-5, (ref,a,b,pitch)
    for i in (1,2,3,5,6,7):
        assert abs(math.dist(coords[f"U2.{i}"],coords[f"U2.{i+1}"])-1.27)<1e-5, i
    assert all(4.8 <= math.dist(coords[f"U2.{i}"],coords[f"U2.{9-i}"]) <= 5.4 for i in range(1,5))
    print("PASS    U1 and JP3 single rows at 2.54 mm, U1 drills 1.35 mm, U2 at 1.27 mm in two SOIC rows.")
    print(f"PASS    All {count} terminal pads at 3.81 mm pitch, 1.20 mm drills in 2.00 mm pads.")
    # Flatten deposited copper on each side, then subtract drill voids. No net
    # attribute is used for connectivity. A plated barrel joins the two sides.
    holes = combine([buffer(point(*q), d/2, QUADRANT) for q, d in {**pth, **npth}.items()])
    groups, islands = [], []
    for layer in (front, back):
        cut = difference(layer, holes)
        assert cut and valid(cut) == 1
        group = []
        for j in range(lengeo(cut)):
            geo = part(cut, j)
            assert typeid(geo) == 3
            group.append(len(islands))
            islands.append(geo)
        groups.append(group)
    parent = list(range(len(islands)))
    def root(idx):
        while parent[idx] != idx:
            idx = parent[idx]
        return idx
    def touch(side, g):
        ids = [i for i in groups[side] if intersects(islands[i], g)]
        assert len(ids) == 1, ("Expected one continuous land at drill or pad", ids)
        return ids[0]
    for q, d in pth.items():
        # A 3 um band outside the drilled circle probes the plated land.
        contact = buffer(point(*q), d/2 + 0.003, QUADRANT)
        parent[root(touch(0, contact))] = root(touch(1, contact))
    grouped = defaultdict(set)
    for q, (pin, _, w, h) in top.items():
        if pin:
            core = buffer(point(*q), min(w, h) * 0.45, QUADRANT)
            grouped[root(touch(0, core))].add(pin)
    physical = set(map(frozenset, grouped.values()))
    assert physical == nets, ("Net mismatch", nets - physical, physical - nets)
    assert set(grouped) == {root(i) for i in range(len(islands))}, "Unassigned copper island"
    print(f"PASS    {len(physical)} physical pad groups match schematic after drilling, no opens, shorts or detached islands.")
    field = {i for i, pins in grouped.items() if any(re.fullmatch(r"X[1-8]\.\d", p) for p in pins)}
    assert len(field) == 64
    dimensions = defaultdict(list)
    for i in range(len(islands)):
        dimensions[root(i) in field].append(islands[i])
    # Use individual geometries to avoid introducing a union tolerance.
    gap = min(distance(a, b) for a in map(prepare, dimensions[False]) for b in dimensions[True])
    print(f"CHECK   Minimum projected field-to-logic copper separation across all layers = {gap:.4f} mm.")
    assert gap >= 5.9999, gap
    # Report the smaller spacing *between* two circuits on the field side.
    # Same-channel + and - are excluded. This is not a dielectric rating.
    channels = {}
    for i in field:
        key, = [p for p in grouped[i] if p.startswith("X")]
        ref, number = map(int, key[1:].split("."))
        channels[i] = (ref - 1) * 4 + (number + 1) // 2
    field_islands = [i for i in range(len(islands)) if root(i) in field]
    prepared = {i:prepare(islands[i]) for i in field_islands}
    pair_gap = min(distance(prepared[i], islands[j]) for i in field_islands for j in field_islands
                   if j > i and channels[root(i)] != channels[root(j)])
    print(f"CHECK   Minimum projected copper separation between distinct field channels = {pair_gap:.4f} mm.")
    print("        The field-to-logic separation does not apply between adjacent dimming pairs.")
    print("Scope   Nominal geometry, 72 chords per quadrant, 0.001 mm drill coordinates.")
    print("        This checks topology and projected spacing only. It does not establish")
    print("        voltage ratings, physical fit, isolation safety, thermal or circuit operation.")


if __name__ == "__main__":
    source = Path(sys.argv[1]) if len(sys.argv) > 1 else HOME.parent / "fabrication-review"
    files, xml, pinsets = read_inputs(HOME, source)
    design = contract()
    assert len(design) == 181 and len(xml) == 498
    assert design == pinsets, ("Contract mismatch", design - pinsets, pinsets - design)
    print("PASS    Rev F protected supply, host, test points, PWM and 32 isolated two-wire channel pin sets.")
    audit(files, xml, pinsets)
