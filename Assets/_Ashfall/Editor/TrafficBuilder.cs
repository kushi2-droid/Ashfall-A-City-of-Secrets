using Ashfall.Data;
using Ashfall.Traffic;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.SceneManagement;

namespace Ashfall.Editor
{
    /// <summary>
    /// Spawns 6 lightweight kinematic AI traffic cars looping cleanly around the Downtown
    /// roundabout and outer secondary street ring (strictly clear of Cafe & parked vehicles).
    /// </summary>
    public static class TrafficBuilder
    {
        private const string RootObjectName = "Ashfall_Traffic";
        private const string DataFolder = "Assets/_Ashfall/Data";
        private const string ConfigPath = DataFolder + "/DefaultTrafficConfig.asset";
        private const string GeneratedFolder = "Assets/_Ashfall/Generated/Traffic";

        [MenuItem("Ashfall/Build Downtown Ambient Traffic")]
        public static void BuildTraffic()
        {
            EnsureFolder("Assets/_Ashfall");
            EnsureFolder(DataFolder);
            EnsureFolder("Assets/_Ashfall/Generated");
            ResetGeneratedFolder();

            TrafficConfig cfg = LoadOrCreateConfig();
            Scene active = SceneManager.GetActiveScene();
            RemoveExistingRoots(active);

            GameObject root = new GameObject(RootObjectName);

            Material tireMat = MakeLit("TrafficTire", new Color32(28, 30, 34, 255), 0.12f);
            Material trimMat = MakeLit("TrafficTrim", new Color32(34, 38, 44, 255), 0.25f);
            Material glassMat = MakeLit("TrafficGlass", new Color32(118, 152, 180, 255), 0.72f);
            Material headMat = MakeUnlit("TrafficHead", new Color32(255, 246, 206, 255));
            Material tailMat = MakeUnlit("TrafficTail", new Color32(198, 44, 38, 255));
            Material brakeMat = MakeUnlit("TrafficBrake", new Color32(255, 68, 48, 255));
            Material beamMat = MakeTransparentUnlit("TrafficBeam", new Color(1f, 0.94f, 0.72f, 0.11f));

            Material[] bodyMats = new Material[cfg.carColors.Length];
            for (int i = 0; i < cfg.carColors.Length; i++)
            {
                bodyMats[i] = MakeLit($"TrafficBody_{i}", cfg.carColors[i], 0.42f);
            }

            // 1. Roundabout loop (16 smooth waypoints, counter-clockwise around r=31.8m)
            const int rbCount = 16;
            Vector3[] rbLoop = new Vector3[rbCount];
            for (int i = 0; i < rbCount; i++)
            {
                float a = (i / (float)rbCount) * Mathf.PI * 2f;
                rbLoop[i] = new Vector3(
                    cfg.plazaCenterXZ.x + Mathf.Cos(a) * cfg.roundaboutLaneRadius,
                    cfg.roadElevation,
                    cfg.plazaCenterXZ.y + Mathf.Sin(a) * cfg.roundaboutLaneRadius);
            }

            int[] rbStarts = { 0, 5, 11 };
            for (int i = 0; i < rbStarts.Length; i++)
            {
                SpawnCar(root.transform, $"Traffic_Roundabout_{i}", rbLoop, rbStarts[i],
                    cfg.roundaboutCruiseSpeed, cfg, bodyMats[i % bodyMats.Length],
                    tireMat, trimMat, glassMat, headMat, tailMat, brakeMat, beamMat);
            }

            // 2. Outer secondary street ring (stays well clear of parked Sedan/Moto on South Ave & Cafe!)
            Vector3[] ringLoop =
            {
                new Vector3(cfg.secondaryMinX, cfg.roadElevation, cfg.secondaryMinZ),
                new Vector3(cfg.secondaryMaxX, cfg.roadElevation, cfg.secondaryMinZ),
                new Vector3(cfg.secondaryMaxX, cfg.roadElevation, cfg.secondaryMaxZ),
                new Vector3(cfg.secondaryMinX, cfg.roadElevation, cfg.secondaryMaxZ),
            };

            int[] ringStarts = { 0, 1, 2 };
            for (int i = 0; i < ringStarts.Length; i++)
            {
                SpawnCar(root.transform, $"Traffic_Avenue_{i}", ringLoop, ringStarts[i],
                    cfg.avenueCruiseSpeed, cfg, bodyMats[(i + 3) % bodyMats.Length],
                    tireMat, trimMat, glassMat, headMat, tailMat, brakeMat, beamMat);
            }

            AssetDatabase.SaveAssets();
            EditorSceneManager.MarkSceneDirty(active);
            Debug.Log($"[Ashfall] Built '{RootObjectName}' with {root.transform.childCount} ambient AI traffic vehicles.");
        }

