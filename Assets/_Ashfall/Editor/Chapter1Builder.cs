using System.Collections.Generic;
using Ashfall.CameraRig;
using Ashfall.Chapter1;
using Ashfall.Data;
using Ashfall.Player;
using Ashfall.UI;
using Ashfall.Vehicles;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.SceneManagement;

namespace Ashfall.Editor
{
    public static class Chapter1Builder
    {
        private const string RootObjectName = "Ashfall_Chapter1";
        private const string CafeRootPath = "Ashfall_DowntownBuildings/Cafe_Greybox";
        private const string DataFolder = "Assets/_Ashfall/Data";
        private const string ConfigPath = DataFolder + "/DefaultChapter1Config.asset";
        private const string GeneratedFolder = "Assets/_Ashfall/Generated/Chapter1";

        [MenuItem("Ashfall/Build Chapter 1: The Last Cup")]
        public static void BuildChapter1()
        {
            EnsureFolder("Assets/_Ashfall");
            EnsureFolder(DataFolder);
            EnsureFolder("Assets/_Ashfall/Generated");

            Scene activeScene = SceneManager.GetActiveScene();
            if (!HasRoot(activeScene, "Ashfall_CityLayout")) CityLayoutBuilder.BuildCityLayout();
            if (!HasRoot(activeScene, "Ashfall_DowntownRoads")) DowntownRoadsBuilder.BuildDowntownRoads();
            if (!HasRoot(activeScene, "Ashfall_DowntownBuildings")) DowntownBuildingsBuilder.BuildDowntownBuildings();
            if (!HasRoot(activeScene, "Ashfall_NPCs")) NpcSpawnerBuilder.BuildDowntownNpcs();
            if (!HasRoot(activeScene, "Ashfall_PlayerRig")) PlayerRigBuilder.SetupPlayerRig();
            if (!HasRoot(activeScene, "Ashfall_Vehicles")) VehicleBuilder.BuildVehicles();

            Chapter1Config config = LoadOrCreateConfig();
            ResetGeneratedFolder();
            RemoveExistingRoots(activeScene);

            Transform cafe = FindCafeTransform(activeScene);
            if (cafe == null)
            {
                Debug.LogError("[Ashfall] Could not find Cafe_Greybox. Run Ashfall/Build Downtown Buildings & Cafe first.");
                return;
            }

            GameObject root = new GameObject(RootObjectName);
            if (!Application.isBatchMode)
            {
                Undo.RegisterCreatedObjectUndo(root, "Build Ashfall Chapter 1: The Last Cup");
            }

            Material markerMat = CreateLitMaterial("ClueBeacon", new Color32(248, 198, 68, 255), 0.35f);
            Material brassMat = CreateLitMaterial("BrassToken", new Color32(218, 174, 72, 255), 0.65f);
            Material watchBandMat = CreateLitMaterial("WatchBand", new Color32(42, 34, 30, 255), 0.25f);
            Material notebookMat = CreateLitMaterial("VictimNotebook", new Color32(58, 72, 92, 255), 0.20f);
            Material entryMat = CreateLitMaterial("EntryBeacon", new Color32(248, 198, 68, 255), 0.35f);

            // Subtle non-graphic scene props & two Cafe regular witnesses matching Chapter 1 clues
            BuildCanonProps(root.transform, cafe, brassMat, watchBandMat, notebookMat);
            BuildCafeRegularWitnesses(root.transform, cafe);

            // 7 interactive inspection hotspots positioned directly at the Cafe zones
            var hotspots = new List<InspectionHotspot>();
            if (config.clues != null)
            {
                for (int i = 0; i < config.clues.Length; i++)
                {
                    InspectionClueDef c = config.clues[i];
                    Vector3 worldPos = cafe.TransformPoint(c.cafeLocalOffset);
                    hotspots.Add(CreateHotspot(root.transform, c, worldPos, markerMat));
                }
            }

            // Gentle outdoor breadcrumb diamond outside the west Cafe door so players spot where Ch1 begins
            GameObject entryBeacon = BuildEntryBeacon(root.transform, cafe.TransformPoint(new Vector3(-12.6f, 0.9f, 3.2f)), entryMat);

            // Wire manager & HUD
            ArjunMovementController arjun = Object.FindFirstObjectByType<ArjunMovementController>();
            HighAngledFollowCamera cam = Object.FindFirstObjectByType<HighAngledFollowCamera>();
            PlayerVehicleInteraction vehInteract = Object.FindFirstObjectByType<PlayerVehicleInteraction>();

            Chapter1Manager mgr = root.AddComponent<Chapter1Manager>();
            mgr.Configure(config, arjun, cam, vehInteract, hotspots.ToArray(), entryBeacon);

            Chapter1Hud hud = root.AddComponent<Chapter1Hud>();
            hud.Configure(mgr);

            AssetDatabase.SaveAssets();
            AssetDatabase.Refresh();
            EditorSceneManager.MarkSceneDirty(activeScene);

            Debug.Log($"[Ashfall] Built '{RootObjectName}' with {hotspots.Count} Cafe inspection areas and Deduction Checkpoint.");
        }

