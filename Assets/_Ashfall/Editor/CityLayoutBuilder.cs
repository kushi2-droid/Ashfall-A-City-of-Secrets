using Ashfall.Data;
using Ashfall.World;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.SceneManagement;

namespace Ashfall.Editor
{
    public static class CityLayoutBuilder
    {
        private const string RootObjectName = "Ashfall_CityLayout";
        private const string DataFolder = "Assets/_Ashfall/Data";
        private const string ConfigAssetPath = DataFolder + "/DefaultCityLayoutConfig.asset";
        private const string GeneratedFolder = "Assets/_Ashfall/Generated";
        private const string GeneratedCityFolder = GeneratedFolder + "/CityLayout";

        [MenuItem("Ashfall/Build City Layout")]
        public static void BuildCityLayout()
        {
            EnsureFolder("Assets/_Ashfall");
            EnsureFolder(DataFolder);
            EnsureFolder(GeneratedFolder);

            CityLayoutConfig config = LoadOrCreateConfig();
            ResetGeneratedFolder();

            Scene activeScene = SceneManager.GetActiveScene();
            RemoveExistingLayoutRoots(activeScene);

            GameObject root = new GameObject(RootObjectName);
            if (!Application.isBatchMode)
            {
                Undo.RegisterCreatedObjectUndo(root, "Build Ashfall City Layout");
            }

            BuildGround(root.transform, config);
            BuildSea(root.transform, config);
            BuildCoastline(root.transform, config);
            BuildNorthwestForestHill(root.transform, config);
            BuildDistricts(root.transform, config);
            Camera topDownCam = BuildTopDownCamera(root.transform, config);
            EnsureDirectionalLight(root.transform, activeScene);

            AssetDatabase.SaveAssets();
            AssetDatabase.Refresh();
            EditorSceneManager.MarkSceneDirty(activeScene);

            int districtCount = config.districts != null ? config.districts.Length : 0;
            Debug.Log(
                $"[Ashfall] Built city layout '{RootObjectName}' with {districtCount} districts. " +
                $"Ground: {config.groundWidth}x{config.groundDepth} m. " +
                $"TopDownCamera orthoSize={topDownCam.orthographicSize:F1}, far={topDownCam.farClipPlane:F0}."
            );
        }

        private static CityLayoutConfig LoadOrCreateConfig()
        {
            CityLayoutConfig config = AssetDatabase.LoadAssetAtPath<CityLayoutConfig>(ConfigAssetPath);
            if (config == null)
            {
                config = ScriptableObject.CreateInstance<CityLayoutConfig>();
                config.ApplyDefaults();
                AssetDatabase.CreateAsset(config, ConfigAssetPath);
                AssetDatabase.SaveAssets();
            }

            return config;
        }

        private static void ResetGeneratedFolder()
        {
            if (AssetDatabase.IsValidFolder(GeneratedCityFolder))
            {
                AssetDatabase.DeleteAsset(GeneratedCityFolder);
            }

            EnsureFolder(GeneratedCityFolder);
        }

        private static void EnsureFolder(string folderPath)
        {
            if (AssetDatabase.IsValidFolder(folderPath))
            {
                return;
            }

            int lastSlash = folderPath.LastIndexOf('/');
            string parent = folderPath.Substring(0, lastSlash);
            string name = folderPath.Substring(lastSlash + 1);
            EnsureFolder(parent);
            AssetDatabase.CreateFolder(parent, name);
        }

        private static void RemoveExistingLayoutRoots(Scene scene)
        {
            GameObject[] roots = scene.GetRootGameObjects();
            for (int i = roots.Length - 1; i >= 0; i--)
            {
                if (roots[i].name == RootObjectName)
                {
                    if (Application.isBatchMode)
                    {
                        Object.DestroyImmediate(roots[i]);
                    }
                    else
                    {
                        Undo.DestroyObjectImmediate(roots[i]);
                    }
                }
            }
        }

