using System.IO;
using System.Linq;
using UnityEditor;
using UnityEditor.Animations;
using UnityEngine;
using UnityEngine.Rendering;

namespace Ashfall.Editor
{
    /// <summary>
    /// Configures import settings for Blender-exported Ashfall character FBXs & palette atlases,
    /// extracts clean isolated looping animation clips (Idle, Walk, Sprint, RideMoto), and builds
    /// the shared AshfallCharacter AnimatorController used across Arjun, NPCs, and the motorcycle rider.
    /// </summary>
    public static class AshfallCharacterAssetPipeline
    {
        public const string ArtFolder = "Assets/_Ashfall/Art/Characters";
        public const string TexturesFolder = ArtFolder + "/Textures";
        public const string MaterialsFolder = ArtFolder + "/Materials";
        public const string ControllerPath = ArtFolder + "/AshfallCharacter.controller";

        public const string DetectiveCoatFbx = ArtFolder + "/Char_DetectiveCoat.fbx";
        public const string CafeApronFbx = ArtFolder + "/Char_CafeApron.fbx";
        public const string CitizenJacketFbx = ArtFolder + "/Char_CitizenJacket.fbx";
        public const string CitizenCoatFbx = ArtFolder + "/Char_CitizenCoat.fbx";

        public const string IdleAnimFbx = ArtFolder + "/Anim_Idle.fbx";
        public const string WalkAnimFbx = ArtFolder + "/Anim_Walk.fbx";
        public const string SprintAnimFbx = ArtFolder + "/Anim_Sprint.fbx";
        public const string RideMotoAnimFbx = ArtFolder + "/Anim_RideMoto.fbx";

        private static readonly string[] CharacterFbxs =
        {
            DetectiveCoatFbx,
            CafeApronFbx,
            CitizenJacketFbx,
            CitizenCoatFbx,
        };

        private static readonly (string Path, string ClipName)[] AnimFbxs =
        {
            (IdleAnimFbx, "Idle"),
            (WalkAnimFbx, "Walk"),
            (SprintAnimFbx, "Sprint"),
            (RideMotoAnimFbx, "RideMoto"),
        };

        [MenuItem("Ashfall/Import & Setup Blender Characters")]
        public static void EnsureAssetsConfigured()
        {
            EnsureFolder(MaterialsFolder);
            ConfigurePaletteTextures();
            ConfigureCharacterFbxs();
            ConfigureAnimationFbxs();
            AssetDatabase.SaveAssets();
            AssetDatabase.Refresh();

            BuildOrUpdateAnimatorController();
            BuildPaletteMaterials();
            AssetDatabase.SaveAssets();
            AssetDatabase.Refresh();
            Debug.Log("[Ashfall] Configured Blender character FBXs, isolated animation clips, palette materials, and AshfallCharacter.controller.");
        }

        public static RuntimeAnimatorController LoadSharedController()
        {
            var ctrl = AssetDatabase.LoadAssetAtPath<RuntimeAnimatorController>(ControllerPath);
            if (ctrl == null)
            {
                EnsureAssetsConfigured();
                ctrl = AssetDatabase.LoadAssetAtPath<RuntimeAnimatorController>(ControllerPath);
            }
            return ctrl;
        }

        public static Avatar LoadMasterAvatar()
        {
            Avatar avatar = AssetDatabase.LoadAllAssetsAtPath(DetectiveCoatFbx)
                .OfType<Avatar>()
                .FirstOrDefault();
            if (avatar == null)
            {
                EnsureAssetsConfigured();
                avatar = AssetDatabase.LoadAllAssetsAtPath(DetectiveCoatFbx)
                    .OfType<Avatar>()
                    .FirstOrDefault();
            }
            return avatar;
        }

