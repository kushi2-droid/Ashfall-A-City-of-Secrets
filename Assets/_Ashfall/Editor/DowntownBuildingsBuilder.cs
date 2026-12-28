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
    /// Builds all 28 architecturally detailed stylized low-poly Downtown buildings across 4
    /// distinct archetypes (Glass Curtain-Wall Skyscraper, Art-Deco Office, Plaza Corner Shopfront,
    /// Low-Rise Coastal Townhouse), the Downtown roundabout fountain & streetlamp streetscape,
    /// and the enterable Chapter 1 Cafe with patio & mullioned windows.
    /// Shares a compact palette of ~14 static URP materials to stay fast in WebGL.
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
            public Material trimDark;
            public Material trimCream;
            public Material windowDark;
            public Material windowLit;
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
                Undo.RegisterCreatedObjectUndo(root, "Build Ashfall Downtown Buildings & Cafe");
            }

            Palette pal = new Palette
            {
                facades = new[]
                {
                    CreateLitMaterial("ConcreteLight", config.concreteLight, 0.12f),
                    CreateLitMaterial("ConcreteWarm", config.concreteWarm, 0.12f),
                    CreateLitMaterial("SlateTower", config.slateTower, 0.28f),
                    CreateLitMaterial("CoastalTerracotta", new Color32(186, 126, 98, 255), 0.12f),
                    CreateLitMaterial("HarborNavy", new Color32(78, 96, 118, 255), 0.22f),
                },
                roofCap = CreateLitMaterial("RoofCap", config.roofCap, 0.12f),
                trimDark = CreateLitMaterial("TrimDark", new Color32(52, 58, 68, 255), 0.24f),
                trimCream = CreateLitMaterial("TrimCream", new Color32(228, 222, 208, 255), 0.14f),
                windowDark = CreateLitMaterial("WindowDark", new Color32(54, 78, 102, 255), 0.65f),
                windowLit = CreateUnlitMaterial("WindowWarmGlow", new Color32(246, 214, 146, 255)),
                awnings = new[]
                {
                    CreateLitMaterial("AwningBurgundy", new Color32(158, 58, 52, 255), 0.14f),
                    CreateLitMaterial("AwningTeal", new Color32(44, 124, 118, 255), 0.14f),
                    CreateLitMaterial("AwningOchre", new Color32(198, 152, 56, 255), 0.14f),
                    CreateLitMaterial("AwningNavy", new Color32(48, 72, 108, 255), 0.14f),
                },
                water = CreateLitMaterial("PlazaWater", new Color32(68, 162, 192, 255), 0.80f),
                foliage = CreateLitMaterial("PlazaFoliage", new Color32(58, 112, 54, 255), 0.08f),
                trunk = CreateLitMaterial("PlazaTrunk", new Color32(96, 72, 52, 255), 0.08f),
                lampGlow = CreateUnlitMaterial("LampGlow", new Color32(255, 240, 198, 255)),
            };

            BuildDesignedCityBlocks(root.transform, pal);
            BuildPlazaStreetscape(root.transform, pal);
            BuildEnterableCafe(root.transform, config, pal);

            AssetDatabase.SaveAssets();
            AssetDatabase.Refresh();
            EditorSceneManager.MarkSceneDirty(activeScene);

            Debug.Log(
                $"[Ashfall] Built '{RootObjectName}' with 28 detailed Downtown buildings, plaza fountain/streetlamps, and polished enterable Cafe."
            );
        }

        // -------------------------------------------------------------------
        // 28 Detailed Downtown Buildings Across 4 Archetypes
        // -------------------------------------------------------------------
        private static void BuildDesignedCityBlocks(Transform parent, Palette pal)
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

            for (int i = 0; i < specs.Count; i++)
            {
                BuildArchetypeBuilding(blocksRoot.transform, specs[i], pal, i);
            }
        }

        private static void BuildArchetypeBuilding(Transform parent, BuildingSpec s, Palette pal, int seed)
        {
            GameObject host = new GameObject(s.name);
            host.transform.SetParent(parent, false);
            host.transform.localPosition = new Vector3(s.centerXZ.x, 0f, s.centerXZ.y);

            Material facade = pal.facades[s.matIndex % pal.facades.Length];
            Material awning = pal.awnings[s.awningIndex % pal.awnings.Length];
            float w = s.sizeXZ.x;
            float d = s.sizeXZ.y;
            float h = s.height;

            // Main solid structural box (single collider per building keeps physics crisp & WebGL-fast!)
            CreateBox(host.transform, "Core", new Vector3(0f, h * 0.5f, 0f), new Vector3(w, h, d), facade, true, true);

            // Ground-floor podium band & lobby cornice
            float podiumH = Mathf.Min(4.6f, h * 0.42f);
            CreateBox(host.transform, "PodiumBand", new Vector3(0f, podiumH, 0f), new Vector3(w + 0.9f, 0.7f, d + 0.9f), pal.trimCream, false, true);
            CreateBox(host.transform, "RoofCornice", new Vector3(0f, h + 0.4f, 0f), new Vector3(w + 1.1f, 0.8f, d + 1.1f), pal.trimDark, false, true);

            // Ground storefront glass strips & colorful awning on plaza/street side
            CreateBox(host.transform, "ShopGlass_X", new Vector3(0f, podiumH * 0.48f, 0f), new Vector3(w + 0.24f, podiumH * 0.62f, d * 0.72f), pal.windowDark, false, true);
            CreateBox(host.transform, "ShopGlass_Z", new Vector3(0f, podiumH * 0.48f, 0f), new Vector3(w * 0.72f, podiumH * 0.62f, d + 0.24f), pal.windowDark, false, true);

            float awningSide = s.centerXZ.y >= 0f ? -1f : 1f;
            GameObject aw = CreateBox(host.transform, "Awning", new Vector3(0f, podiumH - 0.55f, awningSide * (d * 0.5f + 1.1f)), new Vector3(w * 0.62f, 0.28f, 2.2f), awning, false, true);
            aw.transform.localRotation = Quaternion.Euler(awningSide * -10f, 0f, 0f);

            // Upper-story horizontal window bands across all 4 facades (interleaved with occasional warm lit floor!)
            int floors = Mathf.Max(1, Mathf.FloorToInt((h - podiumH - 1.2f) / 3.8f));
            for (int f = 0; f < floors; f++)
            {
                float fy = podiumH + 2.2f + f * 3.8f;
                if (fy > h - 1.0f) break;
                Material winMat = ((seed + f) % 5 == 0) ? pal.windowLit : pal.windowDark;
                CreateBox(host.transform, $"WinBandX_{f}", new Vector3(0f, fy, 0f), new Vector3(w + 0.20f, 1.55f, d * 0.80f), winMat, false, true);
                CreateBox(host.transform, $"WinBandZ_{f}", new Vector3(0f, fy, 0f), new Vector3(w * 0.80f, 1.55f, d + 0.20f), winMat, false, true);
            }

            // Archetype-specific silhouettes & rooftop details
            switch (s.style)
            {
                case ArchStyle.GlassTower:
                    // Vertical structural mullions
                    for (int m = -1; m <= 1; m++)
                    {
                        CreateBox(host.transform, $"MullionX_{m}", new Vector3(m * w * 0.28f, h * 0.5f, 0f), new Vector3(1.1f, h, d + 0.5f), pal.trimDark, false, true);
                        CreateBox(host.transform, $"MullionZ_{m}", new Vector3(0f, h * 0.5f, m * d * 0.28f), new Vector3(w + 0.5f, h, 1.1f), pal.trimDark, false, true);
                    }
                    // Stepped setback crown + glowing penthouse band + spire
                    float crownH = 9.5f;
                    CreateBox(host.transform, "CrownTier", new Vector3(0f, h + crownH * 0.5f, 0f), new Vector3(w * 0.66f, crownH, d * 0.66f), facade, false, true);
                    CreateBox(host.transform, "CrownGlass", new Vector3(0f, h + crownH * 0.52f, 0f), new Vector3(w * 0.68f, 3.2f, d * 0.68f), pal.windowLit, false, true);
                    CreateBox(host.transform, "CrownCap", new Vector3(0f, h + crownH + 0.5f, 0f), new Vector3(w * 0.72f, 1.0f, d * 0.72f), pal.trimDark, false, true);
                    CreateCylinder(host.transform, "Spire", new Vector3(0f, h + crownH + 4.8f, 0f), 0.35f, 8.0f, pal.trimDark, false);
                    break;

                case ArchStyle.ArtDecoOffice:
                    // Corner pilasters + stepped roof parapet + skylight/mechanical penthouse
                    for (int sx = -1; sx <= 1; sx += 2)
                    {
                        for (int sz = -1; sz <= 1; sz += 2)
                        {
                            CreateBox(host.transform, $"Pilaster_{sx}_{sz}", new Vector3(sx * (w * 0.5f), h * 0.5f, sz * (d * 0.5f)), new Vector3(1.6f, h + 0.8f, 1.6f), pal.trimCream, false, true);
                        }
                    }
                    CreateBox(host.transform, "Penthouse", new Vector3(w * 0.14f, h + 2.4f, -d * 0.12f), new Vector3(w * 0.38f, 3.4f, d * 0.36f), pal.roofCap, false, true);
                    CreateCylinder(host.transform, "WaterTower", new Vector3(-w * 0.24f, h + 3.2f, d * 0.18f), 2.4f, 3.8f, pal.trimDark, false);
                    break;

                case ArchStyle.CornerShop:
                    // Crisp upper cornice lip + rooftop AC units
                    CreateBox(host.transform, "MidLedge", new Vector3(0f, h * 0.65f, 0f), new Vector3(w + 0.6f, 0.45f, d + 0.6f), pal.trimCream, false, true);
                    CreateBox(host.transform, "HVAC_A", new Vector3(-w * 0.22f, h + 1.15f, d * 0.16f), new Vector3(4.2f, 1.4f, 3.2f), pal.roofCap, false, true);
                    CreateBox(host.transform, "HVAC_B", new Vector3(w * 0.18f, h + 0.95f, -d * 0.18f), new Vector3(3.0f, 1.0f, 2.8f), pal.trimDark, false, true);
                    break;

                case ArchStyle.LowTownhouse:
                    // Subtle parapet roof cap & skylight trim
                    CreateBox(host.transform, "RoofSkylight", new Vector3(0f, h + 1.0f, 0f), new Vector3(w * 0.44f, 0.8f, d * 0.40f), pal.windowDark, false, true);
                    break;
            }
        }

        // -------------------------------------------------------------------
        // Downtown Roundabout Fountain, Planters & Sidewalk Streetlamps
        // -------------------------------------------------------------------
        private static void BuildPlazaStreetscape(Transform parent, Palette pal)
        {
            GameObject street = new GameObject("PlazaStreetscape");
            street.transform.SetParent(parent, false);

            // Roundabout centerpiece fountain (clear iconic silhouette from street level & above)
            CreateCylinder(street.transform, "FountainBasin", new Vector3(0f, 0.95f, 0f), 4.8f, 1.15f, pal.trimCream, false);
            CreateCylinder(street.transform, "FountainWater", new Vector3(0f, 1.56f, 0f), 4.1f, 0.18f, pal.water, false);
            CreateCylinder(street.transform, "FountainPedestal", new Vector3(0f, 2.75f, 0f), 1.25f, 2.5f, pal.trimCream, false);
            CreateCylinder(street.transform, "FountainBowl", new Vector3(0f, 4.0f, 0f), 2.3f, 0.42f, pal.trimCream, false);
            CreateCylinder(street.transform, "FountainUpperWater", new Vector3(0f, 4.24f, 0f), 1.95f, 0.10f, pal.water, false);
            CreateCylinder(street.transform, "FountainJet", new Vector3(0f, 5.25f, 0f), 0.30f, 2.0f, pal.water, false);
            CreateSphere(street.transform, "FountainSpray", new Vector3(0f, 6.25f, 0f), 0.55f, pal.lampGlow);

            // 6 low-poly multi-puff plaza trees set back near outer grass edge so the fountain stays unobstructed
            for (int i = 0; i < 6; i++)
            {
                float a = (i / 6f) * Mathf.PI * 2f + 0.52f;
                Vector3 tp = new Vector3(Mathf.Cos(a) * 12.2f, 0.17f, Mathf.Sin(a) * 12.2f);
                CreateCylinder(street.transform, $"PlazaTreeTrunk_{i}", tp + new Vector3(0f, 1.5f, 0f), 0.34f, 3.0f, pal.trunk, false);
                CreateLeafyCrown(street.transform, $"PlazaTreeCanopy_{i}", tp + new Vector3(0f, 3.85f, 0f), 1.85f, pal.foliage, i);
            }

            // 8 classic warm sidewalk streetlamps around the outer roundabout promenade (radius ~41.5m)
            for (int i = 0; i < 8; i++)
            {
                float a = (i / 8f) * Mathf.PI * 2f + 0.39f; // tucked in the corners between the 4 crosswalks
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

            float nWinMinX = -hw + 2.4f;
            float nWinMaxX = hw - 4.0f;
            float northZ = hd - t * 0.5f;
            CreateBox(cafe.transform, "Wall_North_WestPier", new Vector3((-hw + nWinMinX) * 0.5f, h * 0.5f, northZ), new Vector3(nWinMinX - (-hw), h, t), wallMat, true, true);
            CreateBox(cafe.transform, "Wall_North_EastPier", new Vector3((nWinMaxX + hw) * 0.5f, h * 0.5f, northZ), new Vector3(hw - nWinMaxX, h, t), wallMat, true, true);
            BuildWindowOpeningX(cafe.transform, "NorthWindow", northZ, nWinMinX, nWinMaxX, t, h, config, wallMat, glassMat, pal.trimDark);

            // Continuous aligned front fascia awning with slim steel support posts
            float awningY = config.cafeDoorHeight + 0.28f;
            float awningSpanZ = (doorMaxZ + 0.9f) - (winStartZ - 0.5f);
            float awningCenterZ = ((doorMaxZ + 0.9f) + (winStartZ - 0.5f)) * 0.5f;
            GameObject awning = CreateBox(
                cafe.transform, "EntranceAwning",
                new Vector3(-hw - 1.25f, awningY, awningCenterZ),
                new Vector3(2.5f, 0.22f, awningSpanZ), awningMat, false, true
            );
            awning.transform.localRotation = Quaternion.Euler(0f, 0f, 12f);

            // Three slim dark-steel corner & mid posts grounding the awning to the forecourt
            float postBottom = 0.0f;
            float postH = awningY - 0.22f - postBottom;
            CreateCylinder(cafe.transform, "AwningPost_N", new Vector3(-hw - 2.35f, postH * 0.5f, doorMaxZ + 0.65f), 0.09f, postH, pal.trimDark, false);
            CreateCylinder(cafe.transform, "AwningPost_Mid", new Vector3(-hw - 2.35f, postH * 0.5f, doorMinZ - 0.55f), 0.09f, postH, pal.trimDark, false);
            CreateCylinder(cafe.transform, "AwningPost_S", new Vector3(-hw - 2.35f, postH * 0.5f, winStartZ - 0.25f), 0.09f, postH, pal.trimDark, false);

            // Decorative dark cornice band wrapping the top of the Cafe
            CreateBox(cafe.transform, "CafeCornice", new Vector3(0f, h - 0.12f, 0f), new Vector3(w + 0.5f, 0.28f, d + 0.5f), pal.trimDark, false, true);

            // South exterior architectural wainscot & framed showcase window strip (hides with south wall on entry!)
            GameObject southWainscot = CreateBox(cafe.transform, "SouthWainscot", new Vector3(0f, 0.72f, -hd - 0.06f), new Vector3(w + 0.08f, 1.44f, 0.12f), woodMat, false, false);
            GameObject southWinFrame = CreateBox(cafe.transform, "SouthDisplayFrame", new Vector3(0.5f, 2.45f, -hd - 0.08f), new Vector3(11.4f, 1.85f, 0.14f), pal.trimDark, false, false);
            GameObject southWinPane = CreateBox(cafe.transform, "SouthDisplayGlass", new Vector3(0.5f, 2.45f, -hd - 0.11f), new Vector3(10.8f, 1.50f, 0.08f), pal.windowLit, false, false);
            GameObject southWinMull = CreateBox(cafe.transform, "SouthDisplayMullion", new Vector3(0.5f, 2.45f, -hd - 0.13f), new Vector3(0.18f, 1.60f, 0.12f), pal.trimDark, false, false);

            // Forecourt apron + welcome mat + cozy wooden planter boxes with rounded bushes (clear of spawn & doorway!)
            Material forecourtMat = CreateLitMaterial("CafeForecourt", new Color32(184, 180, 170, 255), 0.12f);
            CreateBox(cafe.transform, "ForecourtApron", new Vector3(-hw - 5.3f, -0.02f, 2.0f), new Vector3(10.6f, 0.04f, d + 6.0f), forecourtMat, true, true);
            CreateBox(cafe.transform, "EntranceMat", new Vector3(-hw - 0.6f, 0.03f, doorCenterZ), new Vector3(1.8f, 0.04f, doorW - 0.4f), awningMat, false, true);

            CreateBox(cafe.transform, "Planter_N", new Vector3(-hw - 1.2f, 0.42f, 6.95f), new Vector3(1.1f, 0.84f, 1.6f), woodMat, true, true);
            CreateSphere(cafe.transform, "PlanterBush_N", new Vector3(-hw - 1.2f, 1.15f, 6.95f), 0.52f, pal.foliage);
            CreateBox(cafe.transform, "Planter_S", new Vector3(-hw - 1.2f, 0.42f, -6.95f), new Vector3(1.1f, 0.84f, 1.6f), woodMat, true, true);
            CreateSphere(cafe.transform, "PlanterBush_S", new Vector3(-hw - 1.2f, 1.15f, -6.95f), 0.52f, pal.foliage);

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
            Renderer roofRenderer = roof.GetComponent<Renderer>();

            GameObject triggerGo = new GameObject("InteriorRoofTrigger");
            triggerGo.transform.SetParent(cafe.transform, false);
            triggerGo.transform.localPosition = new Vector3(0f, h * 0.5f, 0f);
            BoxCollider trigger = triggerGo.AddComponent<BoxCollider>();
            trigger.isTrigger = true;
            trigger.size = new Vector3(w - t * 2f, h, d - t * 2f);
            InteriorRoofToggle toggle = triggerGo.AddComponent<InteriorRoofToggle>();
            var hideList = new List<Renderer>
            {
                roofRenderer,
                roofHvac.GetComponent<Renderer>(),
                southWall.GetComponent<Renderer>(),
                southWainscot.GetComponent<Renderer>(),
                southWinFrame.GetComponent<Renderer>(),
                southWinPane.GetComponent<Renderer>(),
                southWinMull.GetComponent<Renderer>()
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
            // Mullion divider bar
            CreateBox(parent, $"{name}_Mullion", new Vector3(x, sillH + winH * 0.5f, cz), new Vector3(0.18f, winH, 0.14f), frameMat, false, true);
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
            // Two crisp vertical mullion bars across wide north window
            CreateBox(parent, $"{name}_MullionL", new Vector3(cx - span * 0.22f, sillH + winH * 0.5f, z), new Vector3(0.16f, winH, 0.18f), frameMat, false, true);
            CreateBox(parent, $"{name}_MullionR", new Vector3(cx + span * 0.22f, sillH + winH * 0.5f, z), new Vector3(0.16f, winH, 0.18f), frameMat, false, true);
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
            // Fixed flush facing west toward the plaza & doorway — never floats detached at odd angles
            signRoot.transform.localRotation = Quaternion.Euler(0f, 90f, 0f);

            // Twin support brackets anchoring sign directly into roof fascia/cornice
            CreateBox(signRoot.transform, "SignPost_L", new Vector3(-2.3f, -1.05f, 0.16f), new Vector3(0.22f, 1.15f, 0.22f), frameMat, false, false).isStatic = false;
            CreateBox(signRoot.transform, "SignPost_R", new Vector3(2.3f, -1.05f, 0.16f), new Vector3(0.22f, 1.15f, 0.22f), frameMat, false, false).isStatic = false;

            GameObject frame = CreateBox(signRoot.transform, "SignFrame", new Vector3(0f, 0f, 0.22f), new Vector3(7.1f, 1.95f, 0.18f), frameMat, false, false);
            frame.isStatic = false;
            GameObject plate = CreateBox(signRoot.transform, "SignPlate", new Vector3(0f, 0f, 0.10f), new Vector3(6.7f, 1.6f, 0.16f), bgMat, false, false);
            plate.isStatic = false;

            GameObject textGo = new GameObject("SignText");
            textGo.transform.SetParent(signRoot.transform, false);
            textGo.transform.localPosition = new Vector3(0f, 0f, -0.01f);
            textGo.transform.localRotation = Quaternion.identity;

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

            Material mat = new Material(shader) { name = $"Mat_{name}" };
            if (mat.HasProperty("_BaseColor")) mat.SetColor("_BaseColor", color);
            if (mat.HasProperty("_Color")) mat.SetColor("_Color", color);
            if (mat.HasProperty("_Smoothness")) mat.SetFloat("_Smoothness", smoothness);
            if (mat.HasProperty("_Glossiness")) mat.SetFloat("_Glossiness", smoothness);
            mat.enableInstancing = true;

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
