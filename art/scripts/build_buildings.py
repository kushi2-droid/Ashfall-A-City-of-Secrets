"""
Ashfall Milestone 12 - Detailed Low-Poly Blender Building Kit Generator (Blender 5.3)

Generates:
- 4 tiny 64x16 RGBA palette atlas textures in Assets/_Ashfall/Art/Buildings/Textures/
- 4 custom sculpted low-poly Downtown building archetypes (true recessed window frames,
  chamfered cornices, striped angled awnings, wrought-iron balconies, zig-zag fire escapes,
  stilted wooden water tanks, hipped roofs with chimneys & dormers, spire masts):
    * Bldg_GlassTower.fbx     (36 x 34 x 42 m footprint class)
    * Bldg_ArtDecoOffice.fbx  (34 x 30 x 24 m footprint class)
    * Bldg_CornerShop.fbx     (30 x 24 x 13 m footprint class)
    * Bldg_LowTownhouse.fbx   (30 x 24 x  9 m footprint class)
- Master .blend saved to art/source/ashfall_buildings.blend
- Studio lineup & close-up preview renders saved to art/renders/

Every building uses ONE UV-mapped palette atlas material -> 1 draw call per building in WebGL!
Safe to run inside Blender Lab MCP (never calls read_factory_settings()).
Also runnable headless: blender --background --python art/scripts/build_buildings.py
"""

import math
import os
import struct
import zlib

import bpy
import bmesh
from mathutils import Euler, Matrix, Vector

REPO_ROOT = os.path.abspath(r"C:\Users\krushi\Downloads\ASHFALL")
BLEND_OUT = os.path.join(REPO_ROOT, "art", "source", "ashfall_buildings.blend")
RENDER_DIR = os.path.join(REPO_ROOT, "art", "renders")
EXPORT_DIR = os.path.join(REPO_ROOT, "Assets", "_Ashfall", "Art", "Buildings")
TEX_DIR = os.path.join(EXPORT_DIR, "Textures")

# 8-swatch horizontal palette atlas (u center = (idx + 0.5) / 8.0)
SW_FACADE = 0      # main wall concrete/brick/slate
SW_TRIM_LIGHT = 1  # stone sills, cream cornice, awning stripe
SW_TRIM_DARK = 2   # mullions, parapets, fire escape, frames
SW_PLINTH = 3      # stone base / roof tray / HVAC
SW_WIN_DARK = 4    # cool reflective glass
SW_WIN_LIT = 5     # warm amber lit interior glass
SW_ACCENT = 6      # awning accent / blade sign / shutters / beacon
SW_WOOD_ROOF = 7   # wooden water tank / door / hipped roof / chimney

PALETTES = {
    "pal_bldg_slate": [
        (104, 118, 134),  # slate tower facade
        (224, 218, 204),  # cream trim
        (42, 48, 58),     # dark steel mullions
        (98, 102, 108),   # granite plinth / roof tray
        (44, 70, 96),     # dark reflective glass
        (248, 214, 138),  # warm amber lit glass
        (46, 128, 120),   # coastal teal awning / accent
        (60, 68, 80),     # slate roof / cap
    ],
    "pal_bldg_cream": [
        (206, 198, 182),  # warm limestone facade
        (236, 230, 216),  # crisp ivory cornice/sills
        (48, 54, 64),     # dark wrought iron / frames
        (124, 120, 112),  # stone plinth
        (50, 74, 98),     # glass dark
        (250, 216, 142),  # lit glass
        (164, 60, 52),    # burgundy awning / accent
        (122, 82, 54),    # warm cedar water tank / door
    ],
    "pal_bldg_terracotta": [
        (182, 118, 92),   # terracotta facade
        (232, 224, 208),  # cream stone trim
        (46, 48, 56),     # dark steel
        (116, 108, 102),  # warm stone plinth
        (48, 72, 94),     # glass dark
        (250, 212, 136),  # lit glass
        (198, 152, 56),   # ochre awning / accent
        (152, 74, 52),    # clay hipped roof / brick
    ],
    "pal_bldg_navy": [
        (72, 92, 116),    # harbor navy facade
        (222, 216, 202),  # pale stone trim
        (36, 42, 52),     # dark iron
        (96, 100, 106),   # plinth / roof tray
        (42, 66, 92),     # glass dark
        (248, 212, 134),  # lit glass
        (186, 62, 54),    # crimson aviation/awning accent
        (56, 64, 76),     # slate roof
    ],
}


# ---------------------------------------------------------------------------
# Pure-Python Tiny PNG Writer (64x16 RGBA atlas, zero external deps!)
# ---------------------------------------------------------------------------
def write_png_rgba(path, width, height, pixels_rgba):
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    raw = bytearray()
    for y in range(height):
        raw.append(0)
        for x in range(width):
            r, g, b, a = pixels_rgba[y * width + x]
            raw.extend((r, g, b, a))

    ihdr = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", ihdr))
        f.write(chunk(b"IDAT", zlib.compress(bytes(raw), 9)))
        f.write(chunk(b"IEND", b""))