        private static void BuildGround(Transform parent, CityLayoutConfig config)
        {
            GameObject ground = GameObject.CreatePrimitive(PrimitiveType.Plane);
            ground.name = "Ground";
            ground.transform.SetParent(parent, false);
            ground.transform.localPosition = Vector3.zero;
            // Built-in Plane is 10x10 m; scale to exact groundWidth x groundDepth.
            ground.transform.localScale = new Vector3(config.groundWidth * 0.1f, 1f, config.groundDepth * 0.1f);

            MeshRenderer renderer = ground.GetComponent<MeshRenderer>();
            Texture2D gridTex = GetOrCreateScaleGridTexture();
            // Built-in Plane UV spans 1x1 across the whole slab; tile so 1 cell = 10 m, major line = 50 m.
            Vector2 groundTile = new Vector2(config.groundWidth / 50f, config.groundDepth / 50f);
            renderer.sharedMaterial = CreateLitMaterial("Ground", config.groundColor, gridTex, groundTile);
            ground.isStatic = true;
        }

        private static void BuildSea(Transform parent, CityLayoutConfig config)
        {
            Mesh seaMesh = CityLayoutMeshBuilder.BuildSeaMesh(config);
            SaveMeshAsset(seaMesh, "Sea");

            GameObject sea = new GameObject("Sea");
            sea.transform.SetParent(parent, false);
            sea.transform.localPosition = new Vector3(0f, config.seaElevation, 0f);

            MeshFilter filter = sea.AddComponent<MeshFilter>();
            filter.sharedMesh = seaMesh;

            MeshRenderer renderer = sea.AddComponent<MeshRenderer>();
            renderer.sharedMaterial = CreateLitMaterial("Sea", config.seaColor);
            sea.isStatic = true;
        }

        private static void BuildCoastline(Transform parent, CityLayoutConfig config)
        {
            Mesh coastMesh = CityLayoutMeshBuilder.BuildCoastlineMesh(config);
            SaveMeshAsset(coastMesh, "Coastline");

            GameObject coast = new GameObject("Coastline");
            coast.transform.SetParent(parent, false);
            coast.transform.localPosition = new Vector3(0f, config.coastlineElevation, 0f);

            MeshFilter filter = coast.AddComponent<MeshFilter>();
            filter.sharedMesh = coastMesh;

            MeshRenderer renderer = coast.AddComponent<MeshRenderer>();
            renderer.sharedMaterial = CreateLitMaterial("Coastline", config.shoreColor);
            coast.isStatic = true;
        }

        private static void BuildNorthwestForestHill(Transform parent, CityLayoutConfig config)
        {
            GameObject hillRoot = new GameObject("NorthwestForestHill");
            hillRoot.transform.SetParent(parent, false);

            Mesh hillMesh = CityLayoutMeshBuilder.BuildHillMesh(config);
            SaveMeshAsset(hillMesh, "HillTerrain");

            GameObject terrain = new GameObject("HillTerrain");
            terrain.transform.SetParent(hillRoot.transform, false);
            terrain.AddComponent<MeshFilter>().sharedMesh = hillMesh;
            terrain.AddComponent<MeshRenderer>().sharedMaterial = CreateLitMaterial("HillTerrain", config.hillColor);
            // MeshCollider lets Arjun walk smoothly up the hill to Krish's Estate plateau.
            terrain.AddComponent<MeshCollider>().sharedMesh = hillMesh;
            terrain.isStatic = true;

            Mesh canopyMesh = CityLayoutMeshBuilder.BuildForestCanopyMesh(config);
            SaveMeshAsset(canopyMesh, "ForestCanopy");

            GameObject canopy = new GameObject("ForestCanopy");
            canopy.transform.SetParent(hillRoot.transform, false);
            canopy.AddComponent<MeshFilter>().sharedMesh = canopyMesh;
            canopy.AddComponent<MeshRenderer>().sharedMaterial = CreateLitMaterial("ForestCanopy", config.canopyColor);
            canopy.isStatic = true;
        }