        private static void BuildCanonProps(
            Transform parent,
            Transform cafe,
            Material brassMat,
            Material watchBandMat,
            Material notebookMat)
        {
            GameObject props = new GameObject("Ch1_Props");
            props.transform.SetParent(parent, false);

            // Victim's Table local center is (-3.2, 0.82, 3.0)
            Vector3 tableTop = cafe.TransformPoint(new Vector3(-3.2f, 0.82f, 3.0f));
            CreateProp(props.transform, "VictimNotebook", tableTop + new Vector3(-0.32f, 0.025f, -0.25f), new Vector3(0.28f, 0.04f, 0.36f), notebookMat, PrimitiveType.Cube);
            CreateProp(props.transform, "VictimWatchStrap", tableTop + new Vector3(0.18f, 0.02f, -0.18f), new Vector3(0.24f, 0.02f, 0.06f), watchBandMat, PrimitiveType.Cube);
            CreateProp(props.transform, "VictimWatchFace", tableTop + new Vector3(0.18f, 0.03f, -0.18f), new Vector3(0.10f, 0.02f, 0.10f), brassMat, PrimitiveType.Cylinder);
            // The "wristed coin" — actually brass Cafe Counter Token #14 caught on the watch clasp!
            CreateProp(props.transform, "CounterToken14_OnClasp", tableTop + new Vector3(0.27f, 0.03f, -0.15f), new Vector3(0.08f, 0.015f, 0.08f), brassMat, PrimitiveType.Cylinder);

            // Service counter brass order token tray (slot #14 visibly missing!)
            Vector3 counterTop = cafe.TransformPoint(new Vector3(7.4f, 1.12f, 1.85f));
            CreateProp(props.transform, "TokenRackBase", counterTop, new Vector3(0.45f, 0.04f, 1.15f), watchBandMat, PrimitiveType.Cube);
            for (int i = 0; i < 6; i++)
            {
                if (i == 3) continue; // visibly empty slot for missing Token #14!
                float zOff = -0.42f + i * 0.17f;
                CreateProp(props.transform, $"CounterToken_{i + 11}", counterTop + new Vector3(0f, 0.03f, zOff), new Vector3(0.11f, 0.015f, 0.11f), brassMat, PrimitiveType.Cylinder);
            }
        }

        private static void BuildCafeRegularWitnesses(Transform parent, Transform cafe)
        {
            // Place 2 background regular patrons beside the Witness & Other Tables hotspots using shared Blender FBXs.
            GameObject group = new GameObject("Ch1_WitnessPatrons");
            group.transform.SetParent(parent, false);

            SpawnStaticPatron(
                group.transform,
                "Regular_SouthTable",
                cafe.TransformPoint(new Vector3(0.45f, 0.04f, -4.0f)),
                110f,
                CharacterRigFactory.CreateNpcPalette("Crosswalk", new Color32(109, 86, 130, 255), new Color32(226, 182, 152, 255))
            );
            SpawnStaticPatron(
                group.transform,
                "Regular_NorthTable",
                cafe.TransformPoint(new Vector3(3.85f, 0.04f, 3.6f)),
                -90f,
                CharacterRigFactory.CreateNpcPalette("OuterPromenade", new Color32(176, 143, 66, 255), new Color32(216, 166, 130, 255))
            );
        }

