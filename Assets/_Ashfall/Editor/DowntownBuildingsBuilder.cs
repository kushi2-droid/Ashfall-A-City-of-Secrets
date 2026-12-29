using System.Collections.Generic;
using Ashfall.Data;
using Ashfall.World;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.SceneManagement;

namespace Ashfall.Editor
{
    /// <summary>
    /// Builds all 28 handcrafted-detail stylized low-poly Downtown buildings across 4 distinct
    /// archetypes using BuildingMeshFactory (merged by material for low WebGL draw calls!),
    /// featuring individual framed windows, sills, warm lit rooms, window AC units, striped
    /// awnings, blade signs, balconies, fire escapes, water towers on stilts, hipped roofs with
    /// chimneys, the roundabout fountain streetscape, and the richly dressed Chapter 1 Cafe.
    /// </summary>
    public static class DowntownBuildingsBuilder
    {
        private const string RootObjectName = "Ashfall_DowntownBuildings";
        private const string CityLayoutRootName = "Ashfall_CityLayout";
        private const string RoadsRootName = "Ashfall_DowntownRoads";
        private const string DataFolder = "Assets/_Ashfall/Data";
        private const string ConfigPath = DataFolder + "/DefaultDowntownBuildingsConfig.asset";
        private const string GeneratedFolder = "Assets/_Ashfall/Generated/DowntownBuildings";

        private enum ArchStyle
        {
            GlassTower,
            ArtDecoOffice,
            CornerShop,
            LowTownhouse
        }

        private struct BuildingSpec
        {
            public string name;
            public Vector2 centerXZ;
            public Vector2 sizeXZ;
            public float height;
            public int matIndex;
            public int awningIndex;
            public ArchStyle style;
        }

        private struct Palette
        {
            public Material[] facades;
            public Material roofCap;
            public Material roofTerra;
            public Material roofSlate;
            public Material stoneBase;
            public Material trimDark;
            public Material trimCream;
            public Material woodWarm;
            public Material brick;
            public Material brass;
            public Material windowDark;
            public Material windowLit;
            public Material beaconRed;
            public Material[] awnings;
            public Material water;
            public Material foliage;
            public Material trunk;
            public Material lampGlow;
        }

        [MenuItem("Ashfall/Build Downtown Buildings & Cafe")]
        public static void BuildDowntownBuildings()
        {
            EnsureFolder("Assets/_Ashfall");
            EnsureFolder(DataFolder);
            EnsureFolder("Assets/_Ashfall/Generated");

            Scene activeScene = SceneManager.GetActiveScene();
            if (!HasRoot(activeScene, CityLayoutRootName)) CityLayoutBuilder.BuildCityLayout();
            if (!HasRoot(activeScene, RoadsRootName)) DowntownRoadsBuilder.BuildDowntownRoads();

            DowntownBuildingsConfig config = LoadOrCreateConfig();
            ResetGeneratedFolder();
            RemoveExistingRoots(activeScene);

            GameObject root = new GameObject(RootObjectName);
            root.transform.position = new Vector3(config.plazaCenterXZ.x, config.groundElevation, config.plazaCenterXZ.y);
            if (!Application.isBatchMode)
            {
                Undo.RegisterCreatedObjectUndo(root, "Build Ashfall Detailed Downtown Buildings & Cafe");
            }

            Palette pal = new Palette
            {
                facades = new[]
                {
                    CreateLitMaterial("ConcreteLight", config.concreteLight, 0.14f),
                    CreateLitMaterial("ConcreteWarm", config.concreteWarm, 0.12f),
                    CreateLitMaterial("SlateTower", config.slateTower, 0.30f),
                    CreateLitMaterial("CoastalTerracotta", new Color32(182, 118, 92, 255), 0.12f),
                    CreateLitMaterial("HarborNavy", new Color32(72, 92, 116, 255), 0.24f),
                },
                roofCap = CreateLitMaterial("RoofCap", new Color32(102, 106, 112, 255), 0.10f),
                roofTerra = CreateLitMaterial("RoofTerracotta", new Color32(158, 78, 56, 255), 0.14f),
                roofSlate = CreateLitMaterial("RoofSlate", new Color32(58, 66, 78, 255), 0.18f),
                stoneBase = CreateLitMaterial("StonePlinth", new Color32(118, 116, 110, 255), 0.14f),
                trimDark = CreateLitMaterial("TrimDark", new Color32(46, 52, 62, 255), 0.28f),
                trimCream = CreateLitMaterial("TrimCream", new Color32(230, 224, 210, 255), 0.14f),
                woodWarm = CreateLitMaterial("WoodTank", new Color32(118, 82, 52, 255), 0.16f),
                brick = CreateLitMaterial("BrickChimney", new Color32(142, 72, 58, 255), 0.10f),
                brass = CreateLitMaterial("BrassAccent", new Color32(204, 168, 86, 255), 0.55f),
                windowDark = CreateLitMaterial("WindowDark", new Color32(46, 72, 96, 255), 0.72f),
                windowLit = CreateUnlitMaterial("WindowWarmGlow", new Color32(248, 212, 138, 255)),
                beaconRed = CreateUnlitMaterial("AviationRed", new Color32(238, 62, 52, 255)),
                awnings = new[]
                {
                    CreateLitMaterial("AwningBurgundy", new Color32(158, 56, 50, 255), 0.14f),
                    CreateLitMaterial("AwningTeal", new Color32(44, 124, 118, 255), 0.14f),
                    CreateLitMaterial("AwningOchre", new Color32(198, 152, 56, 255), 0.14f),
                    CreateLitMaterial("AwningNavy", new Color32(48, 72, 108, 255), 0.14f),
                },
                water = CreateLitMaterial("PlazaWater", new Color32(68, 162, 192, 255), 0.80f),
                foliage = CreateLitMaterial("PlazaFoliage", new Color32(58, 112, 54, 255), 0.08f),
                trunk = CreateLitMaterial("PlazaTrunk", new Color32(96, 72, 52, 255), 0.08f),
                lampGlow = CreateUnlitMaterial("LampGlow", new Color32(255, 240, 198, 255)),
            };

            int mergedMeshes = BuildDesignedCityBlocks(root.transform, pal);
            BuildPlazaStreetscape(root.transform, pal);
            BuildEnterableCafe(root.transform, config, pal);

            AssetDatabase.SaveAssets();
            AssetDatabase.Refresh();
            EditorSceneManager.MarkSceneDirty(activeScene);

            Debug.Log(
                $"[Ashfall] Built '{RootObjectName}' with 28 custom Blender building instances ({mergedMeshes} renderers), plaza fountain streetscape, and detailed Cafe."
            );
        }

