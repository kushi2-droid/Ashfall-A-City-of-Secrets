using Ashfall.Data;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.SceneManagement;

namespace Ashfall.Editor
{
    /// <summary>
    /// Populates Downtown sidewalks & promenade with grounded static street furniture:
    /// glass-shelter bus stops, park benches, trash bins, crosswalk bollards, newspaper kiosks,
    /// and subtle warm lamp glow pools — strictly clear of road lanes, spawn, and Cafe entrance.
    /// </summary>
    public static class StreetPropsBuilder
    {
        private const string RootObjectName = "Ashfall_StreetProps";
        private const string GeneratedFolder = "Assets/_Ashfall/Generated/StreetProps";

        [MenuItem("Ashfall/Build Downtown Street Props")]
        public static void BuildStreetProps()
        {
            EnsureFolder("Assets/_Ashfall/Generated");
            ResetGeneratedFolder();

            Scene active = SceneManager.GetActiveScene();
            RemoveExistingRoots(active);

            GameObject root = new GameObject(RootObjectName);
            Vector2 plaza = new Vector2(155f, 60f);
            float elev = 0.48f;
            root.transform.position = new Vector3(plaza.x, elev, plaza.y);

            Material steel = MakeLit("PropSteel", new Color32(46, 52, 62, 255), 0.35f);
            Material wood = MakeLit("PropWood", new Color32(126, 86, 54, 255), 0.16f);
            Material teal = MakeLit("PropTeal", new Color32(48, 118, 118, 255), 0.22f);
            Material ochre = MakeLit("PropOchre", new Color32(198, 152, 62, 255), 0.22f);
            Material glass = MakeTransparentLit("PropGlass", new Color(0.55f, 0.74f, 0.86f, 0.42f));
            Material pool = MakeTransparentUnlit("LampPool", new Color(1f, 0.86f, 0.56f, 0.14f));

            // 1. Subtle ground light pools beneath the 8 roundabout streetlamps (radius 41.5m)
            for (int i = 0; i < 8; i++)
            {
                float a = (i / 8f) * Mathf.PI * 2f + 0.39f;
                Vector3 lp = new Vector3(Mathf.Cos(a) * 41.5f, 0.04f, Mathf.Sin(a) * 41.5f);
                GameObject disc = GameObject.CreatePrimitive(PrimitiveType.Cylinder);
                disc.name = $"LampPool_{i}";
                Object.DestroyImmediate(disc.GetComponent<Collider>());
                disc.transform.SetParent(root.transform, false);
                disc.transform.localPosition = lp;
                disc.transform.localScale = new Vector3(9.5f, 0.02f, 9.5f);
                MeshRenderer mr = disc.GetComponent<MeshRenderer>();
                mr.sharedMaterial = pool;
                mr.shadowCastingMode = ShadowCastingMode.Off;
                mr.receiveShadows = false;
                disc.isStatic = true;
            }

            // 2. 8 wooden sidewalk benches + 4 trash bins tucked neatly on the outer roundabout promenade (r=44.5m)
            for (int i = 0; i < 8; i++)
            {
                float a = (i / 8f) * Mathf.PI * 2f + 0.52f;
                Vector3 bp = new Vector3(Mathf.Cos(a) * 44.5f, 0f, Mathf.Sin(a) * 44.5f);
                float yaw = -a * Mathf.Rad2Deg - 90f;
                BuildBench(root.transform, $"Bench_{i}", bp, yaw, steel, wood);

                if (i % 2 == 0)
                {
                    Vector3 binPos = new Vector3(Mathf.Cos(a + 0.08f) * 44.2f, 0f, Mathf.Sin(a + 0.08f) * 44.2f);
                    BuildTrashBin(root.transform, $"TrashBin_{i}", binPos, steel, teal);
                }
            }

            // 3. 4 stylized glass-shelter Bus Stops along outer avenues (clear of intersections & Cafe forecourt)
            BuildBusStop(root.transform, "BusStop_North", new Vector3(11.2f, 0f, 64f), 90f, steel, wood, glass, teal);
            BuildBusStop(root.transform, "BusStop_SouthW", new Vector3(-11.2f, 0f, -66f), -90f, steel, wood, glass, teal);
            BuildBusStop(root.transform, "BusStop_East", new Vector3(68f, 0f, 11.2f), 0f, steel, wood, glass, teal);
            BuildBusStop(root.transform, "BusStop_West", new Vector3(-68f, 0f, -11.2f), 180f, steel, wood, glass, teal);

            // 4. Corner crosswalk safety bollards framing the 4 roundabout pedestrian approaches
            Vector2[] cardinal = { Vector2.up, Vector2.down, Vector2.right, Vector2.left };
            int bIdx = 0;
            for (int c = 0; c < cardinal.Length; c++)
            {
                Vector2 dir = cardinal[c];
                Vector2 perp = new Vector2(-dir.y, dir.x);
                for (int s = -1; s <= 1; s += 2)
                {
                    Vector2 p = dir * 38.6f + perp * (s * 9.8f);
                    Cyl(root.transform, $"Bollard_{bIdx++}", new Vector3(p.x, 0.45f, p.y), 0.14f, 0.9f, steel, false);
                    Cyl(root.transform, $"BollardCap_{bIdx}", new Vector3(p.x, 0.92f, p.y), 0.145f, 0.12f, ochre, false);
                }
            }

            // 5. 2 compact corner newspaper kiosks flanking the north plaza corners
            BuildKiosk(root.transform, "Kiosk_NW", new Vector3(-31f, 0f, 39f), 45f, steel, teal, ochre);
            BuildKiosk(root.transform, "Kiosk_NE", new Vector3(31f, 0f, 39f), -45f, steel, ochre, teal);

            AssetDatabase.SaveAssets();
            EditorSceneManager.MarkSceneDirty(active);
            Debug.Log($"[Ashfall] Built '{RootObjectName}' with {root.transform.childCount} grounded Downtown street props.");
        }

