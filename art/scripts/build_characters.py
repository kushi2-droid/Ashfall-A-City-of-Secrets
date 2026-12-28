"""
Ashfall Milestone 7 - Stylized Low-Poly Character & Animation Generator (Blender 5.3)

Generates:
- 7 tiny 64x16 RGBA palette atlas textures in Assets/_Ashfall/Art/Characters/Textures/
- 1 shared humanoid armature (Ashfall_Rig, 22 bones, 1.80 m tall, Z-up, facing -Y -> +Z in Unity)
- 4 stylized low-poly character meshes sharing Ashfall_Rig and UV swatch layout:
    * Char_DetectiveCoat.fbx  (Arjun)
    * Char_CafeApron.fbx      (Cafe barista & floor server)
    * Char_CitizenJacket.fbx  (Casual city pedestrians)
    * Char_CitizenCoat.fbx    (Tailored coat & scarf pedestrians)
- 4 baked animations on Ashfall_Rig exported in Char_Animations.fbx:
    * Idle (60f @ 30fps, 2.0s)
    * Walk (30f @ 30fps, 1.0s)
    * Sprint (20f @ 30fps, 0.67s)
    * RideMoto (36f @ 30fps, 1.2s) - hands solve to exact motorcycle handlebar grips
- .blend master source saved to art/source/ashfall_characters.blend
- Studio lineup & pose preview renders saved to art/renders/

Safe to run inside Blender Lab MCP (never calls read_factory_settings()).
Also runnable headless: blender --background --python art/scripts/build_characters.py
"""

import math
import os
import struct
import zlib

import bpy
import bmesh
from mathutils import Euler, Matrix, Vector

REPO_ROOT = os.path.abspath(r"C:\Users\krushi\Downloads\ASHFALL")
BLEND_OUT = os.path.join(REPO_ROOT, "art", "source", "ashfall_characters.blend")
RENDER_DIR = os.path.join(REPO_ROOT, "art", "renders")
EXPORT_DIR = os.path.join(REPO_ROOT, "Assets", "_Ashfall", "Art", "Characters")
TEX_DIR = os.path.join(EXPORT_DIR, "Textures")

FPS = 30

# Swatch indices inside the 8-column palette atlas (u center = (idx + 0.5) / 8.0)
SW_COAT = 0
SW_PANTS = 1
SW_SKIN = 2
SW_HAIR = 3
SW_SHOES = 4
SW_ACCENT = 5
SW_TRIM = 6
SW_EYES = 7
NUM_SWATCHES = 8

PALETTES = {
    "pal_arjun": [
        (34, 52, 74),     # coat: iconic navy detective trenchcoat
        (38, 42, 48),     # pants: charcoal trousers
        (228, 184, 150),  # skin
        (28, 24, 22),     # hair: dark swept
        (26, 22, 20),     # shoes: dark leather
        (222, 220, 210),  # accent: crisp shirt collar
        (46, 36, 30),     # trim: belt & tie
        (20, 18, 22),     # eyes
    ],
    "pal_barista": [
        (236, 234, 226),  # shirt: crisp white
        (46, 50, 56),     # pants: slate
        (221, 169, 134),  # skin
        (30, 26, 24),     # hair
        (30, 28, 28),     # shoes
        (43, 122, 115),   # accent: teal cafe apron
        (194, 158, 86),   # trim: brass buttons / pocket trim
        (20, 18, 22),     # eyes
    ],
    "pal_server": [
        (236, 234, 226),  # shirt: crisp white
        (46, 50, 56),     # pants: slate
        (230, 182, 150),  # skin
        (67, 42, 28),     # hair: warm chestnut
        (30, 28, 28),     # shoes
        (156, 66, 58),    # accent: burgundy cafe apron
        (106, 44, 38),    # trim: apron bow / strap accent
        (20, 18, 22),     # eyes
    ],
    "pal_plaza_walker": [
        (92, 120, 82),    # coat: olive field jacket
        (52, 56, 63),     # pants: grey trousers
        (226, 182, 152),  # skin
        (30, 26, 24),     # hair
        (34, 32, 34),     # shoes
        (216, 208, 192),  # accent: inner tee / collar
        (59, 77, 52),     # trim: cuffs / hem
        (20, 18, 22),     # eyes
    ],
    "pal_south_ave": [
        (148, 110, 82),   # coat: warm camel coat
        (46, 50, 56),     # pants
        (200, 144, 110),  # skin
        (62, 40, 28),     # hair: warm brown
        (30, 26, 24),     # shoes
        (212, 196, 172),  # accent: cream scarf
        (82, 58, 42),     # trim: buttons / belt
        (20, 18, 22),     # eyes
    ],
    "pal_crosswalk": [
        (109, 86, 130),   # coat: muted plum jacket
        (44, 48, 56),     # pants
        (228, 185, 155),  # skin
        (31, 27, 26),     # hair
        (36, 34, 36),     # shoes
        (223, 221, 216),  # accent: light shirt
        (67, 52, 82),     # trim: lapel / cuffs
        (20, 18, 22),     # eyes
    ],
    "pal_outer_promenade": [
        (176, 143, 66),   # coat: ochre tailored coat
        (42, 47, 56),     # pants: navy-grey
        (216, 166, 130),  # skin
        (28, 24, 22),     # hair
        (30, 27, 24),     # shoes
        (228, 218, 196),  # accent: cream scarf
        (94, 74, 34),     # trim: buttons
        (20, 18, 22),     # eyes
    ],
}


# ---------------------------------------------------------------------------
# Pure-Python PNG writer for tiny 64x16 palette atlases (zero external deps)
# ---------------------------------------------------------------------------
def _png_chunk(tag: bytes, data: bytes) -> bytes:
    crc = zlib.crc32(tag + data) & 0xFFFFFFFF
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", crc)


def write_palette_png(path: str, swatches):
    w, h = 64, 16
    col_w = w // NUM_SWATCHES
    rows = []
    for y in range(h):
        # PNG y=0 is top (UV v=1.0 -> highlight); y=h-1 is bottom (UV v=0.0 -> slight AO)
        t = 1.0 - (y / float(h - 1))
        shade = 0.86 + 0.18 * t  # subtle vertical depth gradient
        row = bytearray([0])  # filter type 0
        for x in range(w):
            sw = min(NUM_SWATCHES - 1, x // col_w)
            r, g, b = swatches[sw]
            rr = max(0, min(255, int(round(r * shade))))
            gg = max(0, min(255, int(round(g * shade))))
            bb = max(0, min(255, int(round(b * shade))))
            row.extend((rr, gg, bb, 255))
        rows.append(bytes(row))
    raw = b"".join(rows)
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)
    png = b"\x89PNG\r\n\x1a\n" + _png_chunk(b"IHDR", ihdr) + _png_chunk(b"IDAT", zlib.compress(raw, 9)) + _png_chunk(b"IEND", b"")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(png)


def ensure_dirs():
    for d in (os.path.dirname(BLEND_OUT), RENDER_DIR, EXPORT_DIR, TEX_DIR):
        os.makedirs(d, exist_ok=True)


def clear_scene():
    # Safe clear that preserves Blender UI and MCP add-on
    if bpy.context.object and bpy.context.object.mode != "OBJECT":
        bpy.ops.object.mode_set(mode="OBJECT")
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    for col in (bpy.data.actions, bpy.data.meshes, bpy.data.armatures, bpy.data.materials, bpy.data.images, bpy.data.cameras, bpy.data.lights):
        for item in list(col):
            col.remove(item)


def make_palette_material(mat_name: str, png_path: str):
    img = bpy.data.images.load(png_path, check_existing=True)
    img.pack()
    mat = bpy.data.materials.new(mat_name)
    mat.use_nodes = True
    nt = mat.node_tree
    nt.nodes.clear()
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    bsdf = nt.nodes.new("ShaderNodeBsdfPrincipled")
    bsdf.inputs["Roughness"].default_value = 0.72
    bsdf.inputs["Specular IOR Level"].default_value = 0.25
    tex = nt.nodes.new("ShaderNodeTexImage")
    tex.image = img
    tex.interpolation = "Closest"
    nt.links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
    nt.links.new(bsdf.outputs["BSDF"], out.inputs["Surface"])
    return mat


# ---------------------------------------------------------------------------
# Shared Humanoid Armature (Ashfall_Rig) - 1.80m tall, Z-up, facing -Y
# ---------------------------------------------------------------------------
# Bone positions in Blender space (X right, -Y forward, Z up)
ARM_A_SPREAD_X = 0.045  # subtle A-pose spread per arm segment