        // -------------------------------------------------------------------
        // 28 Detailed Downtown Buildings (Exact Footprints Preserved!)
        // -------------------------------------------------------------------
        private static int BuildDesignedCityBlocks(Transform parent, Palette pal)
        {
            GameObject blocksRoot = new GameObject("CityBlocks");
            blocksRoot.transform.SetParent(parent, false);

            var specs = new List<BuildingSpec>
            {
                // North-central & North outer blocks (tallest skyline behind plaza)
                new BuildingSpec { name = "Tower_N1_W", centerXZ = new Vector2(-88f, 152f), sizeXZ = new Vector2(36f, 34f), height = 42f, matIndex = 2, awningIndex = 3, style = ArchStyle.GlassTower },
                new BuildingSpec { name = "Block_N1_E", centerXZ = new Vector2(-36f, 152f), sizeXZ = new Vector2(34f, 30f), height = 24f, matIndex = 0, awningIndex = 0, style = ArchStyle.ArtDecoOffice },
                new BuildingSpec { name = "Tower_N2_W", centerXZ = new Vector2(38f, 152f), sizeXZ = new Vector2(34f, 32f), height = 48f, matIndex = 4, awningIndex = 1, style = ArchStyle.GlassTower },
                new BuildingSpec { name = "Block_N2_E", centerXZ = new Vector2(90f, 152f), sizeXZ = new Vector2(34f, 30f), height = 28f, matIndex = 1, awningIndex = 2, style = ArchStyle.ArtDecoOffice },
                new BuildingSpec { name = "Block_NW_Corner", centerXZ = new Vector2(-170f, 152f), sizeXZ = new Vector2(46f, 36f), height = 18f, matIndex = 3, awningIndex = 1, style = ArchStyle.ArtDecoOffice },
                new BuildingSpec { name = "Block_NE_Corner", centerXZ = new Vector2(170f, 152f), sizeXZ = new Vector2(46f, 36f), height = 22f, matIndex = 0, awningIndex = 3, style = ArchStyle.ArtDecoOffice },

                // Inner north blocks flanking plaza (pushed clear of 41 m promenade)
                new BuildingSpec { name = "PlazaTower_NW_A", centerXZ = new Vector2(-82f, 76f), sizeXZ = new Vector2(36f, 34f), height = 34f, matIndex = 2, awningIndex = 2, style = ArchStyle.GlassTower },
                new BuildingSpec { name = "PlazaShop_NW_B", centerXZ = new Vector2(-38f, 84f), sizeXZ = new Vector2(28f, 22f), height = 14f, matIndex = 1, awningIndex = 0, style = ArchStyle.CornerShop },
                new BuildingSpec { name = "PlazaTower_NE_A", centerXZ = new Vector2(82f, 76f), sizeXZ = new Vector2(36f, 34f), height = 36f, matIndex = 4, awningIndex = 1, style = ArchStyle.GlassTower },
                new BuildingSpec { name = "PlazaShop_NE_B", centerXZ = new Vector2(38f, 84f), sizeXZ = new Vector2(28f, 22f), height = 16f, matIndex = 3, awningIndex = 2, style = ArchStyle.CornerShop },

                // West & East outer flanking blocks
                new BuildingSpec { name = "Block_W_NorthA", centerXZ = new Vector2(-170f, 76f), sizeXZ = new Vector2(44f, 32f), height = 22f, matIndex = 0, awningIndex = 3, style = ArchStyle.ArtDecoOffice },
                new BuildingSpec { name = "Block_W_NorthB", centerXZ = new Vector2(-170f, 34f), sizeXZ = new Vector2(40f, 26f), height = 14f, matIndex = 1, awningIndex = 0, style = ArchStyle.CornerShop },
                new BuildingSpec { name = "Block_E_NorthA", centerXZ = new Vector2(170f, 76f), sizeXZ = new Vector2(44f, 32f), height = 26f, matIndex = 2, awningIndex = 1, style = ArchStyle.ArtDecoOffice },
                new BuildingSpec { name = "Block_E_NorthB", centerXZ = new Vector2(170f, 34f), sizeXZ = new Vector2(40f, 26f), height = 16f, matIndex = 0, awningIndex = 2, style = ArchStyle.CornerShop },

                new BuildingSpec { name = "Block_W_SouthA", centerXZ = new Vector2(-170f, -38f), sizeXZ = new Vector2(42f, 28f), height = 12f, matIndex = 3, awningIndex = 1, style = ArchStyle.CornerShop },
                new BuildingSpec { name = "Block_W_SouthB", centerXZ = new Vector2(-170f, -80f), sizeXZ = new Vector2(44f, 30f), height = 10f, matIndex = 0, awningIndex = 3, style = ArchStyle.CornerShop },
                new BuildingSpec { name = "Block_E_SouthA", centerXZ = new Vector2(170f, -38f), sizeXZ = new Vector2(42f, 28f), height = 14f, matIndex = 1, awningIndex = 0, style = ArchStyle.CornerShop },
                new BuildingSpec { name = "Block_E_SouthB", centerXZ = new Vector2(170f, -80f), sizeXZ = new Vector2(44f, 30f), height = 12f, matIndex = 2, awningIndex = 2, style = ArchStyle.CornerShop },

                // Inner south blocks (low-rise for crisp south-to-north sightlines)
                new BuildingSpec { name = "PlazaShop_SW_A", centerXZ = new Vector2(-82f, -72f), sizeXZ = new Vector2(36f, 32f), height = 11f, matIndex = 1, awningIndex = 0, style = ArchStyle.CornerShop },
                new BuildingSpec { name = "PlazaShop_SW_B", centerXZ = new Vector2(-36f, -84f), sizeXZ = new Vector2(28f, 22f), height = 9f, matIndex = 3, awningIndex = 2, style = ArchStyle.LowTownhouse },
                new BuildingSpec { name = "PlazaShop_SE_East", centerXZ = new Vector2(88f, -72f), sizeXZ = new Vector2(34f, 34f), height = 12f, matIndex = 0, awningIndex = 1, style = ArchStyle.CornerShop },
                new BuildingSpec { name = "PlazaShop_SE_South", centerXZ = new Vector2(38f, -89f), sizeXZ = new Vector2(30f, 18f), height = 8f, matIndex = 1, awningIndex = 3, style = ArchStyle.LowTownhouse },

                // Outer south strip (kept low-rise)
                new BuildingSpec { name = "Block_SW_Corner", centerXZ = new Vector2(-170f, -152f), sizeXZ = new Vector2(46f, 34f), height = 10f, matIndex = 0, awningIndex = 2, style = ArchStyle.CornerShop },
                new BuildingSpec { name = "Block_S1_W", centerXZ = new Vector2(-88f, -152f), sizeXZ = new Vector2(36f, 30f), height = 9f, matIndex = 1, awningIndex = 0, style = ArchStyle.LowTownhouse },
                new BuildingSpec { name = "Block_S1_E", centerXZ = new Vector2(-36f, -152f), sizeXZ = new Vector2(32f, 28f), height = 8f, matIndex = 4, awningIndex = 1, style = ArchStyle.LowTownhouse },
                new BuildingSpec { name = "Block_S2_W", centerXZ = new Vector2(38f, -152f), sizeXZ = new Vector2(32f, 28f), height = 8f, matIndex = 3, awningIndex = 2, style = ArchStyle.LowTownhouse },
                new BuildingSpec { name = "Block_S2_E", centerXZ = new Vector2(90f, -152f), sizeXZ = new Vector2(34f, 30f), height = 10f, matIndex = 0, awningIndex = 3, style = ArchStyle.CornerShop },
                new BuildingSpec { name = "Block_SE_Corner", centerXZ = new Vector2(170f, -152f), sizeXZ = new Vector2(46f, 34f), height = 10f, matIndex = 2, awningIndex = 0, style = ArchStyle.CornerShop },
            };

            AshfallBuildingAssetPipeline.EnsureAssetsConfigured();
            Material[] bldgMats = AshfallBuildingAssetPipeline.LoadPaletteMaterials();
            GameObject fbxTower = AshfallBuildingAssetPipeline.LoadArchetypePrefab("Bldg_GlassTower");
            GameObject fbxOffice = AshfallBuildingAssetPipeline.LoadArchetypePrefab("Bldg_ArtDecoOffice");
            GameObject fbxShop = AshfallBuildingAssetPipeline.LoadArchetypePrefab("Bldg_CornerShop");
            GameObject fbxHouse = AshfallBuildingAssetPipeline.LoadArchetypePrefab("Bldg_LowTownhouse");

            int totalPlaced = 0;
            for (int i = 0; i < specs.Count; i++)
            {
                BuildingSpec s = specs[i];
                GameObject src = fbxShop;
                Vector3 nativeSize = new Vector3(30f, 13f, 24f);
                switch (s.style)
                {
                    case ArchStyle.GlassTower: src = fbxTower; nativeSize = new Vector3(36f, 42f, 34f); break;
                    case ArchStyle.ArtDecoOffice: src = fbxOffice; nativeSize = new Vector3(34f, 24f, 30f); break;
                    case ArchStyle.CornerShop: src = fbxShop; nativeSize = new Vector3(30f, 13f, 24f); break;
                    case ArchStyle.LowTownhouse: src = fbxHouse; nativeSize = new Vector3(30f, 9f, 24f); break;
                }

                if (src != null && bldgMats != null && bldgMats.Length >= 4)
                {
                    GameObject host = new GameObject(s.name);
                    host.transform.SetParent(parent.Find("CityBlocks") ?? blocksRoot.transform, false);
                    host.transform.localPosition = new Vector3(s.centerXZ.x, 0f, s.centerXZ.y);
                    // Blender front (-Y) exports to Unity +Z; rotate 180 when north of plaza so storefronts face center!
                    bool faceSouth = s.centerXZ.y >= 0f;
                    host.transform.localRotation = Quaternion.Euler(0f, faceSouth ? 180f : 0f, 0f);

                    GameObject meshInst = Object.Instantiate(src, host.transform, false);
                    meshInst.name = "BlenderMesh";
                    meshInst.transform.localPosition = Vector3.zero;
                    meshInst.transform.localRotation = Quaternion.identity;
                    meshInst.transform.localScale = new Vector3(
                        s.sizeXZ.x / nativeSize.x,
                        s.height / nativeSize.y,
                        s.sizeXZ.y / nativeSize.z);

                    // Pick rich varied atlas colorway per building (1 draw call per building!)
                    int palIdx = s.style == ArchStyle.GlassTower
                        ? (i % 2 == 0 ? 0 : 3) // slate or harbor navy towers
                        : (s.style == ArchStyle.ArtDecoOffice
                            ? (i % 3 == 0 ? 2 : 1) // cream limestone or terracotta offices
                            : (i + s.matIndex) % 4);
                    Material chosenMat = bldgMats[palIdx];
                    foreach (MeshRenderer mr in meshInst.GetComponentsInChildren<MeshRenderer>(true))
                    {
                        mr.sharedMaterial = chosenMat;
                        mr.gameObject.isStatic = true;
                        totalPlaced++;
                    }
                    // Single crisp BoxCollider matching exact footprint
                    BoxCollider bc = host.AddComponent<BoxCollider>();
                    bc.center = new Vector3(0f, s.height * 0.5f, 0f);
                    bc.size = new Vector3(s.sizeXZ.x, s.height, s.sizeXZ.y);
                    host.isStatic = true;
                }
                else
                {
                    BuildingMeshFactory fallback = new BuildingMeshFactory();
                    totalPlaced += BuildDetailedBuilding(blocksRoot.transform, s, pal, fallback, i);
                }
            }
            return totalPlaced;
        }