        private static void BuildBench(Transform parent, string name, Vector3 pos, float yaw, Material steel, Material wood)
        {
            GameObject g = new GameObject(name);
            g.transform.SetParent(parent, false);
            g.transform.localPosition = pos;
            g.transform.localRotation = Quaternion.Euler(0f, yaw, 0f);
            Box(g.transform, "Seat", new Vector3(0f, 0.48f, 0f), new Vector3(2.2f, 0.12f, 0.62f), wood, false);
            Box(g.transform, "Back", new Vector3(0f, 0.82f, -0.25f), new Vector3(2.2f, 0.44f, 0.10f), wood, false);
            Box(g.transform, "LegL", new Vector3(-0.88f, 0.24f, 0f), new Vector3(0.12f, 0.48f, 0.56f), steel, false);
            Box(g.transform, "LegR", new Vector3(0.88f, 0.24f, 0f), new Vector3(0.12f, 0.48f, 0.56f), steel, false);
        }

        private static void BuildTrashBin(Transform parent, string name, Vector3 pos, Material steel, Material accent)
        {
            Cyl(parent, name + "_Body", pos + new Vector3(0f, 0.48f, 0f), 0.30f, 0.96f, steel, false);
            Cyl(parent, name + "_Band", pos + new Vector3(0f, 0.86f, 0f), 0.32f, 0.14f, accent, false);
        }

        private static void BuildBusStop(
            Transform parent, string name, Vector3 pos, float yaw,
            Material steel, Material wood, Material glass, Material teal)
        {
            GameObject g = new GameObject(name);
            g.transform.SetParent(parent, false);
            g.transform.localPosition = pos;
            g.transform.localRotation = Quaternion.Euler(0f, yaw, 0f);

            Box(g.transform, "Roof", new Vector3(0f, 2.75f, 0f), new Vector3(4.8f, 0.16f, 2.0f), steel, true);
            Box(g.transform, "RoofTrim", new Vector3(0f, 2.86f, 0f), new Vector3(4.9f, 0.12f, 2.1f), teal, false);
            Box(g.transform, "BackGlass", new Vector3(0f, 1.38f, -0.90f), new Vector3(4.4f, 2.5f, 0.08f), glass, false);
            Box(g.transform, "Post_L", new Vector3(-2.2f, 1.35f, -0.88f), new Vector3(0.14f, 2.7f, 0.14f), steel, true);
            Box(g.transform, "Post_R", new Vector3(2.2f, 1.35f, -0.88f), new Vector3(0.14f, 2.7f, 0.14f), steel, true);
            Box(g.transform, "Post_FL", new Vector3(-2.2f, 1.35f, 0.82f), new Vector3(0.12f, 2.7f, 0.12f), steel, false);
            Box(g.transform, "Bench", new Vector3(0f, 0.48f, -0.45f), new Vector3(3.4f, 0.12f, 0.56f), wood, false);
            Cyl(g.transform, "StopSignPole", new Vector3(2.9f, 1.6f, 0.6f), 0.08f, 3.2f, steel, false);
            Box(g.transform, "StopSignPlate", new Vector3(2.9f, 2.95f, 0.6f), new Vector3(0.7f, 0.9f, 0.08f), teal, false);
        }