BONE_SPECS = [
    # (name, parent, head, tail)
    ("Root",       None,         (0.0,    0.0,   0.0),   (0.0,   -0.25,  0.0)),
    ("Hips",       "Root",       (0.0,    0.0,   0.88),  (0.0,    0.0,   1.00)),
    ("Spine",      "Hips",       (0.0,    0.0,   1.00),  (0.0,    0.0,   1.18)),
    ("Chest",      "Spine",      (0.0,    0.0,   1.18),  (0.0,    0.0,   1.42)),
    ("Neck",       "Chest",      (0.0,    0.0,   1.42),  (0.0,    0.0,   1.51)),
    ("Head",       "Neck",       (0.0,    0.0,   1.51),  (0.0,    0.0,   1.80)),

    ("Shoulder.L", "Chest",      (0.06,   0.0,   1.39),  (0.20,   0.0,   1.37)),
    ("UpperArm.L", "Shoulder.L", (0.20,   0.0,   1.37),  (0.245,  0.01,  1.10)),
    ("Forearm.L",  "UpperArm.L", (0.245,  0.01,  1.10),  (0.275, -0.02,  0.84)),
    ("Hand.L",     "Forearm.L",  (0.275, -0.02,  0.84),  (0.285, -0.03,  0.71)),

    ("Shoulder.R", "Chest",      (-0.06,  0.0,   1.39),  (-0.20,  0.0,   1.37)),
    ("UpperArm.R", "Shoulder.R", (-0.20,  0.0,   1.37),  (-0.245, 0.01,  1.10)),
    ("Forearm.R",  "UpperArm.R", (-0.245, 0.01,  1.10),  (-0.275,-0.02,  0.84)),
    ("Hand.R",     "Forearm.R",  (-0.275,-0.02,  0.84),  (-0.285,-0.03,  0.71)),

    ("Thigh.L",    "Hips",       (0.105,  0.0,   0.88),  (0.105,  0.0,   0.46)),
    ("Shin.L",     "Thigh.L",    (0.105,  0.0,   0.46),  (0.105,  0.01,  0.08)),
    ("Foot.L",     "Shin.L",     (0.105,  0.01,  0.08),  (0.105, -0.11,  0.035)),
    ("Toe.L",      "Foot.L",     (0.105, -0.11,  0.035), (0.105, -0.20,  0.025)),

    ("Thigh.R",    "Hips",       (-0.105, 0.0,   0.88),  (-0.105, 0.0,   0.46)),
    ("Shin.R",     "Thigh.R",    (-0.105, 0.0,   0.46),  (-0.105, 0.01,  0.08)),
    ("Foot.R",     "Shin.R",     (-0.105, 0.01,  0.08),  (-0.105,-0.11,  0.035)),
    ("Toe.R",      "Foot.R",     (-0.105,-0.11,  0.035), (-0.105,-0.20,  0.025)),
]


def build_armature(name="Ashfall_Rig"):
    arm_data = bpy.data.armatures.new(name)
    arm_data.display_type = "STICK"
    arm_obj = bpy.data.objects.new(name, arm_data)
    bpy.context.collection.objects.link(arm_obj)
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.object.mode_set(mode="EDIT")

    ebones = arm_data.edit_bones
    created = {}
    for bname, parent_name, head, tail in BONE_SPECS:
        eb = ebones.new(bname)
        eb.head = Vector(head)
        eb.tail = Vector(tail)
        eb.use_deform = (bname != "Root")
        if parent_name:
            eb.parent = created[parent_name]
            eb.use_connect = False
        # Clean roll so local X bends forward/back consistently
        if bname in ("Spine", "Chest", "Neck", "Head", "Hips", "Thigh.L", "Thigh.R", "Shin.L", "Shin.R"):
            eb.align_roll(Vector((0.0, -1.0, 0.0)))
        created[bname] = eb

    bpy.ops.object.mode_set(mode="OBJECT")
    arm_obj.show_in_front = True
    return arm_obj


# ---------------------------------------------------------------------------
# BMesh Stylized Low-Poly Geometry Helpers
# ---------------------------------------------------------------------------
class CharacterMeshBuilder:
    def __init__(self, name: str):
        self.name = name
        self.bm = bmesh.new()
        self.uv_layer = self.bm.loops.layers.uv.new("UVMap")
        self.deform_layer = self.bm.verts.layers.deform.new("Weights")
        self.group_names = []
        self._group_idx = {}

    def _gid(self, bone_name: str) -> int:
        if bone_name not in self._group_idx:
            self._group_idx[bone_name] = len(self.group_names)
            self.group_names.append(bone_name)
        return self._group_idx[bone_name]

    def set_weight(self, v, weights: dict):
        d = v[self.deform_layer]
        for bname, w in weights.items():
            if w > 0.001:
                d[self._gid(bname)] = w

    def _paint_faces(self, faces, swatch: int, z_min=None, z_max=None):
        u = (swatch + 0.5) / float(NUM_SWATCHES)
        if z_min is None or z_max is None:
            zs = [v.co.z for f in faces for v in f.verts]
            z_min = min(zs) if zs else 0.0
            z_max = max(zs) if zs else 1.0
        span = max(0.001, z_max - z_min)
        for f in faces:
            for loop in f.loops:
                vz = (loop.vert.co.z - z_min) / span
                v = 0.08 + 0.84 * max(0.0, min(1.0, vz))
                loop[self.uv_layer].uv = (u, v)

    def add_loft(self, rings, swatch: int, cap_bottom=True, cap_top=True, closed=True):
        """
        rings: list of (points_list, weights_dict_or_fn)
        Each points_list must have the same vertex count.
        """
        vert_rings = []
        for pts, winfo in rings:
            vr = []
            for p in pts:
                v = self.bm.verts.new(Vector(p))
                if callable(winfo):
                    self.set_weight(v, winfo(v.co))
                else:
                    self.set_weight(v, winfo)
                vr.append(v)
            vert_rings.append(vr)

        faces = []
        n_pts = len(vert_rings[0])
        for r in range(len(vert_rings) - 1):
            r0 = vert_rings[r]
            r1 = vert_rings[r + 1]
            count = n_pts if closed else n_pts - 1
            for i in range(count):
                j = (i + 1) % n_pts
                try:
                    faces.append(self.bm.faces.new((r0[i], r0[j], r1[j], r1[i])))
                except ValueError:
                    pass
        if cap_bottom and closed and n_pts >= 3:
            try:
                faces.append(self.bm.faces.new(list(reversed(vert_rings[0]))))
            except ValueError:
                pass
        if cap_top and closed and n_pts >= 3:
            try:
                faces.append(self.bm.faces.new(vert_rings[-1]))
            except ValueError:
                pass

        bmesh.ops.recalc_face_normals(self.bm, faces=faces)
        self._paint_faces(faces, swatch)
        return faces

    def add_box(self, center, size, swatch: int, weights: dict, rot_deg=(0, 0, 0), bevel_amt=0.0):
        cx, cy, cz = center
        sx, sy, sz = size
        mat = (
            Matrix.Translation(Vector((cx, cy, cz)))
            @ Euler([math.radians(a) for a in rot_deg], "XYZ").to_matrix().to_4x4()
            @ Matrix.Diagonal((sx, sy, sz, 1.0))
        )
        res = bmesh.ops.create_cube(self.bm, size=1.0, matrix=mat)
        verts = res["verts"]
        vset = set(verts)
        if bevel_amt > 0.0:
            edges = [e for e in self.bm.edges if e.verts[0] in vset and e.verts[1] in vset]
            bres = bmesh.ops.bevel(self.bm, geom=edges, offset=bevel_amt, segments=1, affect="EDGES", clamp_overlap=True)
            vset = {v for v in vset if v.is_valid}
            vset.update(v for v in bres["verts"] if v.is_valid)
        faces = [f for f in self.bm.faces if f.is_valid and all(v in vset for v in f.verts)]
        for v in vset:
            if callable(weights):
                self.set_weight(v, weights(v.co))
            else:
                self.set_weight(v, weights)
        bmesh.ops.recalc_face_normals(self.bm, faces=faces)
        self._paint_faces(faces, swatch)
        return faces

    def add_icosphere(self, center, scale, swatch: int, weights: dict, subdivisions=1):
        cx, cy, cz = center
        sx, sy, sz = scale
        mat = Matrix.Translation(Vector((cx, cy, cz))) @ Matrix.Diagonal((sx, sy, sz, 1.0))
        res = bmesh.ops.create_icosphere(self.bm, subdivisions=subdivisions, radius=1.0, matrix=mat)
        verts = res["verts"]
        vset = set(verts)
        faces = [f for f in self.bm.faces if all(v in vset for v in f.verts)]
        for v in verts:
            self.set_weight(v, weights(v.co) if callable(weights) else weights)
        self._paint_faces(faces, swatch)
        return faces

    def finalize(self, arm_obj, mat):
        # Ensure clean triangulation-ready normals and flat shading for stylized low-poly look
        bmesh.ops.recalc_face_normals(self.bm, faces=self.bm.faces)
        mesh = bpy.data.meshes.new(self.name)
        self.bm.to_mesh(mesh)
        self.bm.free()

        for poly in mesh.polygons:
            poly.use_smooth = False

        obj = bpy.data.objects.new(self.name, mesh)
        bpy.context.collection.objects.link(obj)
        for gname in self.group_names:
            obj.vertex_groups.new(name=gname)
        # Re-assign group indices properly? bmesh deform layer uses integer indices matching creation order
        obj.data.materials.append(mat)

        obj.parent = arm_obj
        mod = obj.modifiers.new(name="Armature", type="ARMATURE")
        mod.object = arm_obj
        return obj


def oval_ring(cx, cy, cz, rx, ry, n=8, phase=0.0, front_squash=1.0, back_squash=1.0):
    pts = []
    for i in range(n):
        a = phase + (2.0 * math.pi * i) / n
        x = cx + math.cos(a) * rx
        sy = math.sin(a)
        # -Y is front in Blender
        r_y = ry * (front_squash if sy < 0 else back_squash)
        y = cy + sy * r_y
        pts.append((x, y, cz))
    return pts


