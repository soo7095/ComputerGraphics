"""Convert selected pinned CARLA props into the city library format.

Run with Blender background mode, then pass the cache revision and a staging directory
after --. Source files are read only. Outputs use the existing city manifest format.
"""
import argparse
import json
import math
import re
import shutil
import sys
import time
from pathlib import Path
from xml.etree import ElementTree as ET

import bpy
import numpy as np
from mathutils import Vector


def material_name(obj):
    if not obj.data.materials or obj.data.materials[0] is None:
        return ""
    return re.sub(r"\.\d{3}$", "", obj.data.materials[0].name)

def array(parent, name, kind, values, components=1):
    node = ET.SubElement(parent, "DataArray", type=kind, Name=name, format="ascii")
    if components != 1:
        node.set("NumberOfComponents", str(components))
    node.text = " ".join(format(value, ".9g") if isinstance(value, float) else str(value)
                         for value in values)

def write_mesh(obj, pivot, output, filename):
    mesh = obj.data
    mesh.calc_loop_triangles()
    coordinates, normals, texcoords, connectivity = [], [], [], []
    unique_corners = {}
    normal_matrix = obj.matrix_world.to_3x3().inverted().transposed()
    uv_layer = mesh.uv_layers.active
    assert uv_layer is not None, obj.name
    for triangle in mesh.loop_triangles:
        corners = list(triangle.loops)
        if obj.matrix_world.to_3x3().determinant() < 0:
            corners.reverse()
        for loop_index in corners:
            vertex_index = mesh.loops[loop_index].vertex_index
            uv = tuple(uv_layer.data[loop_index].uv)
            normal = tuple((normal_matrix @ mesh.corner_normals[loop_index].vector).normalized())
            key = (vertex_index, uv, normal)
            if key not in unique_corners:
                unique_corners[key] = len(coordinates)
                coordinates.append(tuple(obj.matrix_world @ mesh.vertices[vertex_index].co - pivot))
                normals.append(normal)
                texcoords.append(uv)
            connectivity.append(unique_corners[key])
    assert coordinates and connectivity
    vtk = ET.Element("VTKFile", type="PolyData", version="0.1", byte_order="LittleEndian")
    piece = ET.SubElement(ET.SubElement(vtk, "PolyData"), "Piece",
                         NumberOfPoints=str(len(coordinates)), NumberOfVerts="0",
                         NumberOfLines="0", NumberOfStrips="0",
                         NumberOfPolys=str(len(connectivity) // 3))
    point_data = ET.SubElement(piece, "PointData", Normals="Normals", TCoords="UV")
    array(point_data, "Normals", "Float32", (v for row in normals for v in row), 3)
    array(point_data, "UV", "Float32", (v for row in texcoords for v in row), 2)
    array(ET.SubElement(piece, "Points"), "Points", "Float32",
          (v for row in coordinates for v in row), 3)
    polys = ET.SubElement(piece, "Polys")
    array(polys, "connectivity", "Int32", connectivity)
    array(polys, "offsets", "Int32", range(3, len(connectivity) + 1, 3))
    path = output / filename
    ET.ElementTree(vtk).write(path, encoding="utf-8", xml_declaration=True)
    return {
        "mesh": path.name, "material": material_name(obj),
        "points": len(coordinates), "triangles": len(connectivity) // 3,
        "bounds_m": [[min(axis), max(axis)] for axis in zip(*coordinates)],
    }

ASSETS = {
    "Building_CarlaHotel": "ProceduralBuilding_30_RootComponent.usd",
    "Building_CarlaBlock": "ProceduralBuilding_112_RootComponent.usd",
    "Prop_CarlaBench": "SM_Bench03.usd",
    "Prop_CarlaSign": "SM_RoadSigns01.usd",
    "Prop_CarlaLamp": "SM_Streetlight2_group1.usd",
    "Prop_CarlaSignalHead": "SM_TrafficLight__Light01.usd",
    "Tree_CarlaPalm": "SM_FanPalm_01.usd",
}
MATERIALS = {
    "MI_Hotel": ("T_Hotel_D.png", "T_Hotel_N.png", "T_Hotel_ORME.png", .18, .64),
    "MI_Block14_v2": ("T_block14NY_v2_d.png", "T_block14NY_v2_n.png", "T_block14NY_orme.png", .04, .84),
    "MI_Bench03": ("T_Bench03_d.png", "T_Bench03_n.png", "T_Bench03_orm.png", .15, .82),
    "MI_RoadSigns01": ("T_RoadSigns01_d.png", "T_RoadSigns01_n.png", "T_RoadSigns01_orm.png", .12, .72),
    "M_StreetLight_Group1": ("T_StreetLight_group1_d.png", "T_StreetLight_group1_n.png", "T_StreetLight_group1_orm.png", .25, .72),
    "MexicanFanPalm_Main_Trunk": ("MexicanFanPalm_Main_Trunk_BaseColor.png", "-", "-", 0, .95),
    "MexicanFanPalm_Main_Trunk1": ("MexicanFanPalm_Main_Trunk_BaseColor.png", "-", "-", 0, .95),
}


def image_channels(path, maximum=1024):
    image = bpy.data.images.load(str(path))
    try:
        image.colorspace_settings.name = "Non-Color"
        width, height = image.size
        scale = min(1., maximum/max(width,height))
        if scale < 1:
            image.scale(max(1, round(width*scale)), max(1, round(height*scale)))
        pixels = np.empty(len(image.pixels), dtype=np.float32)
        image.pixels.foreach_get(pixels)
        return pixels.reshape(image.size[1], image.size[0], 4)
    finally:
        bpy.data.images.remove(image)


def save_channels(path, pixels):
    height, width, _ = pixels.shape
    image = bpy.data.images.new(path.stem, width, height, alpha=True)
    try:
        image.colorspace_settings.name = "Non-Color"
        image.pixels.foreach_set(pixels.ravel())
        image.filepath_raw = str(path)
        image.file_format = "PNG"
        image.save()
    finally:
        bpy.data.images.remove(image)


def run(cache, output):
    start = time.perf_counter()
    output.mkdir(parents=True, exist_ok=True)
    materials = cache / "Town10HD/Materials/Textures"
    textures = output / "textures"
    textures.mkdir(exist_ok=True)
    manifest, surface, inventory = [], [], []
    prefix = "carla/town10hd/"
    for asset, filename in ASSETS.items():
        source = cache / "Town10HD/Props" / filename
        if not source.is_file():
            print(f"Missing optional asset: {source}")
            continue
        bpy.ops.wm.read_factory_settings(use_empty=True)
        result = bpy.ops.wm.usd_import(filepath=str(source), import_materials=True)
        if result != {"FINISHED"}:
            raise RuntimeError(f"USD import failed: {source}")
        objects = [obj for obj in bpy.context.scene.objects if obj.type == "MESH"]
        if asset == "Building_CarlaBlock":
            # The source floor and roof prototypes share the base's origin.
            # Assemble the opaque exterior and glass shell into a complete block.
            objects = [obj for obj in objects if material_name(obj) in {"MI_Block14_v2", "MI_Block14_Glass"}]
            for obj in objects:
                parent = obj.parent.name.lower()
                lift = 7.5 if "roof" in parent else 0 if "basefloor" in parent else 4.7
                transform = obj.matrix_world.copy()
                transform.translation.z += lift
                obj.matrix_world = transform
            bpy.context.view_layer.update()
        if asset == "Building_CarlaHotel":
            # Upright facade modules share their origins. Use a single complete module.
            objects = [obj for obj in objects if obj.name == "SM_Hotel_Tower_Top"]
        if asset == "Tree_CarlaPalm":
            leaf = materials/"MexicanFanPalm_Main_Leaf_BaseColor.png"
            opacity = materials/"MexicanFanPalm_Main_Leaf_Transparency.png"
            if not leaf.is_file() or not opacity.is_file():
                print("Palm skipped until its foliage color and opacity are available.")
                continue
            pixels = image_channels(leaf)
            mask = image_channels(opacity)
            if pixels.shape != mask.shape:
                raise RuntimeError("Palm opacity dimensions differ from base color")
            pixels[:,:,3] = mask[:,:,0]
            save_channels(textures/"PalmLeaf_rgba.png", pixels)
            objects = [obj for obj in objects if material_name(obj) in
                       {"MexicanFanPalm_Main_Trunk", "MexicanFanPalm_Main_Trunk1", "MexicanFanPalm_Main_Leaf"}]
        if not objects:
            raise RuntimeError(f"No renderable parts: {source}")
        points = [obj.matrix_world @ Vector(corner) for obj in objects for corner in obj.bound_box]
        center = Vector(((min(p.x for p in points)+max(p.x for p in points))/2,
                         (min(p.y for p in points)+max(p.y for p in points))/2,
                         min(p.z for p in points)))
        parts = []
        for idx, obj in enumerate(objects):
            if not obj.data.uv_layers.active:
                print(f"Skipped part without UV: {obj.name}")
                continue
            part = write_mesh(obj, center, output, f"{asset}_{idx}.vtp")
            if part["triangles"] > 1000:
                bpy.context.view_layer.objects.active = obj
                modifier = obj.modifiers.new("City mesh simplification", "DECIMATE")
                modifier.ratio = .45
                bpy.ops.object.modifier_apply(modifier=modifier.name)
                part["lod"] = write_mesh(obj, center, output, f"{asset}_{idx}_lod.vtp")
            mats = MATERIALS.get(part["material"], ("-", "-", "-", .04, .78))
            mapped = []
            for name in mats[:3]:
                if name != "-" and (materials / name).is_file():
                    if not (textures/name).is_file():
                        pixels = image_channels(materials/name)
                        pixels[:,:,3] = 1
                        save_channels(textures/name, pixels)
                    mapped.append(prefix+"textures/"+name)
                else:
                    mapped.append("-")
            if part["material"] == "MexicanFanPalm_Main_Leaf":
                mapped[0] = prefix+"textures/PalmLeaf_rgba.png"
            color = "1 1 1" if mapped[0] != "-" else ".32 .38 .42"
            mesh = prefix+part["mesh"]
            manifest.append(f"{asset} {mesh} {mapped[0]} {color}")
            surface.append(f"{mesh} {mapped[1]} {mapped[2]} {mats[3]} {mats[4]}")
            parts.append(part)
        if parts:
            inventory.append({"asset": asset, "source": filename, "origin_m": list(center), "parts": parts})
    normal = image_channels(materials/"T_Asphalt01_n.png")
    normal[:,:,3] = 1
    save_channels(textures/"Asphalt_normal.png", normal)
    color = image_channels(materials/"T_Asphalt01_d.png")
    # CARLA MDL declares this input linear. Encode for VTK's sRGB base-color texture.
    color[:,:,:3] = np.where(color[:,:,:3] <= .0031308, 12.92*color[:,:,:3],
                            1.055*np.power(color[:,:,:3], 1/2.4)-.055)
    color[:,:,3] = 1
    save_channels(textures/"Asphalt_color.png", color)
    roughness = image_channels(materials/"T_Asphalt01_r.png")
    packed = np.ones_like(roughness)
    packed[:,:,1] = roughness[:,:,0]
    packed[:,:,2] = 0
    save_channels(textures/"Asphalt_orm.png", packed)
    (output/"manifest.rows").write_text("\n".join(manifest)+"\n", encoding="utf-8")
    (output/"materials.rows").write_text("\n".join(surface)+"\n", encoding="utf-8")
    (output/"inventory.json").write_text(json.dumps({"source_revision":cache.name,"assets":inventory},indent=2),encoding="utf-8")
    shutil.copyfile(cache/"NOTICE.md",output/"NOTICE.md")
    print(f"Converted {len(inventory)} assets in {time.perf_counter()-start:.2f}s")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("cache", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args(sys.argv[sys.argv.index("--")+1:])
    run(args.cache, args.output)