        private static void SpawnStaticPatron(Transform parent, string name, Vector3 worldPos, float yaw, CharacterPalette palette)
        {
            GameObject rig = CharacterRigFactory.BuildCharacterRig(parent, name, 1.75f, palette, null);
            rig.transform.position = worldPos;
            rig.transform.rotation = Quaternion.Euler(0f, yaw, 0f);
        }

        private static InspectionHotspot CreateHotspot(
            Transform parent,
            InspectionClueDef def,
            Vector3 worldPos,
            Material markerMat)
        {
            GameObject go = new GameObject($"Hotspot_{def.clueId}");
            go.transform.SetParent(parent, false);
            go.transform.position = worldPos;

            GameObject diamond = GameObject.CreatePrimitive(PrimitiveType.Cube);
            diamond.name = "MarkerDiamond";
            Object.DestroyImmediate(diamond.GetComponent<Collider>());
            diamond.transform.SetParent(go.transform, false);
            diamond.transform.localPosition = new Vector3(0f, 0.65f, 0f);
            diamond.transform.localRotation = Quaternion.Euler(45f, 45f, 0f);
            diamond.transform.localScale = Vector3.one * 0.26f;
            Renderer rend = diamond.GetComponent<Renderer>();
            rend.sharedMaterial = markerMat;

            InspectionHotspot hotspot = go.AddComponent<InspectionHotspot>();
            hotspot.Configure(def.clueId, def.title, def.interactRadius, diamond.transform, rend);
            return hotspot;
        }

        private static GameObject BuildEntryBeacon(Transform parent, Vector3 worldPos, Material mat)
        {
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Cube);
            go.name = "CafeEntryBeacon";
            Object.DestroyImmediate(go.GetComponent<Collider>());
            go.transform.SetParent(parent, false);
            go.transform.position = worldPos + new Vector3(0f, 0.85f, 0f);
            go.transform.localRotation = Quaternion.Euler(45f, 45f, 0f);
            go.transform.localScale = Vector3.one * 0.34f;
            go.GetComponent<Renderer>().sharedMaterial = mat;
            return go;
        }

        private static void CreateProp(
            Transform parent,
            string name,
            Vector3 worldPos,
            Vector3 scale,
            Material mat,
            PrimitiveType type)
        {
            GameObject go = GameObject.CreatePrimitive(type);
            go.name = name;
            Object.DestroyImmediate(go.GetComponent<Collider>());
            go.transform.SetParent(parent, false);
            go.transform.position = worldPos;
            go.transform.localScale = scale;
            go.GetComponent<Renderer>().sharedMaterial = mat;
        }

        private static Chapter1Config LoadOrCreateConfig()
        {
            Chapter1Config cfg = AssetDatabase.LoadAssetAtPath<Chapter1Config>(ConfigPath);
            if (cfg == null)
            {
                cfg = ScriptableObject.CreateInstance<Chapter1Config>();
                cfg.ApplyDefaults();
                AssetDatabase.CreateAsset(cfg, ConfigPath);
                AssetDatabase.SaveAssets();
            }
            else
            {
                cfg.ApplyDefaults();
                EditorUtility.SetDirty(cfg);
                AssetDatabase.SaveAssets();
            }
            return cfg;
        }

        private static Transform FindCafeTransform(Scene scene)
        {
            GameObject[] roots = scene.GetRootGameObjects();
            for (int i = 0; i < roots.Length; i++)
            {
                if (roots[i].name == "Ashfall_DowntownBuildings")
                {
                    return roots[i].transform.Find("Cafe_Greybox");
                }
            }
            return null;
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