def add_common_head_and_hair(b: CharacterMeshBuilder, style: str):
    """Sculpted stylized low-poly head (jaw, cheekbones, nose, ears, brow, eyes) + hairstyle."""
    head_w = {"Head": 1.0}
    neck_w = {"Neck": 0.65, "Head": 0.35}

    # Neck
    b.add_loft([
        (oval_ring(0, 0.005, 1.40, 0.068, 0.065, 8, math.pi / 8), {"Chest": 0.5, "Neck": 0.5}),
        (oval_ring(0, 0.000, 1.48, 0.060, 0.058, 8, math.pi / 8), neck_w),
        (oval_ring(0, -0.005, 1.54, 0.058, 0.056, 8, math.pi / 8), {"Neck": 0.25, "Head": 0.75}),
    ], SW_SKIN)

    # Faceted head from chin to crown (facing -Y)
    head_rings = [
        (oval_ring(0, -0.032, 1.515, 0.060, 0.072, 10, math.pi / 10, 1.12, 0.85), head_w),  # chin/jaw base
        (oval_ring(0, -0.012, 1.568, 0.095, 0.105, 10, math.pi / 10, 1.08, 0.94), head_w),  # jaw/cheeks
        (oval_ring(0, -0.006, 1.635, 0.108, 0.118, 10, math.pi / 10, 1.05, 1.00), head_w),  # eye/brow line
        (oval_ring(0,  0.000, 1.705, 0.106, 0.118, 10, math.pi / 10, 1.00, 1.04), head_w),  # forehead/skull
        (oval_ring(0,  0.008, 1.762, 0.078, 0.088, 10, math.pi / 10, 0.96, 1.00), head_w),  # crown taper
    ]
    b.add_loft(head_rings, SW_SKIN)

    # Stylized nose ridge
    b.add_box((0.0, -0.118, 1.615), (0.032, 0.044, 0.062), SW_SKIN, head_w, rot_deg=(16, 0, 0), bevel_amt=0.005)
    # Ears
    b.add_box(( 0.110, 0.008, 1.632), (0.024, 0.042, 0.062), SW_SKIN, head_w, bevel_amt=0.004)
    b.add_box((-0.110, 0.008, 1.632), (0.024, 0.042, 0.062), SW_SKIN, head_w, bevel_amt=0.004)

    # Crisp dark eyes & subtle brows (clearly readable facing direction!)
    for side in (-1, 1):
        b.add_box((side * 0.046, -0.112, 1.648), (0.026, 0.016, 0.022), SW_EYES, head_w)
        b.add_box((side * 0.048, -0.114, 1.674), (0.040, 0.016, 0.012), SW_HAIR, head_w, rot_deg=(0, side * -6, 0))

    # Distinct hair silhouettes per archetype
    if style == "detective":
        # Swept-back noir detective hair with sideburns & sculpted front wave
        hair_rings = [
            (oval_ring(0, 0.018, 1.622, 0.116, 0.122, 10, math.pi / 10, 0.45, 1.12), head_w),
            (oval_ring(0, 0.010, 1.690, 0.120, 0.130, 10, math.pi / 10, 0.88, 1.14), head_w),
            (oval_ring(0, 0.004, 1.755, 0.114, 0.124, 10, math.pi / 10, 1.08, 1.08), head_w),
            (oval_ring(0, 0.015, 1.798, 0.072, 0.088, 10, math.pi / 10, 1.05, 1.00), head_w),
        ]
        b.add_loft(hair_rings, SW_HAIR)
        # Front swept quiff / fringe
        b.add_box((0.016, -0.056, 1.766), (0.165, 0.130, 0.068), SW_HAIR, head_w, rot_deg=(-14, -6, 8), bevel_amt=0.012)
        for side in (-1, 1):
            b.add_box((side * 0.104, -0.016, 1.652), (0.026, 0.048, 0.074), SW_HAIR, head_w)
    elif style == "apron":
        # Neat cafe worker hair with back low bun/tie for strong overhead silhouette
        hair_rings = [
            (oval_ring(0, 0.016, 1.628, 0.115, 0.120, 10, math.pi / 10, 0.48, 1.10), head_w),
            (oval_ring(0, 0.008, 1.695, 0.120, 0.126, 10, math.pi / 10, 0.90, 1.10), head_w),
            (oval_ring(0, 0.008, 1.760, 0.106, 0.115, 10, math.pi / 10, 0.98, 1.05), head_w),
            (oval_ring(0, 0.016, 1.792, 0.064, 0.072, 10, math.pi / 10, 0.95, 1.00), head_w),
        ]
        b.add_loft(hair_rings, SW_HAIR)
        b.add_icosphere((0.0, 0.136, 1.662), (0.058, 0.054, 0.054), SW_HAIR, head_w, subdivisions=1)
        b.add_box((0.0, -0.060, 1.732), (0.175, 0.088, 0.052), SW_HAIR, head_w, rot_deg=(-18, 0, 0), bevel_amt=0.01)
    elif style == "coat_scarf":
        # Layered shoulder-skimming bob / fuller pedestrian hair
        hair_rings = [
            (oval_ring(0, 0.022, 1.560, 0.122, 0.120, 10, math.pi / 10, 0.42, 1.15), head_w),
            (oval_ring(0, 0.016, 1.640, 0.124, 0.128, 10, math.pi / 10, 0.62, 1.15), head_w),
            (oval_ring(0, 0.008, 1.710, 0.122, 0.128, 10, math.pi / 10, 0.95, 1.12), head_w),
            (oval_ring(0, 0.010, 1.770, 0.100, 0.108, 10, math.pi / 10, 1.00, 1.04), head_w),
        ]
        b.add_loft(hair_rings, SW_HAIR)
    else:
        # Short modern city haircut
        hair_rings = [
            (oval_ring(0, 0.018, 1.635, 0.114, 0.118, 10, math.pi / 10, 0.44, 1.10), head_w),
            (oval_ring(0, 0.010, 1.702, 0.118, 0.124, 10, math.pi / 10, 0.92, 1.10), head_w),
            (oval_ring(0, 0.008, 1.762, 0.104, 0.112, 10, math.pi / 10, 1.00, 1.04), head_w),
            (oval_ring(0, 0.014, 1.792, 0.060, 0.068, 10, math.pi / 10, 0.95, 1.00), head_w),
        ]
        b.add_loft(hair_rings, SW_HAIR)
        b.add_box((0.0, -0.056, 1.750), (0.160, 0.095, 0.048), SW_HAIR, head_w, rot_deg=(-12, 0, 0), bevel_amt=0.009)


def add_common_legs_and_shoes(b: CharacterMeshBuilder, boot_style=False):
    for side, sfx in ((1, "L"), (-1, "R")):
        x = side * 0.105
        thigh_w = {f"Thigh.{sfx}": 1.0}
        knee_w = {f"Thigh.{sfx}": 0.5, f"Shin.{sfx}": 0.5}
        shin_w = {f"Shin.{sfx}": 1.0}
        hip_join = {"Hips": 0.28, f"Thigh.{sfx}": 0.72}

        # Tapered trousers
        leg_rings = [
            (oval_ring(x, 0.000, 0.90, 0.094, 0.098, 8, math.pi / 8), hip_join),
            (oval_ring(x, 0.000, 0.68, 0.084, 0.088, 8, math.pi / 8), thigh_w),
            (oval_ring(x, 0.004, 0.46, 0.072, 0.074, 8, math.pi / 8), knee_w),
            (oval_ring(x, 0.010, 0.26, 0.066, 0.070, 8, math.pi / 8), shin_w),
            (oval_ring(x, 0.012, 0.10, 0.056, 0.060, 8, math.pi / 8), {f"Shin.{sfx}": 0.85, f"Foot.{sfx}": 0.15}),
        ]
        b.add_loft(leg_rings, SW_PANTS)

        # Ankle/shoe cuff
        shoe_sw = SW_SHOES
        foot_w = {f"Foot.{sfx}": 1.0}
        toe_w = {f"Foot.{sfx}": 0.35, f"Toe.{sfx}": 0.65}

        if boot_style:
            b.add_loft([
                (oval_ring(x, 0.012, 0.09, 0.060, 0.064, 8, math.pi / 8), {f"Shin.{sfx}": 0.3, f"Foot.{sfx}": 0.7}),
                (oval_ring(x, 0.012, 0.16, 0.062, 0.066, 8, math.pi / 8), {f"Shin.{sfx}": 0.85, f"Foot.{sfx}": 0.15}),
            ], shoe_sw)

        # Beveled shoe body & toe box (sole flush at Z=0.0!)
        b.add_box((x, -0.025, 0.050), (0.106, 0.170, 0.084), shoe_sw, foot_w, bevel_amt=0.012)
        b.add_box((x, -0.145, 0.036), (0.098, 0.108, 0.058), shoe_sw, toe_w, bevel_amt=0.010)
        # Clean dark sole rim (never clashes with apron trim!)
        b.add_box((x, -0.058, 0.012), (0.108, 0.252, 0.022), SW_EYES, lambda co, s=sfx: {f"Foot.{s}": 0.6, f"Toe.{s}": 0.4} if co.y < -0.10 else {f"Foot.{s}": 1.0})


