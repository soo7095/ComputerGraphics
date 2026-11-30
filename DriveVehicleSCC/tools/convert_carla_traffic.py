"""Convert selected CARLA traffic meshes for offline VTK use with Blender."""
import argparse
import json
import re
import sys
from pathlib import Path

import bpy
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from convert_carla_city import material_name, write_mesh

MODELS = {
    "prius": ("vehicle.toyota.prius", r"BodyWStaticMesh"),
    "patrol": ("vehicle.nissan.patrol_2021", r"BodyWork"),
    "fusorosa": ("vehicle.mitsubishi.fusorosa", r"Body|Exterior|Paint"),
}
WHEELS = ("Wheel_Front_Left", "Wheel_Front_Right", "Wheel_Rear_Left", "Wheel_Rear_Right")


def export_group(objects, pivot, output, name):
    if not objects:
        return None
    bpy.ops.object.select_all(action="DESELECT")
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    if len(objects) > 1:
        bpy.ops.object.join()
    mesh = bpy.context.view_layer.objects.active
    mesh.data.calc_loop_triangles()
    target = 1400 if name in WHEELS else 8500
    if len(mesh.data.loop_triangles)>target:
        modifier = mesh.modifiers.new("Traffic mesh simplification", "DECIMATE")
        modifier.ratio = target/len(mesh.data.loop_triangles)
        bpy.ops.object.modifier_apply(modifier=modifier.name)
    return write_mesh(mesh, pivot, output, name + ".vtp")


def convert(cache, output, key):
    vehicle, paint_pattern = MODELS[key]
    source = cache / "vehicles" / vehicle / (vehicle + ".usda")
    authored = source.read_text(encoding="utf-8")
    output.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    if bpy.ops.wm.usd_import(filepath=str(source), import_materials=True) != {"FINISHED"}:
        raise RuntimeError(f"Failed to open {source}")

    groups = {name: [] for name in ("Brake", "Paint", "Glass", "Trim", *WHEELS)}
    for obj in bpy.context.scene.objects:
        if obj.type != "MESH" or not obj.data.uv_layers.active:
            continue
        parents = (obj.name, obj.parent.name if obj.parent else "")
        wheel = next((name for name in WHEELS if any(p.startswith(name) for p in parents)), None)
        mdl = material_name(obj)
        if wheel:
            group = wheel
        elif obj.name.startswith("Back_Position"):
            group = "Brake"
        elif re.search(paint_pattern, mdl, re.I):
            group = "Paint"
        elif "glass" in mdl.lower():
            if "glassint" in mdl.lower():
                continue
            group = "Glass"
        else:
            group = "Trim"
        groups[group].append(obj)

    def vector(name):
        match = re.search(r"\b" + name + r"\s*=\s*\[([^]]+)\]", authored)
        return [float(value) for value in match[1].split(",")]

    pivots = [Vector(tuple(map(float, entry.split(",")))) for entry in
              re.findall(r"double\[\] pos\s*=\s*\[([^]]+)\]", authored)]
    if len(pivots) != len(WHEELS) or any(not groups[name] for name in WHEELS):
        raise RuntimeError(f"Expected four independently named wheels: {source}")
    if key == "fusorosa":
        lower, upper = vector("render_min"), vector("render_max")
        origin = Vector(((lower[0]+upper[0])/2,(lower[1]+upper[1])/2,lower[2]))
        groups["Wheels"] = [obj for name in WHEELS for obj in groups[name]]
        parts = [part for name in ("Brake", "Paint", "Glass", "Trim", "Wheels")
                 if (part := export_group(groups[name], origin, output, name))]
        (output/"model.json").write_text(json.dumps({"vehicle":vehicle,"source_revision":cache.name,
                                                    "origin_m":list(origin),"parts":parts},indent=2),
                                         encoding="utf-8")
        return
    body = [part for name in ("Brake", "Paint", "Glass", "Trim")
            if (part := export_group(groups[name], Vector(), output, name))]
    wheels = [{"pivot_m": list(pivot),
               "part": export_group(groups[name], pivot, output, name)}
              for name, pivot in zip(WHEELS, pivots)]
    meta = {
        "vehicle": vehicle, "source_revision": cache.name, "body": body, "wheels": wheels,
        "bounds_m": [vector("render_min"), vector("render_max")],
        "wheel_radius_m": float(re.search(r"double radius = ([\d.]+)", authored)[1]),
    }
    (output/"model.json").write_text(json.dumps(meta, indent=2), encoding="utf-8")
    print(key, sum(part["triangles"] for part in body), "body triangles")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("cache", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args(sys.argv[sys.argv.index("--")+1:])
    for model in MODELS:
        convert(args.cache, args.output/model, model)