        private static int BuildDetailedBuilding(
            Transform parent, BuildingSpec s, Palette pal, BuildingMeshFactory f, int seed)
        {
            GameObject host = new GameObject(s.name);
            host.transform.SetParent(parent, false);
            host.transform.localPosition = new Vector3(s.centerXZ.x, 0f, s.centerXZ.y);

            Material facade = pal.facades[s.matIndex % pal.facades.Length];
            Material awning = pal.awnings[s.awningIndex % pal.awnings.Length];
            float w = s.sizeXZ.x;
            float d = s.sizeXZ.y;
            float h = s.height;
            float frontZ = s.centerXZ.y >= 0f ? -1f : 1f;

            // Single solid structural BoxCollider core (crisp physics & zero snags)
            CreateBox(host.transform, "Core", new Vector3(0f, h * 0.5f, 0f), new Vector3(w, h, d), facade, true, true);

            // Ground stone plinth base wrapping entire building
            f.AddBox(new Vector3(0f, 0.55f, 0f), new Vector3(w + 0.55f, 1.1f, d + 0.55f), pal.stoneBase);

            switch (s.style)
            {
                case ArchStyle.GlassTower:
                    BuildGlassTowerDetail(f, w, d, h, frontZ, facade, awning, pal, seed);
                    break;
                case ArchStyle.ArtDecoOffice:
                    BuildArtDecoDetail(f, w, d, h, frontZ, awning, pal, seed);
                    break;
                case ArchStyle.CornerShop:
                    BuildCornerShopDetail(f, w, d, h, frontZ, awning, pal, seed);
                    break;
                case ArchStyle.LowTownhouse:
                    BuildTownhouseDetail(f, w, d, h, frontZ, awning, pal, seed);
                    break;
            }

            return f.CommitTo(host.transform, s.name, GeneratedFolder);
        }

        // -------------------------------------------------------------------
        // Archetype 1: Glass Curtain-Wall Skyscraper
        // -------------------------------------------------------------------
        private static void BuildGlassTowerDetail(
            BuildingMeshFactory f, float w, float d, float h, float frontZ,
            Material facade, Material awning, Palette pal, int seed)
        {
            float lobbyH = 5.4f;
            // Heavy chamfered podium band & double-height lobby canopy with columns
            f.AddBox(new Vector3(0f, lobbyH, 0f), new Vector3(w + 1.0f, 0.9f, d + 1.0f), pal.trimCream);
            AddStorefrontFacade(f, w, d, lobbyH - 0.5f, frontZ, awning, pal, true);

            // Lobby entrance canopy + twin slender steel columns facing plaza
            float canZ = frontZ * (d * 0.5f + 2.2f);
            f.AddBox(new Vector3(0f, 4.35f, canZ), new Vector3(11.0f, 0.42f, 4.0f), pal.trimDark);
            f.AddBox(new Vector3(0f, 4.58f, canZ), new Vector3(11.2f, 0.14f, 4.2f), pal.brass);
            f.AddCyl(new Vector3(-4.6f, 2.1f, frontZ * (d * 0.5f + 3.6f)), 0.24f, 4.2f, pal.trimCream);
            f.AddCyl(new Vector3(4.6f, 2.1f, frontZ * (d * 0.5f + 3.6f)), 0.24f, 4.2f, pal.trimCream);

            // Individual framed curtain-wall panes across ALL 4 faces!
            AddWindowGridAllSides(f, w, d, lobbyH + 1.0f, h - 1.2f, 3.6f, 4.4f, 2.7f, 2.2f, false, false, pal, seed);

            // Structural corner aluminum pilasters & vertical mullions
            for (int sx = -1; sx <= 1; sx += 2)
                for (int sz = -1; sz <= 1; sz += 2)
                    f.AddBox(new Vector3(sx * (w * 0.5f), h * 0.5f, sz * (d * 0.5f)), new Vector3(1.1f, h + 0.6f, 1.1f), pal.trimDark);

            // Top parapet rim
            AddParapetWall(f, w, d, h, 1.3f, 0.7f, pal.trimDark, pal.roofCap);

            // Stepped Setback Crown Tier 1 + Balcony Railing
            float c1W = w * 0.68f, c1D = d * 0.68f, c1H = 7.8f;
            f.AddBox(new Vector3(0f, h + c1H * 0.5f, 0f), new Vector3(c1W, c1H, c1D), facade);
            AddWindowGridAllSides(f, c1W, c1D, h + 1.1f, h + c1H - 1.0f, 3.6f, 4.2f, 2.6f, 2.2f, false, false, pal, seed + 17);
            AddParapetWall(f, c1W, c1D, h + c1H, 0.9f, 0.6f, pal.trimDark, pal.roofCap);

            // Subtle perimeter terrace railing around base of Crown Tier 1
            AddRailBox(f, w * 0.92f, d * 0.92f, h + 1.55f, pal.trimDark);

            // Stepped Crown Tier 2 (glowing penthouse band)
            float c2W = w * 0.44f, c2D = d * 0.44f, c2H = 4.6f;
            float c2Y = h + c1H;
            f.AddBox(new Vector3(0f, c2Y + c2H * 0.5f, 0f), new Vector3(c2W, c2H, c2D), pal.trimDark);
            f.AddBox(new Vector3(0f, c2Y + c2H * 0.52f, 0f), new Vector3(c2W + 0.25f, 2.3f, c2D + 0.25f), pal.windowLit);
            f.AddBox(new Vector3(0f, c2Y + c2H + 0.4f, 0f), new Vector3(c2W + 0.9f, 0.8f, c2D + 0.9f), pal.trimCream);

            // Elevator bulkhead, cooling units & tall spire mast with red aviation beacon
            float topY = c2Y + c2H + 0.8f;
            f.AddBox(new Vector3(c2W * 0.18f, topY + 1.3f, -c2D * 0.16f), new Vector3(4.2f, 2.6f, 3.6f), pal.roofCap);
            f.AddCyl(new Vector3(-c2W * 0.22f, topY + 1.0f, c2D * 0.18f), 1.4f, 2.0f, pal.trimDark);
            f.AddCyl(new Vector3(0f, topY + 4.8f, 0f), 0.34f, 9.6f, pal.trimDark);
            f.AddBox(new Vector3(0f, topY + 9.8f, 0f), new Vector3(0.95f, 0.95f, 0.95f), pal.beaconRed);
        }

        // -------------------------------------------------------------------
        // Archetype 2: Art-Deco Mid-Rise Office
        // -------------------------------------------------------------------
        private static void BuildArtDecoDetail(
            BuildingMeshFactory f, float w, float d, float h, float frontZ,
            Material awning, Palette pal, int seed)
        {
            float groundH = 4.6f;
            f.AddBox(new Vector3(0f, groundH, 0f), new Vector3(w + 1.0f, 0.78f, d + 1.0f), pal.trimCream);
            AddStorefrontFacade(f, w, d, groundH - 0.4f, frontZ, awning, pal, true);

            // Individual framed office windows with sills & occasional AC units
            AddWindowGridAllSides(f, w, d, groundH + 1.2f, h - 1.5f, 3.7f, 4.6f, 2.3f, 2.1f, true, false, pal, seed);

            // Corner pilasters + stepped dentil cornice blocks under roofline
            for (int sx = -1; sx <= 1; sx += 2)
                for (int sz = -1; sz <= 1; sz += 2)
                    f.AddBox(new Vector3(sx * (w * 0.5f), h * 0.5f, sz * (d * 0.5f)), new Vector3(1.8f, h + 1.0f, 1.8f), pal.trimCream);

            int dentilsX = Mathf.Max(3, Mathf.FloorToInt(w / 3.4f));
            for (int i = 0; i < dentilsX; i++)
            {
                float dx = Mathf.Lerp(-w * 0.44f, w * 0.44f, i / (float)(dentilsX - 1));
                f.AddBox(new Vector3(dx, h - 0.35f, d * 0.5f + 0.38f), new Vector3(0.7f, 0.55f, 0.65f), pal.trimCream);
                f.AddBox(new Vector3(dx, h - 0.35f, -d * 0.5f - 0.38f), new Vector3(0.7f, 0.55f, 0.65f), pal.trimCream);
            }

            AddParapetWall(f, w, d, h, 1.35f, 0.75f, pal.trimCream, pal.roofCap);

            // Exterior steel fire-escape stack on east or west facade
            float sideX = (seed % 2 == 0) ? 1f : -1f;
            int feFloors = Mathf.Max(2, Mathf.FloorToInt((h - groundH - 1.5f) / 3.7f));
            for (int k = 0; k < feFloors; k++)
            {
                float fy = groundH + 0.6f + k * 3.7f;
                Vector3 deck = new Vector3(sideX * (w * 0.5f + 1.05f), fy, 0f);
                f.AddBox(deck, new Vector3(1.8f, 0.16f, 6.2f), pal.trimDark);
                // Railing posts + top bar
                f.AddBox(deck + new Vector3(sideX * 0.85f, 0.55f, 0f), new Vector3(0.12f, 0.12f, 6.2f), pal.trimDark);
                f.AddBox(deck + new Vector3(sideX * 0.85f, 0.55f, -2.9f), new Vector3(0.12f, 1.1f, 0.12f), pal.trimDark);
                f.AddBox(deck + new Vector3(sideX * 0.85f, 0.55f, 2.9f), new Vector3(0.12f, 1.1f, 0.12f), pal.trimDark);
                // Diagonal zig-zag steel stair linking up to next floor
                if (k < feFloors - 1)
                {
                    float dir = (k % 2 == 0) ? 1f : -1f;
                    f.AddBoxRot(
                        deck + new Vector3(sideX * 0.4f, 1.85f, 0f),
                        Quaternion.Euler(dir * 38f, 0f, 0f),
                        new Vector3(0.55f, 0.14f, 5.4f),
                        pal.trimDark);
                }
            }

            // Rooftop stair bulkhead with steel door + wooden water tower on 4 angled stilts + HVAC units
            f.AddBox(new Vector3(w * 0.20f, h + 1.9f, -d * 0.16f), new Vector3(6.8f, 3.8f, 5.6f), pal.stoneBase);
            f.AddBox(new Vector3(w * 0.20f, h + 3.95f, -d * 0.16f), new Vector3(7.3f, 0.35f, 6.1f), pal.trimDark);
            f.AddBox(new Vector3(w * 0.20f, h + 1.25f, -d * 0.16f + 2.86f), new Vector3(1.5f, 2.3f, 0.14f), pal.trimDark);

            Vector3 wt = new Vector3(-w * 0.24f, h, d * 0.20f);
            for (int lx = -1; lx <= 1; lx += 2)
                for (int lz = -1; lz <= 1; lz += 2)
                    f.AddBox(wt + new Vector3(lx * 1.45f, 1.8f, lz * 1.45f), new Vector3(0.32f, 3.6f, 0.32f), pal.trimDark);
            f.AddCyl(wt + new Vector3(0f, 5.1f, 0f), 2.3f, 3.4f, pal.woodWarm);
            f.AddCyl(wt + new Vector3(0f, 4.3f, 0f), 2.38f, 0.22f, pal.trimDark);
            f.AddCyl(wt + new Vector3(0f, 5.8f, 0f), 2.38f, 0.22f, pal.trimDark);
            f.AddHippedRoof(wt + new Vector3(0f, 6.75f, 0f), 4.9f, 4.9f, 1.6f, 0.05f, pal.roofSlate);

            f.AddBox(new Vector3(-w * 0.15f, h + 0.9f, -d * 0.20f), new Vector3(3.8f, 1.6f, 3.0f), pal.trimDark);
            f.AddCyl(new Vector3(-w * 0.15f, h + 1.78f, -d * 0.20f), 0.95f, 0.18f, pal.roofCap);
        }