def add_common_arms(b: CharacterMeshBuilder, short_sleeve=False, coat_cuff=True):
    for side, sfx in ((1, "L"), (-1, "R")):
        # Match bone coordinates in A-pose
        sh_w = {f"Shoulder.{sfx}": 0.45, f"UpperArm.{sfx}": 0.55}
        ua_w = {f"UpperArm.{sfx}": 1.0}
        el_w = {f"UpperArm.{sfx}": 0.50, f"Forearm.{sfx}": 0.50}
        fa_w = {f"Forearm.{sfx}": 1.0}
        wr_w = {f"Forearm.{sfx}": 0.35, f"Hand.{sfx}": 0.65}
        hd_w = {f"Hand.{sfx}": 1.0}

        if short_sleeve:
            # Rolled cafe shirt sleeve tucked smoothly into shoulder
            b.add_loft([
                (oval_ring(side * 0.158, 0.000, 1.355, 0.068, 0.072, 8, math.pi / 8), sh_w),
                (oval_ring(side * 0.212, 0.005, 1.245, 0.064, 0.066, 8, math.pi / 8), ua_w),
                (oval_ring(side * 0.225, 0.007, 1.185, 0.066, 0.068, 8, math.pi / 8), ua_w),
            ], SW_COAT)
            # Bare skin arm below rolled sleeve
            b.add_loft([
                (oval_ring(side * 0.225, 0.007, 1.195, 0.052, 0.054, 8, math.pi / 8), ua_w),
                (oval_ring(side * 0.245, 0.010, 1.100, 0.048, 0.050, 8, math.pi / 8), el_w),
                (oval_ring(side * 0.260, -0.005, 0.960, 0.046, 0.048, 8, math.pi / 8), fa_w),
                (oval_ring(side * 0.275, -0.020, 0.835, 0.038, 0.042, 8, math.pi / 8), wr_w),
            ], SW_SKIN)
        else:
            # Full jacket/coat sleeve tucked cleanly into shoulder socket
            b.add_loft([
                (oval_ring(side * 0.158, 0.000, 1.355, 0.074, 0.078, 8, math.pi / 8), sh_w),
                (oval_ring(side * 0.215, 0.005, 1.245, 0.068, 0.070, 8, math.pi / 8), ua_w),
                (oval_ring(side * 0.245, 0.010, 1.100, 0.062, 0.063, 8, math.pi / 8), el_w),
                (oval_ring(side * 0.264, -0.008, 0.945, 0.056, 0.058, 8, math.pi / 8), fa_w),
                (oval_ring(side * 0.275, -0.020, 0.840, 0.052, 0.054, 8, math.pi / 8), wr_w),
            ], SW_COAT)
            if coat_cuff:
                cuff_w = {f"Forearm.{sfx}": 0.85, f"Hand.{sfx}": 0.15}
                b.add_box((side * 0.273, -0.019, 0.872), (0.104, 0.104, 0.026), SW_TRIM, cuff_w, bevel_amt=0.004)

        # Sculpted stylized hand + thumb
        b.add_box((side * 0.282, -0.026, 0.780), (0.060, 0.088, 0.112), SW_SKIN, hd_w, rot_deg=(4, 0, 0), bevel_amt=0.010)
        b.add_box((side * 0.252, -0.068, 0.798), (0.028, 0.042, 0.052), SW_SKIN, hd_w, rot_deg=(-22, 0, side * 12), bevel_amt=0.006)


def torso_weight_fn(z):
    if z < 0.96:
        return {"Hips": 0.90, "Spine": 0.10}
    elif z < 1.14:
        t = (z - 0.96) / 0.18
        return {"Hips": 1.0 - t, "Spine": t}
    elif z < 1.32:
        t = (z - 1.14) / 0.18
        return {"Spine": 1.0 - t, "Chest": t}
    return {"Chest": 1.0}


def coat_hem_weight_fn(co: Vector):
    """Split trenchcoat skirt weights smoothly to hips + matching thigh so legs never clip."""
    z = co.z
    if z >= 0.90:
        return {"Hips": 0.90, "Spine": 0.10}
    thigh_blend = max(0.0, min(1.0, (0.90 - z) / 0.28)) * 0.90
    if co.x > 0.025:
        return {"Hips": 1.0 - thigh_blend, "Thigh.L": thigh_blend}
    elif co.x < -0.025:
        return {"Hips": 1.0 - thigh_blend, "Thigh.R": thigh_blend}
    else:
        return {"Hips": 1.0 - thigh_blend * 0.55, "Thigh.L": thigh_blend * 0.275, "Thigh.R": thigh_blend * 0.275}


def build_detective_coat(arm_obj, mat):
    """Arjun - iconic low-poly detective trenchcoat with upturned collar, tie, belt, flared hem."""
    b = CharacterMeshBuilder("Mesh_DetectiveCoat")

    # Torso / trenchcoat body (from flared knee-skimming hem up to broad shoulders)
    rings = [
        (oval_ring(0, 0.008, 0.58, 0.260, 0.205, 12, math.pi / 12, 1.12, 1.12), coat_hem_weight_fn),
        (oval_ring(0, 0.005, 0.76, 0.232, 0.178, 12, math.pi / 12, 1.08, 1.08), coat_hem_weight_fn),
        (oval_ring(0, 0.002, 0.92, 0.195, 0.136, 12, math.pi / 12, 0.96, 1.02), lambda co: torso_weight_fn(co.z)),
        (oval_ring(0, 0.000, 1.06, 0.180, 0.128, 12, math.pi / 12, 0.98, 1.02), lambda co: torso_weight_fn(co.z)),
        (oval_ring(0, -0.005, 1.24, 0.220, 0.144, 12, math.pi / 12, 1.04, 1.04), lambda co: torso_weight_fn(co.z)),
        (oval_ring(0, 0.000, 1.38, 0.236, 0.140, 12, math.pi / 12, 0.98, 1.04), {"Chest": 1.0}),
        (oval_ring(0, 0.006, 1.43, 0.118, 0.098, 12, math.pi / 12, 0.95, 1.00), {"Chest": 0.75, "Neck": 0.25}),
    ]
    b.add_loft(rings, SW_COAT)

    # Trenchcoat belt & brass/dark buckle around waist
    b.add_loft([
        (oval_ring(0, 0.002, 0.975, 0.192, 0.138, 12, math.pi / 12, 1.00, 1.03), {"Hips": 0.45, "Spine": 0.55}),
        (oval_ring(0, 0.002, 1.025, 0.190, 0.136, 12, math.pi / 12, 1.00, 1.03), {"Hips": 0.35, "Spine": 0.65}),
    ], SW_TRIM)
    b.add_box((0.0, -0.142, 1.00), (0.068, 0.024, 0.056), SW_ACCENT, {"Hips": 0.4, "Spine": 0.6}, bevel_amt=0.005)

    # Crisp shirt V-front & dark detective tie nestled flush against chest
    b.add_loft([
        ([(-0.018, -0.132, 1.215), (0.018, -0.132, 1.215), (0.018, -0.118, 1.215), (-0.018, -0.118, 1.215)], {"Chest": 1.0}),
        ([(-0.064, -0.132, 1.405), (0.064, -0.132, 1.405), (0.064, -0.105, 1.405), (-0.064, -0.105, 1.405)], {"Chest": 1.0}),
    ], SW_ACCENT)
    b.add_box((0.0, -0.140, 1.310), (0.028, 0.014, 0.155), SW_TRIM, {"Chest": 1.0}, rot_deg=(-5, 0, 0), bevel_amt=0.003)

    # Upturned detective collar & wide lapels hugging chest smoothly
    for side in (-1, 1):
        b.add_box((side * 0.072, -0.132, 1.310), (0.062, 0.026, 0.195), SW_COAT, {"Chest": 1.0}, rot_deg=(-5, side * 18, side * -12), bevel_amt=0.006)
        # Shoulder epaulettes flush on upper shoulder
        b.add_box((side * 0.168, 0.000, 1.398), (0.095, 0.052, 0.018), SW_TRIM, {"Chest": 0.8, f"Shoulder.{'L' if side>0 else 'R'}": 0.2}, rot_deg=(0, side * 12, 0), bevel_amt=0.003)
    # High back/side collar stand
    b.add_loft([
        (oval_ring(0, 0.015, 1.40, 0.128, 0.112, 10, math.pi / 10, 0.55, 1.08), {"Chest": 0.8, "Neck": 0.2}),
        (oval_ring(0, 0.020, 1.50, 0.138, 0.120, 10, math.pi / 10, 0.45, 1.12), {"Chest": 0.4, "Neck": 0.6}),
    ], SW_COAT)

    add_common_head_and_hair(b, "detective")
    add_common_arms(b, short_sleeve=False, coat_cuff=True)
    add_common_legs_and_shoes(b, boot_style=False)
    return b.finalize(arm_obj, mat)


