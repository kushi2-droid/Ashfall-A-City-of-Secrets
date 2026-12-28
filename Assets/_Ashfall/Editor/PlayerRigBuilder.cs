using Ashfall.CameraRig;
using Ashfall.Data;
using Ashfall.Player;
using Ashfall.UI;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.SceneManagement;

namespace Ashfall.Editor
{
    public static class PlayerRigBuilder
    {
        private const string RigRootName = "Ashfall_PlayerRig";
        private const string CityLayoutRootName = "Ashfall_CityLayout";
        private const string DataFolder = "Assets/_Ashfall/Data";
        private const string PlayerConfigPath = DataFolder + "/DefaultPlayerMovementConfig.asset";
        private const string CityConfigPath = DataFolder + "/DefaultCityLayoutConfig.asset";
        private const string GeneratedPlayerFolder = "Assets/_Ashfall/Generated/Player";

        [MenuItem("Ashfall/Setup Arjun & Follow Camera")]
        public static void SetupPlayerRig()
        {
            EnsureFolder("Assets/_Ashfall");
            EnsureFolder(DataFolder);
            EnsureFolder("Assets/_Ashfall/Generated");

            Scene activeScene = SceneManager.GetActiveScene();
            GameObject cityRoot = FindCityLayoutRoot(activeScene);
            if (cityRoot == null)
            {
                CityLayoutBuilder.BuildCityLayout();
                cityRoot = FindCityLayoutRoot(activeScene);
            }

            PlayerMovementConfig playerConfig = LoadOrCreatePlayerConfig();
            CityLayoutConfig cityConfig = AssetDatabase.LoadAssetAtPath<CityLayoutConfig>(CityConfigPath);
            ResetGeneratedFolder();
            RemoveExistingRigRoots(activeScene);

            GameObject rigRoot = new GameObject(RigRootName);
            if (!Application.isBatchMode)
            {
                Undo.RegisterCreatedObjectUndo(rigRoot, "Setup Arjun & Follow Camera");
            }

            Camera mapCamera = FindTopDownMapCamera(cityRoot);
            if (mapCamera != null)
            {
                mapCamera.depth = 5f;
                mapCamera.enabled = false;
            }

            GameObject arjun = BuildCapsuleArjun(rigRoot.transform, playerConfig);
            Camera followCam = BuildFollowCamera(rigRoot.transform, arjun.transform, playerConfig, mapCamera, activeScene);

            ArjunMovementController controller = arjun.AddComponent<ArjunMovementController>();
            controller.Configure(playerConfig, followCam.transform);

            ScaleCheckHud hud = rigRoot.AddComponent<ScaleCheckHud>();
            hud.Configure(controller, cityConfig, followCam.GetComponent<HighAngledFollowCamera>());

            AssetDatabase.SaveAssets();
            AssetDatabase.Refresh();
            EditorSceneManager.MarkSceneDirty(activeScene);

            Debug.Log(
                $"[Ashfall] Built '{RigRootName}' at {arjun.transform.position}. " +
                $"Walk={playerConfig.walkSpeed} m/s, Sprint={playerConfig.sprintSpeed} m/s, " +
                $"CamPitch={playerConfig.cameraPitchDegrees}°, CamDist={playerConfig.cameraDistance} m."
            );
        }

        private static GameObject BuildCapsuleArjun(Transform parent, PlayerMovementConfig config)
        {
            GameObject arjun = new GameObject("Arjun");
            arjun.transform.SetParent(parent, false);
            arjun.transform.position = config.spawnPosition;

            CharacterController cc = arjun.AddComponent<CharacterController>();
            cc.height = config.capsuleHeight;
            cc.radius = config.capsuleRadius;
            cc.center = new Vector3(0f, config.capsuleHeight * 0.5f, 0f);
            cc.stepOffset = Mathf.Min(config.stepOffset, config.capsuleHeight * 0.45f);
            cc.slopeLimit = config.slopeLimit;

            CharacterPalette palette = CharacterRigFactory.CreateArjunPalette();
            CharacterRigFactory.BuildCharacterRig(
                arjun.transform,
                "ArjunModel",
                config.capsuleHeight,
                palette,
                CreateLitMaterial
            );

            return arjun;
        }

        private static Camera BuildFollowCamera(
            Transform parent,
            Transform target,
            PlayerMovementConfig config,
            Camera mapCamera,
            Scene activeScene)
        {
            GameObject camGo = new GameObject("FollowCamera");
            camGo.transform.SetParent(parent, false);
            camGo.tag = "MainCamera";

            Camera cam = camGo.AddComponent<Camera>();
            cam.depth = 20f;
            cam.clearFlags = CameraClearFlags.SolidColor;
            cam.backgroundColor = new Color32(118, 148, 178, 255);
            cam.orthographic = false;
            cam.fieldOfView = config.cameraFieldOfView;
            cam.nearClipPlane = 0.5f;
            cam.farClipPlane = config.cameraFarClip;

            if (!SceneHasAudioListener(activeScene))
            {
                camGo.AddComponent<AudioListener>();
            }

            HighAngledFollowCamera follow = camGo.AddComponent<HighAngledFollowCamera>();
            follow.Configure(target, config, mapCamera);
            return cam;
        }

        private static PlayerMovementConfig LoadOrCreatePlayerConfig()
        {
            PlayerMovementConfig config = AssetDatabase.LoadAssetAtPath<PlayerMovementConfig>(PlayerConfigPath);
            if (config == null)
            {
                config = ScriptableObject.CreateInstance<PlayerMovementConfig>();
                AssetDatabase.CreateAsset(config, PlayerConfigPath);
                AssetDatabase.SaveAssets();
            }

            return config;
        }

        private static GameObject FindCityLayoutRoot(Scene scene)
        {
            GameObject[] roots = scene.GetRootGameObjects();
            for (int i = 0; i < roots.Length; i++)
            {
                if (roots[i].name == CityLayoutRootName)
                {
                    return roots[i];
                }
            }

            return null;
        }

        private static Camera FindTopDownMapCamera(GameObject cityRoot)
        {
            if (cityRoot == null)
            {
                return null;
            }

            Transform camT = cityRoot.transform.Find("TopDownCamera");
            return camT != null ? camT.GetComponent<Camera>() : null;
        }

        private static bool SceneHasAudioListener(Scene scene)
        {
            AudioListener[] listeners = Object.FindObjectsByType<AudioListener>();
            for (int i = 0; i < listeners.Length; i++)
            {
                if (listeners[i].gameObject.scene == scene)
                {
                    return true;
                }
            }

            return false;
        }

        private static void RemoveExistingRigRoots(Scene scene)
        {
            GameObject[] roots = scene.GetRootGameObjects();
            for (int i = roots.Length - 1; i >= 0; i--)
            {
                if (roots[i].name == RigRootName)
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

        private static void ResetGeneratedFolder()
        {
            if (AssetDatabase.IsValidFolder(GeneratedPlayerFolder))
            {
                AssetDatabase.DeleteAsset(GeneratedPlayerFolder);
            }

            EnsureFolder(GeneratedPlayerFolder);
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

        private static Material CreateLitMaterial(string name, Color color, float smoothness = 0.25f)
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

            AssetDatabase.CreateAsset(mat, $"{GeneratedPlayerFolder}/Mat_{name}.mat");
            return mat;
        }

        private static void DestroyCollider(GameObject go)
        {
            Collider col = go.GetComponent<Collider>();
            if (col != null)
            {
                Object.DestroyImmediate(col);
            }
        }
    }
}