        private static void BuildDistricts(Transform parent, CityLayoutConfig config)
        {
            GameObject districtsRoot = new GameObject("Districts");
            districtsRoot.transform.SetParent(parent, false);

            if (config.districts == null)
            {
                return;
            }

            Material backdropMaterial = CreateUnlitMaterial("LabelBackdrop", config.labelBackdropColor);
            Texture2D gridTex = GetOrCreateScaleGridTexture();
            Font labelFont = LoadBuiltinFont();

            for (int i = 0; i < config.districts.Length; i++)
            {
                DistrictSpec spec = config.districts[i];
                string safeName = SanitizeName(spec.displayName);

                GameObject districtGo = new GameObject($"District_{safeName}");
                districtGo.transform.SetParent(districtsRoot.transform, false);
                districtGo.transform.localPosition = new Vector3(spec.centerXZ.x, 0f, spec.centerXZ.y);

                GameObject block = GameObject.CreatePrimitive(PrimitiveType.Cube);
                block.name = "Block";
                block.transform.SetParent(districtGo.transform, false);
                block.transform.localPosition = new Vector3(0f, spec.elevation + spec.height * 0.5f, 0f);
                block.transform.localRotation = Quaternion.Euler(0f, spec.rotationY, 0f);
                block.transform.localScale = new Vector3(spec.sizeXZ.x, spec.height, spec.sizeXZ.y);
                Vector2 blockTile = new Vector2(spec.sizeXZ.x / 50f, spec.sizeXZ.y / 50f);
                block.GetComponent<MeshRenderer>().sharedMaterial = CreateLitMaterial($"District_{safeName}", spec.color, gridTex, blockTile);
                block.isStatic = true;

                BuildDistrictLabel(districtGo.transform, spec, config, labelFont, backdropMaterial);
            }
        }

        private static void BuildDistrictLabel(
            Transform parent,
            DistrictSpec spec,
            CityLayoutConfig config,
            Font labelFont,
            Material backdropMaterial)
        {
            float labelY = spec.elevation + spec.height + spec.labelHeightOffset;

            GameObject labelRoot = new GameObject("Label");
            labelRoot.transform.SetParent(parent, false);
            labelRoot.transform.localPosition = new Vector3(spec.labelOffsetXZ.x, labelY, spec.labelOffsetXZ.y);
            // Rotated (90, 0, 0): local -Z faces +Y (up) and local +Y faces +Z (north).
            labelRoot.transform.localRotation = Quaternion.Euler(90f, 0f, 0f);

            GameObject textGo = new GameObject("LabelText");
            textGo.transform.SetParent(labelRoot.transform, false);
            textGo.transform.localPosition = Vector3.zero;
            textGo.transform.localRotation = Quaternion.identity;

            TextMesh textMesh = textGo.AddComponent<TextMesh>();
            textMesh.text = spec.displayName;
            textMesh.anchor = TextAnchor.MiddleCenter;
            textMesh.alignment = TextAlignment.Center;
            textMesh.fontStyle = FontStyle.Bold;
            textMesh.fontSize = config.labelFontSize;
            textMesh.characterSize = config.labelCharacterSize;
            textMesh.color = config.labelTextColor;

            MeshRenderer textRenderer = textGo.GetComponent<MeshRenderer>();
            if (labelFont != null)
            {
                textMesh.font = labelFont;
                textRenderer.sharedMaterial = labelFont.material;
            }

            // Compute backing quad size from actual text bounds with formula fallback.
            Bounds textBounds = textRenderer.bounds;
            float pillWidth = textBounds.size.x > 1f
                ? textBounds.size.x + config.labelBackdropPaddingX * 2f
                : spec.displayName.Length * config.labelCharacterSize * 4.2f + config.labelBackdropPaddingX * 2f;
            float pillHeight = textBounds.size.z > 1f
                ? textBounds.size.z + config.labelBackdropPaddingZ * 2f
                : config.labelCharacterSize * 9.5f + config.labelBackdropPaddingZ * 2f;

            // Keep every label pill cleanly inside its district block footprint (e.g. Beach, Krish's Estate).
            float maxPillWidth = Mathf.Max(20f, spec.sizeXZ.x * config.labelMaxBlockWidthFraction);
            if (pillWidth > maxPillWidth)
            {
                float shrink = maxPillWidth / pillWidth;
                textMesh.characterSize = config.labelCharacterSize * shrink;
                pillWidth = maxPillWidth;
                pillHeight = Mathf.Max(pillHeight * shrink, 26f);
            }

            GameObject backdrop = GameObject.CreatePrimitive(PrimitiveType.Quad);
            backdrop.name = "LabelBackdrop";
            Collider backdropCollider = backdrop.GetComponent<Collider>();
            if (backdropCollider != null)
            {
                Object.DestroyImmediate(backdropCollider);
            }

            backdrop.transform.SetParent(labelRoot.transform, false);
            // Offset slightly behind text along local +Z so text always renders in front without z-fighting.
            backdrop.transform.localPosition = new Vector3(0f, 0f, config.labelBackdropVerticalOffset);
            backdrop.transform.localRotation = Quaternion.identity;
            backdrop.transform.localScale = new Vector3(pillWidth, pillHeight, 1f);
            backdrop.GetComponent<MeshRenderer>().sharedMaterial = backdropMaterial;
            // Not marked static because the parent label billboards to the active camera.
            backdrop.isStatic = false;

            // Hide oversized district map labels from the street-level FollowCamera while keeping
            // them visible on the orthographic TopDownCamera (M map) and Scene View.
            CityLabelBillboard bb = labelRoot.AddComponent<CityLabelBillboard>();
            bb.Configure(true);
        }