def build_cafe_apron(arm_obj, mat):
    """Cafe barista & floor server - rolled-sleeve shirt, bib apron with front pocket & back bow."""
    b = CharacterMeshBuilder("Mesh_CafeApron")

    # Shirt torso
    rings = [
        (oval_ring(0, 0.000, 0.90, 0.172, 0.122, 10, math.pi / 10), {"Hips": 1.0}),
        (oval_ring(0, 0.000, 1.06, 0.162, 0.118, 10, math.pi / 10), lambda co: torso_weight_fn(co.z)),
        (oval_ring(0, -0.004, 1.24, 0.194, 0.130, 10, math.pi / 10), lambda co: torso_weight_fn(co.z)),
        (oval_ring(0, 0.000, 1.375, 0.214, 0.128, 10, math.pi / 10), {"Chest": 1.0}),
        (oval_ring(0, 0.004, 1.43, 0.108, 0.092, 10, math.pi / 10), {"Chest": 0.75, "Neck": 0.25}),
    ]
    b.add_loft(rings, SW_COAT)

    # Crisp shirt collar tips
    for side in (-1, 1):
        b.add_box((side * 0.056, -0.088, 1.415), (0.068, 0.032, 0.036), SW_COAT, {"Chest": 0.9, "Neck": 0.1}, rot_deg=(-15, side * -18, side * 12), bevel_amt=0.004)

    # Bib apron front (colored accent swatch!)
    b.add_box((0.0, -0.132, 1.15), (0.240, 0.032, 0.340), SW_ACCENT, lambda co: torso_weight_fn(co.z), bevel_amt=0.008)
    # Apron waist skirt (wraps slightly around front/sides)
    b.add_loft([
        (oval_ring(0, -0.012, 0.62, 0.212, 0.164, 10, math.pi / 10, 1.08, 0.85), coat_hem_weight_fn),
        (oval_ring(0, -0.010, 0.86, 0.192, 0.142, 10, math.pi / 10, 1.06, 0.88), coat_hem_weight_fn),
        (oval_ring(0, -0.006, 0.99, 0.184, 0.136, 10, math.pi / 10, 1.04, 0.94), {"Hips": 0.55, "Spine": 0.45}),
    ], SW_ACCENT)
    # Front apron pocket (slim & placed cleanly proud of apron skirt!)
    b.add_box((0.0, -0.172, 0.86), (0.165, 0.018, 0.115), SW_TRIM, {"Hips": 0.85, "Spine": 0.15}, bevel_amt=0.003)
    # Neck strap & waist band + back bow
    for side in (-1, 1):
        b.add_box((side * 0.088, -0.068, 1.375), (0.026, 0.155, 0.024), SW_ACCENT, {"Chest": 1.0}, rot_deg=(28, 0, side * -12))
    b.add_loft([
        (oval_ring(0, 0.002, 0.97, 0.192, 0.140, 10, math.pi / 10), {"Hips": 0.45, "Spine": 0.55}),
        (oval_ring(0, 0.002, 1.01, 0.192, 0.140, 10, math.pi / 10), {"Hips": 0.40, "Spine": 0.60}),
    ], SW_TRIM)
    b.add_box((0.0, 0.154, 0.96), (0.115, 0.042, 0.085), SW_ACCENT, {"Hips": 0.7, "Spine": 0.3}, bevel_amt=0.008)

    add_common_head_and_hair(b, "apron")
    add_common_arms(b, short_sleeve=True, coat_cuff=False)
    add_common_legs_and_shoes(b, boot_style=False)
    return b.finalize(arm_obj, mat)


def build_citizen_jacket(arm_obj, mat):
    """Casual city pedestrian - structured field/bomber jacket with inner shirt stripe & sneakers."""
    b = CharacterMeshBuilder("Mesh_CitizenJacket")

    rings = [
        (oval_ring(0, 0.000, 0.86, 0.192, 0.136, 10, math.pi / 10), {"Hips": 1.0}),
        (oval_ring(0, 0.000, 0.92, 0.198, 0.140, 10, math.pi / 10), {"Hips": 0.9, "Spine": 0.1}),
        (oval_ring(0, 0.000, 1.08, 0.180, 0.132, 10, math.pi / 10), lambda co: torso_weight_fn(co.z)),
        (oval_ring(0, -0.004, 1.26, 0.212, 0.142, 10, math.pi / 10), lambda co: torso_weight_fn(co.z)),
        (oval_ring(0, 0.000, 1.38, 0.222, 0.138, 10, math.pi / 10), {"Chest": 1.0}),
        (oval_ring(0, 0.004, 1.43, 0.112, 0.096, 10, math.pi / 10), {"Chest": 0.75, "Neck": 0.25}),
    ]
    b.add_loft(rings, SW_COAT)

    # Ribbed jacket hem & popped collar trim
    b.add_loft([
        (oval_ring(0, 0.000, 0.85, 0.190, 0.134, 10, math.pi / 10), {"Hips": 1.0}),
        (oval_ring(0, 0.000, 0.905, 0.196, 0.139, 10, math.pi / 10), {"Hips": 0.95, "Spine": 0.05}),
    ], SW_TRIM)
    b.add_loft([
        (oval_ring(0, 0.008, 1.40, 0.116, 0.104, 10, math.pi / 10, 0.7, 1.05), {"Chest": 0.8, "Neck": 0.2}),
        (oval_ring(0, 0.012, 1.465, 0.120, 0.108, 10, math.pi / 10, 0.65, 1.08), {"Chest": 0.5, "Neck": 0.5}),
    ], SW_TRIM)

    # Subtle front zipper placket + cream tee V-peek at collar
    b.add_box((0.0, -0.137, 1.15), (0.028, 0.014, 0.44), SW_TRIM, lambda co: torso_weight_fn(co.z))
    b.add_loft([
        ([( -0.020, -0.132, 1.29), (0.020, -0.132, 1.29), (0.020, -0.118, 1.29), (-0.020, -0.118, 1.29)], {"Chest": 1.0}),
        ([( -0.054, -0.132, 1.41), (0.054, -0.132, 1.41), (0.054, -0.106, 1.41), (-0.054, -0.106, 1.41)], {"Chest": 1.0}),
    ], SW_ACCENT)
    # Pelvis trouser block tucked neatly inside jacket hem so hip joint stays watertight
    b.add_box((0.0, 0.0, 0.845), (0.265, 0.180, 0.125), SW_PANTS, {"Hips": 1.0}, bevel_amt=0.015)

    add_common_head_and_hair(b, "casual")
    add_common_arms(b, short_sleeve=False, coat_cuff=True)
    add_common_legs_and_shoes(b, boot_style=False)
    return b.finalize(arm_obj, mat)


def build_citizen_coat(arm_obj, mat):
    """Tailored coat pedestrian - mid-length wool coat, cozy wrap scarf, boots, layered hair."""
    b = CharacterMeshBuilder("Mesh_CitizenCoat")

    rings = [
        (oval_ring(0, 0.006, 0.64, 0.232, 0.172, 10, math.pi / 10, 1.02, 1.06), coat_hem_weight_fn),
        (oval_ring(0, 0.004, 0.82, 0.205, 0.150, 10, math.pi / 10), coat_hem_weight_fn),
        (oval_ring(0, 0.000, 0.98, 0.174, 0.126, 10, math.pi / 10), lambda co: torso_weight_fn(co.z)),
        (oval_ring(0, -0.004, 1.22, 0.204, 0.136, 10, math.pi / 10), lambda co: torso_weight_fn(co.z)),
        (oval_ring(0, 0.000, 1.37, 0.214, 0.132, 10, math.pi / 10), {"Chest": 1.0}),
        (oval_ring(0, 0.004, 1.43, 0.110, 0.094, 10, math.pi / 10), {"Chest": 0.75, "Neck": 0.25}),
    ]
    b.add_loft(rings, SW_COAT)

    # Cozy wrap scarf around neck + hanging end
    b.add_loft([
        (oval_ring(0, 0.002, 1.395, 0.138, 0.128, 10, math.pi / 10, 1.08, 1.04), {"Chest": 0.8, "Neck": 0.2}),
        (oval_ring(0, 0.004, 1.480, 0.134, 0.124, 10, math.pi / 10, 1.06, 1.04), {"Chest": 0.35, "Neck": 0.65}),
    ], SW_ACCENT)
    b.add_box((0.055, -0.146, 1.24), (0.068, 0.028, 0.28), SW_ACCENT, {"Chest": 1.0}, rot_deg=(-6, 0, -6), bevel_amt=0.006)

    # Front coat buttons
    for bz in (0.98, 1.12, 1.26):
        b.add_box((-0.022, -0.140, bz), (0.022, 0.018, 0.022), SW_TRIM, torso_weight_fn(bz))

    add_common_head_and_hair(b, "coat_scarf")
    add_common_arms(b, short_sleeve=False, coat_cuff=True)
    add_common_legs_and_shoes(b, boot_style=True)
    return b.finalize(arm_obj, mat)


# ---------------------------------------------------------------------------
# Animation Helpers (Blender 5.3 Action + NLA Strips)
# ---------------------------------------------------------------------------
def reset_pose(arm_obj):
    for pb in arm_obj.pose.bones:
        pb.rotation_mode = "XYZ"
        pb.location = (0.0, 0.0, 0.0)
        pb.rotation_euler = (0.0, 0.0, 0.0)
        pb.scale = (1.0, 1.0, 1.0)


def set_bone_rot(arm_obj, bname, rx_deg=0.0, ry_deg=0.0, rz_deg=0.0):
    pb = arm_obj.pose.bones[bname]
    # Compute delta relative to bone's rest orientation so world-axis angles stay intuitive!
    # World delta Euler: X pitches forward/back (in Blender -Y forward, +X tilts head/upper toward -Y!)
    rest_mat = pb.bone.matrix_local.to_3x3()
    world_delta = Euler((math.radians(rx_deg), math.radians(ry_deg), math.radians(rz_deg)), "XYZ").to_matrix()
    local_delta = rest_mat.inverted() @ world_delta @ rest_mat
    pb.rotation_mode = "XYZ"
    pb.rotation_euler = local_delta.to_euler("XYZ")


def set_hips_offset(arm_obj, dx=0.0, dy=0.0, dz=0.0):
    pb = arm_obj.pose.bones["Hips"]
    rest_mat = pb.bone.matrix_local.to_3x3()
    pb.location = rest_mat.inverted() @ Vector((dx, dy, dz))


