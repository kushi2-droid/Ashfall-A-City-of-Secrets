using Ashfall.Characters;
using UnityEditor;
using UnityEngine;

namespace Ashfall.Editor
{
    public struct CharacterPalette
    {
        public Color coatOrShirt;
        public Color trousers;
        public Color skin;
        public Color hair;
        public Color shoes;
        public Color accent; // collar/apron/lapel/belt
        public bool hasTrenchCoat;
        public bool hasApron;
        public string modelAssetPath;
        public string paletteKey;
    }

    /// <summary>
    /// Instantiates Ashfall's Blender-exported stylized low-poly character rigs
    /// sharing Ashfall_Rig and the shared AshfallCharacter AnimatorController.
    /// Zero primitive cube parts, 1 SkinnedMeshRenderer & 1 palette material per character.
    /// </summary>
    public static class CharacterRigFactory
    {
        public static CharacterPalette CreateArjunPalette() => new CharacterPalette
        {
            coatOrShirt = new Color32(34, 52, 74, 255),
            trousers = new Color32(38, 42, 48, 255),
            skin = new Color32(228, 184, 150, 255),
            hair = new Color32(28, 24, 22, 255),
            shoes = new Color32(26, 22, 20, 255),
            accent = new Color32(222, 220, 210, 255),
            hasTrenchCoat = true,
            hasApron = false,
            modelAssetPath = AshfallCharacterAssetPipeline.DetectiveCoatFbx,
            paletteKey = "pal_arjun"
        };

        public static CharacterPalette CreateNpcPalette(string npcName, Color primaryCoat, Color skin)
        {
            bool isBarista = npcName.Contains("Counter");
            bool isServer = npcName.Contains("Floor");
            bool isTailoredCoat = npcName.Contains("OuterPromenade") || npcName.Contains("SouthAve");

            string modelPath;
            string palKey;

            if (isBarista)
            {
                modelPath = AshfallCharacterAssetPipeline.CafeApronFbx;
                palKey = "pal_barista";
            }
            else if (isServer)
            {
                modelPath = AshfallCharacterAssetPipeline.CafeApronFbx;
                palKey = "pal_server";
            }
            else if (npcName.Contains("SouthAve"))
            {
                modelPath = AshfallCharacterAssetPipeline.CitizenCoatFbx;
                palKey = "pal_south_ave";
            }
            else if (npcName.Contains("OuterPromenade"))
            {
                modelPath = AshfallCharacterAssetPipeline.CitizenCoatFbx;
                palKey = "pal_outer_promenade";
            }
            else if (npcName.Contains("Crosswalk"))
            {
                modelPath = AshfallCharacterAssetPipeline.CitizenJacketFbx;
                palKey = "pal_crosswalk";
            }
            else
            {
                modelPath = AshfallCharacterAssetPipeline.CitizenJacketFbx;
                palKey = "pal_plaza_walker";
            }

            return new CharacterPalette
            {
                coatOrShirt = isBarista || isServer ? new Color32(236, 234, 226, 255) : primaryCoat,
                trousers = new Color32(46, 50, 56, 255),
                skin = skin,
                hair = isServer || npcName.Contains("SouthAve")
                    ? new Color32(62, 40, 28, 255)
                    : new Color32(28, 24, 22, 255),
                shoes = new Color32(30, 28, 28, 255),
                accent = primaryCoat,
                hasTrenchCoat = isTailoredCoat,
                hasApron = isBarista || isServer,
                modelAssetPath = modelPath,
                paletteKey = palKey
            };
        }

        public static GameObject BuildCharacterRig(
            Transform parent,
            string rigName,
            float targetHeight,
            CharacterPalette palette,
            System.Func<string, Color, float, Material> makeMaterial)
        {
            return InstantiateBlenderCharacter(parent, rigName, targetHeight, palette, Vector3.zero, false);
        }

        /// <summary>
        /// Instantiates Arjun's Blender rig seated in the RideMoto animation pose on the motorcycle.
        /// </summary>
        public static GameObject BuildSeatedRiderRig(
            Transform parent,
            string rigName,
            CharacterPalette palette,
            System.Func<string, Color, float, Material> makeMaterial)
        {
            // RideMoto clip has bent elbows & draped coat hem; hands align flush onto handlebar grips.
            return InstantiateBlenderCharacter(parent, rigName, 1.80f, palette, new Vector3(0f, -0.02f, -0.06f), true);
        }

        private static GameObject InstantiateBlenderCharacter(
            Transform parent,
            string rigName,
            float targetHeight,
            CharacterPalette palette,
            Vector3 localPosition,
            bool startRiding)
        {
            RuntimeAnimatorController controller = AshfallCharacterAssetPipeline.LoadSharedController();
            string fbxPath = string.IsNullOrEmpty(palette.modelAssetPath)
                ? AshfallCharacterAssetPipeline.DetectiveCoatFbx
                : palette.modelAssetPath;

            GameObject fbxAsset = AssetDatabase.LoadAssetAtPath<GameObject>(fbxPath);
            if (fbxAsset == null)
            {
                Debug.LogError($"[Ashfall] Missing Blender character FBX at '{fbxPath}'. Run Ashfall/Import & Setup Blender Characters.");
                return new GameObject(rigName);
            }

            GameObject instance = (GameObject)PrefabUtility.InstantiatePrefab(fbxAsset, parent);
            instance.name = rigName;
            instance.transform.localPosition = localPosition;
            instance.transform.localRotation = Quaternion.identity;

            float scale = Mathf.Clamp(targetHeight / 1.80f, 0.7f, 1.3f);
            instance.transform.localScale = Vector3.one * scale;

            // Remove any stray colliders on visual rig hierarchy
            Collider[] cols = instance.GetComponentsInChildren<Collider>(true);
            for (int i = 0; i < cols.Length; i++)
            {
                Object.DestroyImmediate(cols[i]);
            }

            // Apply single shared palette material (1 draw call per character!)
            string palKey = string.IsNullOrEmpty(palette.paletteKey) ? "pal_arjun" : palette.paletteKey;
            Material palMat = AshfallCharacterAssetPipeline.GetOrCreatePaletteMaterial(palKey);
            SkinnedMeshRenderer[] renderers = instance.GetComponentsInChildren<SkinnedMeshRenderer>(true);
            for (int i = 0; i < renderers.Length; i++)
            {
                renderers[i].sharedMaterial = palMat;
                renderers[i].updateWhenOffscreen = false;
            }

            // Wire shared AnimatorController & lightweight runtime driver
            Animator animator = instance.GetComponent<Animator>();
            if (animator == null)
            {
                animator = instance.AddComponent<Animator>();
            }
            animator.runtimeAnimatorController = controller;
            animator.applyRootMotion = false;
            animator.cullingMode = AnimatorCullingMode.AlwaysAnimate;

            AshfallCharacterAnimator driver = instance.GetComponent<AshfallCharacterAnimator>();
            if (driver == null)
            {
                driver = instance.AddComponent<AshfallCharacterAnimator>();
            }
            driver.Configure(startRiding, 1.0f);

            return instance;
        }
    }
}