        public static Material GetOrCreatePaletteMaterial(string paletteKey)
        {
            string matPath = $"{MaterialsFolder}/Mat_{paletteKey}.mat";
            Material mat = AssetDatabase.LoadAssetAtPath<Material>(matPath);
            if (mat != null)
            {
                return mat;
            }

            string texPath = $"{TexturesFolder}/{paletteKey}.png";
            ConfigureSinglePaletteTexture(texPath);
            Texture2D tex = AssetDatabase.LoadAssetAtPath<Texture2D>(texPath);

            Shader shader = GraphicsSettings.currentRenderPipeline != null
                ? Shader.Find("Universal Render Pipeline/Lit")
                    ?? Shader.Find("Universal Render Pipeline/Simple Lit")
                    ?? Shader.Find("Standard")
                : Shader.Find("Standard");

            mat = new Material(shader) { name = $"Mat_{paletteKey}" };
            if (mat.HasProperty("_BaseColor")) mat.SetColor("_BaseColor", Color.white);
            if (mat.HasProperty("_Color")) mat.SetColor("_Color", Color.white);
            if (mat.HasProperty("_BaseMap") && tex != null) mat.SetTexture("_BaseMap", tex);
            if (mat.HasProperty("_MainTex") && tex != null) mat.SetTexture("_MainTex", tex);
            if (mat.HasProperty("_Smoothness")) mat.SetFloat("_Smoothness", 0.18f);
            if (mat.HasProperty("_Glossiness")) mat.SetFloat("_Glossiness", 0.18f);
            if (mat.HasProperty("_Metallic")) mat.SetFloat("_Metallic", 0.0f);
            mat.enableInstancing = true;

            EnsureFolder(MaterialsFolder);
            AssetDatabase.CreateAsset(mat, matPath);
            return mat;
        }

        public static AnimationClip LoadClip(string clipName)
        {
            foreach (var entry in AnimFbxs)
            {
                if (entry.ClipName != clipName)
                {
                    continue;
                }
                return AssetDatabase.LoadAllAssetsAtPath(entry.Path)
                    .OfType<AnimationClip>()
                    .FirstOrDefault(c => !c.name.StartsWith("__preview__"));
            }
            return null;
        }

        private static void ConfigurePaletteTextures()
        {
            if (!Directory.Exists(TexturesFolder))
            {
                return;
            }

            string[] pngs = Directory.GetFiles(TexturesFolder, "*.png", SearchOption.TopDirectoryOnly);
            for (int i = 0; i < pngs.Length; i++)
            {
                ConfigureSinglePaletteTexture(pngs[i].Replace('\\', '/'));
            }
        }

        private static void ConfigureSinglePaletteTexture(string assetPath)
        {
            TextureImporter ti = AssetImporter.GetAtPath(assetPath) as TextureImporter;
            if (ti == null)
            {
                AssetDatabase.ImportAsset(assetPath, ImportAssetOptions.ForceSynchronousImport);
                ti = AssetImporter.GetAtPath(assetPath) as TextureImporter;
            }
            if (ti == null)
            {
                return;
            }

            bool dirty = false;
            if (ti.filterMode != FilterMode.Point) { ti.filterMode = FilterMode.Point; dirty = true; }
            if (ti.mipmapEnabled) { ti.mipmapEnabled = false; dirty = true; }
            if (ti.wrapMode != TextureWrapMode.Clamp) { ti.wrapMode = TextureWrapMode.Clamp; dirty = true; }
            if (!ti.sRGBTexture) { ti.sRGBTexture = true; dirty = true; }
            if (ti.textureCompression != TextureImporterCompression.Uncompressed)
            {
                ti.textureCompression = TextureImporterCompression.Uncompressed;
                dirty = true;
            }
            if (dirty)
            {
                ti.SaveAndReimport();
            }
        }

        private static void ConfigureCharacterFbxs()
        {
            // Configure DetectiveCoat first so it owns the master shared Generic Avatar.
            for (int i = 0; i < CharacterFbxs.Length; i++)
            {
                string path = CharacterFbxs[i];
                ModelImporter mi = AssetImporter.GetAtPath(path) as ModelImporter;
                if (mi == null)
                {
                    AssetDatabase.ImportAsset(path, ImportAssetOptions.ForceSynchronousImport);
                    mi = AssetImporter.GetAtPath(path) as ModelImporter;
                }
                if (mi == null)
                {
                    continue;
                }

                mi.globalScale = 1.0f;
                mi.useFileScale = true;
                mi.animationType = ModelImporterAnimationType.Generic;
                mi.avatarSetup = ModelImporterAvatarSetup.CreateFromThisModel;
                mi.importAnimation = false;
                mi.importCameras = false;
                mi.importLights = false;
                mi.materialImportMode = ModelImporterMaterialImportMode.None;
                mi.isReadable = false;
                mi.importNormals = ModelImporterNormals.Calculate;
                mi.normalSmoothingAngle = 0f;
                mi.SaveAndReimport();
            }
        }