        // -------------------------------------------------------------------
        // Archetype 3: Plaza Corner Shopfront & Apartments
        // -------------------------------------------------------------------
        private static void BuildCornerShopDetail(
            BuildingMeshFactory f, float w, float d, float h, float frontZ,
            Material awning, Palette pal, int seed)
        {
            float shopH = Mathf.Min(4.4f, h * 0.45f);
            f.AddBox(new Vector3(0f, shopH, 0f), new Vector3(w + 0.9f, 0.65f, d + 0.9f), pal.trimCream);
            AddStorefrontFacade(f, w, d, shopH - 0.35f, frontZ, awning, pal, true);

            // Projecting perpendicular blade sign on corner facing plaza
            float bx = (seed % 2 == 0) ? (w * 0.5f - 2.2f) : (-w * 0.5f + 2.2f);
            f.AddBox(new Vector3(bx, shopH + 1.8f, frontZ * (d * 0.5f + 1.2f)), new Vector3(0.28f, 1.9f, 2.0f), awning);
            f.AddBox(new Vector3(bx, shopH + 1.8f, frontZ * (d * 0.5f + 0.3f)), new Vector3(0.14f, 0.14f, 0.65f), pal.trimDark);
            f.AddBox(new Vector3(bx, shopH + 2.5f, frontZ * (d * 0.5f + 1.2f)), new Vector3(0.34f, 0.18f, 2.15f), pal.brass);

            // Upper individual apartment windows with sills, AC boxes & mini Juliet balconies
            AddWindowGridAllSides(f, w, d, shopH + 1.2f, h - 1.3f, 3.6f, 4.4f, 2.1f, 2.0f, true, false, pal, seed);

            // Parapet roof lip + glass skylight frame + HVAC units + vent pipes + rooftop dish
            AddParapetWall(f, w, d, h, 1.05f, 0.65f, pal.trimDark, pal.roofCap);
            f.AddBox(new Vector3(0f, h + 0.55f, 0f), new Vector3(w * 0.36f, 0.7f, d * 0.34f), pal.trimDark);
            f.AddBox(new Vector3(0f, h + 0.92f, 0f), new Vector3(w * 0.32f, 0.18f, d * 0.30f), pal.windowDark);
            f.AddBox(new Vector3(-w * 0.25f, h + 0.85f, d * 0.18f), new Vector3(3.6f, 1.4f, 2.8f), pal.trimDark);
            f.AddBox(new Vector3(w * 0.24f, h + 0.7f, -d * 0.18f), new Vector3(2.8f, 1.1f, 2.4f), pal.stoneBase);
            f.AddCyl(new Vector3(w * 0.28f, h + 1.6f, d * 0.22f), 0.22f, 2.2f, pal.trimCream);
            f.AddCyl(new Vector3(-w * 0.28f, h + 1.2f, -d * 0.22f), 0.18f, 1.4f, pal.trimDark);
        }

        // -------------------------------------------------------------------
        // Archetype 4: Coastal Low-Rise Townhouse with Hipped Roof & Chimney
        // -------------------------------------------------------------------
        private static void BuildTownhouseDetail(
            BuildingMeshFactory f, float w, float d, float h, float frontZ,
            Material awning, Palette pal, int seed)
        {
            // Raised entry stoop, wooden door, brass handle & porch sconce on plaza side
            float dz = frontZ * (d * 0.5f + 0.1f);
            f.AddBox(new Vector3(0f, 0.35f, frontZ * (d * 0.5f + 1.2f)), new Vector3(5.2f, 0.7f, 2.2f), pal.stoneBase);
            f.AddBox(new Vector3(0f, 0.16f, frontZ * (d * 0.5f + 2.4f)), new Vector3(5.2f, 0.32f, 0.8f), pal.stoneBase);
            f.AddBox(new Vector3(0f, 1.9f, dz), new Vector3(2.3f, 3.0f, 0.22f), pal.trimCream);
            f.AddBox(new Vector3(0f, 1.85f, dz + frontZ * 0.06f), new Vector3(1.85f, 2.65f, 0.18f), pal.woodWarm);
            f.AddBox(new Vector3(0.55f, 1.7f, dz + frontZ * 0.18f), new Vector3(0.14f, 0.38f, 0.12f), pal.brass);
            f.AddBox(new Vector3(-1.45f, 2.5f, dz + frontZ * 0.15f), new Vector3(0.28f, 0.42f, 0.28f), pal.lampGlow);

            // Individual shuttered apartment windows on all 4 facades
            AddWindowGridAllSides(f, w, d, 3.6f, h - 1.2f, 3.4f, 4.6f, 2.0f, 1.9f, true, true, pal, seed);

            // Overhanging fascia cornice + real sloped low-poly hipped roof!
            f.AddBox(new Vector3(0f, h + 0.15f, 0f), new Vector3(w + 1.6f, 0.55f, d + 1.6f), pal.trimCream);
            Material roofMat = (seed % 2 == 0) ? pal.roofTerra : pal.roofSlate;
            f.AddHippedRoof(new Vector3(0f, h + 0.4f, 0f), w + 1.8f, d + 1.8f, 3.4f, 0.52f, roofMat);

            // Brick chimney stack with cap
            Vector3 chPos = new Vector3(w * 0.24f, h + 2.6f, -d * 0.14f);
            f.AddBox(chPos, new Vector3(1.8f, 3.8f, 1.8f), pal.brick);
            f.AddBox(chPos + new Vector3(0f, 1.98f, 0f), new Vector3(2.15f, 0.28f, 2.15f), pal.trimCream);
        }

        // -------------------------------------------------------------------
        // Shared Architectural Builders (Windows, Storefronts, Parapets)
        // -------------------------------------------------------------------
        private static void AddStorefrontFacade(
            BuildingMeshFactory f, float w, float d, float shopH, float frontZ,
            Material awning, Palette pal, bool stripedAwning)
        {
            float winY = shopH * 0.48f + 0.5f;
            float winH = Mathf.Max(1.6f, shopH * 0.62f);

            // Ground storefront glass bays separated by dark mullions along X & Z
            int baysX = Mathf.Max(2, Mathf.FloorToInt((w - 4f) / 6.2f));
            for (int i = 0; i < baysX; i++)
            {
                float x = Mathf.Lerp(-w * 0.36f, w * 0.36f, baysX == 1 ? 0.5f : i / (float)(baysX - 1));
                float bw = Mathf.Min(4.2f, (w * 0.68f) / baysX);
                Material pane = (i == baysX / 2) ? pal.windowLit : pal.windowDark;
                f.AddBox(new Vector3(x, winY, d * 0.5f + 0.08f), new Vector3(bw + 0.35f, winH + 0.35f, 0.22f), pal.trimDark);
                f.AddBox(new Vector3(x, winY, d * 0.5f + 0.14f), new Vector3(bw, winH, 0.12f), pane);
                f.AddBox(new Vector3(x, winY, -d * 0.5f - 0.08f), new Vector3(bw + 0.35f, winH + 0.35f, 0.22f), pal.trimDark);
                f.AddBox(new Vector3(x, winY, -d * 0.5f - 0.14f), new Vector3(bw, winH, 0.12f), pane);
            }

            int baysZ = Mathf.Max(2, Mathf.FloorToInt((d - 4f) / 6.2f));
            for (int i = 0; i < baysZ; i++)
            {
                float z = Mathf.Lerp(-d * 0.36f, d * 0.36f, baysZ == 1 ? 0.5f : i / (float)(baysZ - 1));
                float bd = Mathf.Min(4.2f, (d * 0.68f) / baysZ);
                f.AddBox(new Vector3(w * 0.5f + 0.08f, winY, z), new Vector3(0.22f, winH + 0.35f, bd + 0.35f), pal.trimDark);
                f.AddBox(new Vector3(w * 0.5f + 0.14f, winY, z), new Vector3(0.12f, winH, bd), pal.windowDark);
                f.AddBox(new Vector3(-w * 0.5f - 0.08f, winY, z), new Vector3(0.22f, winH + 0.35f, bd + 0.35f), pal.trimDark);
                f.AddBox(new Vector3(-w * 0.5f - 0.14f, winY, z), new Vector3(0.12f, winH, bd), pal.windowDark);
            }

            // Striped angled storefront awning along plaza-facing front facade
            float awW = w * 0.68f;
            float awY = shopH - 0.35f;
            float awZ = frontZ * (d * 0.5f + 1.25f);
            Quaternion awRot = Quaternion.Euler(frontZ * -13f, 0f, 0f);
            if (stripedAwning)
            {
                int stripes = Mathf.Max(5, Mathf.FloorToInt(awW / 1.4f));
                float sw = awW / stripes;
                for (int s = 0; s < stripes; s++)
                {
                    float sx = -awW * 0.5f + (s + 0.5f) * sw;
                    Material sm = (s % 2 == 0) ? awning : pal.trimCream;
                    f.AddBoxRot(new Vector3(sx, awY, awZ), awRot, new Vector3(sw - 0.04f, 0.24f, 2.3f), sm);
                }
            }
            else
            {
                f.AddBoxRot(new Vector3(0f, awY, awZ), awRot, new Vector3(awW, 0.24f, 2.3f), awning);
            }
        }

