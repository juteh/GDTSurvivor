"""
Generates placeholder player ships and weapon mounts for the hangar (Docs/Specs/HangarAndEquipment.md).

Simple low-poly box shapes, flat shaded. They only have to show the difference between the ships and
where the weapons sit; real models replace them later (same socket names).

Run headless (no Blender window needed):
    blender -b --python Tools/blender_ship_placeholder_generator.py

Produces (in Tools/model_output/):
    SM_Ship_Allrounder.fbx   - starter ship, ~120 cm long: 2 primary, 1 secondary hardpoint
    SM_Ship_Fighter.fbx      - slim and fast, ~115 cm: 3 primary hardpoints
    SM_Ship_Cruiser.fbx      - big and heavy, ~180 cm: 2 primary, 2 secondary hardpoints
    SM_Mount_Laser.fbx       - one long barrel
    SM_Mount_Scatter.fbx     - three short barrels in a fan
    SM_Mount_Broadside.fbx   - barrels to the left and right
    SM_Mount_Missile.fbx     - missile pod with two tubes

Conventions (match APlayerSpaceShipPawn::ApplyLoadout, which shows the mesh unrotated at scale 1):
    nose towards +X, up = +Z, 1 Blender meter = 100 Unreal units.
    Ships carry sockets (FBX empties named SOCKET_<name>, Unreal strips the prefix):
        Hardpoint_Primary_<n>, Hardpoint_Secondary_<n>
    Mounts carry a socket "Muzzle" where projectiles start.

Material slots: Hull (grey), Accent (orange), Glow (cyan, emissive in Unreal).
Import into Unreal with "Combine Meshes" on and the default scale.
"""
import os

import bmesh
import bpy
from mathutils import Vector

OUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "model_output")

MATERIALS = [
    ("Hull", (0.35, 0.38, 0.42, 1.0)),
    ("Accent", (0.9, 0.45, 0.1, 1.0)),
    ("Glow", (0.2, 0.9, 1.0, 1.0)),
]
HULL, ACCENT, GLOW = range(len(MATERIALS))

# Unreal units -> Blender meters.
U = 0.01


def box(bm, center, size, material, taper=1.0):
    """Box at center (Unreal units) with size (x, y, z). taper < 1 narrows the +X end (a nose)."""
    cx, cy, cz = center
    sx, sy, sz = size[0] / 2, size[1] / 2, size[2] / 2
    verts = []
    for x in (-sx, sx):
        scale = taper if x > 0 else 1.0
        for y in (-sy, sy):
            for z in (-sz, sz):
                verts.append(bm.verts.new(((cx + x) * U, (cy + y * scale) * U, (cz + z * scale) * U)))
    # Index = x*4 + y*2 + z
    faces = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]
    for face in faces:
        f = bm.faces.new([verts[i] for i in face])
        f.material_index = material


def build(name, parts, sockets):
    """parts: list of (center, size, material, taper). sockets: name -> (x, y, z) in Unreal units."""
    bm = bmesh.new()
    for center, size, material, taper in parts:
        box(bm, center, size, material, taper)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)

    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    for material in MATERIAL_OBJECTS:
        mesh.materials.append(material)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)

    empties = []
    for socket, location in sockets.items():
        empty = bpy.data.objects.new("SOCKET_" + socket, None)
        empty.location = Vector(location) * U
        empty.parent = obj
        bpy.context.collection.objects.link(empty)
        empties.append(empty)
    return obj, empties


def export(obj, empties):
    path = os.path.join(OUT_DIR, obj.name + ".fbx")
    bpy.ops.object.select_all(action="DESELECT")
    for selected in [obj] + empties:
        selected.select_set(True)
    bpy.ops.export_scene.fbx(
        filepath=path,
        use_selection=True,
        object_types={"MESH", "EMPTY"},
        mesh_smooth_type="FACE",
        apply_unit_scale=True,
        # Bake units and axes into the data: otherwise the socket empties reach Unreal with scale 100 and a
        # 180° rotation, and every weapon on them is drawn 100x too big and upside down.
        apply_scale_options="FBX_SCALE_ALL",
        bake_space_transform=True,
        axis_forward="-Y",
        axis_up="Z",
    )
    dims = obj.dimensions
    print("Wrote %s (%d faces, %d sockets, %.0f x %.0f x %.0f cm)" % (
        path, len(obj.data.polygons), len(empties), dims.x * 100, dims.y * 100, dims.z * 100))