        private static void SpawnCar(
            Transform parent, string name, Vector3[] loop, int startIdx, float speed, TrafficConfig cfg,
            Material body, Material tire, Material trim, Material glass,
            Material head, Material tail, Material brake, Material beam)
        {
            int nextIdx = (startIdx + 1) % loop.Length;
            Vector3 pos = loop[startIdx];
            Vector3 dir = loop[nextIdx] - pos;
            dir.y = 0f;

            GameObject go = new GameObject(name);
            go.transform.SetParent(parent, false);
            go.transform.position = pos;
            if (dir.sqrMagnitude > 0.001f) go.transform.rotation = Quaternion.LookRotation(dir.normalized, Vector3.up);

            BoxCollider col = go.AddComponent<BoxCollider>();
            col.size = new Vector3(1.9f, 1.4f, 4.1f);
            col.center = new Vector3(0f, 0.78f, 0f);

            Box(go.transform, "Chassis", new Vector3(0f, 0.58f, 0f), new Vector3(1.86f, 0.62f, 4.05f), body);
            Box(go.transform, "Cabin", new Vector3(0f, 1.15f, -0.15f), new Vector3(1.58f, 0.56f, 2.0f), body);
            Box(go.transform, "WindF", new Vector3(0f, 1.15f, 0.86f), new Vector3(1.42f, 0.42f, 0.08f), glass);
            Box(go.transform, "WindR", new Vector3(0f, 1.15f, -1.16f), new Vector3(1.42f, 0.42f, 0.08f), glass);
            Box(go.transform, "BumperF", new Vector3(0f, 0.36f, 2.04f), new Vector3(1.88f, 0.20f, 0.14f), trim);
            Box(go.transform, "BumperR", new Vector3(0f, 0.36f, -2.04f), new Vector3(1.88f, 0.20f, 0.14f), trim);
            Box(go.transform, "HeadL", new Vector3(-0.62f, 0.64f, 2.05f), new Vector3(0.32f, 0.16f, 0.08f), head);
            Box(go.transform, "HeadR", new Vector3(0.62f, 0.64f, 2.05f), new Vector3(0.32f, 0.16f, 0.08f), head);
            Box(go.transform, "TailL", new Vector3(-0.62f, 0.64f, -2.05f), new Vector3(0.34f, 0.16f, 0.08f), tail);
            Box(go.transform, "TailR", new Vector3(0.62f, 0.64f, -2.05f), new Vector3(0.34f, 0.16f, 0.08f), tail);

            GameObject bl = Box(go.transform, "BrakeL", new Vector3(-0.62f, 0.64f, -2.11f), new Vector3(0.42f, 0.22f, 0.06f), brake);
            GameObject br = Box(go.transform, "BrakeR", new Vector3(0.62f, 0.64f, -2.11f), new Vector3(0.42f, 0.22f, 0.06f), brake);

            float wr = 0.34f;
            Transform[] wheels =
            {
                Wheel(go.transform, "W_FL", new Vector3(-0.88f, wr, 1.24f), wr, 0.24f, tire),
                Wheel(go.transform, "W_FR", new Vector3(0.88f, wr, 1.24f), wr, 0.24f, tire),
                Wheel(go.transform, "W_RL", new Vector3(-0.88f, wr, -1.24f), wr, 0.24f, tire),
                Wheel(go.transform, "W_RR", new Vector3(0.88f, wr, -1.24f), wr, 0.24f, tire),
            };

            AmbientTrafficCar ai = go.AddComponent<AmbientTrafficCar>();
            ai.Configure(
                loop, nextIdx, speed, cfg.accelRate, cfg.brakeRate, cfg.turnSpeedDegPerSec,
                cfg.yieldCheckDistance, cfg.yieldCheckRadius, wheels, wr, new[] { bl, br });
        }

