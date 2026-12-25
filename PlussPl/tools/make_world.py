#!/usr/bin/env python3
"""Writes include/pluss/pl/world.h from the Natural Earth 110m country outlines (public domain).

The outlines are read from the web address and are not kept on disk; only the small derived header is written.
Usage: python3 PlussPl/tools/make_world.py
"""
import json, math, re, sys, urllib.request
from pathlib import Path

URL = "https://raw.githubusercontent.com/nvkelso/natural-earth-vector/master/geojson/ne_110m_admin_0_countries.geojson"
STEP = 10        # coordinates are kept in tenths of a degree
SKIP = {"Antarctica"}   # the map covers the inhabited world; Antarctica would shrink every other country
KEYS = ("ADMIN", "NAME", "NAME_LONG", "NAME_EN", "FORMAL_EN", "BRK_NAME", "ABBREV", "ISO_A2", "ISO_A3", "ADM0_A3")

def norm(text):
    return re.sub(r"[^a-z0-9]", "", text.lower())

def ring_centroid(ring):
    area = cx = cy = 0.0
    for (x0, y0), (x1, y1) in zip(ring, ring[1:] + ring[:1]):
        cross = x0 * y1 - x1 * y0
        area += cross; cx += (x0 + x1) * cross; cy += (y0 + y1) * cross
    if abs(area) < 1e-9:
        return ring[0]
    return cx / (3 * area), cy / (3 * area)

def ring_area(ring):
    return abs(sum(x0 * y1 - x1 * y0 for (x0, y0), (x1, y1) in zip(ring, ring[1:] + ring[:1]))) / 2

def quantise(ring):
    out = []
    for lon, lat in ring[:-1] if ring[0] == ring[-1] else ring:
        point = (round(lon * STEP), round(lat * STEP))
        if not out or out[-1] != point:
            out.append(point)
    if len(out) > 1 and out[0] == out[-1]:
        out.pop()
    return out

def main():
    with urllib.request.urlopen(URL, timeout=60) as reply:
        data = json.load(reply)
    countries = []
    for feature in data["features"]:
        props, geometry = feature["properties"], feature["geometry"]
        if props["ADMIN"] in SKIP:
            continue
        polygons = geometry["coordinates"] if geometry["type"] == "MultiPolygon" else [geometry["coordinates"]]
        rings = [quantise(polygon[0]) for polygon in polygons]
        rings = [r for r in rings if len(r) >= 3]
        if not rings:
            continue
        biggest = max(rings, key=ring_area)
        cx, cy = ring_centroid([(x / STEP, y / STEP) for x, y in biggest])
        names = []
        for key in KEYS:
            value = props.get(key)
            if value and value != "-99" and norm(value) not in names:
                names.append(norm(value))
        countries.append((props["ADMIN"], names, cx, cy, rings))
    # A spelling belongs to one country: the one whose own name it is. Where two countries share a spelling and neither owns it, nobody gets it.
    claims = {}
    for name, names, *_ in countries:
        for spelling in names:
            claims.setdefault(spelling, []).append(name)
    countries = [(name, [n for n in names if len(claims[n]) == 1 or norm(name) == n], cx, cy, rings) for name, names, cx, cy, rings in countries]
    countries.sort(key=lambda c: c[0])
    points, starts, index = [], [0], []
    for name, names, cx, cy, rings in countries:
        index.append((len(starts) - 1, len(rings)))
        for ring in rings:
            points.extend(ring)
            starts.append(len(points))
    out = []
    out.append("// Country outlines for maps: the Natural Earth 110m countries (public domain), kept in tenths of a degree.\n"
               "// Written by PlussPl/tools/make_world.py; do not edit by hand.\n#pragma once\n\n#include <cstddef>\n#include <cstdint>\n#include <string_view>\n\nnamespace pluss::pl::world {\n")
    out.append("struct Country {\n  std::string_view name;\n  std::string_view names;   // every spelling that names the country, lowercase letters and digits only, joined by '|'\n  float lon;\n  float lat;\n  std::uint32_t first_ring;\n  std::uint32_t rings;\n};\n")
    out.append("inline constexpr std::size_t country_count = %d;\n" % len(countries))
    out.append("inline constexpr Country countries[country_count] = {")
    for (name, names, cx, cy, rings), (first, count) in zip(countries, index):
        out.append('    {"%s", "|%s|", %.2ff, %.2ff, %d, %d},' % (name.replace('"', '\\"'), "|".join(names), cx, cy, first, count))
    out.append("};\n")
    out.append("inline constexpr std::size_t ring_count = %d;\n" % (len(starts) - 1))
    out.append("// Where each outline starts in `points`; ring i runs from ring_starts[i] to ring_starts[i + 1].\ninline constexpr std::uint32_t ring_starts[ring_count + 1] = {")
    for i in range(0, len(starts), 16):
        out.append("    " + ",".join(map(str, starts[i:i + 16])) + ",")
    out.append("};\n")
    out.append("// Longitude and latitude in tenths of a degree, one pair after another.\ninline constexpr std::int16_t points[%d] = {" % (2 * len(points)))
    flat = [v for p in points for v in p]
    for i in range(0, len(flat), 24):
        out.append("    " + ",".join(map(str, flat[i:i + 24])) + ",")
    out.append("};\n")
    out.append("inline constexpr double point_scale = %d.0;   // points are this many units to the degree\n\n}  // namespace pluss::pl::world\n" % STEP)
    target = Path(__file__).resolve().parent.parent / "include/pluss/pl/world.h"
    target.write_text("\n".join(out))
    print(len(countries), "countries,", len(points), "points,", target.stat().st_size, "bytes")

main()
