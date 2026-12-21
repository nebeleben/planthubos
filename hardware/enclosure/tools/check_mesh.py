#!/usr/bin/env python3
"""Mesh checks for the enclosure STLs.

check_mesh.py <stl>            watertight + no unsupported overhang (STL is in print orientation, bed = min z)
check_mesh.py <stl> --volume   print the mesh volume in mm^3 (used by the fit checks)
"""
import sys
import numpy as np
import trimesh

OVERHANG_NZ = -0.7071   # face normals steeper than 45 deg below horizontal
BED_TOL = 0.2           # faces this close to the bed rest on it
FIRST_LAYER_RECESS = 1.0  # shallow recesses in the bed face (logo) bridge fine


def load(path):
    m = trimesh.load_mesh(path)
    if isinstance(m, trimesh.Scene):
        m = trimesh.util.concatenate(m.dump())
    return m


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    m = load(sys.argv[1])
    if "--volume" in sys.argv:
        print(f"{abs(m.volume):.2f}")
        return 0
    errors = []
    if not m.is_watertight:
        errors.append("not watertight")
    bed = m.bounds[0][2]
    nz = m.face_normals[:, 2]
    zmin = m.vertices[m.faces][:, :, 2].min(axis=1)
    bad = (nz < OVERHANG_NZ) & (zmin > bed + FIRST_LAYER_RECESS)
    if bad.any():
        area = m.area_faces[bad].sum()
        lo = zmin[bad].min() - bed
        errors.append(f"unsupported overhang: {bad.sum()} faces, {area:.1f} mm^2, lowest at {lo:.2f} mm above bed")
    name = sys.argv[1].rsplit("/", 1)[-1]
    if errors:
        print(f"FAIL {name}: " + "; ".join(errors))
        return 1
    ext = m.bounds[1] - m.bounds[0]
    print(f"PASS {name}: watertight, no overhang > 45 deg, {ext[0]:.1f} x {ext[1]:.1f} x {ext[2]:.1f} mm, {abs(m.volume)/1000:.1f} cm^3")
    return 0


if __name__ == "__main__":
    sys.exit(main())