def key_all_bones(arm_obj, frame: int):
    # Do NOT call frame_set(frame) here — it would overwrite the pose we just computed!
    # Do NOT key Root — keeps top bone completely clean across Blender->Unity axis conversion!
    for pb in arm_obj.pose.bones:
        if pb.name == "Root":
            continue
        pb.keyframe_insert(data_path="rotation_euler", frame=frame)
        if pb.name == "Hips":
            pb.keyframe_insert(data_path="location", frame=frame)


def create_action(arm_obj, name: str, frame_count: int):
    arm_obj.animation_data_create()
    arm_obj.animation_data.use_nla = False
    for tr in arm_obj.animation_data.nla_tracks:
        tr.mute = True
    act = bpy.data.actions.new(name)
    act.use_fake_user = True
    act.use_frame_range = True
    act.frame_start = 1
    act.frame_end = frame_count
    arm_obj.animation_data.action = act
    return act


def push_to_nla(arm_obj, act, start_frame=1):
    track = arm_obj.animation_data.nla_tracks.new()
    track.name = act.name
    strip = track.strips.new(act.name, start_frame, act)
    strip.action_frame_start = act.frame_start
    strip.action_frame_end = act.frame_end
    strip.name = act.name
    if act.slots:
        strip.action_slot = act.slots[0]
    track.mute = True
    # Detach active action so NLA exports every strip cleanly
    arm_obj.animation_data.action = None


def aim_bone_world(arm_obj, bname: str, target_world: Vector):
    """Points a pose bone from its current posed head toward target_world, keeping roll clean."""
    bpy.context.view_layer.update()
    pb = arm_obj.pose.bones[bname]
    head = pb.head.copy()
    cur_dir = (pb.tail - pb.head).normalized()
    des_dir = (target_world - head).normalized()
    rot_q = cur_dir.rotation_difference(des_dir)
    # Apply rotation in armature space to pb.matrix
    m = pb.matrix.copy()
    r = rot_q.to_matrix().to_4x4()
    new_m = Matrix.Translation(head) @ r @ Matrix.Translation(-head) @ m
    pb.rotation_mode = "XYZ"
    pb.matrix = new_m
    bpy.context.view_layer.update()


def solve_two_bone_ik(arm_obj, upper_name, lower_name, target_world: Vector, pole_world: Vector):
    """Exact analytical 2-bone IK solver in Blender armature space."""
    bpy.context.view_layer.update()
    pb_u = arm_obj.pose.bones[upper_name]
    pb_l = arm_obj.pose.bones[lower_name]
    root = pb_u.head.copy()
    len1 = pb_u.length
    len2 = pb_l.length

    to_t = target_world - root
    dist = max(0.05, min(len1 + len2 - 0.004, to_t.length))
    dir_t = to_t.normalized()

    # Law of cosines for upper bone bend angle
    cos_a = max(-1.0, min(1.0, (len1 * len1 + dist * dist - len2 * len2) / (2.0 * len1 * dist)))
    sin_a = math.sqrt(max(0.0, 1.0 - cos_a * cos_a))

    # Plane normal using pole vector
    pole_vec = pole_world - root
    perp = pole_vec - dir_t * pole_vec.dot(dir_t)
    if perp.length < 1e-4:
        perp = Vector((0.0, 1.0, 0.0))
    perp.normalize()

    elbow = root + dir_t * (len1 * cos_a) + perp * (len1 * sin_a)
    aim_bone_world(arm_obj, upper_name, elbow)
    aim_bone_world(arm_obj, lower_name, target_world)