        private static void BuildKiosk(Transform parent, string name, Vector3 pos, float yaw, Material steel, Material body, Material awning)
        {
            GameObject g = new GameObject(name);
            g.transform.SetParent(parent, false);
            g.transform.localPosition = pos;
            g.transform.localRotation = Quaternion.Euler(0f, yaw, 0f);
            Box(g.transform, "Base", new Vector3(0f, 1.15f, 0f), new Vector3(2.8f, 2.3f, 2.2f), body, true);
            Box(g.transform, "Roof", new Vector3(0f, 2.45f, 0.1f), new Vector3(3.4f, 0.24f, 2.8f), steel, false);
            GameObject aw = Box(g.transform, "Awning", new Vector3(0f, 1.98f, 1.35f), new Vector3(2.9f, 0.16f, 1.0f), awning, false);
            aw.transform.localRotation = Quaternion.Euler(14f, 0f, 0f);
        }

        private static GameObject Box(Transform parent, string name, Vector3 localPos, Vector3 scale, Material mat, bool collider)
        {
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Cube);
            go.name = name;
            go.transform.SetParent(parent, false);
            go.transform.localPosition = localPos;
            go.transform.localScale = scale;
            go.GetComponent<MeshRenderer>().sharedMaterial = mat;
            if (!collider) Object.DestroyImmediate(go.GetComponent<Collider>());
            go.isStatic = true;
            return go;
        }

        private static GameObject Cyl(Transform parent, string name, Vector3 localPos, float radius, float height, Material mat, bool collider)
        {
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Cylinder);
            go.name = name;
            go.transform.SetParent(parent, false);
            go.transform.localPosition = localPos;
            go.transform.localScale = new Vector3(radius * 2f, height * 0.5f, radius * 2f);
            go.GetComponent<MeshRenderer>().sharedMaterial = mat;
            if (!collider) Object.DestroyImmediate(go.GetComponent<Collider>());
            go.isStatic = true;
            return go;
        }

        private static Material MakeLit(string name, Color color, float smooth)
        {
            Shader s = GraphicsSettings.currentRenderPipeline != null
                ? Shader.Find("Universal Render Pipeline/Lit") ?? Shader.Find("Standard")
                : Shader.Find("Standard");
            Material m = new Material(s) { name = $"Mat_{name}", enableInstancing = true };
            if (m.HasProperty("_BaseColor")) m.SetColor("_BaseColor", color);
            if (m.HasProperty("_Color")) m.SetColor("_Color", color);
            if (m.HasProperty("_Smoothness")) m.SetFloat("_Smoothness", smooth);
            AssetDatabase.CreateAsset(m, $"{GeneratedFolder}/Mat_{name}.mat");
            return m;
        }

        private static Material MakeTransparentLit(string name, Color color)
        {
            Material m = MakeLit(name, color, 0.85f);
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

        private static Material MakeTransparentUnlit(string name, Color color)
        {
            Shader s = GraphicsSettings.currentRenderPipeline != null
                ? Shader.Find("Universal Render Pipeline/Unlit") ?? Shader.Find("Unlit/Color")
                : Shader.Find("Unlit/Color");
            Material m = new Material(s) { name = $"Mat_{name}" };
            if (m.HasProperty("_BaseColor")) m.SetColor("_BaseColor", color);
            if (m.HasProperty("_Color")) m.SetColor("_Color", color);
            if (m.HasProperty("_Surface"))
            {
                m.SetFloat("_Surface", 1f);
                m.SetInt("_SrcBlend", (int)BlendMode.SrcAlpha);
                m.SetInt("_DstBlend", (int)BlendMode.OneMinusSrcAlpha);
                m.SetInt("_ZWrite", 0);
                m.EnableKeyword("_SURFACE_TYPE_TRANSPARENT");
                m.renderQueue = (int)RenderQueue.Transparent;
            }
            AssetDatabase.CreateAsset(m, $"{GeneratedFolder}/Mat_{name}.mat");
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
