"""
Ashfall Milestone 13 - Custom Blender Street-Infill Prop Kit (Blender 5.3)

Generates 5 lightweight stylized low-poly props sharing ONE 64x16 palette atlas:
- Prop_TeaStall.fbx    (striped awning chai/tea stall, counter, cups/kettle shelf, stools, warm bulbs)
- Prop_Garage.fbx      (compact neighborhood garage/workshop with roll-up door, side awning, roof vent)
- Prop_MiniShop.fbx    (corner kiosk/mini-shop with glowing showcase window, striped awning, AC unit)
- Prop_TreeCluster.fbx (multi-puff low-poly coastal tree with tapered trunk & stone/grass ring)
- Prop_StreetLamp.fbx  (sleek curved noir streetlamp with warm glowing lantern hood)

Saves master .blend to art/source/ashfall_infill_props.blend
and preview render to art/renders/infill_props_lineup.png.
Safe inside Blender Lab MCP (never calls read_factory_settings()).
"""

import math
import os
import struct
import zlib

import bpy
import bmesh
from mathutils import Euler, Matrix, Vector

REPO_ROOT = os.path.abspath(r"C:\Users\krushi\Downloads\ASHFALL")
BLEND_OUT = os.path.join(REPO_ROOT, "art", "source", "ashfall_infill_props.blend")
RENDER_DIR = os.path.join(REPO_ROOT, "art", "renders")
EXPORT_DIR = os.path.join(REPO_ROOT, "Assets", "_Ashfall", "Art", "Props")
TEX_DIR = os.path.join(EXPORT_DIR, "Textures")

# 8-swatch horizontal atlas
SW_WALL = 0      # warm cream plaster
SW_STEEL = 1     # dark steel / shutters / pole
SW_WOOD = 2      # warm timber counter / trunk / stools
SW_AWNING_A = 3  # coastal teal awning / roof trim
SW_AWNING_B = 4  # terracotta / saffron chai accent
SW_FOLIAGE = 5   # lush low-poly leaf green
SW_GLASS = 6     # cool shop window glass
SW_GLOW = 7      # warm lantern / lit shop glow

SWATCHES = [
    (216, 206, 188),
    (52, 58, 68),
    (124, 84, 52),
    (46, 128, 120),
    (194, 86, 52),
    (58, 118, 56),
    (54, 82, 108),
    (255, 226, 148),
]


def write_png_rgba(path, w, h, pixels):
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    raw = bytearray()
    for y in range(h):
        raw.append(0)
        for x in range(w):
            raw.extend(pixels[y * w + x])
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", ihdr))
        f.write(chunk(b"IDAT", zlib.compress(bytes(raw), 9)))
        f.write(chunk(b"IEND", b""))