        private static GameObject Box(Transform parent, string name, Vector3 pos, Vector3 scale, Material mat)
        {
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Cube);
            go.name = name;
            Object.DestroyImmediate(go.GetComponent<Collider>());
            go.transform.SetParent(parent, false);
            go.transform.localPosition = pos;
            go.transform.localScale = scale;
            go.GetComponent<MeshRenderer>().sharedMaterial = mat;
            return go;
        }

        private static Transform Wheel(Transform parent, string name, Vector3 pos, float r, float w, Material mat)
        {
            GameObject p = new GameObject(name);
            p.transform.SetParent(parent, false);
            p.transform.localPosition = pos;
            GameObject c = GameObject.CreatePrimitive(PrimitiveType.Cylinder);
            c.name = "Mesh";
            Object.DestroyImmediate(c.GetComponent<Collider>());
            c.transform.SetParent(p.transform, false);
            c.transform.localRotation = Quaternion.Euler(0f, 0f, 90f);
            c.transform.localScale = new Vector3(r * 2f, w * 0.5f, r * 2f);
            c.GetComponent<MeshRenderer>().sharedMaterial = mat;
            return p.transform;
        }

        private static TrafficConfig LoadOrCreateConfig()
        {
            TrafficConfig cfg = AssetDatabase.LoadAssetAtPath<TrafficConfig>(ConfigPath);
            if (cfg == null)
            {
                cfg = ScriptableObject.CreateInstance<TrafficConfig>();
                AssetDatabase.CreateAsset(cfg, ConfigPath);
                AssetDatabase.SaveAssets();
            }
            return cfg;
        }

        private static Material MakeLit(string name, Color c, float smooth)
        {
            Shader s = GraphicsSettings.currentRenderPipeline != null
                ? Shader.Find("Universal Render Pipeline/Lit") ?? Shader.Find("Standard")
                : Shader.Find("Standard");
            Material m = new Material(s) { name = $"Mat_{name}", enableInstancing = true };
            if (m.HasProperty("_BaseColor")) m.SetColor("_BaseColor", c);
            if (m.HasProperty("_Color")) m.SetColor("_Color", c);
            if (m.HasProperty("_Smoothness")) m.SetFloat("_Smoothness", smooth);
            AssetDatabase.CreateAsset(m, $"{GeneratedFolder}/Mat_{name}.mat");
            return m;
        }

        private static Material MakeUnlit(string name, Color c)
        {
            Shader s = GraphicsSettings.currentRenderPipeline != null
                ? Shader.Find("Universal Render Pipeline/Unlit") ?? Shader.Find("Unlit/Color")
                : Shader.Find("Unlit/Color");
            Material m = new Material(s) { name = $"Mat_{name}" };
            if (m.HasProperty("_BaseColor")) m.SetColor("_BaseColor", c);
            if (m.HasProperty("_Color")) m.SetColor("_Color", c);
            AssetDatabase.CreateAsset(m, $"{GeneratedFolder}/Mat_{name}.mat");
            return m;
        }

        private static Material MakeTransparentUnlit(string name, Color c)
        {
            Material m = MakeUnlit(name, c);
            if (m.HasProperty("_Surface"))
            {
                m.SetFloat("_Surface", 1f);
                m.SetInt("_SrcBlend", (int)BlendMode.SrcAlpha);
                m.SetInt("_DstBlend", (int)BlendMode.OneMinusSrcAlpha);
                m.SetInt("_ZWrite", 0);
                m.EnableKeyword("_SURFACE_TYPE_TRANSPARENT");
                m.renderQueue = (int)RenderQueue.Transparent;
            }
            return m;
        }

        private static void RemoveExistingRoots(Scene scene)
        {
            GameObject[] roots = scene.GetRootGameObjects();
            for (int i = roots.Length - 1; i >= 0; i--)
            {
                if (roots[i].name == RootObjectName) Object.DestroyImmediate(roots[i]);
            }
        }

        private static void ResetGeneratedFolder()
        {
            if (AssetDatabase.IsValidFolder(GeneratedFolder)) AssetDatabase.DeleteAsset(GeneratedFolder);
            EnsureFolder(GeneratedFolder);
        }

        private static void EnsureFolder(string path)
        {
            if (AssetDatabase.IsValidFolder(path)) return;
            int slash = path.LastIndexOf('/');
            EnsureFolder(path.Substring(0, slash));
            AssetDatabase.CreateFolder(path.Substring(0, slash), path.Substring(slash + 1));
        }
    }
}
