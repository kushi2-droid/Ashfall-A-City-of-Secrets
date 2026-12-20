#!/usr/bin/env python3
"""Export Blender orthographic pixel-crisp 4bpp sprite sheets for ASHFALL-GBA.

Usage (requires Blender 3.6+ installed locally):
    blender --background path/to/asset.blend --python tools/blender_export_ashfall.py -- \
        --mode vehicle --name veh_noir_sedan --size 64x32 --angles 8 --tilt 22

Modes:
    vehicle  : Renders N yaw angles around Z axis (default 8 -> 0, 45, ..., 315 deg).
    building : Renders 1 or 2 crisp 45-60 deg orthographic facade views.
    ped      : Renders 4-frame walk cycle along timeline frames 1..4.

Post-processes each PNG with Pillow:
  - Nearest-neighbor downscale to exact GBA sprite multiple (e.g. 64x32, 64x64, 16x32)
  - Hard alpha cutout (no anti-aliased fringe halos)
  - 15-color adaptive quantization + index 0 strictly transparent (4bpp grit-ready)
  - Outputs directly into assets/placeholders/ (or --out dir) for `make assets && make rom`.
"""
from __future__ import annotations

import argparse
import math
import sys
from pathlib import Path

try:
    import bpy  # type: ignore
except ImportError:
    bpy = None


def parse_args() -> argparse.Namespace:
    argv = sys.argv
    if "--" in argv:
        argv = argv[argv.index("--") + 1 :]
    else:
        argv = []
    p = argparse.ArgumentParser(description="ASHFALL Blender -> GBA 4bpp sprite exporter")
    p.add_argument("--mode", choices=["vehicle", "building", "ped"], required=True)
    p.add_argument("--name", required=True, help="Output base name, e.g. veh_noir_sedan")
    p.add_argument("--size", default="64x32", help="GBA sprite WxH (e.g. 64x32, 64x64, 32x64, 16x32)")
    p.add_argument("--angles", type=int, default=8, help="Yaw angles for vehicle mode")
    p.add_argument("--tilt", type=float, default=20.0, help="Camera elevation angle in degrees (buildings: 45-60)")
    p.add_argument("--out", default="assets/placeholders", help="Output directory")
    return p.parse_args(argv)


def quantize_4bpp_indexed(png_path: Path, target_w: int, target_h: int) -> None:
    """Hard alpha threshold + 15-color palette quantization with index 0 transparent."""
    from PIL import Image

    im = Image.open(png_path).convert("RGBA")
    if im.size != (target_w, target_h):
        im = im.resize((target_w, target_h), Image.Resampling.NEAREST)

    alpha = im.split()[3]
    mask = alpha.point(lambda a: 255 if a >= 128 else 0)
    rgb = im.convert("RGB")
    q = rgb.quantize(colors=15, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.BAYER)
    q_pal = q.getpalette() or []
    # Shift all quantized indices up by +1 so index 0 is strictly transparent
    out_pal = [0, 0, 0] + q_pal[: 15 * 3]
    while len(out_pal) < 256 * 3:
        out_pal.append(0)

    out = Image.new("P", (target_w, target_h), 0)
    out.putpalette(out_pal)
    src_px = q.load()
    msk_px = mask.load()
    dst_px = out.load()
    for y in range(target_h):
        for x in range(target_w):
            if msk_px[x, y] > 0:
                dst_px[x, y] = min(15, int(src_px[x, y]) + 1)
    out.save(png_path)


def setup_ortho_scene(scene, w: int, h: int, tilt_deg: float) -> object:
    scene.render.engine = "BLENDER_EEVEE_NEXT" if "BLENDER_EEVEE_NEXT" in [e.identifier for e in scene.render.bl_rna.properties["render"].fixed_type.properties["engine"].enum_items] else "BLENDER_EEVEE"
    scene.render.resolution_x = w * 2
    scene.render.resolution_y = h * 2
    scene.render.resolution_percentage = 100
    scene.render.film_transparent = True
    scene.render.filter_size = 0.01  # pixel-crisp nearest-edge feel
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"

    cam_obj = scene.camera
    if cam_obj is None:
        cam_data = bpy.data.cameras.new("ASHFALL_OrthoCam")
        cam_obj = bpy.data.objects.new("ASHFALL_OrthoCam", cam_data)
        scene.collection.objects.link(cam_obj)
        scene.camera = cam_obj

    cam_obj.data.type = "ORTHO"
    rig = bpy.data.objects.new("ASHFALL_CamRig", None)
    scene.collection.objects.link(rig)
    cam_obj.parent = rig
    tilt = math.radians(tilt_deg)
    dist = 12.0
    cam_obj.location = (0.0, -dist * math.cos(tilt), dist * math.sin(tilt))
    cam_obj.rotation_euler = (math.pi / 2.0 - tilt, 0.0, 0.0)
    return rig


def main() -> None:
    args = parse_args()
    w, h = [int(x) for x in args.size.lower().split("x", 1)]
    out_dir = Path(args.out)
    out_dir.mkdir(parents=True, exist_ok=True)

    if bpy is None:
        print("ERROR: Blender Python API (`bpy`) not found.")
        print("Install Blender 3.6+ and run:")
        print(f"  blender --background <model.blend> --python {__file__} -- --mode {args.mode} --name {args.name} --size {args.size}")
        sys.exit(2)

    scene = bpy.context.scene
    rig = setup_ortho_scene(scene, w, h, args.tilt)

    if args.mode == "vehicle":
        for i in range(args.angles):
            deg = int(round(i * (360.0 / args.angles)))
            rig.rotation_euler = (0.0, 0.0, math.radians(deg))
            out_png = out_dir / f"{args.name}_a{deg:03d}_{w}x{h}.png"
            scene.render.filepath = str(out_png)
            bpy.ops.render.render(write_still=True)
            quantize_4bpp_indexed(out_png, w, h)
            print("Exported", out_png)
    elif args.mode == "building":
        out_png = out_dir / f"{args.name}_{w}x{h}.png"
        rig.rotation_euler = (0.0, 0.0, math.radians(22.0))
        scene.render.filepath = str(out_png)
        bpy.ops.render.render(write_still=True)
        quantize_4bpp_indexed(out_png, w, h)
        print("Exported", out_png)
    elif args.mode == "ped":
        for frame in range(1, 5):
            scene.frame_set(frame)
            out_png = out_dir / f"{args.name}_f{frame}_{w}x{h}.png"
            scene.render.filepath = str(out_png)
            bpy.ops.render.render(write_still=True)
            quantize_4bpp_indexed(out_png, w, h)
            print("Exported", out_png)


if __name__ == "__main__":
    main()