        private static Camera BuildTopDownCamera(Transform parent, CityLayoutConfig config)
        {
            GameObject camGo = new GameObject("TopDownCamera");
            camGo.transform.SetParent(parent, false);
            camGo.transform.localPosition = new Vector3(0f, config.cameraHeight, 0f);
            camGo.transform.localRotation = Quaternion.Euler(90f, 0f, 0f);

            Camera cam = camGo.AddComponent<Camera>();
            cam.orthographic = true;

            float halfDepth = config.groundDepth * 0.5f;
            float halfWidth = config.groundWidth * 0.5f;
            float aspect = config.referenceAspect > 0.01f ? config.referenceAspect : (16f / 9f);
            cam.orthographicSize = Mathf.Max(halfDepth, halfWidth / aspect) * config.cameraPaddingMultiplier;

            cam.depth = 10f;
            cam.clearFlags = CameraClearFlags.SolidColor;
            cam.backgroundColor = config.cameraBackgroundColor;
            cam.nearClipPlane = 1f;
            cam.farClipPlane = Mathf.Max(1200f, config.cameraHeight + 400f);

            // Intentionally no AudioListener so existing scene cameras never conflict.
            return cam;
        }

        private static void EnsureDirectionalLight(Transform parent, Scene activeScene)
        {
            Light[] existingLights = Object.FindObjectsByType<Light>();
            for (int i = 0; i < existingLights.Length; i++)
            {
                if (existingLights[i].type == LightType.Directional && existingLights[i].gameObject.scene == activeScene)
                {
                    return;
                }
            }

            GameObject lightGo = new GameObject("CityDirectionalLight");
            lightGo.transform.SetParent(parent, false);
            lightGo.transform.localRotation = Quaternion.Euler(55f, -35f, 0f);

            Light light = lightGo.AddComponent<Light>();
            light.type = LightType.Directional;
            light.color = new Color(1f, 0.96f, 0.89f, 1f);
            light.intensity = 1.15f;
            light.shadows = LightShadows.Soft;
        }

        private static Material CreateLitMaterial(string name, Color color, Texture2D albedoTex = null, Vector2? tiling = null)
        {
            Shader shader = GraphicsSettings.currentRenderPipeline != null
                ? Shader.Find("Universal Render Pipeline/Lit")
                    ?? Shader.Find("Universal Render Pipeline/Simple Lit")
                    ?? Shader.Find("Standard")
                : Shader.Find("Standard");

            Material mat = SaveMaterial(shader, name, color);
            if (albedoTex != null)
            {
                Vector2 scale = tiling ?? Vector2.one;
                if (mat.HasProperty("_BaseMap"))
                {
                    mat.SetTexture("_BaseMap", albedoTex);
                    mat.SetTextureScale("_BaseMap", scale);
                }
                if (mat.HasProperty("_MainTex"))
                {
                    mat.SetTexture("_MainTex", albedoTex);
                    mat.SetTextureScale("_MainTex", scale);
                }
            }

            return mat;
        }