def build_animations(arm_obj):
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.object.mode_set(mode="POSE")

    # 1. Idle (60 frames @ 30fps = 2.0 s loop)
    n_idle = 60
    act_idle = create_action(arm_obj, "Idle", n_idle)
    for f in range(1, n_idle + 1, 5):
        t = (f - 1) / float(n_idle)
        p = t * 2.0 * math.pi
        reset_pose(arm_obj)
        set_hips_offset(arm_obj, 0.0, 0.0, math.sin(p) * 0.008)
        set_bone_rot(arm_obj, "Chest", math.sin(p) * 1.8, math.sin(p * 0.5) * 1.2, 0.0)
        set_bone_rot(arm_obj, "Head", -math.sin(p) * 1.0, math.sin(p) * 2.8, 0.0)
        set_bone_rot(arm_obj, "UpperArm.L", 2.0 + math.sin(p) * 1.5, 0.0, 2.0)
        set_bone_rot(arm_obj, "UpperArm.R", 2.0 - math.sin(p) * 1.5, 0.0, -2.0)
        set_bone_rot(arm_obj, "Forearm.L", -10.0, 0.0, 0.0)
        set_bone_rot(arm_obj, "Forearm.R", -10.0, 0.0, 0.0)
        key_all_bones(arm_obj, f)
    # Exact loop end frame
    t = 0.0
    reset_pose(arm_obj)
    set_hips_offset(arm_obj, 0.0, 0.0, 0.0)
    set_bone_rot(arm_obj, "Chest", 0.0, 0.0, 0.0)
    set_bone_rot(arm_obj, "Head", 0.0, 0.0, 0.0)
    set_bone_rot(arm_obj, "UpperArm.L", 2.0, 0.0, 2.0)
    set_bone_rot(arm_obj, "UpperArm.R", 2.0, 0.0, -2.0)
    set_bone_rot(arm_obj, "Forearm.L", -10.0, 0.0, 0.0)
    set_bone_rot(arm_obj, "Forearm.R", -10.0, 0.0, 0.0)
    key_all_bones(arm_obj, n_idle)
    push_to_nla(arm_obj, act_idle, 1)

    # 2. Walk (30 frames @ 30fps = 1.0 s crisp detective stride)
    n_walk = 30
    act_walk = create_action(arm_obj, "Walk", n_walk)
    for f in range(1, n_walk + 1):
        t = (f - 1) / float(n_walk - 1)
        p = t * 2.0 * math.pi
        s = math.sin(p)
        c = math.cos(p)
        reset_pose(arm_obj)

        # Two-beat stride bob, subtle pelvic roll & counter-rotation
        bob = abs(s) * 0.038 - 0.018
        set_hips_offset(arm_obj, -c * 0.012, 0.0, bob)
        set_bone_rot(arm_obj, "Hips", 2.0, s * 5.0, c * 2.8)
        set_bone_rot(arm_obj, "Spine", 3.0, -s * 4.0, -c * 1.6)
        set_bone_rot(arm_obj, "Chest", 2.5, -s * 6.0, -c * 1.4)
        set_bone_rot(arm_obj, "Head", -5.0, s * 4.5, 0.0)

        # Legs (In Blender world +X tilts forward/up toward -Y! Let's verify sign:
        # thigh points -Z; rotating +X around right axis (+X) swings -Z toward +Y (backward)
        # Wait: Right-hand rule on +X axis: thumb +X (right), fingers curl +Y -> +Z -> -Y -> -Z.
        # So +X rotation takes (0, 0, -1) -> (0, +sin, -cos) = BACKWARD (+Y)!
        # Therefore -X swings leg FORWARD (-Y) and +X swings knee BACKWARD (+Y)!)
        left_leg = -s * 28.0
        right_leg = s * 28.0
        # Knee bends backward (+X) on recovery swing
        left_knee = max(0.0, math.sin(p - 0.7)) * 42.0 + 4.0
        right_knee = max(0.0, math.sin(p + math.pi - 0.7)) * 42.0 + 4.0
        left_foot = math.sin(p + 0.5) * 14.0
        right_foot = math.sin(p + math.pi + 0.5) * 14.0

        set_bone_rot(arm_obj, "Thigh.L", left_leg, 0.0, 0.0)
        set_bone_rot(arm_obj, "Shin.L", left_knee, 0.0, 0.0)
        set_bone_rot(arm_obj, "Foot.L", left_foot, 0.0, 0.0)

        set_bone_rot(arm_obj, "Thigh.R", right_leg, 0.0, 0.0)
        set_bone_rot(arm_obj, "Shin.R", right_knee, 0.0, 0.0)
        set_bone_rot(arm_obj, "Foot.R", right_foot, 0.0, 0.0)

        # Arms swing opposite legs; slight elbow bend (-X bends forearm forward toward -Y)
        set_bone_rot(arm_obj, "UpperArm.L", s * 24.0, 0.0, 4.0)
        set_bone_rot(arm_obj, "Forearm.L", -18.0 - max(0.0, -s) * 14.0, 0.0, 0.0)
        set_bone_rot(arm_obj, "UpperArm.R", -s * 24.0, 0.0, -4.0)
        set_bone_rot(arm_obj, "Forearm.R", -18.0 - max(0.0, s) * 14.0, 0.0, 0.0)

        key_all_bones(arm_obj, f)
    push_to_nla(arm_obj, act_walk, 1)

    # 3. Sprint (20 frames @ 30fps = 0.67 s athletic chase run)
    n_sprint = 20
    act_sprint = create_action(arm_obj, "Sprint", n_sprint)
    for f in range(1, n_sprint + 1):
        t = (f - 1) / float(n_sprint - 1)
        p = t * 2.0 * math.pi
        s = math.sin(p)
        c = math.cos(p)
        reset_pose(arm_obj)

        bob = abs(s) * 0.095 - 0.036
        set_hips_offset(arm_obj, -c * 0.018, 0.0, bob)
        # Dynamic ~24 deg athletic forward lean (+X tilts spine/chest toward -Y)
        set_bone_rot(arm_obj, "Hips", 9.0, s * 10.0, c * 4.5)
        set_bone_rot(arm_obj, "Spine", 8.0, -s * 8.0, -c * 2.5)
        set_bone_rot(arm_obj, "Chest", 7.0, -s * 12.0, -c * 2.5)
        set_bone_rot(arm_obj, "Head", -20.0, s * 7.0, 0.0)

        left_leg = -s * 56.0 - 8.0
        right_leg = s * 56.0 - 8.0
        left_knee = max(0.0, math.sin(p - 0.65)) * 86.0 + 16.0
        right_knee = max(0.0, math.sin(p + math.pi - 0.65)) * 86.0 + 16.0

        set_bone_rot(arm_obj, "Thigh.L", left_leg, 0.0, 0.0)
        set_bone_rot(arm_obj, "Shin.L", left_knee, 0.0, 0.0)
        set_bone_rot(arm_obj, "Foot.L", math.sin(p + 0.4) * 24.0, 0.0, 0.0)

        set_bone_rot(arm_obj, "Thigh.R", right_leg, 0.0, 0.0)
        set_bone_rot(arm_obj, "Shin.R", right_knee, 0.0, 0.0)
        set_bone_rot(arm_obj, "Foot.R", math.sin(p + math.pi + 0.4) * 24.0, 0.0, 0.0)

        # Vigorous bent-elbow pumping arms
        set_bone_rot(arm_obj, "UpperArm.L", s * 52.0, 0.0, 7.0)
        set_bone_rot(arm_obj, "Forearm.L", -86.0 - max(0.0, -s) * 18.0, 0.0, 0.0)
        set_bone_rot(arm_obj, "UpperArm.R", -s * 52.0, 0.0, -7.0)
        set_bone_rot(arm_obj, "Forearm.R", -86.0 - max(0.0, s) * 18.0, 0.0, 0.0)

        key_all_bones(arm_obj, f)
    push_to_nla(arm_obj, act_sprint, 1)

    # 4. RideMoto (36 frames @ 30fps = 1.2 s loop seated on motorcycle!)
    # Matches VehicleBuilder.cs motorcycle geometry when RiderVisual localPosition = (0, 0, -0.34):
    #   Seat top y = 0.88 (Blender z = 0.88)
    #   Handlebar grips = Unity (±0.38, 1.24, +1.02) -> Blender (±0.38, -1.02, 1.24)
    #   Footpegs = Unity (±0.28, 0.42, -0.05) -> Blender (±0.28, +0.05, 0.42)
    # Note: In Blender -Y forward, leaning forward toward -Y is -X rotation!
    n_ride = 36
    act_ride = create_action(arm_obj, "RideMoto", n_ride)
    for f in range(1, n_ride + 1, 3):
        t = (f - 1) / float(n_ride - 1)
        p = t * 2.0 * math.pi
        vib = math.sin(p * 2.0) * 0.005
        breath = math.sin(p) * 1.4
        reset_pose(arm_obj)

        # Lower hips cleanly onto saddle cushion; upright-forward tuck keeps coat hem draped smoothly down
        set_hips_offset(arm_obj, 0.0, 0.14, 0.01 + vib)
        set_bone_rot(arm_obj, "Hips", 2.0, 0.0, 0.0)
        set_bone_rot(arm_obj, "Spine", 11.0, 0.0, 0.0)
        set_bone_rot(arm_obj, "Chest", 10.0 + breath, 0.0, 0.0)
        set_bone_rot(arm_obj, "Neck", -10.0, 0.0, 0.0)
        set_bone_rot(arm_obj, "Head", -15.0 - breath * 0.6, 0.0, 0.0)

        # Natural ~30 deg elbow bend gripping handlebar ends cleanly
        solve_two_bone_ik(arm_obj, "UpperArm.L", "Forearm.L", Vector(( 0.38, -0.66, 1.21)), Vector(( 0.85, 0.25, 0.90)))
        solve_two_bone_ik(arm_obj, "UpperArm.R", "Forearm.R", Vector((-0.38, -0.66, 1.21)), Vector((-0.85, 0.25, 0.90)))
        # Legs tucked neatly beside tank & pegs
        solve_two_bone_ik(arm_obj, "Thigh.L", "Shin.L", Vector(( 0.27, -0.05, 0.42)), Vector(( 0.44, -0.82, 0.68)))
        solve_two_bone_ik(arm_obj, "Thigh.R", "Shin.R", Vector((-0.27, -0.05, 0.42)), Vector((-0.44, -0.82, 0.68)))

        set_bone_rot(arm_obj, "Foot.L", 4.0, 0.0, 0.0)
        set_bone_rot(arm_obj, "Foot.R", 4.0, 0.0, 0.0)
        key_all_bones(arm_obj, f)

    # Exact loop end frame
    reset_pose(arm_obj)
    set_hips_offset(arm_obj, 0.0, 0.14, 0.01)
    set_bone_rot(arm_obj, "Hips", 2.0, 0.0, 0.0)
    set_bone_rot(arm_obj, "Spine", 11.0, 0.0, 0.0)
    set_bone_rot(arm_obj, "Chest", 10.0, 0.0, 0.0)
    set_bone_rot(arm_obj, "Neck", -10.0, 0.0, 0.0)
    set_bone_rot(arm_obj, "Head", -15.0, 0.0, 0.0)
    solve_two_bone_ik(arm_obj, "UpperArm.L", "Forearm.L", Vector(( 0.38, -0.66, 1.21)), Vector(( 0.85, 0.25, 0.90)))
    solve_two_bone_ik(arm_obj, "UpperArm.R", "Forearm.R", Vector((-0.38, -0.66, 1.21)), Vector((-0.85, 0.25, 0.90)))
    solve_two_bone_ik(arm_obj, "Thigh.L", "Shin.L", Vector(( 0.27, -0.05, 0.42)), Vector(( 0.44, -0.82, 0.68)))
    solve_two_bone_ik(arm_obj, "Thigh.R", "Shin.R", Vector((-0.27, -0.05, 0.42)), Vector((-0.44, -0.82, 0.68)))
    set_bone_rot(arm_obj, "Foot.L", 4.0, 0.0, 0.0)
    set_bone_rot(arm_obj, "Foot.R", 4.0, 0.0, 0.0)
    key_all_bones(arm_obj, n_ride)
    push_to_nla(arm_obj, act_ride, 1)

    reset_pose(arm_obj)
    # Re-enable NLA cleanly so FBX exporter finds every strip
    arm_obj.animation_data.use_nla = True
    for tr in arm_obj.animation_data.nla_tracks:
        tr.mute = False
    bpy.ops.object.mode_set(mode="OBJECT")
    return [act_idle, act_walk, act_sprint, act_ride]


# ---------------------------------------------------------------------------
# Export FBX (1 unit = 1m, Z-up Blender -> Y-up/+Z-forward Unity)
# ---------------------------------------------------------------------------
def export_character_fbx(arm_obj, mesh_obj, filepath):
    bpy.ops.object.select_all(action="DESELECT")
    arm_obj.select_set(True)
    mesh_obj.select_set(True)
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.export_scene.fbx(
        filepath=filepath,
        use_selection=True,
        global_scale=1.0,
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_ALL",
        bake_space_transform=False,
        axis_forward="-Z",
        axis_up="Y",
        object_types={"ARMATURE", "MESH"},
        use_mesh_modifiers=True,
        mesh_smooth_type="FACE",
        add_leaf_bones=False,
        primary_bone_axis="Y",
        secondary_bone_axis="X",
        use_armature_deform_only=False,
        bake_anim=False,
        path_mode="AUTO",
        embed_textures=False,
    )


def export_single_action_fbx(arm_obj, act, filepath):
    """Exports exactly one isolated action on Ashfall_Rig with zero NLA cross-bleed."""
    scene = bpy.context.scene
    prev_start, prev_end = scene.frame_start, scene.frame_end
    scene.frame_start = int(act.frame_start)
    scene.frame_end = int(act.frame_end)

    arm_obj.animation_data_create()
    arm_obj.animation_data.use_nla = False
    for tr in arm_obj.animation_data.nla_tracks:
        tr.mute = True
    arm_obj.animation_data.action = act
    if act.slots:
        arm_obj.animation_data.action_slot = act.slots[0]
    scene.frame_set(int(act.frame_start))
    bpy.context.view_layer.update()

    bpy.ops.object.select_all(action="DESELECT")
    arm_obj.select_set(True)
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.export_scene.fbx(
        filepath=filepath,
        use_selection=True,
        global_scale=1.0,
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_ALL",
        bake_space_transform=False,
        axis_forward="-Z",
        axis_up="Y",
        object_types={"ARMATURE"},
        add_leaf_bones=False,
        primary_bone_axis="Y",
        secondary_bone_axis="X",
        use_armature_deform_only=False,
        bake_anim=True,
        bake_anim_use_all_bones=True,
        bake_anim_use_nla_strips=False,
        bake_anim_use_all_actions=False,
        bake_anim_force_startend_keying=True,
        bake_anim_step=1.0,
        bake_anim_simplify_factor=0.0,
    )

    scene.frame_start, scene.frame_end = prev_start, prev_end
    arm_obj.animation_data.action = None


def count_tris(obj):
    return sum(max(0, len(p.vertices) - 2) for p in obj.data.polygons)


