# Ashfall: A City of Secrets

A **20-chapter stylized low-poly detective action-adventure** built in **Unity (C#, Universal Render Pipeline)** targeting **WebGL first**, with custom regenerable **Blender** characters and animations.

Investigate linked crimes across **Ashfall**, a coastal city with nine districts, an enterable cafe, patrolling citizens, drivable vehicles, and a mystery where justice can be bent.

> **Note:** The earlier GBA / C99 / devkitARM prototype is retired and preserved in git history (`v0.1`, `v0.2`). Active development is on Unity 6 (URP) + Blender + WebGL.

---

## Current Status — Milestone 13 Complete ✅

| # | Milestone | Status |
|---|---|---|
| 1 | City layout: 9 coastal districts from `docs/ashfall_map.png` | Done |
| 2 | Playable Arjun + high-angled follow camera | Done |
| 3 | Downtown roundabout plaza, avenues, crosswalks | Done |
| 4 | Downtown buildings & enterable Cafe (all 28 redesigned) | Done |
| 5 | Patrolling NPCs (plaza, crosswalks, Cafe staff) | Done |
| 6 | Drivable Sedan & Street Motorcycle with collisions | Done |
| 7 | Custom Blender low-poly characters & baked animations | Done |
| 8 | Chapter 1 playable (*The Last Cup* — start to "Gotcha.") | Done |
| 9 | Full 9-district city map, connecting roads & Downtown skyline polish | Done |
| 10 | Coastal dusk atmosphere, ambient traffic, street props, driving cam, radar minimap & outer district upgrades | Done |
| 11 | Procedural building detail factory & Cafe exterior polish | Done |
| 12 | Custom Blender 5.3 building FBX kit (28 instances = 28 draw calls, 4 palette atlases) | Done |
| 13 | **Blender infill prop kit: tea stalls, garages, mini-shops, trees & curved streetlamps** | **Done** |
| 14 | Chapter 2 & outer district Blender assets / interiors | Next |

---

## Screenshots

### Blender Character Lineup & Animations
All characters share a single 22-bone armature (`Ashfall_Rig`, 1.80 m tall, Z-up → Y-up `+Z` forward in Unity) with 4 isolated animation clips (`Idle`, `Walk`, `Sprint`, `RideMoto`) and tiny `64×16` point-filtered palette atlases (**1 draw call per character, ~3.9 KB total textures**).

![Blender Character Lineup](art/renders/characters_lineup.png)

| Walk Pose | Athletic Sprint Pose | Motorcycle Ride Pose |
|---|---|---|
| ![Walk](art/renders/characters_walk_pose.png) | ![Sprint](art/renders/characters_sprint_pose.png) | ![RideMoto](art/renders/characters_ridemoto_pose.png) |

### In-Engine Unity 6 (URP) — Milestone 7
| Follow Camera (`15.5 m`) | Cafe Cutaway (`12.5 m`) |
|---|---|
| ![Plaza Follow Cam](docs/screenshots/m7_plaza_walk.png) | ![Cafe Cutaway](docs/screenshots/m7_cafe_staff.png) |

| Arjun Close-Up | Motorcycle Rider Alignment |
|---|---|
| ![Arjun Close-Up](docs/screenshots/m7_arjun_closeup.png) | ![Motorcycle Rider](docs/screenshots/m7_moto_side.png) |

### Chapter 1 — *The Last Cup* (Unity 6 URP)
| All 7 Cafe Inspection Areas & Props | Inside Cafe Cutaway (`12.5 m`) |
|---|---|
| ![Chapter 1 Overview](docs/screenshots/m8_cafe_all7_overview.png) | ![Chapter 1 Hotspots](docs/screenshots/m8_cafe_hotspots.png) |

### Full 9-District City Map & Redesigned Downtown (Milestone 9)
All 28 Downtown buildings redesigned across 4 stylized low-poly archetypes (`GlassTower`, `ArtDecoOffice`, `CornerShop`, `LowTownhouse`), paired with a tiered roundabout fountain, rounded multi-puff plaza trees, warm streetlamps, grounded steel-posted Cafe awning & fascia sign, muted coastal district palettes, 9 canon-locked connecting roads, and framed twin-post exit signposts.

| Downtown Skyline (All 28 Buildings) | Roundabout Fountain & Plaza Street View |
|---|---|
| ![Downtown Skyline](docs/screenshots/m9_downtown_skyline.png) | ![Plaza Street](docs/screenshots/m9_downtown_plaza_street.png) |

| Polished Enterable Cafe Exterior | Coastal Beach & Commercial Port T-Junction |
|---|---|
| ![Cafe Exterior](docs/screenshots/m9_downtown_cafe_exterior.png) | ![Port & Beach](docs/screenshots/m9_port_beach.png) |

| Live Full 9-District Top-Down Map (`M`) |
|---|
| ![Full City Map](docs/screenshots/m9_topdown_full_map.png) |

### Living Coastal Dusk City, Driving Polish & Outer District Pass (Milestone 10)
Procedural coastal twilight skybox & fog, 6 zero-GC kinematic AI traffic cars looping Downtown with obstacle yield & brake lights, 46 grounded street props (bus stops, benches, trash bins, bollards, kiosks, lamp glow pools), dynamic driving-follow camera with building-collision `SphereCast` avoidance & collision shake, zero-camera-pass bottom-left radar minimap with active Ch1 objective routing, and 216 detail meshes upgrading all 8 outer districts.

| Dusk Downtown Skyline | Driving Follow View & Roundabout Life |
|---|---|
| ![Dusk Skyline](docs/screenshots/m10_dusk_skyline.png) | ![Driving View](docs/screenshots/m10_driving_view.png) |

| Beach Pier, Lifeguard Tower & Cone Umbrellas | Industrial Factories, Gate Arch & Loading Apron |
|---|---|
| ![Beach Detail](docs/screenshots/m10_beach_detail.png) | ![Industrial Detail](docs/screenshots/m10_industrial_detail.png) |

| Old Ashfall Historic Square & Obelisk | Airport Terminal, Jet Bridges & Runway Lights |
|---|---|
| ![Old Ashfall](docs/screenshots/m10_old_ashfall.png) | ![Airport Detail](docs/screenshots/m10_airport_detail.png) |

### Detailed Sculpted Downtown Architecture (Milestone 11)
Built via `BuildingMeshFactory` (merges sculpted sub-meshes by material — **253 static meshes** total for all 28 buildings, faster than the earlier greybox): individual framed windows with sills, shutters & AC condenser units across all 4 facades, glass tower porticos, balcony railings & red-beacon spires, Art-Deco dentil cornices, zig-zag steel fire escapes & stilted wooden water towers, corner shop striped awnings & brass blade signs, townhouse hipped roofs & brick chimneys, and a red/cream striped-awning Cafe with sconces, chalkboard menu board, shutters & flowerbox.

| Glass Tower, Art-Deco Office, Fire Escape & Water Tower | Detailed Striped-Awning Cafe & Skyline |
|---|---|
| ![Tower & Office](docs/screenshots/m11_tower_office_closeup.png) | ![Cafe Detail](docs/screenshots/m11_cafe_closeup.png) |

| Townhouse Hipped Roof, Chimney, Shutters & Corner Shops |
|---|
| ![Townhouse & Shops](docs/screenshots/m11_townhouse_shops.png) |

### Custom Blender 5.3 Building Kit (Milestone 12)
Generated deterministically by [`art/scripts/build_buildings.py`](art/scripts/build_buildings.py) and imported via `AshfallBuildingAssetPipeline.cs`. All 28 Downtown buildings share 4 custom sculpted FBX archetypes (`278 KB` total) and 4 tiny `64×16` point-filtered palette atlases — **only 28 renderers total (1 draw call per building)**.

| Blender Building Lineup | Tower & Art-Deco Close-Up | Shops & Townhouse Close-Up |
|---|---|---|
| ![Blender Buildings Lineup](art/renders/buildings_lineup.png) | ![Blender Tower Close-Up](art/renders/buildings_tower_office_closeup.png) | ![Blender Shops Close-Up](art/renders/buildings_shop_townhouse_closeup.png) |

| In-Engine Unity — Dusk Skyline (28 Blender Instances) | In-Engine Unity — Driving View & Cafe |
|---|---|
| ![M12 Skyline](docs/screenshots/m12_blender_skyline.png) | ![M12 Driving](docs/screenshots/m12_blender_driving.png) |

| In-Engine Unity — Towers, Offices & Water Tanks | In-Engine Unity — Townhouse, Shutters & Shops |
|---|---|
| ![M12 Tower Office](docs/screenshots/m12_blender_tower_office.png) | ![M12 Townhouse](docs/screenshots/m12_blender_townhouse.png) |

### City Infill Props — Tea Stalls, Garages, Mini-Shops, Trees & Lamps (Milestone 13)
Generated in Blender 5.3 by [`art/scripts/build_infill_props.py`](art/scripts/build_infill_props.py) (`107 KB` total, **1 shared `64×16` palette atlas**) and placed across Downtown lots, Old Ashfall, Residential yards, and inter-district highway corridors via `CityInfillBuilder.cs` with strict mathematical road & Cafe-forecourt clearance.

| Blender Infill Prop Lineup | Downtown Corner Mini-Shop & Buildings |
|---|---|
| ![Infill Lineup](art/renders/infill_props_lineup.png) | ![Downtown Infill](docs/screenshots/m13_downtown_infill.png) |

| Filled Downtown Skyline | Old Ashfall Stalls, Garage & Trees | Inter-District Groves & Lamps |
|---|---|---|
| ![Filled Skyline](docs/screenshots/m13_skyline_filled.png) | ![Old Ashfall Filled](docs/screenshots/m13_old_ashfall_filled.png) | ![Highway Infill](docs/screenshots/m13_highway_infill.png) |

### City Layout Reference
![Ashfall City Map](docs/ashfall_map.png)

---

## Character Pipeline & Budgets

Generated deterministically by [`art/scripts/build_characters.py`](art/scripts/build_characters.py) (Blender 5.3+):

| Asset | Role | Triangles | FBX Size |
|---|---|---:|---:|
| `Char_DetectiveCoat.fbx` | Arjun & motorcycle rider | 1,752 | ~96 KB |
| `Char_CafeApron.fbx` | Barista (teal apron) & floor server (burgundy apron) | 1,628 | ~94 KB |
| `Char_CitizenJacket.fbx` | Casual plaza & crosswalk pedestrians | 1,464 | ~90 KB |
| `Char_CitizenCoat.fbx` | Tailored coat & scarf pedestrians | 1,452 | ~90 KB |
| `Anim_Idle.fbx` | 1.97 s looping idle breathing | — | ~229 KB |
| `Anim_Walk.fbx` | 0.97 s looping stride cycle | — | ~204 KB |
| `Anim_Sprint.fbx` | 0.63 s looping athletic sprint (`25.8°` chest tilt) | — | ~183 KB |
| `Anim_RideMoto.fbx` | 1.17 s looping seated motorcycle grip (2-bone IK) | — | ~200 KB |

**WebGL Build (Milestone 13, Brotli compressed):** `14.86 MB` (`14,864,287` bytes total — only `+11 KB` for 200+ infill props, `0` errors, `2` warnings).

---

## Controls (WebGL Preview)

- **WASD / Arrow keys:** Walk (`4.5 m/s`) or Drive (`Sedan` / `Motorcycle`)
- **Shift + WASD:** Sprint (`12 m/s`)
- **E:** Inspect nearby Chapter 1 clue / Enter or Exit nearby Sedan or Street Motorcycle
- **J:** Open Case Notebook / Deduction Checkpoint (once all 7 clues are logged)
- **1 / 2 / 3:** Choose deduction answer
- **Space:** Brake while driving
- **Mouse wheel:** Zoom (`8–75 m`; defaults to `15.5 m` outside, smoothly tightens to `12.5 m` inside the Cafe)
- **M:** Toggle Top-Down City Map
- **R:** Reset distance/time marker
- **H:** Toggle HUD

---

## Project Structure

```text
Assets/_Ashfall/
  Art/Characters/          # Exported Blender FBXs, 64x16 palette PNGs, AnimatorController
  Camera/                  # HighAngledFollowCamera (smooth zoom + interior cutaway zoom)
  Characters/              # AshfallCharacterAnimator (zero-alloc Animator driver)
  Data/                    # ScriptableObject configs (city, roads, buildings, NPCs, player, vehicles)
  Editor/                  # Scene builders, Blender importer pipeline, Milestone 7 verifier
  NPC/                     # WaypointPatrolNpc (anti-stuck CharacterController patrols)
  Player/                  # ArjunMovementController
  UI/                      # ScaleCheckHud
  Vehicles/                # VehicleController, PlayerVehicleInteraction
  World/                   # CityLabelBillboard, InteriorRoofToggle
art/
  scripts/build_characters.py   # Regenerable bpy generator script
  source/ashfall_characters.blend
  renders/                      # Blender studio preview renders
docs/
  ashfall_map.png               # One-third scale city map reference
  screenshots/                  # Unity URP Milestone 7 captures
.agents/                        # Ashfall studio workflow, canon, roadmap, and agent roles
AGENTS.md                       # Project rules and technical constraints
```

---

## Quick Start

### 1. Open in Unity (6000.7+ URP with WebGL Build Support)
1. Install **Git** and **Git LFS** (`git lfs install`), then clone this repo.
2. Copy `Assets/_Ashfall/` into a Unity URP project (or open the project containing `Assets/_Ashfall/`).
3. Use the **Ashfall** menu items to rebuild scenes from code (no hand-edited `.unity` files):
   - `Ashfall/Import & Setup Blender Characters`
   - `Ashfall/Build City Layout`
   - `Ashfall/Build Downtown Roads`
   - `Ashfall/Build Downtown Buildings`
   - `Ashfall/Build Downtown NPCs`
   - `Ashfall/Setup Arjun & Follow Camera`
   - `Ashfall/Build Downtown Vehicles`
   - `Ashfall/Verify Milestone 7 Characters`

### 2. Regenerate Blender Characters
```powershell
blender --background --python art/scripts/build_characters.py
```
Exports all 4 rest-pose character FBXs, 4 isolated animation FBXs, 7 palette PNGs, `.blend` master source, and studio preview renders.

---

## Setting Overview

- **City:** Eastern coastline, no river, no ring highway. Nine fixed districts: **Downtown**, **Old Ashfall**, **Residential**, **Krish's Estate**, **Industrial**, **Commercial Port**, **Beach**, **Hospital**, and **Airport**.
- **Scale:** One-third scale (~2.6 km × 1.7 km) for solo development.
- **Core Cast:** Arjun (suspended detective), Rani (surgeon), Kiran (officer), Varun (cyber officer), Krish (civic leader), Leona (pilot).
- Full canon and roadmap live in `.agents/skills/ashfall-studio/references/`.

---

## License & Originality

All assets, code, maps, names, and story content are original work for **Ashfall: A City of Secrets**.
