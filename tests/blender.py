"""Run in Blender 4.3+ with --background --factory-startup."""
import math
from pathlib import Path
import sys

import bmesh
import bpy

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.wm.obj_import(filepath=str(Path(sys.argv[-1]).resolve()))
mesh = bpy.context.selected_objects[0].data
assert len(mesh.vertices) == 40962 and len(mesh.polygons) == 81920
assert all(len(face.vertices) == 3 for face in mesh.polygons)
assert all(math.isfinite(v) for point in mesh.vertices for v in point.co)

bm = bmesh.new()
bm.from_mesh(mesh)
assert all(edge.is_manifold for edge in bm.edges)
assert all(face.calc_area() > 0 for face in bm.faces)
bm.free()
print("PASS Blender OBJ import, 40962 vertices and 81920 nondegenerate triangles")