        private static void ConfigureAnimationFbxs()
        {
            Avatar masterAvatar = LoadMasterAvatar();

            for (int i = 0; i < AnimFbxs.Length; i++)
            {
                var (path, clipName) = AnimFbxs[i];
                ModelImporter mi = AssetImporter.GetAtPath(path) as ModelImporter;
                if (mi == null)
                {
                    AssetDatabase.ImportAsset(path, ImportAssetOptions.ForceSynchronousImport);
                    mi = AssetImporter.GetAtPath(path) as ModelImporter;
                }
                if (mi == null)
                {
                    Debug.LogError($"[Ashfall] Missing animation FBX at {path}");
                    continue;
                }

                mi.globalScale = 1.0f;
                mi.useFileScale = true;
                mi.animationType = ModelImporterAnimationType.Generic;
                if (masterAvatar != null)
                {
                    mi.avatarSetup = ModelImporterAvatarSetup.CopyFromOther;
                    mi.sourceAvatar = masterAvatar;
                }
                else
                {
                    mi.avatarSetup = ModelImporterAvatarSetup.CreateFromThisModel;
                }
                mi.importAnimation = true;
                mi.importCameras = false;
                mi.importLights = false;
                mi.materialImportMode = ModelImporterMaterialImportMode.None;
                mi.animationCompression = ModelImporterAnimationCompression.KeyframeReduction;

                ModelImporterClipAnimation[] defaults = mi.defaultClipAnimations;
                if (defaults != null && defaults.Length > 0)
                {
                    ModelImporterClipAnimation c = defaults[0];
                    c.name = clipName;
                    c.loopTime = true;
                    c.lockRootRotation = false;
                    c.lockRootHeightY = false;
                    c.lockRootPositionXZ = false;
                    mi.clipAnimations = new[] { c };
                    Debug.Log($"[Ashfall] Imported animation '{clipName}' from {Path.GetFileName(path)} ({c.firstFrame}-{c.lastFrame})");
                }

                mi.SaveAndReimport();
            }
        }

