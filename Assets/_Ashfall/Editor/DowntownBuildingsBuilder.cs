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
    public static class DowntownBuildingsBuilder
    {
        private const string RootObjectName = "Ashfall_DowntownBuildings";
        private const string CityLayoutRootName = "Ashfall_CityLayout";
        private const string RoadsRootName = "Ashfall_DowntownRoads";
        private const string DataFolder = "Assets/_Ashfall/Data";
        private const string ConfigPath = DataFolder + "/DefaultDowntownBuildingsConfig.asset";
        private const string GeneratedFolder = "Assets/_Ashfall/Generated/DowntownBuildings";

        private struct BuildingSpec
        {
            public string name;
            public Vector2 centerXZ; // local to Downtown plaza center
            public Vector2 sizeXZ;
            public float height;
            public int matIndex; // 0=concreteLight, 1=concreteWarm, 2=slateTower
            public bool hasRoofCap;
        }

        [MenuItem("Ashfall/Build Downtown Buildings & Cafe")]
        public static void BuildDowntownBuildings()
        {
            EnsureFolder("Assets/_Ashfall");
            EnsureFolder(DataFolder);
            EnsureFolder("Assets/_Ashfall/Generated");

            Scene activeScene = SceneManager.GetActiveScene();
            if (!HasRoot(activeScene, CityLayoutRootName))
            {
                CityLayoutBuilder.BuildCityLayout();
            }
            if (!HasRoot(activeScene, RoadsRootName))
            {
                DowntownRoadsBuilder.BuildDowntownRoads();
            }

            DowntownBuildingsConfig config = LoadOrCreateConfig();
            ResetGeneratedFolder();
            RemoveExistingRoots(activeScene);

            GameObject root = new GameObject(RootObjectName);
            root.transform.position = new Vector3(config.plazaCenterXZ.x, config.groundElevation, config.plazaCenterXZ.y);
            if (!Application.isBatchMode)
            {
                Undo.RegisterCreatedObjectUndo(root, "Build Ashfall Downtown Buildings & Cafe");
            }

            Material[] buildingMats =
            {
                CreateLitMaterial("ConcreteLight", config.concreteLight, 0.10f),
                CreateLitMaterial("ConcreteWarm", config.concreteWarm, 0.10f),
                CreateLitMaterial("SlateTower", config.slateTower, 0.25f)
            };
            Material roofCapMat = CreateLitMaterial("RoofCap", config.roofCap, 0.12f);

            BuildGreyboxCityBlocks(root.transform, buildingMats, roofCapMat);
            BuildEnterableCafe(root.transform, config);

            AssetDatabase.SaveAssets();
            AssetDatabase.Refresh();
            EditorSceneManager.MarkSceneDirty(activeScene);

            Debug.Log(
                $"[Ashfall] Built '{RootObjectName}' with greybox Downtown skyline and enterable Cafe " +
                $"at world ({config.plazaCenterXZ.x + config.cafeCenterXZ.x:F1}, {config.plazaCenterXZ.y + config.cafeCenterXZ.y:F1})."
            );
        }

        /// <summary>
        /// Places varied greybox massing across the Downtown blocks while respecting every road,
        /// sidewalk setback, the curved roundabout promenade, and south-to-north camera sightlines.
        /// </summary>
        private static void BuildGreyboxCityBlocks(Transform parent, Material[] mats, Material roofCapMat)
        {
            GameObject blocksRoot = new GameObject("CityBlocks");
            blocksRoot.transform.SetParent(parent, false);

            var specs = new List<BuildingSpec>
            {
                // --- North-central & North outer blocks (tallest skyline behind plaza) ---
                new BuildingSpec { name = "Tower_N1_W", centerXZ = new Vector2(-88f, 152f), sizeXZ = new Vector2(36f, 34f), height = 42f, matIndex = 2, hasRoofCap = true },
                new BuildingSpec { name = "Block_N1_E", centerXZ = new Vector2(-36f, 152f), sizeXZ = new Vector2(34f, 30f), height = 24f, matIndex = 0, hasRoofCap = true },
                new BuildingSpec { name = "Tower_N2_W", centerXZ = new Vector2(38f, 152f), sizeXZ = new Vector2(34f, 32f), height = 48f, matIndex = 2, hasRoofCap = true },
                new BuildingSpec { name = "Block_N2_E", centerXZ = new Vector2(90f, 152f), sizeXZ = new Vector2(34f, 30f), height = 28f, matIndex = 1, hasRoofCap = true },
                new BuildingSpec { name = "Block_NW_Corner", centerXZ = new Vector2(-170f, 152f), sizeXZ = new Vector2(46f, 36f), height = 18f, matIndex = 1, hasRoofCap = false },
                new BuildingSpec { name = "Block_NE_Corner", centerXZ = new Vector2(170f, 152f), sizeXZ = new Vector2(46f, 36f), height = 22f, matIndex = 0, hasRoofCap = true },

                // --- Inner north blocks flanking plaza (pushed clear of 41 m promenade) ---
                new BuildingSpec { name = "PlazaTower_NW_A", centerXZ = new Vector2(-82f, 76f), sizeXZ = new Vector2(36f, 34f), height = 34f, matIndex = 2, hasRoofCap = true },
                new BuildingSpec { name = "PlazaShop_NW_B", centerXZ = new Vector2(-38f, 84f), sizeXZ = new Vector2(28f, 22f), height = 14f, matIndex = 1, hasRoofCap = false },
                new BuildingSpec { name = "PlazaTower_NE_A", centerXZ = new Vector2(82f, 76f), sizeXZ = new Vector2(36f, 34f), height = 36f, matIndex = 0, hasRoofCap = true },
                new BuildingSpec { name = "PlazaShop_NE_B", centerXZ = new Vector2(38f, 84f), sizeXZ = new Vector2(28f, 22f), height = 16f, matIndex = 2, hasRoofCap = false },

                // --- West & East outer flanking blocks ---
                new BuildingSpec { name = "Block_W_NorthA", centerXZ = new Vector2(-170f, 76f), sizeXZ = new Vector2(44f, 32f), height = 22f, matIndex = 0, hasRoofCap = true },
                new BuildingSpec { name = "Block_W_NorthB", centerXZ = new Vector2(-170f, 34f), sizeXZ = new Vector2(40f, 26f), height = 14f, matIndex = 1, hasRoofCap = false },
                new BuildingSpec { name = "Block_E_NorthA", centerXZ = new Vector2(170f, 76f), sizeXZ = new Vector2(44f, 32f), height = 26f, matIndex = 2, hasRoofCap = true },
                new BuildingSpec { name = "Block_E_NorthB", centerXZ = new Vector2(170f, 34f), sizeXZ = new Vector2(40f, 26f), height = 16f, matIndex = 0, hasRoofCap = false },

                new BuildingSpec { name = "Block_W_SouthA", centerXZ = new Vector2(-170f, -38f), sizeXZ = new Vector2(42f, 28f), height = 12f, matIndex = 1, hasRoofCap = false },
                new BuildingSpec { name = "Block_W_SouthB", centerXZ = new Vector2(-170f, -80f), sizeXZ = new Vector2(44f, 30f), height = 10f, matIndex = 0, hasRoofCap = false },
                new BuildingSpec { name = "Block_E_SouthA", centerXZ = new Vector2(170f, -38f), sizeXZ = new Vector2(42f, 28f), height = 14f, matIndex = 0, hasRoofCap = false },
                new BuildingSpec { name = "Block_E_SouthB", centerXZ = new Vector2(170f, -80f), sizeXZ = new Vector2(44f, 30f), height = 12f, matIndex = 2, hasRoofCap = false },

                // --- Inner south blocks (kept low on south edge for clear follow-camera sightlines) ---
                new BuildingSpec { name = "PlazaShop_SW_A", centerXZ = new Vector2(-82f, -72f), sizeXZ = new Vector2(36f, 32f), height = 11f, matIndex = 1, hasRoofCap = false },
                new BuildingSpec { name = "PlazaShop_SW_B", centerXZ = new Vector2(-36f, -84f), sizeXZ = new Vector2(28f, 22f), height = 9f, matIndex = 0, hasRoofCap = false },
                // SE inner corner hosts the enterable Ch1 Cafe at (31, -53); flank it neatly on the east/south:
                new BuildingSpec { name = "PlazaShop_SE_East", centerXZ = new Vector2(88f, -72f), sizeXZ = new Vector2(34f, 34f), height = 12f, matIndex = 0, hasRoofCap = true },
                new BuildingSpec { name = "PlazaShop_SE_South", centerXZ = new Vector2(38f, -89f), sizeXZ = new Vector2(30f, 18f), height = 8f, matIndex = 1, hasRoofCap = false },

                // --- Outer south strip (low-rise so south camera isn't blocked) ---
                new BuildingSpec { name = "Block_SW_Corner", centerXZ = new Vector2(-170f, -152f), sizeXZ = new Vector2(46f, 34f), height = 10f, matIndex = 0, hasRoofCap = false },
                new BuildingSpec { name = "Block_S1_W", centerXZ = new Vector2(-88f, -152f), sizeXZ = new Vector2(36f, 30f), height = 9f, matIndex = 1, hasRoofCap = false },
                new BuildingSpec { name = "Block_S1_E", centerXZ = new Vector2(-36f, -152f), sizeXZ = new Vector2(32f, 28f), height = 8f, matIndex = 2, hasRoofCap = false },
                new BuildingSpec { name = "Block_S2_W", centerXZ = new Vector2(38f, -152f), sizeXZ = new Vector2(32f, 28f), height = 8f, matIndex = 1, hasRoofCap = false },
                new BuildingSpec { name = "Block_S2_E", centerXZ = new Vector2(90f, -152f), sizeXZ = new Vector2(34f, 30f), height = 10f, matIndex = 0, hasRoofCap = false },
                new BuildingSpec { name = "Block_SE_Corner", centerXZ = new Vector2(170f, -152f), sizeXZ = new Vector2(46f, 34f), height = 10f, matIndex = 2, hasRoofCap = false },
            };

            for (int i = 0; i < specs.Count; i++)
            {
                BuildingSpec s = specs[i];
                GameObject go = GameObject.CreatePrimitive(PrimitiveType.Cube);
                go.name = s.name;
                go.transform.SetParent(blocksRoot.transform, false);
                go.transform.localPosition = new Vector3(s.centerXZ.x, s.height * 0.5f, s.centerXZ.y);
                go.transform.localScale = new Vector3(s.sizeXZ.x, s.height, s.sizeXZ.y);
                go.GetComponent<MeshRenderer>().sharedMaterial = mats[s.matIndex % mats.Length];
                go.isStatic = true;

                if (s.hasRoofCap)
                {
                    GameObject cap = GameObject.CreatePrimitive(PrimitiveType.Cube);
                    cap.name = s.name + "_RoofCap";
                    cap.transform.SetParent(blocksRoot.transform, false);
                    cap.transform.localPosition = new Vector3(s.centerXZ.x, s.height + 0.5f, s.centerXZ.y);
                    cap.transform.localScale = new Vector3(s.sizeXZ.x - 4f, 1.0f, s.sizeXZ.y - 4f);
                    cap.GetComponent<MeshRenderer>().sharedMaterial = roofCapMat;
                    cap.isStatic = true;
                }
            }
        }

        /// <summary>
        /// Builds the enterable Ch1 greybox Cafe on the SE inner corner facing the South Avenue
        /// sidewalk and roundabout promenade. Includes all Ch1 spatial zones cleanly: entrance,
        /// window, counter, victim's table (with 3 cup cylinders), other tables, and witness space.
        /// Roof hides automatically when Arjun enters.
        /// </summary>
        private static void BuildEnterableCafe(Transform parent, DowntownBuildingsConfig config)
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

            // Floor slab (slightly above sidewalk at 0.04m so zero z-fighting, effortless step)
            CreateBox(cafe.transform, "CafeFloor", new Vector3(0f, 0.02f, 0f), new Vector3(w, 0.04f, d), floorMat, true, true);

            // Solid East wall (behind service counter)
            CreateBox(cafe.transform, "Wall_East", new Vector3(hw - t * 0.5f, h * 0.5f, 0f), new Vector3(t, h, d), wallMat, true, true);

            // Solid South wall (collider always active; renderer hides with roof for clean cutaway view)
            GameObject southWall = CreateBox(cafe.transform, "Wall_South", new Vector3(0f, h * 0.5f, -hd + t * 0.5f), new Vector3(w, h, t), wallMat, true, false);

            // West wall (front entrance facing Arjun's sidewalk spawn + front window overlooking avenue)
            float doorW = config.cafeDoorWidth;
            float doorCenterZ = 3.2f; // north-west side right next to roundabout promenade
            float doorMinZ = doorCenterZ - doorW * 0.5f;
            float doorMaxZ = doorCenterZ + doorW * 0.5f;
            float westX = -hw + t * 0.5f;

            // North corner pier next to doorway
            float northPierLen = hd - doorMaxZ;
            if (northPierLen > 0.2f)
            {
                CreateBox(cafe.transform, "Wall_West_NorthPier", new Vector3(westX, h * 0.5f, doorMaxZ + northPierLen * 0.5f), new Vector3(t, h, northPierLen), wallMat, true, true);
            }
            // Header above doorway
            float lintelH = h - config.cafeDoorHeight;
            CreateBox(cafe.transform, "Wall_West_DoorHeader", new Vector3(westX, config.cafeDoorHeight + lintelH * 0.5f, doorCenterZ), new Vector3(t, lintelH, doorW), wallMat, true, true);
            // South half of west wall with large front window
            float winStartZ = -hd + 1.6f;
            float winEndZ = doorMinZ - 1.2f;
            CreateBox(cafe.transform, "Wall_West_MidPier", new Vector3(westX, h * 0.5f, (winEndZ + doorMinZ) * 0.5f), new Vector3(t, h, doorMinZ - winEndZ), wallMat, true, true);
            CreateBox(cafe.transform, "Wall_West_SouthPier", new Vector3(westX, h * 0.5f, (-hd + winStartZ) * 0.5f), new Vector3(t, h, winStartZ - (-hd)), wallMat, true, true);
            BuildWindowOpeningZ(cafe.transform, "WestWindow", westX, winStartZ, winEndZ, t, h, config, wallMat, glassMat);

            // North wall (plaza-facing wall with wide panoramic window)
            float nWinMinX = -hw + 2.4f;
            float nWinMaxX = hw - 4.0f;
            float northZ = hd - t * 0.5f;
            CreateBox(cafe.transform, "Wall_North_WestPier", new Vector3((-hw + nWinMinX) * 0.5f, h * 0.5f, northZ), new Vector3(nWinMinX - (-hw), h, t), wallMat, true, true);
            CreateBox(cafe.transform, "Wall_North_EastPier", new Vector3((nWinMaxX + hw) * 0.5f, h * 0.5f, northZ), new Vector3(hw - nWinMaxX, h, t), wallMat, true, true);
            BuildWindowOpeningX(cafe.transform, "NorthWindow", northZ, nWinMinX, nWinMaxX, t, h, config, wallMat, glassMat);

            // Warm cafe entrance awning & sign above west doorway (unmistakable landmark!)
            GameObject awning = CreateBox(
                cafe.transform,
                "EntranceAwning",
                new Vector3(-hw - 1.4f, config.cafeDoorHeight + 0.35f, doorCenterZ),
                new Vector3(2.8f, 0.25f, doorW + 1.8f),
                awningMat,
                false,
                true
            );
            awning.transform.localRotation = Quaternion.Euler(0f, 0f, 12f);

            // Forecourt sidewalk apron connecting South Avenue east sidewalk edge cleanly to the Cafe door
            Material forecourtMat = CreateLitMaterial("CafeForecourt", new Color32(190, 186, 174, 255), 0.12f);
            CreateBox(cafe.transform, "ForecourtApron", new Vector3(-hw - 5.3f, -0.02f, 2.0f), new Vector3(10.6f, 0.04f, d + 6.0f), forecourtMat, true, true);

            // Small forecourt welcome mat leading directly into doorway
            CreateBox(cafe.transform, "EntranceMat", new Vector3(-hw - 0.6f, 0.03f, doorCenterZ), new Vector3(1.8f, 0.04f, doorW - 0.4f), awningMat, false, true);

            // Signboard on top of awning facing west toward South Avenue spawn
            GameObject cafeSign = BuildCafeSign(cafe.transform, new Vector3(-hw - 0.2f, h + 1.55f, doorCenterZ), signBgMat);

            // --- Interior greybox props (Ch1 spatial zones, generous aisles >= 2.5m) ---
            GameObject props = new GameObject("InteriorProps");
            props.transform.SetParent(cafe.transform, false);

            // Counter along east wall (service area)
            CreateBox(props.transform, "Counter", new Vector3(hw - 3.6f, 0.55f, 0.2f), new Vector3(1.4f, 1.1f, 9.0f), woodMat, true, true);

            // Victim's Table near NW window sightline + 3 clearly readable cup cylinders
            Vector3 victimTablePos = new Vector3(-3.2f, 0f, 3.0f);
            BuildTable(props.transform, "VictimsTable", victimTablePos, woodMat, true);
            CreateCylinder(props.transform, "Drink_1", victimTablePos + new Vector3(-0.38f, 0.97f, 0.16f), 0.14f, 0.30f, cupMat, false);
            CreateCylinder(props.transform, "Drink_2", victimTablePos + new Vector3(0.35f, 0.97f, 0.22f), 0.14f, 0.30f, cupMat, false);
            CreateCylinder(props.transform, "Drink_3", victimTablePos + new Vector3(0.02f, 0.97f, -0.34f), 0.14f, 0.30f, cupMat, false);

            // Other tables (plenty of clearance around doorway, counter, and victim's table)
            BuildTable(props.transform, "OtherTable_SW", new Vector3(-4.5f, 0f, -3.5f), woodMat, false);
            BuildTable(props.transform, "OtherTable_SC", new Vector3(1.8f, 0f, -4.0f), woodMat, false);
            BuildTable(props.transform, "OtherTable_NC", new Vector3(2.4f, 0f, 3.6f), woodMat, false);

            // Auto-hiding roof slab (visible outside and on map; hidden when Arjun walks inside!)
            GameObject roof = CreateBox(cafe.transform, "CafeRoof", new Vector3(0f, h + 0.18f, 0f), new Vector3(w + 0.4f, 0.36f, d + 0.4f), roofMat, false, false);
            Renderer roofRenderer = roof.GetComponent<Renderer>();

            // Interior trigger box covering walkable floor inside walls
            GameObject triggerGo = new GameObject("InteriorRoofTrigger");
            triggerGo.transform.SetParent(cafe.transform, false);
            triggerGo.transform.localPosition = new Vector3(0f, h * 0.5f, 0f);
            BoxCollider trigger = triggerGo.AddComponent<BoxCollider>();
            trigger.isTrigger = true;
            trigger.size = new Vector3(w - t * 2f, h, d - t * 2f);
            InteriorRoofToggle toggle = triggerGo.AddComponent<InteriorRoofToggle>();
            var hideList = new List<Renderer> { roofRenderer, southWall.GetComponent<Renderer>() };
            hideList.AddRange(cafeSign.GetComponentsInChildren<Renderer>(true));
            toggle.Configure(hideList.ToArray());
        }

        private static void BuildWindowOpeningZ(
            Transform parent, string name, float x, float zMin, float zMax,
            float thickness, float wallH, DowntownBuildingsConfig config,
            Material wallMat, Material glassMat)
        {
            float span = zMax - zMin;
            float cz = (zMin + zMax) * 0.5f;
            float sillH = config.cafeWindowSillHeight;
            float winH = config.cafeWindowHeight;
            float topH = wallH - (sillH + winH);

            CreateBox(parent, $"{name}_Sill", new Vector3(x, sillH * 0.5f, cz), new Vector3(thickness, sillH, span), wallMat, true, true);
            CreateBox(parent, $"{name}_Header", new Vector3(x, sillH + winH + topH * 0.5f, cz), new Vector3(thickness, topH, span), wallMat, true, true);
            CreateBox(parent, $"{name}_Glass", new Vector3(x, sillH + winH * 0.5f, cz), new Vector3(0.08f, winH, span), glassMat, true, false);
        }

        private static void BuildWindowOpeningX(
            Transform parent, string name, float z, float xMin, float xMax,
            float thickness, float wallH, DowntownBuildingsConfig config,
            Material wallMat, Material glassMat)
        {
            float span = xMax - xMin;
            float cx = (xMin + xMax) * 0.5f;
            float sillH = config.cafeWindowSillHeight;
            float winH = config.cafeWindowHeight;
            float topH = wallH - (sillH + winH);

            CreateBox(parent, $"{name}_Sill", new Vector3(cx, sillH * 0.5f, z), new Vector3(span, sillH, thickness), wallMat, true, true);
            CreateBox(parent, $"{name}_Header", new Vector3(cx, sillH + winH + topH * 0.5f, z), new Vector3(span, topH, thickness), wallMat, true, true);
            CreateBox(parent, $"{name}_Glass", new Vector3(cx, sillH + winH * 0.5f, z), new Vector3(span, winH, 0.08f), glassMat, true, false);
        }

        private static void BuildTable(Transform parent, string name, Vector3 localPos, Material woodMat, bool threeChairs)
        {
            GameObject group = new GameObject(name);
            group.transform.SetParent(parent, false);
            group.transform.localPosition = localPos;

            CreateCylinder(group.transform, "TableTop", new Vector3(0f, 0.78f, 0f), 0.85f, 0.08f, woodMat, false);
            CreateCylinder(group.transform, "TablePedestal", new Vector3(0f, 0.39f, 0f), 0.14f, 0.78f, woodMat, false);

            // Tall smooth blocker keeps characters sliding cleanly around tables instead of stepping onto tabletops.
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

        private static GameObject BuildCafeSign(Transform parent, Vector3 localPos, Material bgMat)
        {
            GameObject signRoot = new GameObject("CafeSign");
            signRoot.transform.SetParent(parent, false);
            signRoot.transform.localPosition = localPos;
            // Face west toward Arjun on South Avenue; billboard keeps it crisp from top-down & angled views.
            signRoot.transform.localRotation = Quaternion.Euler(0f, 90f, 0f);

            GameObject plate = CreateBox(signRoot.transform, "SignPlate", new Vector3(0f, 0f, 0.12f), new Vector3(6.8f, 1.8f, 0.18f), bgMat, false, false);
            plate.isStatic = false;

            GameObject textGo = new GameObject("SignText");
            textGo.transform.SetParent(signRoot.transform, false);
            textGo.transform.localPosition = Vector3.zero;
            textGo.transform.localRotation = Quaternion.identity;

            TextMesh tm = textGo.AddComponent<TextMesh>();
            tm.text = "CAFE";
            tm.anchor = TextAnchor.MiddleCenter;
            tm.alignment = TextAlignment.Center;
            tm.fontStyle = FontStyle.Bold;
            tm.fontSize = 48;
            tm.characterSize = 0.26f;
            tm.color = new Color32(252, 244, 224, 255);

            Font font = Resources.GetBuiltinResource<Font>("LegacyRuntime.ttf") ?? Resources.GetBuiltinResource<Font>("Arial.ttf");
            if (font != null)
            {
                tm.font = font;
                textGo.GetComponent<MeshRenderer>().sharedMaterial = font.material;
            }

            // Also keep the Cafe sign crisp without clipping against the roof
            signRoot.AddComponent<CityLabelBillboard>();
            return signRoot;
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
            if (!addCollider)
            {
                Object.DestroyImmediate(go.GetComponent<Collider>());
            }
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
            if (addCollider)
            {
                go.AddComponent<MeshCollider>().sharedMesh = go.GetComponent<MeshFilter>().sharedMesh;
            }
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

            AssetDatabase.CreateAsset(mat, $"{GeneratedFolder}/Mat_{name}.mat");
            return mat;
        }

        private static Material CreateTransparentMaterial(string name, Color color)
        {
            Material mat = CreateLitMaterial(name, color, 0.8f);
            // Enable simple alpha transparency in URP/Lit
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
            if (AssetDatabase.IsValidFolder(GeneratedFolder))
            {
                AssetDatabase.DeleteAsset(GeneratedFolder);
            }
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
