# ASHFALL: visual style reference

Two reference screenshots (a behind-the-car racing view and a city-driving view) are kept in `assets/reference/`.
They are for STUDYING THE LOOK ONLY. Never convert, trace, copy or include them in the ROM. All ASHFALL art must be
original (our own Blender renders or generated placeholders).

## What the references show (our target)

1. Pre-rendered 3D look: scenery and vehicles look like small 3D renders, not hand-drawn pixel art.
2. Heavy dithering: gradients (sky, road, shadows) use ordered or noise dithering on a limited palette.
3. Painted sky: a bright gradient sky with soft clouds, a sun glow near the horizon. It is a separate background
   layer that scrolls only slightly when the camera turns.
4. Skyline strip: a row of buildings sits on the horizon, painted into the same background layer as the sky.
5. Perspective ground: a road that narrows toward the horizon with lane markings, a kerb, and a grass or pavement
   strip. The ground texture is noisy and low contrast so the dithering hides the pixel stretch.
6. Scaled objects: trees, lamp posts and buildings are billboards that grow as the player approaches.
7. Vehicle: the player's car is a pre-rendered sprite seen from behind and slightly above, with a dark shadow
   under it. Use several turn frames (straight, left, right) instead of true rotation.
8. HUD: a progress or health bar at the top, a round speed gauge, and a circular minimap with the player arrow.
   Keep the HUD small so it does not cover the road.
9. Colour: warm sky (cyan to yellow), grey road, pastel buildings, saturated vehicle colour. Limit to 256 colours
   per image, and share palettes where possible.

## What ASHFALL must do differently

- Setting is a rainy, moody noir city, so the sky and palette are darker and cooler than the references.
- Nine districts, each with its own tile group, billboard set and skyline. See docs/CITY_GEOGRAPHY.md.
- Interiors and investigation scenes keep the flat layered look and do not use the perspective ground.

## Size note

Photographic detail at 8bpp costs ROM. Estimate the size per scene before committing to a look, and compare it
with the project's ROM size target.
