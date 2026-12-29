using Ashfall.CameraRig;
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
    public static class VehicleBuilder
    {
        private const string RootObjectName = "Ashfall_Vehicles";
        private const string CityLayoutRootName = "Ashfall_CityLayout";
        private const string RoadsRootName = "Ashfall_DowntownRoads";
        private const string PlayerRigRootName = "Ashfall_PlayerRig";
        private const string DataFolder = "Assets/_Ashfall/Data";
        private const string SedanConfigPath = DataFolder + "/DefaultSedanConfig.asset";
        private const string MotoConfigPath = DataFolder + "/DefaultMotorcycleConfig.asset";
        private const string GeneratedFolder = "Assets/_Ashfall/Generated/Vehicles";

        [MenuItem("Ashfall/Build Downtown Vehicles")]
        public static void BuildVehicles()
        {
            EnsureFolder("Assets/_Ashfall");
            EnsureFolder(DataFolder);
            EnsureFolder("Assets/_Ashfall/Generated");

            Scene activeScene = SceneManager.GetActiveScene();
            if (!HasRoot(activeScene, CityLayoutRootName)) CityLayoutBuilder.BuildCityLayout();
            if (!HasRoot(activeScene, RoadsRootName)) DowntownRoadsBuilder.BuildDowntownRoads();

            VehicleConfig sedanConfig = LoadOrCreateConfig(SedanConfigPath, true);
            VehicleConfig motoConfig = LoadOrCreateConfig(MotoConfigPath, false);

            ResetGeneratedFolder();
            RemoveExistingRoots(activeScene);

            GameObject root = new GameObject(RootObjectName);
            if (!Application.isBatchMode)
            {
                Undo.RegisterCreatedObjectUndo(root, "Build Ashfall Downtown Vehicles");
            }

            Material tireMat = CreateLitMaterial("TireRubber", new Color32(28, 30, 34, 255), 0.12f);
            Material headlightMat = CreateUnlitMaterial("Headlight", new Color32(255, 246, 204, 255));
            Material taillightMat = CreateUnlitMaterial("Taillight", new Color32(180, 38, 34, 255));
            Material brakeGlowMat = CreateUnlitMaterial("BrakeGlow", new Color32(255, 64, 48, 255));
            Material beamMat = CreateTransparentUnlitMaterial("HeadlightBeam", new Color(1f, 0.94f, 0.72f, 0.12f));

            // Parked neatly in the east lane of South Avenue right next to the Cafe forecourt & Arjun's spawn.
            VehicleController sedan = BuildSedan(root.transform, new Vector3(158.6f, 0.38f, 2.0f), sedanConfig, tireMat, headlightMat, taillightMat, brakeGlowMat, beamMat);
            VehicleController moto = BuildMotorcycle(root.transform, new Vector3(158.6f, 0.38f, -6.5f), motoConfig, tireMat, headlightMat, taillightMat, brakeGlowMat, beamMat);

            WireIntoPlayerRig(activeScene, new[] { sedan, moto });

            AssetDatabase.SaveAssets();
            AssetDatabase.Refresh();
            EditorSceneManager.MarkSceneDirty(activeScene);

            Debug.Log("[Ashfall] Built 'Ashfall_Vehicles' with 1 Sedan and 1 Motorcycle beside the Downtown Cafe forecourt.");
        }

        private static VehicleController BuildSedan(
            Transform parent, Vector3 pos, VehicleConfig config,
            Material tireMat, Material headlightMat, Material taillightMat,
            Material brakeGlowMat, Material beamMat)
        {
            GameObject go = new GameObject("Vehicle_Sedan");
            go.transform.SetParent(parent, false);
            go.transform.position = pos;

            go.AddComponent<Rigidbody>();
            go.AddComponent<BoxCollider>();

            GameObject visual = new GameObject("Visual");
            visual.transform.SetParent(go.transform, false);

            Material bodyMat = CreateLitMaterial("SedanBody", config.primaryColor, 0.45f);
            Material trimMat = CreateLitMaterial("SedanTrim", config.secondaryColor, 0.25f);
            Material glassMat = CreateLitMaterial("SedanGlass", config.glassColor, 0.78f);

            // Lower body chassis
            CreateDecorBox(visual.transform, "Chassis", new Vector3(0f, 0.62f, 0f), new Vector3(1.92f, 0.68f, 4.35f), bodyMat);
            // Upper cabin
            CreateDecorBox(visual.transform, "Cabin", new Vector3(0f, 1.24f, -0.18f), new Vector3(1.66f, 0.60f, 2.15f), bodyMat);
            // Front & rear windshields (slightly proud of cabin so unmistakable front/back silhouette)
            CreateDecorBox(visual.transform, "WindshieldFront", new Vector3(0f, 1.24f, 0.90f), new Vector3(1.48f, 0.44f, 0.08f), glassMat);
            CreateDecorBox(visual.transform, "WindshieldRear", new Vector3(0f, 1.24f, -1.26f), new Vector3(1.48f, 0.44f, 0.08f), glassMat);
            // Bumpers
            CreateDecorBox(visual.transform, "BumperFront", new Vector3(0f, 0.40f, 2.20f), new Vector3(1.94f, 0.22f, 0.16f), trimMat);
            CreateDecorBox(visual.transform, "BumperRear", new Vector3(0f, 0.40f, -2.20f), new Vector3(1.94f, 0.22f, 0.16f), trimMat);
            // Headlights & taillights
            CreateDecorBox(visual.transform, "Headlight_L", new Vector3(-0.66f, 0.68f, 2.20f), new Vector3(0.36f, 0.18f, 0.08f), headlightMat);
            CreateDecorBox(visual.transform, "Headlight_R", new Vector3(0.66f, 0.68f, 2.20f), new Vector3(0.36f, 0.18f, 0.08f), headlightMat);
            CreateDecorBox(visual.transform, "Taillight_L", new Vector3(-0.66f, 0.68f, -2.20f), new Vector3(0.38f, 0.18f, 0.08f), taillightMat);
            CreateDecorBox(visual.transform, "Taillight_R", new Vector3(0.66f, 0.68f, -2.20f), new Vector3(0.38f, 0.18f, 0.08f), taillightMat);

            // 4 wheels
            float wheelR = 0.36f;
            Transform[] wheels =
            {
                CreateWheel(visual.transform, "Wheel_FL", new Vector3(-0.92f, wheelR,  1.34f), wheelR, 0.26f, tireMat),
                CreateWheel(visual.transform, "Wheel_FR", new Vector3( 0.92f, wheelR,  1.34f), wheelR, 0.26f, tireMat),
                CreateWheel(visual.transform, "Wheel_RL", new Vector3(-0.92f, wheelR, -1.34f), wheelR, 0.26f, tireMat),
                CreateWheel(visual.transform, "Wheel_RR", new Vector3( 0.92f, wheelR, -1.34f), wheelR, 0.26f, tireMat),
            };

            // Front/rear wheel spheres glide smoothly over 0.10 m sidewalks while the raised BoxCollider
            // chassis crashes solidly into buildings, walls, vehicles, and the central plaza plinth.
            AddWheelSkid(go, new Vector3(0f, wheelR,  1.34f), wheelR);
            AddWheelSkid(go, new Vector3(0f, wheelR, -1.34f), wheelR);

            // Keep crisp emissive headlight lenses & bright crimson brake-light glow (no blocky ground rectangles!)
            GameObject brakeL = CreateDecorBoxRet(visual.transform, "BrakeGlow_L", new Vector3(-0.66f, 0.68f, -2.26f), new Vector3(0.46f, 0.24f, 0.06f), brakeGlowMat);
            GameObject brakeR = CreateDecorBoxRet(visual.transform, "BrakeGlow_R", new Vector3(0.66f, 0.68f, -2.26f), new Vector3(0.46f, 0.24f, 0.06f), brakeGlowMat);

            VehicleController ctrl = go.AddComponent<VehicleController>();
            ctrl.Configure(config, visual.transform, wheels, wheelR, null, null, new[] { brakeL, brakeR });
            return ctrl;
        }

        private static VehicleController BuildMotorcycle(
            Transform parent, Vector3 pos, VehicleConfig config,
            Material tireMat, Material headlightMat, Material taillightMat,
            Material brakeGlowMat, Material beamMat)
        {
            GameObject go = new GameObject("Vehicle_Motorcycle");
            go.transform.SetParent(parent, false);
            go.transform.position = pos;

            go.AddComponent<Rigidbody>();
            go.AddComponent<BoxCollider>();

            GameObject visual = new GameObject("Visual");
            visual.transform.SetParent(go.transform, false);

            Material bodyMat = CreateLitMaterial("MotoBody", config.primaryColor, 0.50f);
            Material frameMat = CreateLitMaterial("MotoFrame", config.secondaryColor, 0.30f);

            // Sleek frame & tank
            CreateDecorBox(visual.transform, "Frame", new Vector3(0f, 0.62f, 0f), new Vector3(0.42f, 0.34f, 1.45f), frameMat);
            CreateDecorBox(visual.transform, "Tank", new Vector3(0f, 0.92f, 0.22f), new Vector3(0.48f, 0.32f, 0.72f), bodyMat);
            CreateDecorBox(visual.transform, "Seat", new Vector3(0f, 0.80f, -0.45f), new Vector3(0.36f, 0.16f, 0.74f), frameMat);
            // Handlebars
            CreateDecorBox(visual.transform, "Fork", new Vector3(0f, 0.98f, 0.76f), new Vector3(0.18f, 0.60f, 0.18f), frameMat);
            CreateDecorBox(visual.transform, "Handlebars", new Vector3(0f, 1.24f, 0.68f), new Vector3(0.92f, 0.08f, 0.10f), frameMat);
            // Headlight & taillight
            CreateDecorBox(visual.transform, "Headlight", new Vector3(0f, 1.02f, 0.88f), new Vector3(0.24f, 0.20f, 0.08f), headlightMat);
            CreateDecorBox(visual.transform, "Taillight", new Vector3(0f, 0.86f, -0.86f), new Vector3(0.24f, 0.14f, 0.08f), taillightMat);

            // 2 wheels
            float wheelR = 0.36f;
            Transform[] wheels =
            {
                CreateWheel(visual.transform, "Wheel_F", new Vector3(0f, wheelR,  0.84f), wheelR, 0.18f, tireMat),
                CreateWheel(visual.transform, "Wheel_R", new Vector3(0f, wheelR, -0.82f), wheelR, 0.22f, tireMat),
            };

            // Articulated seated detective rider shown only while Arjun is riding the motorcycle.
            CharacterPalette riderPalette = CharacterRigFactory.CreateArjunPalette();
            GameObject rider = CharacterRigFactory.BuildSeatedRiderRig(
                visual.transform,
                "RiderVisual",
                riderPalette,
                CreateLitMaterial
            );
            rider.SetActive(false);

            AddWheelSkid(go, new Vector3(0f, wheelR,  0.84f), wheelR);
            AddWheelSkid(go, new Vector3(0f, wheelR, -0.82f), wheelR);

            GameObject motoBrake = CreateDecorBoxRet(visual.transform, "BrakeGlow_R", new Vector3(0f, 0.86f, -0.92f), new Vector3(0.32f, 0.20f, 0.06f), brakeGlowMat);

            VehicleController ctrl = go.AddComponent<VehicleController>();
            ctrl.Configure(config, visual.transform, wheels, wheelR, rider, null, new[] { motoBrake });
            return ctrl;
        }

        private static void WireIntoPlayerRig(Scene scene, VehicleController[] vehicles)
        {
            GameObject[] roots = scene.GetRootGameObjects();
            for (int i = 0; i < roots.Length; i++)
            {
                if (roots[i].name != PlayerRigRootName)
                {
                    continue;
                }

                Transform arjunT = roots[i].transform.Find("Arjun");
                Transform camT = roots[i].transform.Find("FollowCamera");
                ArjunMovementController arjun = arjunT != null ? arjunT.GetComponent<ArjunMovementController>() : null;
                HighAngledFollowCamera cam = camT != null ? camT.GetComponent<HighAngledFollowCamera>() : null;

                PlayerVehicleInteraction interaction = roots[i].GetComponent<PlayerVehicleInteraction>();
                if (interaction == null)
                {
                    interaction = roots[i].AddComponent<PlayerVehicleInteraction>();
                }
                interaction.Configure(arjun, cam, vehicles);

                ScaleCheckHud hud = roots[i].GetComponent<ScaleCheckHud>();
                if (hud != null)
                {
                    hud.SetVehicleInteraction(interaction);
                }
            }
        }

        private static void AddWheelSkid(GameObject host, Vector3 center, float radius)
        {
            SphereCollider sc = host.AddComponent<SphereCollider>();
            sc.center = center;
            sc.radius = radius;
        }

        private static void CreateDecorBox(Transform parent, string name, Vector3 localPos, Vector3 scale, Material mat)
        {
            CreateDecorBoxRet(parent, name, localPos, scale, mat);
        }

        private static GameObject CreateDecorBoxRet(Transform parent, string name, Vector3 localPos, Vector3 scale, Material mat)
        {
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Cube);
            go.name = name;
            Object.DestroyImmediate(go.GetComponent<Collider>());
            go.transform.SetParent(parent, false);
            go.transform.localPosition = localPos;
            go.transform.localScale = scale;
            go.GetComponent<MeshRenderer>().sharedMaterial = mat;
            return go;
        }

        private static GameObject CreateGroundBeam(Transform parent, string name, Vector3 localPos, Vector3 scale, Material mat)
        {
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Cube);
            go.name = name;
            Object.DestroyImmediate(go.GetComponent<Collider>());
            go.transform.SetParent(parent, false);
            go.transform.localPosition = localPos;
            go.transform.localScale = scale;
            MeshRenderer mr = go.GetComponent<MeshRenderer>();
            mr.sharedMaterial = mat;
            mr.shadowCastingMode = ShadowCastingMode.Off;
            mr.receiveShadows = false;
            return go;
        }

        private static Material CreateTransparentUnlitMaterial(string name, Color color)
        {
            Shader shader = GraphicsSettings.currentRenderPipeline != null
                ? Shader.Find("Universal Render Pipeline/Unlit") ?? Shader.Find("Unlit/Color") ?? Shader.Find("Standard")
                : Shader.Find("Unlit/Color") ?? Shader.Find("Standard");
            Material mat = new Material(shader) { name = $"Mat_{name}" };
            if (mat.HasProperty("_BaseColor")) mat.SetColor("_BaseColor", color);
            if (mat.HasProperty("_Color")) mat.SetColor("_Color", color);
            if (mat.HasProperty("_Surface"))
            {
                mat.SetFloat("_Surface", 1f);
                mat.SetInt("_SrcBlend", (int)BlendMode.SrcAlpha);
                mat.SetInt("_DstBlend", (int)BlendMode.OneMinusSrcAlpha);
                mat.SetInt("_ZWrite", 0);
                mat.EnableKeyword("_SURFACE_TYPE_TRANSPARENT");
                mat.renderQueue = (int)RenderQueue.Transparent;
            }
            AssetDatabase.CreateAsset(mat, $"{GeneratedFolder}/Mat_{name}.mat");
            return mat;
        }

        private static Transform CreateWheel(Transform parent, string name, Vector3 localPos, float radius, float width, Material mat)
        {
            GameObject pivot = new GameObject(name);
            pivot.transform.SetParent(parent, false);
            pivot.transform.localPosition = localPos;

            GameObject cyl = GameObject.CreatePrimitive(PrimitiveType.Cylinder);
            cyl.name = "TireMesh";
            Object.DestroyImmediate(cyl.GetComponent<Collider>());
            cyl.transform.SetParent(pivot.transform, false);
            cyl.transform.localRotation = Quaternion.Euler(0f, 0f, 90f);
            cyl.transform.localScale = new Vector3(radius * 2f, width * 0.5f, radius * 2f);
            cyl.GetComponent<MeshRenderer>().sharedMaterial = mat;

            return pivot.transform;
        }

        private static VehicleConfig LoadOrCreateConfig(string path, bool isSedan)
        {
            VehicleConfig cfg = AssetDatabase.LoadAssetAtPath<VehicleConfig>(path);
            if (cfg == null)
            {
                cfg = ScriptableObject.CreateInstance<VehicleConfig>();
                if (isSedan) cfg.ApplySedanDefaults();
                else cfg.ApplyMotorcycleDefaults();
                AssetDatabase.CreateAsset(cfg, path);
                AssetDatabase.SaveAssets();
            }
            return cfg;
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