        private static void AddWindowGridAllSides(
            BuildingMeshFactory f, float w, float d,
            float yStart, float yEnd, float floorStep, float colStep,
            float winW, float winH, bool addSillsAndAc, bool addShutters,
            Palette pal, int seed)
        {
            if (yEnd < yStart) return;
            int floors = Mathf.Max(1, Mathf.FloorToInt((yEnd - yStart) / floorStep) + 1);
            int colsX = Mathf.Max(2, Mathf.FloorToInt((w - 3.6f) / colStep));
            int colsZ = Mathf.Max(2, Mathf.FloorToInt((d - 3.6f) / colStep));

            for (int fl = 0; fl < floors; fl++)
            {
                float fy = yStart + fl * floorStep;
                if (fy > yEnd + 0.4f) break;

                // Front & back (+Z / -Z)
                for (int c = 0; c < colsX; c++)
                {
                    float x = Mathf.Lerp(-w * 0.39f, w * 0.39f, colsX == 1 ? 0.5f : c / (float)(colsX - 1));
                    bool lit = ((seed * 7 + fl * 5 + c * 3) % 6 == 0);
                    Material pane = lit ? pal.windowLit : pal.windowDark;

                    AddSingleWindowZ(f, new Vector3(x, fy, d * 0.5f), 1f, winW, winH, pane, addSillsAndAc, addShutters, ((seed + fl + c) % 7 == 0), pal);
                    AddSingleWindowZ(f, new Vector3(x, fy, -d * 0.5f), -1f, winW, winH, pane, addSillsAndAc, addShutters, ((seed + fl * 2 + c) % 9 == 0), pal);
                }

                // East & west (+X / -X)
                for (int c = 0; c < colsZ; c++)
                {
                    float z = Mathf.Lerp(-d * 0.39f, d * 0.39f, colsZ == 1 ? 0.5f : c / (float)(colsZ - 1));
                    bool lit = ((seed * 3 + fl * 7 + c * 4) % 7 == 0);
                    Material pane = lit ? pal.windowLit : pal.windowDark;

                    AddSingleWindowX(f, new Vector3(w * 0.5f, fy, z), 1f, winW, winH, pane, addSillsAndAc, addShutters, false, pal);
                    AddSingleWindowX(f, new Vector3(-w * 0.5f, fy, z), -1f, winW, winH, pane, addSillsAndAc, addShutters, false, pal);
                }
            }
        }

        private static void AddSingleWindowZ(
            BuildingMeshFactory f, Vector3 wallPos, float outSign, float ww, float wh,
            Material pane, bool sill, bool shutters, bool acUnit, Palette pal)
        {
            f.AddBox(wallPos + new Vector3(0f, 0f, outSign * 0.08f), new Vector3(ww + 0.36f, wh + 0.36f, 0.16f), pal.trimDark);
            f.AddBox(wallPos + new Vector3(0f, 0f, outSign * 0.13f), new Vector3(ww, wh, 0.10f), pane);
            if (sill)
            {
                f.AddBox(wallPos + new Vector3(0f, -wh * 0.5f - 0.16f, outSign * 0.24f), new Vector3(ww + 0.56f, 0.22f, 0.44f), pal.trimCream);
            }
            if (shutters)
            {
                f.AddBox(wallPos + new Vector3(-ww * 0.5f - 0.38f, 0f, outSign * 0.14f), new Vector3(0.42f, wh + 0.1f, 0.14f), pal.trimDark);
                f.AddBox(wallPos + new Vector3(ww * 0.5f + 0.38f, 0f, outSign * 0.14f), new Vector3(0.42f, wh + 0.1f, 0.14f), pal.trimDark);
            }
            if (acUnit)
            {
                f.AddBox(wallPos + new Vector3(0f, -wh * 0.5f - 0.55f, outSign * 0.44f), new Vector3(1.15f, 0.72f, 0.78f), pal.roofCap);
            }
        }

        private static void AddSingleWindowX(
            BuildingMeshFactory f, Vector3 wallPos, float outSign, float ww, float wh,
            Material pane, bool sill, bool shutters, bool acUnit, Palette pal)
        {
            f.AddBox(wallPos + new Vector3(outSign * 0.08f, 0f, 0f), new Vector3(0.16f, wh + 0.36f, ww + 0.36f), pal.trimDark);
            f.AddBox(wallPos + new Vector3(outSign * 0.13f, 0f, 0f), new Vector3(0.10f, wh, ww), pane);
            if (sill)
            {
                f.AddBox(wallPos + new Vector3(outSign * 0.24f, -wh * 0.5f - 0.16f, 0f), new Vector3(0.44f, 0.22f, ww + 0.56f), pal.trimCream);
            }
            if (shutters)
            {
                f.AddBox(wallPos + new Vector3(outSign * 0.14f, 0f, -ww * 0.5f - 0.38f), new Vector3(0.14f, wh + 0.1f, 0.42f), pal.trimDark);
                f.AddBox(wallPos + new Vector3(outSign * 0.14f, 0f, ww * 0.5f + 0.38f), new Vector3(0.14f, wh + 0.1f, 0.42f), pal.trimDark);
            }
        }

        private static void AddParapetWall(BuildingMeshFactory f, float w, float d, float roofY, float pH, float pT, Material wallMat, Material trayMat)
        {
            f.AddBox(new Vector3(0f, roofY + 0.10f, 0f), new Vector3(w - pT, 0.22f, d - pT), trayMat);
            f.AddBox(new Vector3(0f, roofY + pH * 0.5f, d * 0.5f + 0.05f), new Vector3(w + 0.8f, pH, pT), wallMat);
            f.AddBox(new Vector3(0f, roofY + pH * 0.5f, -d * 0.5f - 0.05f), new Vector3(w + 0.8f, pH, pT), wallMat);
            f.AddBox(new Vector3(w * 0.5f + 0.05f, roofY + pH * 0.5f, 0f), new Vector3(pT, pH, d + 0.8f), wallMat);
            f.AddBox(new Vector3(-w * 0.5f - 0.05f, roofY + pH * 0.5f, 0f), new Vector3(pT, pH, d + 0.8f), wallMat);
        }

        private static void AddRailBox(BuildingMeshFactory f, float w, float d, float y, Material mat)
        {
            f.AddBox(new Vector3(0f, y, d * 0.5f), new Vector3(w, 0.16f, 0.16f), mat);
            f.AddBox(new Vector3(0f, y, -d * 0.5f), new Vector3(w, 0.16f, 0.16f), mat);
            f.AddBox(new Vector3(w * 0.5f, y, 0f), new Vector3(0.16f, 0.16f, d), mat);
            f.AddBox(new Vector3(-w * 0.5f, y, 0f), new Vector3(0.16f, 0.16f, d), mat);
        }

        // -------------------------------------------------------------------
        // Downtown Roundabout Fountain, Multi-Puff Trees & Streetlamps
        // -------------------------------------------------------------------
        private static void BuildPlazaStreetscape(Transform parent, Palette pal)
        {
            GameObject street = new GameObject("PlazaStreetscape");
            street.transform.SetParent(parent, false);

            CreateCylinder(street.transform, "FountainBasin", new Vector3(0f, 0.95f, 0f), 4.8f, 1.15f, pal.trimCream, false);
            CreateCylinder(street.transform, "FountainWater", new Vector3(0f, 1.56f, 0f), 4.1f, 0.18f, pal.water, false);
            CreateCylinder(street.transform, "FountainPedestal", new Vector3(0f, 2.75f, 0f), 1.25f, 2.5f, pal.trimCream, false);
            CreateCylinder(street.transform, "FountainBowl", new Vector3(0f, 4.0f, 0f), 2.3f, 0.42f, pal.trimCream, false);
            CreateCylinder(street.transform, "FountainUpperWater", new Vector3(0f, 4.24f, 0f), 1.95f, 0.10f, pal.water, false);
            CreateCylinder(street.transform, "FountainJet", new Vector3(0f, 5.25f, 0f), 0.30f, 2.0f, pal.water, false);
            CreateSphere(street.transform, "FountainSpray", new Vector3(0f, 6.25f, 0f), 0.55f, pal.lampGlow);

            for (int i = 0; i < 6; i++)
            {
                float a = (i / 6f) * Mathf.PI * 2f + 0.52f;
                Vector3 tp = new Vector3(Mathf.Cos(a) * 12.2f, 0.17f, Mathf.Sin(a) * 12.2f);
                CreateCylinder(street.transform, $"PlazaTreeTrunk_{i}", tp + new Vector3(0f, 1.5f, 0f), 0.34f, 3.0f, pal.trunk, false);
                CreateLeafyCrown(street.transform, $"PlazaTreeCanopy_{i}", tp + new Vector3(0f, 3.85f, 0f), 1.85f, pal.foliage, i);
            }

            for (int i = 0; i < 8; i++)
            {
                float a = (i / 8f) * Mathf.PI * 2f + 0.39f;
                Vector3 lp = new Vector3(Mathf.Cos(a) * 41.5f, 0.13f, Mathf.Sin(a) * 41.5f);
                CreateCylinder(street.transform, $"LampPost_{i}", lp + new Vector3(0f, 3.2f, 0f), 0.18f, 6.4f, pal.trimDark, false);
                CreateBox(street.transform, $"LampHead_{i}", lp + new Vector3(0f, 6.55f, 0f), new Vector3(0.85f, 0.55f, 0.85f), pal.lampGlow, false, true);
            }
        }

