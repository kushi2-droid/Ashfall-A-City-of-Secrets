using System;
using System.IO;
using System.Linq;
using Ashfall.Data;
using UnityEditor;
using UnityEditor.Build.Reporting;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.SceneManagement;

namespace Ashfall.Editor
{
    /// <summary>
    /// Verification & WebGL build runner for Milestone 9 (Full 9-district city map).
    /// </summary>
    public static class Milestone9MapVerifier
    {
        private const string ScenePath = "Assets/Scenes/Ashfall_Milestone9.unity";

        public static void RunBatchVerify()
        {
            if (UnityEngine.Rendering.GraphicsSettings.currentRenderPipeline == null)
            {
                string[] urpGuids = AssetDatabase.FindAssets("t:UniversalRenderPipelineAsset");
                if (urpGuids.Length > 0)
                {
                    var rp = AssetDatabase.LoadAssetAtPath<UnityEngine.Rendering.RenderPipelineAsset>(
                        AssetDatabase.GUIDToAssetPath(urpGuids[0]));
                    if (rp != null)
                    {
                        UnityEngine.Rendering.GraphicsSettings.defaultRenderPipeline = rp;
                        QualitySettings.renderPipeline = rp;
                    }
                }
            }

            AshfallCharacterAssetPipeline.EnsureAssetsConfigured();
            // Ensure updated CityLayoutConfig defaults (e.g. Beach coastline shift) apply to cached asset
            var layoutCfg = AssetDatabase.LoadAssetAtPath<CityLayoutConfig>("Assets/_Ashfall/Data/DefaultCityLayoutConfig.asset");
            if (layoutCfg != null)
            {
                layoutCfg.ApplyDefaults();
                EditorUtility.SetDirty(layoutCfg);
                AssetDatabase.SaveAssets();
            }

            Scene scene = EditorSceneManager.NewScene(NewSceneSetup.DefaultGameObjects, NewSceneMode.Single);
            CityLayoutBuilder.BuildCityLayout();
            DowntownRoadsBuilder.BuildDowntownRoads();
            DowntownBuildingsBuilder.BuildDowntownBuildings();
            CityMapExpansionBuilder.BuildFullCityMap();
            NpcSpawnerBuilder.BuildDowntownNpcs();

            var pCfg = AssetDatabase.LoadAssetAtPath<PlayerMovementConfig>("Assets/_Ashfall/Data/DefaultPlayerMovementConfig.asset");
            if (pCfg != null)
            {
                pCfg.cameraDistance = 15.5f;
                pCfg.cafeInteriorCameraDistance = 12.5f;
                pCfg.cameraMinDistance = 8f;
                pCfg.cameraZoomStep = 3.5f;
                EditorUtility.SetDirty(pCfg);
                AssetDatabase.SaveAssets();
            }

            PlayerRigBuilder.SetupPlayerRig();
            VehicleBuilder.BuildVehicles();
            Chapter1Builder.BuildChapter1();

            GameObject mapRoot = scene.GetRootGameObjects().FirstOrDefault(g => g.name == "Ashfall_CityMap");
            if (mapRoot == null)
            {
                Debug.LogError("[M9 FAIL] Missing Ashfall_CityMap root!");
                EditorApplication.Exit(2);
                return;
            }

            int roadCount = mapRoot.transform.Find("ConnectingRoads")?.childCount ?? 0;
            int roadColliders = mapRoot.transform.Find("ConnectingRoads")?.GetComponentsInChildren<MeshCollider>(true).Length ?? 0;
            string[] expectedLandmarks =
            {
                "Landmarks_Industrial", "Landmarks_CommercialPort", "Landmarks_Beach",
                "Landmarks_Hospital", "Landmarks_Airport", "Landmarks_Residential",
                "Landmarks_OldAshfall", "Landmarks_KrishEstate"
            };
            int landmarkGroupsFound = expectedLandmarks.Count(n => mapRoot.transform.Find(n) != null);
            int totalRenderers = mapRoot.GetComponentsInChildren<Renderer>(true).Length;

            Debug.Log($"[M9] Roads={roadCount}, RoadColliders={roadColliders}, LandmarkGroups={landmarkGroupsFound}/8, MapRenderers={totalRenderers}");
            if (roadCount != 9 || roadColliders != 9 || landmarkGroupsFound != 8)
            {
                Debug.LogError($"[M9 FAIL] Expected 9 roads/colliders and 8 landmark groups!");
                EditorApplication.Exit(3);
                return;
            }

            // Verify Downtown redesigned buildings & streetscape
            GameObject downtownRoot = scene.GetRootGameObjects().FirstOrDefault(g => g.name == "Ashfall_DowntownBuildings");
            int blockCount = downtownRoot?.transform.Find("CityBlocks")?.childCount ?? 0;
            int downtownRenderers = downtownRoot?.GetComponentsInChildren<Renderer>(true).Length ?? 0;
            int plazaProps = downtownRoot?.transform.Find("PlazaStreetscape")?.childCount ?? 0;
            Debug.Log($"[M9] DowntownBlocks={blockCount}/28, PlazaProps={plazaProps}, DowntownRenderers={downtownRenderers}");
            if (blockCount != 28)
            {
                Debug.LogError($"[M9 FAIL] Expected 28 Downtown buildings, got {blockCount}!");
                EditorApplication.Exit(4);
                return;
            }

            // Verify ScriptableObject m_Script GUIDs are valid (prevents silent WebGL nulls)
            string[] criticalAssets =
            {
                "Assets/_Ashfall/Data/DefaultCityLayoutConfig.asset",
                "Assets/_Ashfall/Data/DefaultCityMapConfig.asset",
                "Assets/_Ashfall/Data/DefaultChapter1Config.asset",
                "Assets/_Ashfall/Data/DefaultDowntownBuildingsConfig.asset"
            };
            foreach (string assetPath in criticalAssets)
            {
                string yaml = File.Exists(assetPath) ? File.ReadAllText(assetPath) : string.Empty;
                if (string.IsNullOrEmpty(yaml) || yaml.Contains("m_Script: {fileID: 0}"))
                {
                    Debug.LogError($"[M9 FAIL] Missing or broken m_Script on {assetPath}!");
                    EditorApplication.Exit(5);
                    return;
                }
            }
            var verifiedLayout = AssetDatabase.LoadAssetAtPath<CityLayoutConfig>("Assets/_Ashfall/Data/DefaultCityLayoutConfig.asset");
            var beachSpec = verifiedLayout.districts.FirstOrDefault(d => d.displayName == "Beach");
            Debug.Log($"[M9] Verified Beach district centerXZ=({beachSpec.centerXZ.x}, {beachSpec.centerXZ.y}), sizeXZ=({beachSpec.sizeXZ.x}, {beachSpec.sizeXZ.y})");

            string shotDir = Environment.GetEnvironmentVariable("ASHFALL_SHOT_DIR");
            if (!string.IsNullOrEmpty(shotDir) && SystemInfo.graphicsDeviceType != UnityEngine.Rendering.GraphicsDeviceType.Null)
            {
                Directory.CreateDirectory(shotDir);
                CaptureShots(scene, shotDir);
            }

            // Keep saved scene strictly at Arjun's spawn with fresh Ch1 config
            Directory.CreateDirectory("Assets/Scenes");
            EditorSceneManager.SaveScene(scene, ScenePath);
            Debug.Log($"[M9] Saved scene: {ScenePath}");
            Debug.Log("[M9] ALL CHECKS PASSED!");
            EditorApplication.Exit(0);
        }