def make_palette_png():
    os.makedirs(TEX_DIR, exist_ok=True)
    w, h = 64, 16
    pixels = []
    for _y in range(h):
        for x in range(w):
            idx = min(7, (x * 8) // w)
            r, g, b = SWATCHES[idx]
            pixels.append((r, g, b, 255))
    out = os.path.join(TEX_DIR, "pal_infill_props.png")
    write_png_rgba(out, w, h, pixels)
    return out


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


def make_material(tex_path):
    mat = bpy.data.materials.new("Mat_InfillProps")
    mat.use_nodes = True
    nt = mat.node_tree
    nt.nodes.clear()
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    bsdf = nt.nodes.new("ShaderNodeBsdfPrincipled")
    bsdf.inputs["Roughness"].default_value = 0.72
    tex = nt.nodes.new("ShaderNodeTexImage")
    img = bpy.data.images.load(tex_path, check_existing=True)
    img.pack()
    tex.image = img
    tex.interpolation = "Closest"
    nt.links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
    nt.links.new(bsdf.outputs["BSDF"], out.inputs["Surface"])
    return mat


class PropBuilder:
    def __init__(self, name, mat):
        self.name = name
        self.mat = mat
        self.bm = bmesh.new()
        self.uv = self.bm.loops.layers.uv.new("UVMap")

    def _uv(self, faces, sw):
        u = (sw + 0.5) / 8.0
        for f in faces:
            for l in f.loops:
                l[self.uv].uv = (u, 0.5)

    def box(self, cx, cy, cz, sx, sy, sz, sw, rot=(0, 0, 0), bevel=0.0):
        mat = Matrix.Translation((cx, cy, cz)) @ Euler(rot, "XYZ").to_matrix().to_4x4() @ Matrix.Diagonal((sx, sy, sz, 1.0))
        ret = bmesh.ops.create_cube(self.bm, size=1.0, matrix=mat)
        verts = [v for v in ret["verts"] if v.is_valid]
        faces = list({f for v in verts for f in v.link_faces})
        if bevel > 0.0:
            edges = list({e for v in verts for e in v.link_edges})
            bret = bmesh.ops.bevel(self.bm, geom=edges, offset=bevel, segments=1, affect="EDGES", clamp_overlap=True)
            faces = list(set(faces) | set(bret.get("faces", [])))
        self._uv([f for f in faces if f.is_valid], sw)

    def cyl(self, cx, cy, cz, r1, r2, h, segs, sw, rot=(0, 0, 0)):
        mat = Matrix.Translation((cx, cy, cz)) @ Euler(rot, "XYZ").to_matrix().to_4x4()
        ret = bmesh.ops.create_cone(self.bm, cap_ends=True, cap_tris=False, segments=segs, radius1=r1, radius2=r2, depth=h, matrix=mat)
        verts = [v for v in ret["verts"] if v.is_valid]
        self._uv(list({f for v in verts for f in v.link_faces if f.is_valid}), sw)

    def icosphere(self, cx, cy, cz, r, sw, sx=1.0, sy=1.0, sz=1.0):
        mat = Matrix.Translation((cx, cy, cz)) @ Matrix.Diagonal((sx, sy, sz, 1.0))
        ret = bmesh.ops.create_icosphere(self.bm, subdivisions=1, radius=r, matrix=mat)
        verts = [v for v in ret["verts"] if v.is_valid]
        self._uv(list({f for v in verts for f in v.link_faces if f.is_valid}), sw)

    def finish(self):
        bmesh.ops.recalc_face_normals(self.bm, faces=self.bm.faces)
        mesh = bpy.data.meshes.new(self.name + "_Mesh")
        self.bm.to_mesh(mesh)
        self.bm.free()
        obj = bpy.data.objects.new(self.name, mesh)
        obj.data.materials.append(self.mat)
        bpy.context.scene.collection.objects.link(obj)
        return obj


def build_tea_stall(mat):
    p = PropBuilder("Prop_TeaStall", mat)
    # Compact raised timber deck + counter + backwall
    p.box(0, 0, 0.14, 5.2, 3.8, 0.28, SW_STEEL)
    p.box(0, 1.35, 1.55, 4.8, 0.32, 2.8, SW_WALL)
    p.box(0, -0.55, 0.72, 4.6, 0.95, 1.12, SW_WOOD, bevel=0.05)
    p.box(0, -0.58, 1.32, 4.8, 1.12, 0.12, SW_WALL)
    # Corner bamboo/steel canopy posts
    for sx in (-2.25, 2.25):
        for sy in (-1.35, 1.35):
            p.cyl(sx, sy, 1.75, 0.09, 0.09, 3.1, 6, SW_STEEL)
    # Sloped striped tea-stall awning facing -Y
    for i in range(7):
        sw = SW_AWNING_B if i % 2 == 0 else SW_WALL
        sx = -2.28 + i * 0.76
        p.box(sx, -0.15, 3.25, 0.72, 4.2, 0.16, sw, rot=(math.radians(11), 0, 0))
    # Back kettle shelf + brass/cream kettle + tiny tea cups on counter + warm hanging bulbs
    p.box(0, 1.10, 2.05, 3.6, 0.38, 0.10, SW_WOOD)
    p.cyl(-0.8, -0.55, 1.62, 0.22, 0.18, 0.46, 8, SW_STEEL)
    p.cyl(0.4, -0.55, 1.48, 0.10, 0.10, 0.20, 6, SW_WALL)
    p.cyl(0.75, -0.55, 1.48, 0.10, 0.10, 0.20, 6, SW_WALL)
    p.box(-1.2, -1.35, 2.85, 0.26, 0.26, 0.28, SW_GLOW)
    p.box(1.2, -1.35, 2.85, 0.26, 0.26, 0.28, SW_GLOW)
    # 2 low wooden customer stools out front
    for sx in (-1.1, 1.1):
        p.cyl(sx, -1.95, 0.28, 0.18, 0.14, 0.56, 6, SW_STEEL)
        p.cyl(sx, -1.95, 0.58, 0.30, 0.30, 0.10, 8, SW_WOOD)
    return p.finish()


def build_garage(mat):
    p = PropBuilder("Prop_Garage", mat)
    w, d, h = 8.4, 7.6, 4.6
    p.box(0, 0, h * 0.5, w, d, h, SW_WALL, bevel=0.10)
    p.box(0, 0, 0.35, w + 0.35, d + 0.35, 0.7, SW_STEEL)
    # Sloped corrugated metal roof overhang + parapet edge
    p.box(0, 0, h + 0.22, w + 0.9, d + 0.9, 0.36, SW_STEEL, rot=(math.radians(4), 0, 0))
    # Corrugated steel roll-up bay door facing -Y (ribbed slats!)
    p.box(0, -d * 0.5 - 0.08, 1.9, 5.4, 0.22, 3.3, SW_STEEL)
    for k in range(5):
        p.box(0, -d * 0.5 - 0.20, 0.75 + k * 0.55, 5.1, 0.08, 0.16, SW_AWNING_A)
    # Header sign band & side service door + warm lamp above bay
    p.box(0, -d * 0.5 - 0.18, 3.85, 6.2, 0.16, 0.55, SW_AWNING_B)
    p.box(0, -d * 0.5 - 0.30, 4.22, 0.55, 0.32, 0.26, SW_GLOW)
    p.box(w * 0.5 + 0.08, 0.8, 1.25, 0.16, 1.3, 2.3, SW_WOOD)
    p.cyl(-2.2, 1.8, h + 0.95, 0.34, 0.34, 1.3, 8, SW_STEEL)
    return p.finish()


def build_mini_shop(mat):
    p = PropBuilder("Prop_MiniShop", mat)
    w, d, h = 7.4, 6.2, 5.2
    p.box(0, 0, h * 0.5, w, d, h, SW_WALL, bevel=0.10)
    p.box(0, 0, 0.35, w + 0.35, d + 0.35, 0.7, SW_STEEL)
    p.box(0, 0, h + 0.25, w + 0.65, d + 0.65, 0.50, SW_STEEL, bevel=0.06)
    # Glowing display glass bay & wood door facing -Y
    p.box(-1.1, -d * 0.5 - 0.10, 1.95, 3.6, 0.18, 2.2, SW_STEEL)
    p.box(-1.1, -d * 0.5 - 0.19, 1.95, 3.25, 0.08, 1.9, SW_GLOW)
    p.box(2.0, -d * 0.5 - 0.10, 1.45, 1.4, 0.18, 2.5, SW_WOOD)
    # Striped teal/cream awning
    for i in range(7):
        sw = SW_AWNING_A if i % 2 == 0 else SW_WALL
        sx = -3.0 + i * 1.0
        p.box(sx, -d * 0.5 - 0.95, 3.35, 0.94, 2.0, 0.18, sw, rot=(math.radians(15), 0, 0))
    # Fascia sign band + blade sign + rooftop AC box
    p.box(0, -d * 0.5 - 0.18, 4.45, 6.2, 0.18, 0.85, SW_AWNING_B)
    p.box(w * 0.5 + 0.72, -1.2, 4.1, 1.25, 0.20, 1.15, SW_AWNING_A)
    p.box(1.5, 0.9, h + 0.9, 1.8, 1.4, 0.9, SW_STEEL)
    return p.finish()


def build_tree_cluster(mat):
    p = PropBuilder("Prop_TreeCluster", mat)
    # Low stone curb ring + tapered trunk + organic 4-puff low-poly canopy
    p.cyl(0, 0, 0.16, 1.25, 1.15, 0.32, 8, SW_STEEL)
    p.cyl(0, 0, 2.1, 0.42, 0.24, 4.2, 7, SW_WOOD)
    p.icosphere(0, 0, 4.9, 2.15, SW_FOLIAGE, sx=1.05, sy=1.05, sz=0.92)
    p.icosphere(1.35, 0.45, 4.25, 1.45, SW_FOLIAGE)
    p.icosphere(-1.25, -0.55, 4.35, 1.38, SW_FOLIAGE)
    p.icosphere(0.25, -1.15, 5.45, 1.30, SW_FOLIAGE)
    return p.finish()


def build_street_lamp(mat):
    p = PropBuilder("Prop_StreetLamp", mat)
    p.cyl(0, 0, 0.35, 0.32, 0.22, 0.7, 8, SW_STEEL)
    p.cyl(0, 0, 3.6, 0.14, 0.10, 6.5, 8, SW_STEEL)
    # Horizontal curved cantilever arm + glowing lantern head
    p.box(0, -0.85, 6.85, 0.14, 1.8, 0.14, SW_STEEL, rot=(math.radians(-10), 0, 0))
    p.box(0, -1.65, 6.95, 0.72, 0.96, 0.20, SW_STEEL)
    p.box(0, -1.65, 6.72, 0.56, 0.78, 0.34, SW_GLOW)
    return p.finish()


def export_fbx(obj, path):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(
        filepath=path,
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
    tex = make_palette_png()
    mat = make_material(tex)

    props = [
        build_tea_stall(mat),
        build_garage(mat),
        build_mini_shop(mat),
        build_tree_cluster(mat),
        build_street_lamp(mat),
    ]

    summary = {}
    for obj in props:
        obj.location = (0, 0, 0)
        out = os.path.join(EXPORT_DIR, f"{obj.name}.fbx")
        export_fbx(obj, out)
        tris = sum(max(0, len(poly.vertices) - 2) for poly in obj.data.polygons)
        summary[obj.name] = {"tris": tris, "bytes": os.path.getsize(out)}

    # Line up cleanly for preview render
    offsets = [-15, -6, 4, 13, 21]
    for obj, x in zip(props, offsets):
        obj.location = (x, 0, 0)

    bpy.ops.mesh.primitive_plane_add(size=80, location=(2, 0, 0))
    g = bpy.context.active_object
    gm = bpy.data.materials.new("StudioGround")
    gm.use_nodes = True
    gm.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.34, 0.35, 0.36, 1.0)
    g.data.materials.append(gm)

    scene = bpy.context.scene
    scene.render.engine = "BLENDER_EEVEE"
    scene.render.resolution_x = 1280
    scene.render.resolution_y = 720
    scene.view_settings.view_transform = "Standard"
    world = bpy.data.worlds.new("PropStudio")
    scene.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs["Color"].default_value = (0.48, 0.52, 0.58, 1.0)

    sun = bpy.data.lights.new("Sun", type="SUN")
    sun.energy = 3.0
    sun.color = (1.0, 0.88, 0.72)
    so = bpy.data.objects.new("Sun", sun)
    so.rotation_euler = (math.radians(52), 0, math.radians(-38))
    scene.collection.objects.link(so)

    cam_d = bpy.data.cameras.new("Cam")
    cam_d.lens = 38
    cam = bpy.data.objects.new("Cam", cam_d)
    scene.collection.objects.link(cam)
    scene.camera = cam
    cam.location = Vector((2, -32, 9.5))
    cam.rotation_euler = (Vector((2, 0, 2.8)) - cam.location).to_track_quat("-Z", "Y").to_euler()
    scene.render.filepath = os.path.join(RENDER_DIR, "infill_props_lineup.png")
    bpy.ops.render.render(write_still=True)

    bpy.ops.wm.save_as_mainfile(filepath=BLEND_OUT)
    return summary


if __name__ == "__main__":
    print("[Ashfall Infill Props]", main())