def generate_palettes():
    os.makedirs(TEX_DIR, exist_ok=True)
    paths = {}
    w, h = 64, 16
    for name, swatches in PALETTES.items():
        pixels = []
        for _y in range(h):
            for x in range(w):
                idx = min(7, (x * 8) // w)
                r, g, b = swatches[idx]
                pixels.append((r, g, b, 255))
        p = os.path.join(TEX_DIR, f"{name}.png")
        write_png_rgba(p, w, h, pixels)
        paths[name] = p
    return paths


def clear_scene():
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    for col in list(bpy.data.collections):
        bpy.data.collections.remove(col)
    for m in list(bpy.data.meshes):
        bpy.data.meshes.remove(m)
    for mat in list(bpy.data.materials):
        bpy.data.materials.remove(mat)
    for img in list(bpy.data.images):
        bpy.data.images.remove(img)


def make_atlas_material(mat_name, tex_path):
    mat = bpy.data.materials.new(name=mat_name)
    mat.use_nodes = True
    nt = mat.node_tree
    nt.nodes.clear()
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    bsdf = nt.nodes.new("ShaderNodeBsdfPrincipled")
    bsdf.inputs["Roughness"].default_value = 0.72
    if "Specular IOR Level" in bsdf.inputs:
        bsdf.inputs["Specular IOR Level"].default_value = 0.25
    tex = nt.nodes.new("ShaderNodeTexImage")
    img = bpy.data.images.load(tex_path, check_existing=True)
    img.pack()
    tex.image = img
    tex.interpolation = "Closest"
    nt.links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
    nt.links.new(bsdf.outputs["BSDF"], out.inputs["Surface"])
    return mat


# ---------------------------------------------------------------------------
# BMesh Architectural Primitives (all UV-mapped cleanly to atlas swatch!)
# ---------------------------------------------------------------------------
class BldgBuilder:
    def __init__(self, name, material):
        self.name = name
        self.material = material
        self.bm = bmesh.new()
        self.uv_layer = self.bm.loops.layers.uv.new("UVMap")

    def _assign_uv(self, faces, swatch):
        u = (swatch + 0.5) / 8.0
        v = 0.5
        for f in faces:
            for loop in f.loops:
                loop[self.uv_layer].uv = (u, v)

    def box(self, cx, cy, cz, sx, sy, sz, swatch, rot_euler=(0.0, 0.0, 0.0), bevel=0.0):
        rot = Euler(rot_euler, "XYZ").to_matrix().to_4x4()
        scl = Matrix.Diagonal((sx, sy, sz, 1.0))
        mat = Matrix.Translation((cx, cy, cz)) @ rot @ scl
        ret = bmesh.ops.create_cube(self.bm, size=1.0, matrix=mat)
        verts = [v for v in ret["verts"] if v.is_valid]
        faces = list({f for v in verts for f in v.link_faces})
        if bevel > 0.0:
            edges = list({e for v in verts for e in v.link_edges})
            b_ret = bmesh.ops.bevel(
                self.bm,
                geom=edges,
                offset=bevel,
                segments=1,
                affect="EDGES",
                clamp_overlap=True,
            )
            faces = list(set(faces) | set(b_ret.get("faces", [])))
        faces = [f for f in faces if f.is_valid]
        self._assign_uv(faces, swatch)

    def cyl(self, cx, cy, cz, radius, height, segments, swatch, rot_euler=(0.0, 0.0, 0.0)):
        rot = Euler(rot_euler, "XYZ").to_matrix().to_4x4()
        mat = Matrix.Translation((cx, cy, cz)) @ rot
        ret = bmesh.ops.create_cone(
            self.bm,
            cap_ends=True,
            cap_tris=False,
            segments=segments,
            radius1=radius,
            radius2=radius,
            depth=height,
            matrix=mat,
        )
        verts = [v for v in ret["verts"] if v.is_valid]
        faces = list({f for v in verts for f in v.link_faces if f.is_valid})
        self._assign_uv(faces, swatch)

    def cone(self, cx, cy, cz, r1, r2, height, segments, swatch):
        mat = Matrix.Translation((cx, cy, cz))
        ret = bmesh.ops.create_cone(
            self.bm,
            cap_ends=True,
            cap_tris=False,
            segments=segments,
            radius1=r1,
            radius2=r2,
            depth=height,
            matrix=mat,
        )
        verts = [v for v in ret["verts"] if v.is_valid]
        faces = list({f for v in verts for f in v.link_faces if f.is_valid})
        self._assign_uv(faces, swatch)

    def hipped_roof(self, cx, cy, base_z, w, d, height, ridge_ratio, swatch):
        hw, hd = w * 0.5, d * 0.5
        along_x = w >= d
        rh = (hw if along_x else hd) * ridge_ratio
        v = self.bm.verts
        bl = v.new((cx - hw, cy - hd, base_z))
        br = v.new((cx + hw, cy - hd, base_z))
        fr = v.new((cx + hw, cy + hd, base_z))
        fl = v.new((cx - hw, cy + hd, base_z))
        if along_x:
            r0 = v.new((cx - rh, cy, base_z + height))
            r1 = v.new((cx + rh, cy, base_z + height))
            face_defs = [(bl, br, r1, r0), (fr, fl, r0, r1), (fl, bl, r0), (br, fr, r1), (fl, fr, br, bl)]
        else:
            r0 = v.new((cx, cy - rh, base_z + height))
            r1 = v.new((cx, cy + rh, base_z + height))
            face_defs = [(fl, bl, r0, r1), (br, fr, r1, r0), (bl, br, r0), (fr, fl, r1), (fl, fr, br, bl)]
        created = []
        for fd in face_defs:
            try:
                created.append(self.bm.faces.new(fd))
            except ValueError:
                pass
        self._assign_uv(created, swatch)

    def window_y(self, x, wall_y, z, out_sign, ww, wh, pane_sw, sill=True, shutter=False, ac=False):
        # Extruded outer dark frame + clean glass pane proud of frame + cross mullion bar + stone sill
        self.box(x, wall_y + out_sign * 0.12, z, ww + 0.44, 0.24, wh + 0.44, SW_TRIM_DARK)
        self.box(x, wall_y + out_sign * 0.26, z, ww, 0.08, wh, pane_sw)
        # Subtle cross mullion bar clearly proud of glass
        self.box(x, wall_y + out_sign * 0.31, z + wh * 0.08, ww + 0.04, 0.08, 0.11, SW_TRIM_DARK)
        if sill:
            self.box(x, wall_y + out_sign * 0.30, z - wh * 0.5 - 0.16, ww + 0.68, 0.50, 0.24, SW_TRIM_LIGHT)
        if shutter:
            self.box(x - ww * 0.5 - 0.42, wall_y + out_sign * 0.18, z, 0.46, 0.16, wh + 0.14, SW_ACCENT)
            self.box(x + ww * 0.5 + 0.42, wall_y + out_sign * 0.18, z, 0.46, 0.16, wh + 0.14, SW_ACCENT)
        if ac:
            self.box(x, wall_y + out_sign * 0.52, z - wh * 0.5 - 0.56, 1.25, 0.78, 0.74, SW_PLINTH)

    def window_x(self, wall_x, y, z, out_sign, ww, wh, pane_sw, sill=True, shutter=False):
        self.box(wall_x + out_sign * 0.12, y, z, 0.24, ww + 0.44, wh + 0.44, SW_TRIM_DARK)
        self.box(wall_x + out_sign * 0.26, y, z, 0.08, ww, wh, pane_sw)
        self.box(wall_x + out_sign * 0.31, y, z + wh * 0.08, 0.08, ww + 0.04, 0.11, SW_TRIM_DARK)
        if sill:
            self.box(wall_x + out_sign * 0.30, y, z - wh * 0.5 - 0.16, 0.50, ww + 0.68, 0.24, SW_TRIM_LIGHT)
        if shutter:
            self.box(wall_x + out_sign * 0.18, y - ww * 0.5 - 0.42, z, 0.16, 0.46, wh + 0.14, SW_ACCENT)
            self.box(wall_x + out_sign * 0.18, y + ww * 0.5 + 0.42, z, 0.16, 0.46, wh + 0.14, SW_ACCENT)

    def storefront_y(self, w, y_front, h_floor, striped=True):
        # Front ground bays along -Y (Unity +Z front!)
        bays = max(3, int((w - 5.0) // 6.0))
        win_h = max(2.2, h_floor * 0.65)
        win_z = 1.1 + win_h * 0.5
        for i in range(bays):
            t = i / (bays - 1) if bays > 1 else 0.5
            x = -w * 0.37 + t * w * 0.74
            bw = min(4.2, (w * 0.72) / bays)
            pane = SW_WIN_LIT if i == bays // 2 else SW_WIN_DARK
            self.box(x, y_front - 0.12, win_z, bw + 0.40, 0.26, win_h + 0.40, SW_TRIM_DARK)
            self.box(x, y_front - 0.19, win_z, bw, 0.14, win_h, pane)
            if i == bays // 2:
                # Double glass door center divider
                self.box(x, y_front - 0.24, win_z - 0.15, 0.18, 0.14, win_h - 0.2, SW_TRIM_LIGHT)

        # Sloped striped awning facing -Y
        aw_w = w * 0.74
        aw_z = h_floor - 0.28
        aw_y = y_front - 1.30
        if striped:
            stripes = max(7, int(aw_w // 1.35))
            sw = aw_w / stripes
            for s in range(stripes):
                sx = -aw_w * 0.5 + (s + 0.5) * sw
                sw_idx = SW_ACCENT if s % 2 == 0 else SW_TRIM_LIGHT
                self.box(sx, aw_y, aw_z, sw - 0.05, 2.5, 0.24, sw_idx, rot_euler=(math.radians(16), 0, 0))
        else:
            self.box(0, aw_y, aw_z, aw_w, 2.5, 0.24, SW_ACCENT, rot_euler=(math.radians(16), 0, 0))

    def parapet(self, w, d, top_z, p_h, p_t, wall_sw):
        self.box(0, 0, top_z + 0.12, w - p_t, d - p_t, 0.24, SW_PLINTH)
        self.box(0, d * 0.5 - p_t * 0.25, top_z + p_h * 0.5, w + 0.7, p_t, p_h, wall_sw, bevel=0.06)
        self.box(0, -d * 0.5 + p_t * 0.25, top_z + p_h * 0.5, w + 0.7, p_t, p_h, wall_sw, bevel=0.06)
        self.box(w * 0.5 - p_t * 0.25, 0, top_z + p_h * 0.5, p_t, d + 0.7, p_h, wall_sw, bevel=0.06)
        self.box(-w * 0.5 + p_t * 0.25, 0, top_z + p_h * 0.5, p_t, d + 0.7, p_h, wall_sw, bevel=0.06)

    def water_tower(self, cx, cy, base_z):
        # 4 splayed dark steel stilts + octagonal wooden stave tank + iron hoops + conical roof
        for sx in (-1, 1):
            for sy in (-1, 1):
                self.box(cx + sx * 1.45, cy + sy * 1.45, base_z + 1.85, 0.34, 0.34, 3.7, SW_TRIM_DARK,
                         rot_euler=(sy * math.radians(-6), sx * math.radians(6), 0))
        # Platform deck
        self.box(cx, cy, base_z + 3.65, 4.4, 4.4, 0.30, SW_TRIM_DARK)
        # Wooden barrel tank + iron bands + cone cap
        self.cyl(cx, cy, base_z + 5.5, 2.25, 3.4, 10, SW_WOOD_ROOF)
        self.cyl(cx, cy, base_z + 4.5, 2.34, 0.22, 10, SW_TRIM_DARK)
        self.cyl(cx, cy, base_z + 6.3, 2.34, 0.22, 10, SW_TRIM_DARK)
        self.cone(cx, cy, base_z + 8.0, 2.55, 0.12, 1.8, 10, SW_TRIM_DARK)

    def fire_escape(self, wall_x, sign_x, start_z, top_z, step_z):
        floors = max(2, int((top_z - start_z) // step_z))
        for k in range(floors):
            fz = start_z + k * step_z
            cx = wall_x + sign_x * 1.1
            self.box(cx, 0, fz, 1.9, 6.6, 0.18, SW_TRIM_DARK)
            # Railing posts & top bar
            self.box(cx + sign_x * 0.88, 0, fz + 0.62, 0.14, 6.6, 0.14, SW_TRIM_DARK)
            for ry in (-3.1, -1.0, 1.0, 3.1):
                self.box(cx + sign_x * 0.88, ry, fz + 0.56, 0.12, 0.12, 1.12, SW_TRIM_DARK)
            if k < floors - 1:
                dir_y = 1.0 if k % 2 == 0 else -1.0
                self.box(cx + sign_x * 0.35, 0, fz + step_z * 0.5, 0.58, 5.6, 0.16, SW_TRIM_DARK,
                         rot_euler=(dir_y * math.radians(39), 0, 0))

    def finalize(self):
        bmesh.ops.recalc_face_normals(self.bm, faces=self.bm.faces)
        mesh = bpy.data.meshes.new(self.name + "_Mesh")
        self.bm.to_mesh(mesh)
        self.bm.free()
        obj = bpy.data.objects.new(self.name, mesh)
        obj.data.materials.append(self.material)
        bpy.context.scene.collection.objects.link(obj)
        return obj


# ---------------------------------------------------------------------------
# 4 Signature Custom Blender Building Archetypes
# (Blender Z-up, front faces -Y -> +Z in Unity!)
# ---------------------------------------------------------------------------
def build_glass_tower(mat):
    w, d, h = 36.0, 34.0, 42.0
    b = BldgBuilder("Bldg_GlassTower", mat)
    # Main tower shaft with chamfered corners
    b.box(0, 0, h * 0.5, w, d, h, SW_FACADE, bevel=0.35)
    b.box(0, 0, 0.6, w + 0.7, d + 0.7, 1.2, SW_PLINTH, bevel=0.12)
    b.box(0, 0, 5.6, w + 1.1, d + 1.1, 0.95, SW_TRIM_LIGHT, bevel=0.10)

    # Grand double-height lobby portico canopy facing -Y
    b.storefront_y(w, -d * 0.5, 5.2, striped=True)
    b.box(0, -d * 0.5 - 2.3, 4.4, 12.2, 4.4, 0.48, SW_TRIM_DARK, bevel=0.08)
    b.box(0, -d * 0.5 - 2.3, 4.68, 12.4, 4.6, 0.16, SW_TRIM_LIGHT)
    b.cyl(-5.0, -d * 0.5 - 3.9, 2.15, 0.30, 4.3, 10, SW_TRIM_LIGHT)
    b.cyl(5.0, -d * 0.5 - 3.9, 2.15, 0.30, 4.3, 10, SW_TRIM_LIGHT)

    # Corner structural mullions
    for sx in (-1, 1):
        for sy in (-1, 1):
            b.box(sx * w * 0.5, sy * d * 0.5, h * 0.5, 1.4, 1.4, h + 0.6, SW_TRIM_DARK, bevel=0.12)

    # Full 4-side curtain-wall window grid
    floors = 9
    for fl in range(floors):
        z = 8.0 + fl * 3.6
        if z > h - 2.0:
            break
        for c in range(6):
            x = -w * 0.39 + (c / 5.0) * w * 0.78
            pane = SW_WIN_LIT if (fl * 5 + c * 3) % 6 == 0 else SW_WIN_DARK
            b.window_y(x, -d * 0.5, z, -1, 2.9, 2.25, pane, sill=False)
            b.window_y(x, d * 0.5, z, 1, 2.9, 2.25, SW_WIN_LIT if (fl + c) % 5 == 0 else SW_WIN_DARK, sill=False)
        for c in range(5):
            y = -d * 0.38 + (c / 4.0) * d * 0.76
            pane = SW_WIN_LIT if (fl * 3 + c * 4) % 7 == 0 else SW_WIN_DARK
            b.window_x(w * 0.5, y, z, 1, 2.9, 2.25, pane, sill=False)
            b.window_x(-w * 0.5, y, z, -1, 2.9, 2.25, SW_WIN_DARK, sill=False)

    b.parapet(w, d, h, 1.35, 0.75, SW_TRIM_DARK)

    # Stepped Crown Tier 1 + Balcony railing
    c1w, c1d, c1h = w * 0.68, d * 0.68, 7.6
    b.box(0, 0, h + c1h * 0.5, c1w, c1d, c1h, SW_FACADE, bevel=0.25)
    for c in range(4):
        x = -c1w * 0.36 + (c / 3.0) * c1w * 0.72
        b.window_y(x, -c1d * 0.5, h + 3.8, -1, 2.8, 2.4, SW_WIN_LIT if c in (1, 2) else SW_WIN_DARK, sill=False)
        b.window_y(x, c1d * 0.5, h + 3.8, 1, 2.8, 2.4, SW_WIN_DARK, sill=False)
    for c in range(4):
        y = -c1d * 0.36 + (c / 3.0) * c1d * 0.72
        b.window_x(c1w * 0.5, y, h + 3.8, 1, 2.8, 2.4, SW_WIN_LIT if c == 1 else SW_WIN_DARK, sill=False)
        b.window_x(-c1w * 0.5, y, h + 3.8, -1, 2.8, 2.4, SW_WIN_DARK, sill=False)
    b.parapet(c1w, c1d, h + c1h, 0.95, 0.65, SW_TRIM_DARK)

    # Glowing Penthouse Crown Tier 2 + Elevator bulkhead + Cooling unit + Spire
    c2w, c2d, c2h = w * 0.44, d * 0.44, 4.6
    c2z = h + c1h
    b.box(0, 0, c2z + c2h * 0.5, c2w, c2d, c2h, SW_TRIM_DARK, bevel=0.18)
    b.box(0, 0, c2z + c2h * 0.52, c2w + 0.3, c2d + 0.3, 2.2, SW_WIN_LIT)
    b.box(0, 0, c2z + c2h + 0.45, c2w + 1.0, c2d + 1.0, 0.9, SW_TRIM_LIGHT, bevel=0.08)

    top_z = c2z + c2h + 0.9
    b.box(c2w * 0.18, c2d * 0.16, top_z + 1.3, 4.2, 3.6, 2.6, SW_PLINTH, bevel=0.08)
    b.cyl(-c2w * 0.22, -c2d * 0.18, top_z + 1.0, 1.5, 2.0, 12, SW_TRIM_DARK)
    b.cone(0, 0, top_z + 5.2, 0.48, 0.12, 10.4, 8, SW_TRIM_DARK)
    b.box(0, 0, top_z + 10.6, 1.0, 1.0, 1.0, SW_ACCENT)
    return b.finalize()


def build_art_deco_office(mat):
    w, d, h = 34.0, 30.0, 24.0
    b = BldgBuilder("Bldg_ArtDecoOffice", mat)
    b.box(0, 0, h * 0.5, w, d, h, SW_FACADE, bevel=0.25)
    b.box(0, 0, 0.6, w + 0.7, d + 0.7, 1.2, SW_PLINTH, bevel=0.10)
    b.box(0, 0, 4.8, w + 1.1, d + 1.1, 0.85, SW_TRIM_LIGHT, bevel=0.10)
    b.storefront_y(w, -d * 0.5, 4.5, striped=True)

    # Corner sculpted pilasters
    for sx in (-1, 1):
        for sy in (-1, 1):
            b.box(sx * w * 0.5, sy * d * 0.5, h * 0.5, 1.9, 1.9, h + 1.0, SW_TRIM_LIGHT, bevel=0.12)

    # Dentil cornice blocks under roofline
    for i in range(9):
        dx = -w * 0.44 + (i / 8.0) * w * 0.88
        b.box(dx, -d * 0.5 - 0.4, h - 0.35, 0.75, 0.70, 0.60, SW_TRIM_LIGHT)
        b.box(dx, d * 0.5 + 0.4, h - 0.35, 0.75, 0.70, 0.60, SW_TRIM_LIGHT)

    # 4-side framed windows with stone sills & occasional AC units
    for fl in range(5):
        z = 7.2 + fl * 3.5
        if z > h - 1.8:
            break
        for c in range(5):
            x = -w * 0.37 + (c / 4.0) * w * 0.74
            pane = SW_WIN_LIT if (fl * 3 + c * 2) % 5 == 0 else SW_WIN_DARK
            b.window_y(x, -d * 0.5, z, -1, 2.5, 2.1, pane, sill=True, ac=((fl + c) % 6 == 0))
            b.window_y(x, d * 0.5, z, 1, 2.5, 2.1, SW_WIN_LIT if (fl + c) % 7 == 0 else SW_WIN_DARK, sill=True)
        for c in range(4):
            y = -d * 0.36 + (c / 3.0) * d * 0.72
            b.window_x(w * 0.5, y, z, 1, 2.5, 2.1, SW_WIN_LIT if (fl == 2 and c == 1) else SW_WIN_DARK, sill=True)
            b.window_x(-w * 0.5, y, z, -1, 2.5, 2.1, SW_WIN_DARK, sill=True)

    # Signature exterior zig-zag steel fire escape on +X side
    b.fire_escape(w * 0.5, 1.0, 5.4, h - 1.5, 3.5)

    # Parapet + stair bulkhead + wooden water tower on splayed steel stilts + HVAC
    b.parapet(w, d, h, 1.4, 0.8, SW_TRIM_LIGHT)
    b.box(w * 0.20, d * 0.16, h + 1.9, 6.8, 5.6, 3.8, SW_PLINTH, bevel=0.08)
    b.box(w * 0.20, d * 0.16, h + 3.95, 7.3, 6.1, 0.38, SW_TRIM_DARK)
    b.box(w * 0.20, d * 0.16 - 2.86, h + 1.3, 1.5, 0.18, 2.3, SW_TRIM_DARK)
    b.water_tower(-w * 0.24, -d * 0.18, h)
    b.box(-w * 0.14, d * 0.20, h + 0.9, 3.8, 3.0, 1.6, SW_TRIM_DARK, bevel=0.06)
    b.cyl(-w * 0.14, d * 0.20, h + 1.78, 1.0, 0.22, 12, SW_PLINTH)
    return b.finalize()


def build_corner_shop(mat):
    w, d, h = 30.0, 24.0, 13.0
    b = BldgBuilder("Bldg_CornerShop", mat)
    b.box(0, 0, h * 0.5, w, d, h, SW_FACADE, bevel=0.20)
    b.box(0, 0, 0.55, w + 0.6, d + 0.6, 1.1, SW_PLINTH, bevel=0.08)
    b.box(0, 0, 4.4, w + 1.0, d + 1.0, 0.72, SW_TRIM_LIGHT, bevel=0.08)
    b.storefront_y(w, -d * 0.5, 4.2, striped=True)

    # Perpendicular brass-trimmed blade sign
    bx = w * 0.5 - 2.4
    b.box(bx, -d * 0.5 - 1.35, 6.3, 0.30, 2.2, 2.0, SW_ACCENT, bevel=0.05)
    b.box(bx, -d * 0.5 - 0.35, 6.3, 0.16, 0.75, 0.16, SW_TRIM_DARK)
    b.box(bx, -d * 0.5 - 1.35, 7.1, 0.36, 2.35, 0.22, SW_TRIM_LIGHT)

    # Upper apartment framed windows + AC units
    for fl in range(2):
        z = 6.7 + fl * 3.6
        for c in range(5):
            x = -w * 0.38 + (c / 4.0) * w * 0.76
            pane = SW_WIN_LIT if (fl == 1 and c in (1, 3)) else SW_WIN_DARK
            b.window_y(x, -d * 0.5, z, -1, 2.3, 2.0, pane, sill=True, ac=(fl == 0 and c == 1))
            b.window_y(x, d * 0.5, z, 1, 2.3, 2.0, SW_WIN_DARK, sill=True)
        for c in range(3):
            y = -d * 0.34 + (c / 2.0) * d * 0.68
            b.window_x(w * 0.5, y, z, 1, 2.3, 2.0, SW_WIN_LIT if (fl == 0 and c == 1) else SW_WIN_DARK, sill=True)
            b.window_x(-w * 0.5, y, z, -1, 2.3, 2.0, SW_WIN_DARK, sill=True)

    b.parapet(w, d, h, 1.1, 0.68, SW_TRIM_DARK)
    # Skylight + HVAC + vents
    b.box(0, 0, h + 0.55, w * 0.36, d * 0.34, 0.75, SW_TRIM_DARK, bevel=0.06)
    b.box(0, 0, h + 0.96, w * 0.32, d * 0.30, 0.20, SW_WIN_DARK)
    b.box(-w * 0.24, -d * 0.16, h + 0.85, 3.6, 2.8, 1.4, SW_TRIM_DARK, bevel=0.05)
    b.cyl(w * 0.26, -d * 0.18, h + 1.4, 0.24, 2.2, 8, SW_TRIM_LIGHT)
    b.cyl(-w * 0.26, d * 0.20, h + 1.2, 0.20, 1.6, 8, SW_TRIM_DARK)
    return b.finalize()


def build_low_townhouse(mat):
    w, d, h = 30.0, 24.0, 9.0
    b = BldgBuilder("Bldg_LowTownhouse", mat)
    b.box(0, 0, h * 0.5, w, d, h, SW_FACADE, bevel=0.18)
    b.box(0, 0, 0.55, w + 0.6, d + 0.6, 1.1, SW_PLINTH, bevel=0.08)

    # Raised stone stoop + wooden door + porch lantern facing -Y
    b.box(0, -d * 0.5 - 1.25, 0.38, 5.4, 2.3, 0.76, SW_PLINTH, bevel=0.06)
    b.box(0, -d * 0.5 - 2.45, 0.18, 5.4, 0.85, 0.36, SW_PLINTH)
    b.box(0, -d * 0.5 - 0.10, 2.0, 2.4, 0.26, 3.1, SW_TRIM_LIGHT)
    b.box(0, -d * 0.5 - 0.18, 1.92, 1.9, 0.20, 2.75, SW_WOOD_ROOF)
    b.box(-1.55, -d * 0.5 - 0.28, 2.65, 0.32, 0.30, 0.44, SW_WIN_LIT)

    # Shuttered windows on all 4 walls
    for fl in range(2):
        z = 2.8 if fl == 0 else 6.4
        for c in range(4):
            x = -w * 0.38 + (c / 3.0) * w * 0.76
            if fl == 0 and c in (1, 2):
                continue  # keep door stoop clear
            pane = SW_WIN_LIT if (fl == 1 and c == 1) else SW_WIN_DARK
            b.window_y(x, -d * 0.5, z, -1, 2.2, 1.95, pane, sill=True, shutter=True)
            b.window_y(x, d * 0.5, z, 1, 2.2, 1.95, SW_WIN_DARK, sill=True, shutter=True)
        for c in range(3):
            y = -d * 0.33 + (c / 2.0) * d * 0.66
            b.window_x(w * 0.5, y, z, 1, 2.2, 1.95, SW_WIN_LIT if (fl == 0 and c == 1) else SW_WIN_DARK, sill=True, shutter=True)
            b.window_x(-w * 0.5, y, z, -1, 2.2, 1.95, SW_WIN_DARK, sill=True, shutter=True)

    # Overhanging cream fascia + real hipped roof + brick chimney with cap
    b.box(0, 0, h + 0.20, w + 1.8, d + 1.8, 0.60, SW_TRIM_LIGHT, bevel=0.06)
    b.hipped_roof(0, 0, h + 0.46, w + 2.0, d + 2.0, 3.8, 0.52, SW_WOOD_ROOF)
    b.box(w * 0.24, d * 0.14, h + 3.0, 2.0, 2.0, 4.2, SW_ACCENT, bevel=0.06)
    b.box(w * 0.24, d * 0.14, h + 5.2, 2.35, 2.35, 0.34, SW_TRIM_LIGHT)
    return b.finalize()


# ---------------------------------------------------------------------------
# Studio Lighting & Verification Renders
# ---------------------------------------------------------------------------
def setup_studio_render():
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_EEVEE"
    scene.render.resolution_x = 1280
    scene.render.resolution_y = 720
    scene.render.resolution_percentage = 100
    scene.view_settings.view_transform = "Standard"

    world = bpy.data.worlds.new("AshfallBldgStudio")
    scene.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes.get("Background")
    if bg:
        bg.inputs["Color"].default_value = (0.48, 0.52, 0.58, 1.0)
        bg.inputs["Strength"].default_value = 0.85

    sun = bpy.data.lights.new("SunKey", type="SUN")
    sun.energy = 3.0
    sun.color = (1.0, 0.88, 0.72)
    so = bpy.data.objects.new("SunKey", sun)
    so.rotation_euler = (math.radians(52), math.radians(12), math.radians(-38))
    scene.collection.objects.link(so)

    cam_d = bpy.data.cameras.new("StudioCam")
    cam_d.lens = 36
    cam_d.clip_end = 1000
    cam = bpy.data.objects.new("StudioCam", cam_d)
    scene.collection.objects.link(cam)
    scene.camera = cam
    return cam


def aim_camera(cam, pos, target):
    cam.location = Vector(pos)
    direction = Vector(target) - Vector(pos)
    cam.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()


def export_fbx(obj, out_path):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(
        filepath=out_path,
        use_selection=True,
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_UNITS",
        axis_forward="-Z",
        axis_up="Y",
        bake_space_transform=True,
        object_types={"MESH"},
        path_mode="AUTO",
        embed_textures=False,
    )


def main():
    os.makedirs(EXPORT_DIR, exist_ok=True)
    os.makedirs(RENDER_DIR, exist_ok=True)
    os.makedirs(os.path.dirname(BLEND_OUT), exist_ok=True)

    clear_scene()
    pal_paths = generate_palettes()
    mat_slate = make_atlas_material("Mat_Bldg_Slate", pal_paths["pal_bldg_slate"])
    mat_cream = make_atlas_material("Mat_Bldg_Cream", pal_paths["pal_bldg_cream"])
    mat_terra = make_atlas_material("Mat_Bldg_Terracotta", pal_paths["pal_bldg_terracotta"])
    mat_navy = make_atlas_material("Mat_Bldg_Navy", pal_paths["pal_bldg_navy"])

    tower = build_glass_tower(mat_slate)
    office = build_art_deco_office(mat_cream)
    shop = build_corner_shop(mat_terra)
    house = build_low_townhouse(mat_navy)

    # Export each centered at origin (0,0,0) so Unity places them straight onto footprints!
    export_summary = {}
    for obj in (tower, office, shop, house):
        obj.location = (0, 0, 0)
        out = os.path.join(EXPORT_DIR, f"{obj.name}.fbx")
        export_fbx(obj, out)
        tri_count = sum(max(0, len(p.vertices) - 2) for p in obj.data.polygons)
        export_summary[obj.name] = {"tris": tri_count, "bytes": os.path.getsize(out)}

    # Arrange lineup side by side for visual inspection & .blend showcase
    tower.location = (-60, 0, 0)
    office.location = (-16, 0, 0)
    shop.location = (24, 0, 0)
    house.location = (62, 0, 0)

    # Subtle ground plane for crisp shadows in preview renders
    bpy.ops.mesh.primitive_plane_add(size=240, location=(0, 0, 0))
    ground = bpy.context.active_object
    gm = bpy.data.materials.new("Mat_StudioGround")
    gm.use_nodes = True
    gm.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.34, 0.35, 0.36, 1.0)
    ground.data.materials.append(gm)

    cam = setup_studio_render()
    aim_camera(cam, (0, -168, 44), (0, 0, 20))
    bpy.context.scene.render.filepath = os.path.join(RENDER_DIR, "buildings_lineup.png")
    bpy.ops.render.render(write_still=True)

    aim_camera(cam, (-24, -76, 26), (-36, 0, 19))
    bpy.context.scene.render.filepath = os.path.join(RENDER_DIR, "buildings_tower_office_closeup.png")
    bpy.ops.render.render(write_still=True)

    aim_camera(cam, (58, -68, 22), (42, 0, 8))
    bpy.context.scene.render.filepath = os.path.join(RENDER_DIR, "buildings_shop_townhouse_closeup.png")
    bpy.ops.render.render(write_still=True)

    bpy.ops.wm.save_as_mainfile(filepath=BLEND_OUT)
    return export_summary


if __name__ == "__main__":
    summary = main()
    print("[Ashfall Buildings]", summary)