def engine(x, y, width):
    """Engine block with a glowing back plate."""
    return [((x, y, 0), (24, width, 14), HULL, 1.0), ((x - 13, y, 0), (2, width * 0.8, 10), GLOW, 1.0)]


SHIPS = {
    # Balanced: medium body, short wings with the two lasers, missile pod on the spine.
    "SM_Ship_Allrounder": (
        [((10, 0, 0), (90, 34, 18), HULL, 0.55),
         ((-5, 0, 10), (30, 18, 8), ACCENT, 0.8),
         ((-5, 0, 0), (40, 110, 6), HULL, 0.6)]
        + engine(-45, -12, 14) + engine(-45, 12, 14),
        {"Hardpoint_Primary_0": (15, -38, 4), "Hardpoint_Primary_1": (15, 38, 4),
         "Hardpoint_Secondary_0": (5, 0, 16)},
    ),
    # Fast: long thin nose, swept wings, three lasers (nose + wing tips).
    "SM_Ship_Fighter": (
        [((15, 0, 0), (100, 22, 14), HULL, 0.35),
         ((-15, 0, 0), (36, 96, 5), HULL, 0.4),
         ((5, 0, 8), (22, 12, 6), ACCENT, 0.7)]
        + engine(-42, 0, 18),
        {"Hardpoint_Primary_0": (60, 0, 4), "Hardpoint_Primary_1": (-5, -44, 3),
         "Hardpoint_Primary_2": (-5, 44, 3)},
    ),
    # Heavy: wide armored body, two gun sponsons in front, two missile pods behind.
    "SM_Ship_Cruiser": (
        [((10, 0, 0), (150, 70, 26), HULL, 0.7),
         ((40, 0, 0), (30, 100, 14), HULL, 1.0),
         ((-25, 0, 0), (40, 120, 14), HULL, 1.0),
         ((0, 0, 16), (50, 30, 10), ACCENT, 0.8)]
        + engine(-75, -25, 20) + engine(-75, 25, 20),
        {"Hardpoint_Primary_0": (45, -48, 9), "Hardpoint_Primary_1": (45, 48, 9),
         "Hardpoint_Secondary_0": (-25, -55, 9), "Hardpoint_Secondary_1": (-25, 55, 9)},
    ),
}

MOUNTS = {
    "SM_Mount_Laser": (
        [((0, 0, 2), (10, 8, 5), ACCENT, 1.0), ((12, 0, 3), (18, 3, 3), HULL, 1.0)],
        {"Muzzle": (22, 0, 3)},
    ),
    "SM_Mount_Scatter": (
        [((0, 0, 2), (10, 12, 5), ACCENT, 1.0),
         ((9, -4, 3), (10, 2.5, 2.5), HULL, 1.0), ((10, 0, 3), (12, 2.5, 2.5), HULL, 1.0),
         ((9, 4, 3), (10, 2.5, 2.5), HULL, 1.0)],
        {"Muzzle": (16, 0, 3)},
    ),
    "SM_Mount_Broadside": (
        [((0, 0, 2), (12, 10, 6), ACCENT, 1.0),
         ((0, -9, 3), (3, 10, 3), HULL, 1.0), ((0, 9, 3), (3, 10, 3), HULL, 1.0)],
        {"Muzzle": (0, 0, 4)},
    ),
    "SM_Mount_Missile": (
        [((0, 0, 3), (16, 12, 7), HULL, 1.0),
         ((6, -3, 3), (6, 4, 4), GLOW, 1.0), ((6, 3, 3), (6, 4, 4), GLOW, 1.0)],
        {"Muzzle": (10, 0, 4)},
    ),
}


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    os.makedirs(OUT_DIR, exist_ok=True)

    global MATERIAL_OBJECTS
    MATERIAL_OBJECTS = []
    for name, color in MATERIALS:
        material = bpy.data.materials.new(name)
        material.diffuse_color = color
        MATERIAL_OBJECTS.append(material)

    for name, (parts, sockets) in list(SHIPS.items()) + list(MOUNTS.items()):
        obj, empties = build(name, parts, sockets)
        export(obj, empties)
        # Free the names: otherwise the next ship's empties become "SOCKET_Hardpoint_Primary_0.001" etc.
        for done in empties + [obj]:
            bpy.data.objects.remove(done, do_unlink=True)


if __name__ == "__main__":
    main()