# ---------------------------------------------------------------------------
# Studio Preview Renders (for visual inspection inside Antigravity!)
# ---------------------------------------------------------------------------
def setup_studio_lighting_and_cam():
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_EEVEE"
    scene.render.resolution_x = 1280
    scene.render.resolution_y = 720
    scene.render.film_transparent = False
    if scene.world is None:
        scene.world = bpy.data.worlds.new("StudioWorld")
    scene.world.use_nodes = True
    bg = scene.world.node_tree.nodes.get("Background")
    if bg:
        bg.inputs["Color"].default_value = (0.62, 0.70, 0.80, 1.0)
        bg.inputs["Strength"].default_value = 0.75

    # Studio ground disk
    bpy.ops.mesh.primitive_plane_add(size=14.0, location=(0.0, 0.0, 0.0))
    ground = bpy.context.active_object
    ground.name = "_StudioGround"
    gmat = bpy.data.materials.new("_GroundMat")
    gmat.use_nodes = True
    gmat.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.46, 0.49, 0.54, 1.0)
    gmat.node_tree.nodes["Principled BSDF"].inputs["Roughness"].default_value = 0.90
    ground.data.materials.append(gmat)

    # Key sun light
    key_data = bpy.data.lights.new("_KeyLight", type="SUN")
    key_data.energy = 3.2
    key_data.color = (1.0, 0.95, 0.88)
    key = bpy.data.objects.new("_KeyLight", key_data)
    key.rotation_euler = Euler((math.radians(52), 0.0, math.radians(-38)), "XYZ")
    bpy.context.collection.objects.link(key)

    # Cool rim/fill light
    fill_data = bpy.data.lights.new("_FillLight", type="AREA")
    fill_data.energy = 120.0
    fill_data.size = 4.0
    fill_data.color = (0.72, 0.84, 1.0)
    fill = bpy.data.objects.new("_FillLight", fill_data)
    fill.location = (-3.2, 2.4, 2.8)
    direction = Vector((0.0, 0.0, 1.0)) - fill.location
    fill.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()
    bpy.context.collection.objects.link(fill)

    cam_data = bpy.data.cameras.new("_PreviewCam")
    cam_data.lens = 48.0
    cam = bpy.data.objects.new("_PreviewCam", cam_data)
    bpy.context.collection.objects.link(cam)
    scene.camera = cam
    return cam, ground, key, fill


def point_camera(cam, pos, target, lens=48.0):
    cam.data.lens = lens
    cam.location = Vector(pos)
    direction = Vector(target) - cam.location
    cam.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()


def render_previews(arm_obj, meshes, actions):
    scene = bpy.context.scene
    cam, ground, key, fill = setup_studio_lighting_and_cam()

    # Keep all characters unhidden and spread horizontally for lineup shot
    offsets = [-1.50, -0.50, 0.50, 1.50]
    for m, ox in zip(meshes, offsets):
        m.hide_render = False
        m.location = (ox, 0.0, 0.0)

    # Shot 1: Lineup of all 4 characters in crisp reset pose!
    arm_obj.animation_data.use_nla = False
    arm_obj.animation_data.action = None
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.object.mode_set(mode="POSE")
    reset_pose(arm_obj)
    bpy.ops.object.mode_set(mode="OBJECT")
    bpy.context.view_layer.update()
    point_camera(cam, (0.35, -5.2, 1.48), (0.0, 0.0, 0.90), lens=44.0)
    lineup_path = os.path.join(RENDER_DIR, "characters_lineup.png")
    scene.render.filepath = lineup_path
    bpy.ops.render.render(write_still=True)

    # Shot 2: Full 3/4 portrait of Arjun (DetectiveCoat)
    for m in meshes:
        m.hide_render = (m.name != "Mesh_DetectiveCoat")
        m.location = (0.0, 0.0, 0.0)
    point_camera(cam, (1.85, -3.75, 1.42), (0.0, 0.0, 0.92), lens=44.0)
    arjun_path = os.path.join(RENDER_DIR, "characters_closeup_arjun.png")
    scene.render.filepath = arjun_path
    bpy.ops.render.render(write_still=True)

    # Shot 3: Arjun mid-stride Walk pose (explicitly bind action_slot for Blender 5.3!)
    act_walk = next(a for a in actions if a.name == "Walk")
    arm_obj.animation_data.use_nla = False
    arm_obj.animation_data.action = act_walk
    if act_walk.slots:
        arm_obj.animation_data.action_slot = act_walk.slots[0]
    scene.frame_set(8)
    bpy.context.view_layer.update()
    point_camera(cam, (3.65, -2.25, 1.38), (0.0, 0.0, 0.90), lens=44.0)
    walk_path = os.path.join(RENDER_DIR, "characters_walk_pose.png")
    scene.render.filepath = walk_path
    bpy.ops.render.render(write_still=True)

    # Shot 3b: Arjun dynamic Sprint pose side 3/4
    act_sprint = next(a for a in actions if a.name == "Sprint")
    arm_obj.animation_data.use_nla = False
    arm_obj.animation_data.action = act_sprint
    if act_sprint.slots:
        arm_obj.animation_data.action_slot = act_sprint.slots[0]
    scene.frame_set(6)
    bpy.context.view_layer.update()
    point_camera(cam, (3.65, -2.10, 1.38), (0.0, 0.0, 0.90), lens=44.0)
    sprint_path = os.path.join(RENDER_DIR, "characters_sprint_pose.png")
    scene.render.filepath = sprint_path
    bpy.ops.render.render(write_still=True)

    # Shot 4: Arjun RideMoto pose
    act_ride = next(a for a in actions if a.name == "RideMoto")
    arm_obj.animation_data.use_nla = False
    arm_obj.animation_data.action = act_ride
    if act_ride.slots:
        arm_obj.animation_data.action_slot = act_ride.slots[0]
    scene.frame_set(1)
    bpy.context.view_layer.update()
    point_camera(cam, (3.35, -1.95, 1.42), (0.0, -0.25, 0.95), lens=44.0)
    ride_path = os.path.join(RENDER_DIR, "characters_ridemoto_pose.png")
    scene.render.filepath = ride_path
    bpy.ops.render.render(write_still=True)

    # Reset scene state cleanly before saving .blend
    arm_obj.animation_data.action = None
    arm_obj.animation_data.use_nla = True
    for tr in arm_obj.animation_data.nla_tracks:
        tr.mute = False
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.object.mode_set(mode="POSE")
    reset_pose(arm_obj)
    bpy.ops.object.mode_set(mode="OBJECT")
    for m, ox in zip(meshes, offsets):
        m.hide_render = False
        m.location = (0.0, 0.0, 0.0)
        m.hide_viewport = (m.name != "Mesh_DetectiveCoat")

    for obj in (cam, ground, key, fill):
        bpy.data.objects.remove(obj, do_unlink=True)

    return [lineup_path, arjun_path, walk_path, sprint_path, ride_path]


def main():
    ensure_dirs()
    clear_scene()
    bpy.context.scene.render.fps = FPS

    # Write palette atlas PNGs
    tex_paths = {}
    for pal_name, swatches in PALETTES.items():
        p = os.path.join(TEX_DIR, f"{pal_name}.png")
        write_palette_png(p, swatches)
        tex_paths[pal_name] = p

    # Build shared materials for Blender preview
    mat_arjun = make_palette_material("Mat_Arjun", tex_paths["pal_arjun"])
    mat_barista = make_palette_material("Mat_Barista", tex_paths["pal_barista"])
    mat_plaza = make_palette_material("Mat_PlazaWalker", tex_paths["pal_plaza_walker"])
    mat_south = make_palette_material("Mat_SouthAve", tex_paths["pal_south_ave"])

    arm_obj = build_armature("Ashfall_Rig")

    mesh_det = build_detective_coat(arm_obj, mat_arjun)
    mesh_apron = build_cafe_apron(arm_obj, mat_barista)
    mesh_jacket = build_citizen_jacket(arm_obj, mat_plaza)
    mesh_coat = build_citizen_coat(arm_obj, mat_south)
    meshes = [mesh_det, mesh_apron, mesh_jacket, mesh_coat]

    # Export all 4 clean REST-POSE character FBXs BEFORE building/evaluating animations!
    exports = [
        (mesh_det, "Char_DetectiveCoat.fbx"),
        (mesh_apron, "Char_CafeApron.fbx"),
        (mesh_jacket, "Char_CitizenJacket.fbx"),
        (mesh_coat, "Char_CitizenCoat.fbx"),
    ]
    exported_files = []
    for m, fname in exports:
        out_fbx = os.path.join(EXPORT_DIR, fname)
        export_character_fbx(arm_obj, m, out_fbx)
        exported_files.append((fname, count_tris(m), os.path.getsize(out_fbx)))

    actions = build_animations(arm_obj)

    # Remove old combined Char_Animations.fbx if present
    old_combined = os.path.join(EXPORT_DIR, "Char_Animations.fbx")
    if os.path.exists(old_combined):
        os.remove(old_combined)

    # Export 4 strictly isolated animation FBXs (zero NLA cross-bleed!)
    for act in actions:
        fname = f"Anim_{act.name}.fbx"
        out_fbx = os.path.join(EXPORT_DIR, fname)
        export_single_action_fbx(arm_obj, act, out_fbx)
        exported_files.append((fname, 0, os.path.getsize(out_fbx)))

    # Save master .blend source
    bpy.ops.wm.save_as_mainfile(filepath=BLEND_OUT)

    # Render preview PNGs for visual inspection
    renders = render_previews(arm_obj, meshes, actions)

    return {
        "blend_path": BLEND_OUT,
        "bones": len(arm_obj.data.bones),
        "exports": exported_files,
        "actions": [a.name for a in actions],
        "renders": renders,
        "palettes": len(tex_paths),
    }


if __name__ == "__main__":
    summary = main()
    print("[ASHFALL BLENDER] Summary:", summary)