        private static Texture2D GetOrCreateScaleGridTexture()
        {
            string path = $"{GeneratedCityFolder}/Tex_ScaleGrid50m.asset";
            Texture2D existing = AssetDatabase.LoadAssetAtPath<Texture2D>(path);
            if (existing != null)
            {
                return existing;
            }

            // 256x256 white texture representing 50m x 50m (5 sub-cells of 10m each).
            const int size = 256;
            const int minorStep = size / 5;
            Texture2D tex = new Texture2D(size, size, TextureFormat.RGBA32, true)
            {
                name = "Tex_ScaleGrid50m",
                wrapMode = TextureWrapMode.Repeat,
                filterMode = FilterMode.Bilinear
            };

            Color baseWhite = Color.white;
            Color minorLine = new Color(0.97f, 0.97f, 0.97f, 1f);
            Color majorLine = new Color(0.93f, 0.93f, 0.93f, 1f);

            Color[] pixels = new Color[size * size];
            for (int y = 0; y < size; y++)
            {
                bool majorY = y < 3 || y >= size - 2;
                bool minorY = (y % minorStep) == 0 || (y % minorStep) == 1;

                for (int x = 0; x < size; x++)
                {
                    bool majorX = x < 3 || x >= size - 2;
                    bool minorX = (x % minorStep) == 0 || (x % minorStep) == 1;

                    if (majorX || majorY)
                    {
                        pixels[y * size + x] = majorLine;
                    }
                    else if (minorX || minorY)
                    {
                        pixels[y * size + x] = minorLine;
                    }
                    else
                    {
                        pixels[y * size + x] = baseWhite;
                    }
                }
            }

            tex.SetPixels(pixels);
            tex.Apply(true, false);
            AssetDatabase.CreateAsset(tex, path);
            return tex;
        }

        private static Material CreateUnlitMaterial(string name, Color color)
        {
            Shader shader = GraphicsSettings.currentRenderPipeline != null
                ? Shader.Find("Universal Render Pipeline/Unlit")
                    ?? Shader.Find("Unlit/Color")
                    ?? Shader.Find("Universal Render Pipeline/Simple Lit")
                    ?? Shader.Find("Standard")
                : Shader.Find("Unlit/Color")
                    ?? Shader.Find("Standard");

            return SaveMaterial(shader, name, color);
        }

        private static Material SaveMaterial(Shader shader, string name, Color color)
        {
            Material mat = new Material(shader) { name = $"Mat_{SanitizeName(name)}" };

            if (mat.HasProperty("_BaseColor")) mat.SetColor("_BaseColor", color);
            if (mat.HasProperty("_Color")) mat.SetColor("_Color", color);
            if (mat.HasProperty("_Smoothness")) mat.SetFloat("_Smoothness", 0.1f);
            if (mat.HasProperty("_Glossiness")) mat.SetFloat("_Glossiness", 0.1f);

            string path = $"{GeneratedCityFolder}/Mat_{SanitizeName(name)}.mat";
            AssetDatabase.CreateAsset(mat, path);
            return mat;
        }

        private static void SaveMeshAsset(Mesh mesh, string name)
        {
            string path = $"{GeneratedCityFolder}/Mesh_{SanitizeName(name)}.asset";
            AssetDatabase.CreateAsset(mesh, path);
        }

        private static Font LoadBuiltinFont()
        {
            Font font = Resources.GetBuiltinResource<Font>("LegacyRuntime.ttf");
            if (font == null)
            {
                font = Resources.GetBuiltinResource<Font>("Arial.ttf");
            }

            return font;
        }

        private static string SanitizeName(string raw)
        {
            if (string.IsNullOrEmpty(raw))
            {
                return "Unnamed";
            }

            char[] chars = raw.ToCharArray();
            for (int i = 0; i < chars.Length; i++)
            {
                char c = chars[i];
                if (!char.IsLetterOrDigit(c) && c != '_')
                {
                    chars[i] = '_';
                }
            }

            return new string(chars);
        }
    }
}
