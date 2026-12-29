using UnityEditor;
using UnityEngine;
using UnityEngine.Rendering;

namespace Ashfall.Editor
{
    /// <summary>
    /// Configures the 5 custom Blender infill prop FBXs (tea stall, garage, mini-shop,
    /// tree cluster, streetlamp) sharing ONE tiny 64x16 palette atlas material for WebGL speed.
    /// </summary>
    public static class AshfallPropAssetPipeline
    {
        public const string PropsFolder = "Assets/_Ashfall/Art/Props";
        public const string TexturesFolder = PropsFolder + "/Textures";
        public const string MaterialsFolder = PropsFolder + "/Materials";
        public const string PaletteName = "pal_infill_props";

        private static readonly string[] FbxNames =
        {
            "Prop_TeaStall",
            "Prop_Garage",
            "Prop_MiniShop",
            "Prop_TreeCluster",
            "Prop_StreetLamp"
        };

        [MenuItem("Ashfall/Import & Setup Blender Infill Props")]
        public static void EnsureAssetsConfigured()
        {
            EnsureFolder(MaterialsFolder);

            string texPath = $"{TexturesFolder}/{PaletteName}.png";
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
            if (tex != null)
            {
                string matPath = $"{MaterialsFolder}/Mat_InfillProps.mat";
                Material mat = AssetDatabase.LoadAssetAtPath<Material>(matPath);
                if (mat == null)
                {
                    Shader s = GraphicsSettings.currentRenderPipeline != null
                        ? Shader.Find("Universal Render Pipeline/Lit") ?? Shader.Find("Standard")
                        : Shader.Find("Standard");
                    mat = new Material(s) { name = "Mat_InfillProps" };
                    AssetDatabase.CreateAsset(mat, matPath);
                }
                if (mat.HasProperty("_BaseMap")) mat.SetTexture("_BaseMap", tex);
                if (mat.HasProperty("_MainTex")) mat.SetTexture("_MainTex", tex);
                if (mat.HasProperty("_BaseColor")) mat.SetColor("_BaseColor", Color.white);
                if (mat.HasProperty("_Color")) mat.SetColor("_Color", Color.white);
                if (mat.HasProperty("_Smoothness")) mat.SetFloat("_Smoothness", 0.18f);
                mat.enableInstancing = true;
                EditorUtility.SetDirty(mat);
            }

            for (int i = 0; i < FbxNames.Length; i++)
            {
                string fbxPath = $"{PropsFolder}/{FbxNames[i]}.fbx";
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
            Debug.Log("[Ashfall] Configured 5 Blender infill prop FBXs and shared Mat_InfillProps atlas.");
        }

        public static GameObject LoadProp(string name)
        {
            return AssetDatabase.LoadAssetAtPath<GameObject>($"{PropsFolder}/{name}.fbx");
        }

        public static Material LoadMaterial()
        {
            return AssetDatabase.LoadAssetAtPath<Material>($"{MaterialsFolder}/Mat_InfillProps.mat");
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