        private static void BuildOrUpdateAnimatorController()
        {
            AnimationClip idle = LoadClip("Idle");
            AnimationClip walk = LoadClip("Walk");
            AnimationClip sprint = LoadClip("Sprint");
            AnimationClip rideMoto = LoadClip("RideMoto");

            if (idle == null || walk == null || sprint == null || rideMoto == null)
            {
                Debug.LogError($"[Ashfall] Missing isolated clips! idle={idle != null}, walk={walk != null}, sprint={sprint != null}, ride={rideMoto != null}");
                return;
            }

            if (AssetDatabase.LoadAssetAtPath<AnimatorController>(ControllerPath) != null)
            {
                AssetDatabase.DeleteAsset(ControllerPath);
            }

            AnimatorController controller = AnimatorController.CreateAnimatorControllerAtPath(ControllerPath);
            controller.AddParameter("Speed", AnimatorControllerParameterType.Float);
            controller.AddParameter("IsRiding", AnimatorControllerParameterType.Bool);

            // Detect whether character FBXs nest the skeleton under an "Ashfall_Rig" child node.
            GameObject detGo = AssetDatabase.LoadAssetAtPath<GameObject>(DetectiveCoatFbx);
            string rigPrefix = (detGo != null && detGo.transform.Find("Ashfall_Rig") != null) ? "Ashfall_Rig/" : "";
            Debug.Log($"[Ashfall] Remapping animation clip paths with rigPrefix='{rigPrefix}'");

            AnimationClip idleClean = CreateRetargetedClip(idle, "Idle", rigPrefix, controller);
            AnimationClip walkClean = CreateRetargetedClip(walk, "Walk", rigPrefix, controller);
            AnimationClip sprintClean = CreateRetargetedClip(sprint, "Sprint", rigPrefix, controller);
            AnimationClip rideClean = CreateRetargetedClip(rideMoto, "RideMoto", rigPrefix, controller);

            AnimatorStateMachine sm = controller.layers[0].stateMachine;

            BlendTree tree = new BlendTree
            {
                name = "LocomotionBlendTree",
                blendType = BlendTreeType.Simple1D,
                blendParameter = "Speed",
                useAutomaticThresholds = false
            };
            AssetDatabase.AddObjectToAsset(tree, controller);
            tree.AddChild(idleClean, 0.0f);
            tree.AddChild(walkClean, 2.2f);
            tree.AddChild(sprintClean, 11.5f);

            AnimatorState locoState = sm.AddState("Locomotion", new Vector3(260, 80, 0));
            locoState.motion = tree;
            sm.defaultState = locoState;

            AnimatorState rideState = sm.AddState("RideMoto", new Vector3(260, 210, 0));
            rideState.motion = rideClean;

            AnimatorStateTransition toRide = locoState.AddTransition(rideState);
            toRide.hasExitTime = false;
            toRide.duration = 0.08f;
            toRide.AddCondition(AnimatorConditionMode.If, 0f, "IsRiding");

            AnimatorStateTransition fromRide = rideState.AddTransition(locoState);
            fromRide.hasExitTime = false;
            fromRide.duration = 0.08f;
            fromRide.AddCondition(AnimatorConditionMode.IfNot, 0f, "IsRiding");
        }

        private static AnimationClip CreateRetargetedClip(
            AnimationClip source,
            string cleanName,
            string rigPrefix,
            AnimatorController hostController)
        {
            AnimationClip clip = new AnimationClip
            {
                name = cleanName,
                frameRate = source.frameRate
            };

            AnimationClipSettings settings = AnimationUtility.GetAnimationClipSettings(source);
            settings.loopTime = true;
            AnimationUtility.SetAnimationClipSettings(clip, settings);

            EditorCurveBinding[] bindings = AnimationUtility.GetCurveBindings(source);
            int copied = 0;
            int skippedRoot = 0;
            for (int i = 0; i < bindings.Length; i++)
            {
                EditorCurveBinding b = bindings[i];
                // Strip empty-path armature object curves so Blender's -90X axis transform never flips the Unity root!
                if (string.IsNullOrEmpty(b.path))
                {
                    skippedRoot++;
                    continue;
                }

                AnimationCurve curve = AnimationUtility.GetEditorCurve(source, b);
                if (curve == null)
                {
                    continue;
                }

                EditorCurveBinding remapped = b;
                if (!string.IsNullOrEmpty(rigPrefix) && !remapped.path.StartsWith(rigPrefix))
                {
                    remapped.path = rigPrefix + remapped.path;
                }
                AnimationUtility.SetEditorCurve(clip, remapped, curve);
                copied++;
            }

            Debug.Log($"[Ashfall] Built clean clip '{cleanName}': copied={copied} curves, strippedRoot={skippedRoot}");
            AssetDatabase.AddObjectToAsset(clip, hostController);
            return clip;
        }

        private static void BuildPaletteMaterials()
        {
            if (!Directory.Exists(TexturesFolder))
            {
                return;
            }

            string[] pngs = Directory.GetFiles(TexturesFolder, "*.png", SearchOption.TopDirectoryOnly);
            for (int i = 0; i < pngs.Length; i++)
            {
                string key = Path.GetFileNameWithoutExtension(pngs[i]);
                GetOrCreatePaletteMaterial(key);
            }
        }

        private static void EnsureFolder(string folderPath)
        {
            if (AssetDatabase.IsValidFolder(folderPath))
            {
                return;
            }
            int lastSlash = folderPath.LastIndexOf('/');
            EnsureFolder(folderPath.Substring(0, lastSlash));
            AssetDatabase.CreateFolder(folderPath.Substring(0, lastSlash), folderPath.Substring(lastSlash + 1));
        }
    }
}
