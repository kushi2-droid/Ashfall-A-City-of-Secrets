using UnityEditor;
using UnityEngine;
using UnityEngine.Rendering;

namespace Ashfall.Editor
{
    /// <summary>
    /// Configures the 4 custom Blender building FBXs and 4 point-filtered 64x16 palette
    /// atlas materials in Assets/_Ashfall/Art/Buildings/ for 1-draw-call-per-building WebGL rendering.
    /// </summary>
    public static class AshfallBuildingAssetPipeline
    {
        public const string BuildingsFolder = "Assets/_Ashfall/Art/Buildings";
        public const string TexturesFolder = BuildingsFolder + "/Textures";
        public const string MaterialsFolder = BuildingsFolder + "/Materials";

        private static readonly string[] PaletteNames =
        {
            "pal_bldg_slate",
            "pal_bldg_cream",
            "pal_bldg_terracotta",
            "pal_bldg_navy"
        };

        private static readonly string[] FbxNames =
        {
            "Bldg_GlassTower",
            "Bldg_ArtDecoOffice",
            "Bldg_CornerShop",
            "Bldg_LowTownhouse"
        };

        [MenuItem("Ashfall/Import & Setup Blender Buildings")]
        public static void EnsureAssetsConfigured()
        {
            EnsureFolder(MaterialsFolder);

            // 1. Configure tiny 64x16 point-filtered palette atlases
            for (int i = 0; i < PaletteNames.Length; i++)
            {
                string texPath = $"{TexturesFolder}/{PaletteNames[i]}.png";
                var ti = AssetImporter.GetAtPath(texPath) as TextureImporter;
                if (ti != null)
                {
                    bool changed = false;
                    if (ti.filterMode != FilterMode.Point) { ti.filterMode = FilterMode.Point; changed = true; }
                    if (ti.mipmapEnabled) { ti.mipmapEnabled = false; changed = true; }
                    if (ti.wrapMode != TextureWrapMode.Clamp) { ti.wrapMode = TextureWrapMode.Clamp; changed = true; }
                    if (ti.textureCompression != TextureImporterCompression.Uncompressed)
                    {
                        ti.textureCompression = TextureImporterCompression.Uncompressed;
                        changed = true;
                    }
                    if (changed) ti.SaveAndReimport();
                }

                Texture2D tex = AssetDatabase.LoadAssetAtPath<Texture2D>(texPath);
                if (tex == null) continue;

                string matPath = $"{MaterialsFolder}/Mat_{PaletteNames[i]}.mat";
                Material mat = AssetDatabase.LoadAssetAtPath<Material>(matPath);
                if (mat == null)
                {
                    Shader s = GraphicsSettings.currentRenderPipeline != null
                        ? Shader.Find("Universal Render Pipeline/Lit") ?? Shader.Find("Standard")
                        : Shader.Find("Standard");
                    mat = new Material(s) { name = $"Mat_{PaletteNames[i]}" };
                    AssetDatabase.CreateAsset(mat, matPath);
                }
                if (mat.HasProperty("_BaseMap")) mat.SetTexture("_BaseMap", tex);
                if (mat.HasProperty("_MainTex")) mat.SetTexture("_MainTex", tex);
                if (mat.HasProperty("_BaseColor")) mat.SetColor("_BaseColor", Color.white);
                if (mat.HasProperty("_Color")) mat.SetColor("_Color", Color.white);
                if (mat.HasProperty("_Smoothness")) mat.SetFloat("_Smoothness", 0.22f);
                mat.enableInstancing = true;
                EditorUtility.SetDirty(mat);
            }

            // 2. Configure Blender building FBXs (no embedded materials, no animation, crisp scale)
            for (int i = 0; i < FbxNames.Length; i++)
            {
                string fbxPath = $"{BuildingsFolder}/{FbxNames[i]}.fbx";
                var mi = AssetImporter.GetAtPath(fbxPath) as ModelImporter;
                if (mi == null) continue;

                bool changed = false;
                if (mi.importAnimation) { mi.importAnimation = false; changed = true; }
                if (mi.materialImportMode != ModelImporterMaterialImportMode.None)
                {
                    mi.materialImportMode = ModelImporterMaterialImportMode.None;
                    changed = true;
                }
                if (!mi.useFileScale) { mi.useFileScale = true; changed = true; }
                if (changed) mi.SaveAndReimport();
            }

            AssetDatabase.SaveAssets();
            Debug.Log("[Ashfall] Configured 4 Blender building FBXs and 4 palette atlas materials.");
        }

        public static GameObject LoadArchetypePrefab(string name)
        {
            return AssetDatabase.LoadAssetAtPath<GameObject>($"{BuildingsFolder}/{name}.fbx");
        }

        public static Material[] LoadPaletteMaterials()
        {
            var mats = new Material[PaletteNames.Length];
            for (int i = 0; i < PaletteNames.Length; i++)
            {
                mats[i] = AssetDatabase.LoadAssetAtPath<Material>($"{MaterialsFolder}/Mat_{PaletteNames[i]}.mat");
            }
            return mats;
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