        // -------------------------------------------------------------------
        // Enterable Chapter 1 Cafe (IDENTICAL coordinates & interior layout!)
        // -------------------------------------------------------------------
        private static void BuildEnterableCafe(Transform parent, DowntownBuildingsConfig config, Palette pal)
        {
            GameObject cafe = new GameObject("Cafe_Greybox");
            cafe.transform.SetParent(parent, false);
            cafe.transform.localPosition = new Vector3(config.cafeCenterXZ.x, 0f, config.cafeCenterXZ.y);

            Material wallMat = CreateLitMaterial("CafeWall", config.cafeWallColor, 0.12f);
            Material floorMat = CreateLitMaterial("CafeFloor", config.cafeFloorColor, 0.18f);
            Material awningMat = CreateLitMaterial("CafeAwning", config.cafeAwningColor, 0.15f);
            Material woodMat = CreateLitMaterial("CafeWood", config.cafeWoodColor, 0.20f);
            Material cupMat = CreateLitMaterial("CafeCup", config.cafeCupColor, 0.40f);
            Material roofMat = CreateLitMaterial("CafeRoof", config.cafeRoofColor, 0.10f);
            Material glassMat = CreateTransparentMaterial("CafeGlass", config.glassTint);
            Material signBgMat = CreateUnlitMaterial("CafeSignBg", config.cafeSignBgColor);

            float w = config.cafeSizeXZ.x;
            float d = config.cafeSizeXZ.y;
            float hw = w * 0.5f;
            float hd = d * 0.5f;
            float h = config.cafeWallHeight;
            float t = config.cafeWallThickness;

            CreateBox(cafe.transform, "CafeFloor", new Vector3(0f, 0.02f, 0f), new Vector3(w, 0.04f, d), floorMat, true, true);
            CreateBox(cafe.transform, "Wall_East", new Vector3(hw - t * 0.5f, h * 0.5f, 0f), new Vector3(t, h, d), wallMat, true, true);
            GameObject southWall = CreateBox(cafe.transform, "Wall_South", new Vector3(0f, h * 0.5f, -hd + t * 0.5f), new Vector3(w, h, t), wallMat, true, false);

            float doorW = config.cafeDoorWidth;
            float doorCenterZ = 3.2f;
            float doorMinZ = doorCenterZ - doorW * 0.5f;
            float doorMaxZ = doorCenterZ + doorW * 0.5f;
            float westX = -hw + t * 0.5f;

            float northPierLen = hd - doorMaxZ;
            if (northPierLen > 0.2f)
            {
                CreateBox(cafe.transform, "Wall_West_NorthPier", new Vector3(westX, h * 0.5f, doorMaxZ + northPierLen * 0.5f), new Vector3(t, h, northPierLen), wallMat, true, true);
            }
            float lintelH = h - config.cafeDoorHeight;
            CreateBox(cafe.transform, "Wall_West_DoorHeader", new Vector3(westX, config.cafeDoorHeight + lintelH * 0.5f, doorCenterZ), new Vector3(t, lintelH, doorW), wallMat, true, true);
            float winStartZ = -hd + 1.6f;
            float winEndZ = doorMinZ - 1.2f;
            CreateBox(cafe.transform, "Wall_West_MidPier", new Vector3(westX, h * 0.5f, (winEndZ + doorMinZ) * 0.5f), new Vector3(t, h, doorMinZ - winEndZ), wallMat, true, true);
            CreateBox(cafe.transform, "Wall_West_SouthPier", new Vector3(westX, h * 0.5f, (-hd + winStartZ) * 0.5f), new Vector3(t, h, winStartZ - (-hd)), wallMat, true, true);
            BuildWindowOpeningZ(cafe.transform, "WestWindow", westX, winStartZ, winEndZ, t, h, config, wallMat, glassMat, pal.trimDark);

            // Crisp door jamb framing & warm glowing flanking sconces
            CreateBox(cafe.transform, "DoorJamb_N", new Vector3(westX - 0.16f, config.cafeDoorHeight * 0.5f, doorMaxZ), new Vector3(0.28f, config.cafeDoorHeight, 0.22f), pal.trimDark, false, true);
            CreateBox(cafe.transform, "DoorJamb_S", new Vector3(westX - 0.16f, config.cafeDoorHeight * 0.5f, doorMinZ), new Vector3(0.28f, config.cafeDoorHeight, 0.22f), pal.trimDark, false, true);
            CreateBox(cafe.transform, "DoorSconce_N", new Vector3(-hw - 0.18f, 2.55f, doorMaxZ + 0.55f), new Vector3(0.24f, 0.42f, 0.24f), pal.lampGlow, false, true);
            CreateBox(cafe.transform, "DoorSconce_S", new Vector3(-hw - 0.18f, 2.55f, doorMinZ - 0.55f), new Vector3(0.24f, 0.42f, 0.24f), pal.lampGlow, false, true);

            float nWinMinX = -hw + 2.4f;
            float nWinMaxX = hw - 4.0f;
            float northZ = hd - t * 0.5f;
            CreateBox(cafe.transform, "Wall_North_WestPier", new Vector3((-hw + nWinMinX) * 0.5f, h * 0.5f, northZ), new Vector3(nWinMinX - (-hw), h, t), wallMat, true, true);
            CreateBox(cafe.transform, "Wall_North_EastPier", new Vector3((nWinMaxX + hw) * 0.5f, h * 0.5f, northZ), new Vector3(hw - nWinMaxX, h, t), wallMat, true, true);
            BuildWindowOpeningX(cafe.transform, "NorthWindow", northZ, nWinMinX, nWinMaxX, t, h, config, wallMat, glassMat, pal.trimDark);

            // Striped red/cream continuous front fascia awning with slim dark-steel posts
            float awningY = config.cafeDoorHeight + 0.28f;
            float awningSpanZ = (doorMaxZ + 0.9f) - (winStartZ - 0.5f);
            float awningCenterZ = ((doorMaxZ + 0.9f) + (winStartZ - 0.5f)) * 0.5f;
            int stripes = 11;
            float stripeW = awningSpanZ / stripes;
            for (int s = 0; s < stripes; s++)
            {
                float sz = awningCenterZ - awningSpanZ * 0.5f + (s + 0.5f) * stripeW;
                Material sm = (s % 2 == 0) ? awningMat : pal.trimCream;
                GameObject slat = CreateBox(cafe.transform, $"AwningStripe_{s}", new Vector3(-hw - 1.25f, awningY, sz), new Vector3(2.5f, 0.22f, stripeW - 0.03f), sm, false, true);
                slat.transform.localRotation = Quaternion.Euler(0f, 0f, 12f);
            }

            float postH = awningY - 0.22f;
            CreateCylinder(cafe.transform, "AwningPost_N", new Vector3(-hw - 2.35f, postH * 0.5f, doorMaxZ + 0.65f), 0.09f, postH, pal.trimDark, false);
            CreateCylinder(cafe.transform, "AwningPost_Mid", new Vector3(-hw - 2.35f, postH * 0.5f, doorMinZ - 0.55f), 0.09f, postH, pal.trimDark, false);
            CreateCylinder(cafe.transform, "AwningPost_S", new Vector3(-hw - 2.35f, postH * 0.5f, winStartZ - 0.25f), 0.09f, postH, pal.trimDark, false);

            CreateBox(cafe.transform, "CafeCornice", new Vector3(0f, h - 0.12f, 0f), new Vector3(w + 0.5f, 0.28f, d + 0.5f), pal.trimDark, false, true);

            // Rich south exterior facade (wainscot, showcase window, shutters & flowerbox — all hide on entry!)
            GameObject southWainscot = CreateBox(cafe.transform, "SouthWainscot", new Vector3(0f, 0.72f, -hd - 0.06f), new Vector3(w + 0.08f, 1.44f, 0.12f), woodMat, false, false);
            GameObject southWinFrame = CreateBox(cafe.transform, "SouthDisplayFrame", new Vector3(0.5f, 2.45f, -hd - 0.08f), new Vector3(11.4f, 1.85f, 0.14f), pal.trimDark, false, false);
            GameObject southWinPane = CreateBox(cafe.transform, "SouthDisplayGlass", new Vector3(0.5f, 2.45f, -hd - 0.15f), new Vector3(10.8f, 1.50f, 0.06f), pal.windowLit, false, false);
            GameObject southWinMull = CreateBox(cafe.transform, "SouthDisplayMullion", new Vector3(0.5f, 2.45f, -hd - 0.19f), new Vector3(0.18f, 1.60f, 0.08f), pal.trimDark, false, false);
            GameObject southShutL = CreateBox(cafe.transform, "SouthShutter_L", new Vector3(-5.65f, 2.45f, -hd - 0.11f), new Vector3(0.85f, 1.85f, 0.12f), awningMat, false, false);
            GameObject southShutR = CreateBox(cafe.transform, "SouthShutter_R", new Vector3(6.65f, 2.45f, -hd - 0.11f), new Vector3(0.85f, 1.85f, 0.12f), awningMat, false, false);
            GameObject southBox = CreateBox(cafe.transform, "SouthFlowerBox", new Vector3(0.5f, 1.38f, -hd - 0.36f), new Vector3(10.4f, 0.42f, 0.56f), woodMat, false, false);
            GameObject southHedge = CreateBox(cafe.transform, "SouthFlowerGreen", new Vector3(0.5f, 1.68f, -hd - 0.36f), new Vector3(9.8f, 0.32f, 0.44f), pal.foliage, false, false);

            // Forecourt apron + welcome mat + wooden planters + cozy chalkboard A-frame menu sign
            Material forecourtMat = CreateLitMaterial("CafeForecourt", new Color32(184, 180, 170, 255), 0.12f);
            CreateBox(cafe.transform, "ForecourtApron", new Vector3(-hw - 5.3f, -0.02f, 2.0f), new Vector3(10.6f, 0.04f, d + 6.0f), forecourtMat, true, true);
            CreateBox(cafe.transform, "EntranceMat", new Vector3(-hw - 0.6f, 0.03f, doorCenterZ), new Vector3(1.8f, 0.04f, doorW - 0.4f), awningMat, false, true);

            CreateBox(cafe.transform, "Planter_N", new Vector3(-hw - 1.2f, 0.42f, 6.95f), new Vector3(1.1f, 0.84f, 1.6f), woodMat, true, true);
            CreateSphere(cafe.transform, "PlanterBush_N", new Vector3(-hw - 1.2f, 1.15f, 6.95f), 0.52f, pal.foliage);
            CreateBox(cafe.transform, "Planter_S", new Vector3(-hw - 1.2f, 0.42f, -6.95f), new Vector3(1.1f, 0.84f, 1.6f), woodMat, true, true);
            CreateSphere(cafe.transform, "PlanterBush_S", new Vector3(-hw - 1.2f, 1.15f, -6.95f), 0.52f, pal.foliage);

            GameObject menuA = CreateBox(cafe.transform, "MenuBoard_A", new Vector3(-hw - 3.6f, 0.65f, -4.6f), new Vector3(0.10f, 1.2f, 0.85f), pal.trimDark, false, true);
            menuA.transform.localRotation = Quaternion.Euler(0f, -15f, -10f);
            GameObject menuB = CreateBox(cafe.transform, "MenuBoard_B", new Vector3(-hw - 3.3f, 0.65f, -4.6f), new Vector3(0.10f, 1.2f, 0.85f), woodMat, false, true);
            menuB.transform.localRotation = Quaternion.Euler(0f, -15f, 10f);

            GameObject cafeSign = BuildCafeSign(cafe.transform, new Vector3(-hw - 0.1f, h + 1.05f, doorCenterZ), signBgMat, pal.trimDark);

            // --- Interior props (exact Chapter 1 positions preserved!) ---
            GameObject props = new GameObject("InteriorProps");
            props.transform.SetParent(cafe.transform, false);

            CreateBox(props.transform, "Counter", new Vector3(hw - 3.6f, 0.55f, 0.2f), new Vector3(1.4f, 1.1f, 9.0f), woodMat, true, true);

            Vector3 victimTablePos = new Vector3(-3.2f, 0f, 3.0f);
            BuildTable(props.transform, "VictimsTable", victimTablePos, woodMat, true);
            CreateCylinder(props.transform, "Drink_1", victimTablePos + new Vector3(-0.38f, 0.97f, 0.16f), 0.14f, 0.30f, cupMat, false);
            CreateCylinder(props.transform, "Drink_2", victimTablePos + new Vector3(0.35f, 0.97f, 0.22f), 0.14f, 0.30f, cupMat, false);
            CreateCylinder(props.transform, "Drink_3", victimTablePos + new Vector3(0.02f, 0.97f, -0.34f), 0.14f, 0.30f, cupMat, false);

            BuildTable(props.transform, "OtherTable_SW", new Vector3(-4.5f, 0f, -3.5f), woodMat, false);
            BuildTable(props.transform, "OtherTable_SC", new Vector3(1.8f, 0f, -4.0f), woodMat, false);
            BuildTable(props.transform, "OtherTable_NC", new Vector3(2.4f, 0f, 3.6f), woodMat, false);

            // Auto-hiding roof slab + parapet coping + HVAC box
            GameObject roof = CreateBox(cafe.transform, "CafeRoof", new Vector3(0f, h + 0.18f, 0f), new Vector3(w + 0.4f, 0.36f, d + 0.4f), roofMat, false, false);
            GameObject roofHvac = CreateBox(cafe.transform, "CafeRoofHVAC", new Vector3(4.5f, h + 0.78f, -3.2f), new Vector3(3.2f, 0.9f, 2.4f), pal.roofCap, false, false);

            GameObject triggerGo = new GameObject("InteriorRoofTrigger");
            triggerGo.transform.SetParent(cafe.transform, false);
            triggerGo.transform.localPosition = new Vector3(0f, h * 0.5f, 0f);
            BoxCollider trigger = triggerGo.AddComponent<BoxCollider>();
            trigger.isTrigger = true;
            trigger.size = new Vector3(w - t * 2f, h, d - t * 2f);
            InteriorRoofToggle toggle = triggerGo.AddComponent<InteriorRoofToggle>();
            var hideList = new List<Renderer>
            {
                roof.GetComponent<Renderer>(),
                roofHvac.GetComponent<Renderer>(),
                southWall.GetComponent<Renderer>(),
                southWainscot.GetComponent<Renderer>(),
                southWinFrame.GetComponent<Renderer>(),
                southWinPane.GetComponent<Renderer>(),
                southWinMull.GetComponent<Renderer>(),
                southShutL.GetComponent<Renderer>(),
                southShutR.GetComponent<Renderer>(),
                southBox.GetComponent<Renderer>(),
                southHedge.GetComponent<Renderer>()
            };
            hideList.AddRange(cafeSign.GetComponentsInChildren<Renderer>(true));
            toggle.Configure(hideList.ToArray());
        }

