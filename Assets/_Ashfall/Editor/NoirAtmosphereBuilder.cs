using Ashfall.Data;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.SceneManagement;

namespace Ashfall.Editor
{
    /// <summary>
    /// Applies Ashfall's coastal twilight noir lighting, distance fog, and warm key sun
    /// while keeping daytime-clear clue readability for detective gameplay and WebGL speed.
    /// </summary>
    public static class NoirAtmosphereBuilder
    {
        private const string DataFolder = "Assets/_Ashfall/Data";
        private const string ConfigPath = DataFolder + "/DefaultNoirAtmosphereConfig.asset";
        private const string GeneratedFolder = "Assets/_Ashfall/Generated/Atmosphere";

        [MenuItem("Ashfall/Apply Coastal Noir Atmosphere")]
        public static void ApplyAtmosphere()
        {
            EnsureFolder("Assets/_Ashfall");
            EnsureFolder(DataFolder);
            EnsureFolder("Assets/_Ashfall/Generated");
            ResetGeneratedFolder();

            NoirAtmosphereConfig cfg = LoadOrCreateConfig();

            // Linear twilight fog hides far slab edge smoothly without muddying Downtown clues
            RenderSettings.fog = true;
            RenderSettings.fogMode = FogMode.Linear;
            RenderSettings.fogColor = cfg.fogColor;
            RenderSettings.fogStartDistance = cfg.fogStartDistance;
            RenderSettings.fogEndDistance = cfg.fogEndDistance;

            // Trilight ambient gives cool twilight shadows + subtle warm horizon bounce
            RenderSettings.ambientMode = AmbientMode.Trilight;
            RenderSettings.ambientSkyColor = cfg.ambientSkyColor;
            RenderSettings.ambientEquatorColor = cfg.ambientEquatorColor;
            RenderSettings.ambientGroundColor = cfg.ambientGroundColor;

            // Clean procedural twilight skybox (zero texture download overhead on WebGL!)
            Shader skyShader = Shader.Find("Skybox/Procedural");
            if (skyShader != null)
            {
                Material skyMat = new Material(skyShader) { name = "Mat_NoirTwilightSky" };
                if (skyMat.HasProperty("_SunSize")) skyMat.SetFloat("_SunSize", 0.03f);
                if (skyMat.HasProperty("_AtmosphereThickness")) skyMat.SetFloat("_AtmosphereThickness", 1.35f);
                if (skyMat.HasProperty("_SkyTint")) skyMat.SetColor("_SkyTint", cfg.skyHorizonColor);
                if (skyMat.HasProperty("_GroundColor")) skyMat.SetColor("_GroundColor", cfg.groundBounceColor);
                if (skyMat.HasProperty("_Exposure")) skyMat.SetFloat("_Exposure", 0.88f);
                AssetDatabase.CreateAsset(skyMat, $"{GeneratedFolder}/Mat_NoirTwilightSky.mat");
                RenderSettings.skybox = skyMat;
            }

            // Tune main directional light to warm golden coastal dusk
            Light sun = FindDirectionalLight();
            if (sun != null)
            {
                sun.transform.rotation = Quaternion.Euler(cfg.sunEulerAngles);
                sun.color = cfg.sunColor;
                sun.intensity = cfg.sunIntensity;
                sun.shadows = LightShadows.Soft;
                sun.shadowStrength = 0.72f;
                RenderSettings.sun = sun;
            }

            // Apply matching clear color on FollowCamera if present
            Scene active = SceneManager.GetActiveScene();
            Camera[] cams = Object.FindObjectsByType<Camera>(FindObjectsSortMode.None);
            for (int i = 0; i < cams.Length; i++)
            {
                if (cams[i].name == "FollowCamera")
                {
                    cams[i].clearFlags = skyShader != null ? CameraClearFlags.Skybox : CameraClearFlags.SolidColor;
                    cams[i].backgroundColor = cfg.skyZenithColor;
                }
            }

            AssetDatabase.SaveAssets();
            EditorSceneManager.MarkSceneDirty(active);
            Debug.Log("[Ashfall] Applied coastal dusk noir atmosphere (fog, trilight ambient, twilight skybox, warm sun).");
        }

        private static Light FindDirectionalLight()
        {
            Light[] lights = Object.FindObjectsByType<Light>(FindObjectsSortMode.None);
            for (int i = 0; i < lights.Length; i++)
            {
                if (lights[i].type == LightType.Directional) return lights[i];
            }
            return null;
        }

        private static NoirAtmosphereConfig LoadOrCreateConfig()
        {
            NoirAtmosphereConfig cfg = AssetDatabase.LoadAssetAtPath<NoirAtmosphereConfig>(ConfigPath);
            if (cfg == null)
            {
                cfg = ScriptableObject.CreateInstance<NoirAtmosphereConfig>();
                AssetDatabase.CreateAsset(cfg, ConfigPath);
                AssetDatabase.SaveAssets();
            }
            return cfg;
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