        public static void BuildWebGLBatch()
        {
            string buildDir = Environment.GetEnvironmentVariable("ASHFALL_WEBGL_OUT");
            if (string.IsNullOrEmpty(buildDir)) buildDir = "Builds/WebGL";
            if (Directory.Exists(buildDir)) Directory.Delete(buildDir, true);
            Directory.CreateDirectory(buildDir);

            BuildReport report = BuildPipeline.BuildPlayer(new BuildPlayerOptions
            {
                scenes = new[] { ScenePath },
                locationPathName = buildDir,
                target = BuildTarget.WebGL,
                options = BuildOptions.None
            });

            Debug.Log(
                $"[M9 WEBGL] Result={report.summary.result}, Errors={report.summary.totalErrors}, " +
                $"Warnings={report.summary.totalWarnings}, SizeBytes={report.summary.totalSize}, Output={buildDir}"
            );
            EditorApplication.Exit(report.summary.result == BuildResult.Succeeded ? 0 : 10);
        }

        private static void CaptureShots(Scene scene, string shotDir)
        {
            GameObject cityRoot = scene.GetRootGameObjects().First(g => g.name == "Ashfall_CityLayout");
            Camera topCam = cityRoot.transform.Find("TopDownCamera").GetComponent<Camera>();
            bool prevEnabled = topCam.enabled;
            topCam.enabled = true;
            RenderToPng(topCam, 1280, 720, Path.Combine(shotDir, "m9_warmup.png"));
            RenderToPng(topCam, 1280, 720, Path.Combine(shotDir, "m9_topdown_full_map.png"));
            topCam.enabled = prevEnabled;

            GameObject camGo = new GameObject("TempMapAerialCam");
            Camera cam = camGo.AddComponent<Camera>();
            cam.clearFlags = CameraClearFlags.SolidColor;
            cam.backgroundColor = new Color32(118, 148, 178, 255);
            cam.fieldOfView = 46f;
            cam.nearClipPlane = 2f;
            cam.farClipPlane = 4500f;

            // Shot 2: Sweeping coastal oblique of entire 9-district city
            cam.transform.position = new Vector3(1180f, 520f, -1080f);
            cam.transform.LookAt(new Vector3(-40f, 0f, 110f));
            RenderToPng(cam, 1280, 720, Path.Combine(shotDir, "m9_oblique_city.png"));

            // Shot 3: Commercial Port & Beach aerial
            cam.transform.position = new Vector3(1220f, 240f, 80f);
            cam.transform.LookAt(new Vector3(780f, 10f, 340f));
            RenderToPng(cam, 1280, 720, Path.Combine(shotDir, "m9_port_beach.png"));

            // Shot 4: Krish's hilltop Estate, winding road, Old Ashfall, Residential & Airport
            cam.transform.position = new Vector3(-250f, 310f, -920f);
            cam.transform.LookAt(new Vector3(-520f, 20f, 260f));
            RenderToPng(cam, 1280, 720, Path.Combine(shotDir, "m9_estate_airport.png"));

            // Downtown anchor (matches DowntownBuildingsConfig: plaza=(155, 0.48, 60), Cafe=(186, 0.48, 7))
            cam.nearClipPlane = 0.5f;
            cam.fieldOfView = 48f;

            // Shot 5: Downtown skyline 3/4 south-east aerial (all 28 buildings, towers, fountain, Cafe)
            cam.transform.position = new Vector3(315f, 118f, -135f);
            cam.transform.LookAt(new Vector3(150f, 14f, 65f));
            RenderToPng(cam, 1280, 720, Path.Combine(shotDir, "m9_downtown_skyline.png"));

            // Shot 6: Downtown plaza street-level view across fountain, lamps, lit windows & north towers
            cam.transform.position = new Vector3(142f, 10.5f, 14f);
            cam.transform.LookAt(new Vector3(162f, 11f, 88f));
            RenderToPng(cam, 1280, 720, Path.Combine(shotDir, "m9_downtown_plaza_street.png"));

            // Shot 7: Polished Cafe exterior close-up (planters, awnings, mullions, cornice, Ch1 beacon)
            cam.transform.position = new Vector3(162f, 8.8f, -7f);
            cam.transform.LookAt(new Vector3(183f, 2.8f, 8.5f));
            RenderToPng(cam, 1280, 720, Path.Combine(shotDir, "m9_downtown_cafe_exterior.png"));

            UnityEngine.Object.DestroyImmediate(camGo);
        }

        private static void RenderToPng(Camera cam, int w, int h, string path)
        {
            RenderTexture rt = new RenderTexture(w, h, 24);
            RenderTexture prevTarget = cam.targetTexture;
            RenderTexture prevActive = RenderTexture.active;
            cam.targetTexture = rt;
            RenderTexture.active = rt;
            cam.Render();

            Texture2D tex = new Texture2D(w, h, TextureFormat.RGB24, false);
            tex.ReadPixels(new Rect(0, 0, w, h), 0, 0);
            tex.Apply();

            File.WriteAllBytes(path, tex.EncodeToPNG());
            cam.targetTexture = prevTarget;
            RenderTexture.active = prevActive;
            UnityEngine.Object.DestroyImmediate(rt);
            UnityEngine.Object.DestroyImmediate(tex);
            Debug.Log($"[M9] Saved screenshot: {path}");
        }
    }
}