        private static void BuildWindowOpeningZ(
            Transform parent, string name, float x, float zMin, float zMax,
            float thickness, float wallH, DowntownBuildingsConfig config,
            Material wallMat, Material glassMat, Material frameMat)
        {
            float span = zMax - zMin;
            float cz = (zMin + zMax) * 0.5f;
            float sillH = config.cafeWindowSillHeight;
            float winH = config.cafeWindowHeight;
            float topH = wallH - (sillH + winH);

            CreateBox(parent, $"{name}_Sill", new Vector3(x, sillH * 0.5f, cz), new Vector3(thickness, sillH, span), wallMat, true, true);
            CreateBox(parent, $"{name}_Header", new Vector3(x, sillH + winH + topH * 0.5f, cz), new Vector3(thickness, topH, span), wallMat, true, true);
            CreateBox(parent, $"{name}_Glass", new Vector3(x, sillH + winH * 0.5f, cz), new Vector3(0.08f, winH, span), glassMat, true, false);
            CreateBox(parent, $"{name}_Mullion", new Vector3(x, sillH + winH * 0.5f, cz), new Vector3(0.18f, winH, 0.14f), frameMat, false, true);
            CreateBox(parent, $"{name}_TrimSill", new Vector3(x - 0.18f, sillH, cz), new Vector3(0.28f, 0.14f, span + 0.3f), frameMat, false, true);
        }

        private static void BuildWindowOpeningX(
            Transform parent, string name, float z, float xMin, float xMax,
            float thickness, float wallH, DowntownBuildingsConfig config,
            Material wallMat, Material glassMat, Material frameMat)
        {
            float span = xMax - xMin;
            float cx = (xMin + xMax) * 0.5f;
            float sillH = config.cafeWindowSillHeight;
            float winH = config.cafeWindowHeight;
            float topH = wallH - (sillH + winH);

            CreateBox(parent, $"{name}_Sill", new Vector3(cx, sillH * 0.5f, z), new Vector3(span, sillH, thickness), wallMat, true, true);
            CreateBox(parent, $"{name}_Header", new Vector3(cx, sillH + winH + topH * 0.5f, z), new Vector3(span, topH, thickness), wallMat, true, true);
            CreateBox(parent, $"{name}_Glass", new Vector3(cx, sillH + winH * 0.5f, z), new Vector3(span, winH, 0.08f), glassMat, true, false);
            CreateBox(parent, $"{name}_MullionL", new Vector3(cx - span * 0.22f, sillH + winH * 0.5f, z), new Vector3(0.16f, winH, 0.18f), frameMat, false, true);
            CreateBox(parent, $"{name}_MullionR", new Vector3(cx + span * 0.22f, sillH + winH * 0.5f, z), new Vector3(0.16f, winH, 0.18f), frameMat, false, true);
            CreateBox(parent, $"{name}_TrimSill", new Vector3(cx, sillH, z + 0.18f), new Vector3(span + 0.3f, 0.14f, 0.28f), frameMat, false, true);
        }

        private static void BuildTable(Transform parent, string name, Vector3 localPos, Material woodMat, bool threeChairs)
        {
            GameObject group = new GameObject(name);
            group.transform.SetParent(parent, false);
            group.transform.localPosition = localPos;

            CreateCylinder(group.transform, "TableTop", new Vector3(0f, 0.78f, 0f), 0.85f, 0.08f, woodMat, false);
            CreateCylinder(group.transform, "TablePedestal", new Vector3(0f, 0.39f, 0f), 0.14f, 0.78f, woodMat, false);

            CapsuleCollider blocker = group.AddComponent<CapsuleCollider>();
            blocker.center = new Vector3(0f, 0.9f, 0f);
            blocker.radius = 0.95f;
            blocker.height = 1.8f;

            int chairs = threeChairs ? 3 : 2;
            for (int i = 0; i < chairs; i++)
            {
                float angle = (i / (float)chairs) * Mathf.PI * 2f + 0.4f;
                Vector3 stoolPos = new Vector3(Mathf.Cos(angle) * 1.25f, 0.25f, Mathf.Sin(angle) * 1.25f);
                CreateCylinder(group.transform, $"Chair_{i + 1}", stoolPos, 0.28f, 0.50f, woodMat, false);
            }
        }

        private static GameObject BuildCafeSign(Transform parent, Vector3 localPos, Material bgMat, Material frameMat)
        {
            GameObject signRoot = new GameObject("CafeSign");
            signRoot.transform.SetParent(parent, false);
            signRoot.transform.localPosition = localPos;
            signRoot.transform.localRotation = Quaternion.Euler(0f, 90f, 0f);

            CreateBox(signRoot.transform, "SignPost_L", new Vector3(-2.3f, -1.05f, 0.16f), new Vector3(0.22f, 1.15f, 0.22f), frameMat, false, false).isStatic = false;
            CreateBox(signRoot.transform, "SignPost_R", new Vector3(2.3f, -1.05f, 0.16f), new Vector3(0.22f, 1.15f, 0.22f), frameMat, false, false).isStatic = false;

            CreateBox(signRoot.transform, "SignFrame", new Vector3(0f, 0f, 0.22f), new Vector3(7.1f, 1.95f, 0.18f), frameMat, false, false).isStatic = false;
            CreateBox(signRoot.transform, "SignPlate", new Vector3(0f, 0f, 0.10f), new Vector3(6.7f, 1.6f, 0.16f), bgMat, false, false).isStatic = false;

            GameObject textGo = new GameObject("SignText");
            textGo.transform.SetParent(signRoot.transform, false);
            textGo.transform.localPosition = new Vector3(0f, 0f, -0.01f);
            TextMesh tm = textGo.AddComponent<TextMesh>();
            tm.text = "CAFE";
            tm.anchor = TextAnchor.MiddleCenter;
            tm.alignment = TextAlignment.Center;
            tm.fontStyle = FontStyle.Bold;
            tm.fontSize = 48;
            tm.characterSize = 0.25f;
            tm.color = new Color32(252, 244, 224, 255);

            Font font = Resources.GetBuiltinResource<Font>("LegacyRuntime.ttf") ?? Resources.GetBuiltinResource<Font>("Arial.ttf");
            if (font != null)
            {
                tm.font = font;
                textGo.GetComponent<MeshRenderer>().sharedMaterial = font.material;
            }
            return signRoot;
        }

        private static GameObject CreateSphere(Transform parent, string name, Vector3 localPos, float radius, Material mat)
        {
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Sphere);
            go.name = name;
            go.transform.SetParent(parent, false);
            go.transform.localPosition = localPos;
            go.transform.localScale = Vector3.one * (radius * 2f);
            go.GetComponent<MeshRenderer>().sharedMaterial = mat;
            Object.DestroyImmediate(go.GetComponent<Collider>());
            go.isStatic = true;
            return go;
        }

        private static void CreateLeafyCrown(Transform parent, string name, Vector3 center, float radius, Material mat, int seed)
        {
            float yaw = seed * 1.1f;
            CreateSphere(parent, name + "_Main", center, radius, mat);
            CreateSphere(parent, name + "_PuffA", center + new Vector3(Mathf.Cos(yaw) * radius * 0.58f, -radius * 0.22f, Mathf.Sin(yaw) * radius * 0.58f), radius * 0.72f, mat);
            CreateSphere(parent, name + "_PuffB", center + new Vector3(-Mathf.Cos(yaw + 0.8f) * radius * 0.55f, -radius * 0.26f, -Mathf.Sin(yaw + 0.8f) * radius * 0.55f), radius * 0.66f, mat);
        }

        private static GameObject CreateBox(
            Transform parent, string name, Vector3 localPos, Vector3 scale,
            Material mat, bool addCollider, bool markStatic)
        {
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Cube);
            go.name = name;
            go.transform.SetParent(parent, false);
            go.transform.localPosition = localPos;
            go.transform.localScale = scale;
            go.GetComponent<MeshRenderer>().sharedMaterial = mat;
            if (!addCollider) Object.DestroyImmediate(go.GetComponent<Collider>());
            go.isStatic = markStatic;
            return go;
        }

        private static GameObject CreateCylinder(
            Transform parent, string name, Vector3 localPos, float radius, float height,
            Material mat, bool addCollider)
        {
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Cylinder);
            go.name = name;
            go.transform.SetParent(parent, false);
            go.transform.localPosition = localPos;
            go.transform.localScale = new Vector3(radius * 2f, height * 0.5f, radius * 2f);
            go.GetComponent<MeshRenderer>().sharedMaterial = mat;
            Object.DestroyImmediate(go.GetComponent<Collider>());
            if (addCollider) go.AddComponent<MeshCollider>().sharedMesh = go.GetComponent<MeshFilter>().sharedMesh;
            go.isStatic = true;
            return go;
        }

        private static Material CreateLitMaterial(string name, Color color, float smoothness)
        {
            Shader shader = GraphicsSettings.currentRenderPipeline != null
                ? Shader.Find("Universal Render Pipeline/Lit")
                    ?? Shader.Find("Universal Render Pipeline/Simple Lit")
                    ?? Shader.Find("Standard")
                : Shader.Find("Standard");

            Material mat = new Material(shader) { name = $"Mat_{name}", enableInstancing = true };
            if (mat.HasProperty("_BaseColor")) mat.SetColor("_BaseColor", color);
            if (mat.HasProperty("_Color")) mat.SetColor("_Color", color);
            if (mat.HasProperty("_Smoothness")) mat.SetFloat("_Smoothness", smoothness);
            if (mat.HasProperty("_Glossiness")) mat.SetFloat("_Glossiness", smoothness);

            AssetDatabase.CreateAsset(mat, $"{GeneratedFolder}/Mat_{name}.mat");
            return mat;
        }

        private static Material CreateTransparentMaterial(string name, Color color)
        {
            Material mat = CreateLitMaterial(name, color, 0.8f);
            if (mat.HasProperty("_Surface"))
            {
                mat.SetFloat("_Surface", 1f);
                mat.SetFloat("_Blend", 0f);
                mat.SetInt("_SrcBlend", (int)BlendMode.SrcAlpha);
                mat.SetInt("_DstBlend", (int)BlendMode.OneMinusSrcAlpha);
                mat.SetInt("_ZWrite", 0);
                mat.EnableKeyword("_SURFACE_TYPE_TRANSPARENT");
                mat.renderQueue = (int)RenderQueue.Transparent;
            }
            return mat;
        }

        private static Material CreateUnlitMaterial(string name, Color color)
        {
            Shader shader = GraphicsSettings.currentRenderPipeline != null
                ? Shader.Find("Universal Render Pipeline/Unlit")
                    ?? Shader.Find("Unlit/Color")
                    ?? Shader.Find("Standard")
                : Shader.Find("Unlit/Color") ?? Shader.Find("Standard");

            Material mat = new Material(shader) { name = $"Mat_{name}" };
            if (mat.HasProperty("_BaseColor")) mat.SetColor("_BaseColor", color);
            if (mat.HasProperty("_Color")) mat.SetColor("_Color", color);
            AssetDatabase.CreateAsset(mat, $"{GeneratedFolder}/Mat_{name}.mat");
            return mat;
        }

        private static DowntownBuildingsConfig LoadOrCreateConfig()
        {
            DowntownBuildingsConfig config = AssetDatabase.LoadAssetAtPath<DowntownBuildingsConfig>(ConfigPath);
            if (config == null)
            {
                config = ScriptableObject.CreateInstance<DowntownBuildingsConfig>();
                AssetDatabase.CreateAsset(config, ConfigPath);
                AssetDatabase.SaveAssets();
            }
            return config;
        }

        private static bool HasRoot(Scene scene, string rootName)
        {
            GameObject[] roots = scene.GetRootGameObjects();
            for (int i = 0; i < roots.Length; i++)
            {
                if (roots[i].name == rootName) return true;
            }
            return false;
        }

        private static void RemoveExistingRoots(Scene scene)
        {
            GameObject[] roots = scene.GetRootGameObjects();
            for (int i = roots.Length - 1; i >= 0; i--)
            {
                if (roots[i].name == RootObjectName)
                {
                    if (Application.isBatchMode) Object.DestroyImmediate(roots[i]);
                    else Undo.DestroyObjectImmediate(roots[i]);
                }
            }
        }

        private static void ResetGeneratedFolder()
        {
            if (AssetDatabase.IsValidFolder(GeneratedFolder)) AssetDatabase.DeleteAsset(GeneratedFolder);
            EnsureFolder(GeneratedFolder);
        }

        private static void EnsureFolder(string folderPath)
        {
            if (AssetDatabase.IsValidFolder(folderPath)) return;
            int lastSlash = folderPath.LastIndexOf('/');
            EnsureFolder(folderPath.Substring(0, lastSlash));
            AssetDatabase.CreateFolder(folderPath.Substring(0, lastSlash), folderPath.Substring(lastSlash + 1));
        }
    }
}
