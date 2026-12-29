using System;
using System.IO;
using System.Linq;
using Ashfall.CameraRig;
using Ashfall.Chapter1;
using Ashfall.Data;
using Ashfall.Player;
using Ashfall.Traffic;
using Ashfall.UI;
using Ashfall.Vehicles;
using UnityEditor;
using UnityEditor.Build.Reporting;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.SceneManagement;

namespace Ashfall.Editor
{
    /// <summary>
    /// Full Milestone 10 assembler, verifier & WebGL build runner:
    /// Dusk noir atmosphere, street furniture, ambient AI traffic, driving camera + collision
    /// avoidance, vector radar minimap, and architectural upgrades across all 8 outer districts.
    /// </summary>
    public static class Milestone10CityPolishVerifier
    {
        private const string ScenePath = "Assets/Scenes/Ashfall_Milestone10.unity";

        [MenuItem("Ashfall/Build Complete Milestone 10 City")]
        public static void BuildCompleteSceneMenu()
        {
            AssembleScene();
            Directory.CreateDirectory("Assets/Scenes");
            EditorSceneManager.SaveScene(SceneManager.GetActiveScene(), ScenePath);
            Debug.Log($"[M10] Built & saved {ScenePath}");
        }

        public static void RunBatchVerify()
        {
            EnsureUrpPipeline();
            Scene scene = AssembleScene();

            int trafficCount = UnityEngine.Object.FindObjectsByType<AmbientTrafficCar>(FindObjectsSortMode.None).Length;
            int propCount = scene.GetRootGameObjects().FirstOrDefault(g => g.name == "Ashfall_StreetProps")?.transform.childCount ?? 0;
            int outerDetailRenderers = scene.GetRootGameObjects().FirstOrDefault(g => g.name == "Ashfall_OuterDetails")?.GetComponentsInChildren<Renderer>(true).Length ?? 0;
            int downtownBlocks = scene.GetRootGameObjects().FirstOrDefault(g => g.name == "Ashfall_DowntownBuildings")?.transform.Find("CityBlocks")?.childCount ?? 0;
            bool hasMinimap = UnityEngine.Object.FindFirstObjectByType<MinimapHud>() != null;

            int infillCount = scene.GetRootGameObjects().FirstOrDefault(g => g.name == "Ashfall_CityInfill")?.GetComponentsInChildren<MeshRenderer>(true).Length ?? 0;
            Debug.Log($"[M10] DowntownBlocks={downtownBlocks}/28, Traffic={trafficCount}, StreetProps={propCount}, OuterDetailRenderers={outerDetailRenderers}, InfillProps={infillCount}, Minimap={hasMinimap}, Fog={RenderSettings.fog}");
            if (downtownBlocks != 28 || trafficCount < 6 || propCount < 20 || outerDetailRenderers < 60 || !hasMinimap)
            {
                Debug.LogError("[M10 FAIL] Missing expected Milestone 10 city elements!");
                EditorApplication.Exit(2);
                return;
            }

            string[] criticalAssets =
            {
                "Assets/_Ashfall/Data/DefaultCityLayoutConfig.asset",
                "Assets/_Ashfall/Data/DefaultCityMapConfig.asset",
                "Assets/_Ashfall/Data/DefaultChapter1Config.asset",
                "Assets/_Ashfall/Data/DefaultNoirAtmosphereConfig.asset",
                "Assets/_Ashfall/Data/DefaultTrafficConfig.asset"
            };
            foreach (string assetPath in criticalAssets)
            {
                string yaml = File.Exists(assetPath) ? File.ReadAllText(assetPath) : string.Empty;
                if (string.IsNullOrEmpty(yaml) || yaml.Contains("m_Script: {fileID: 0}"))
                {
                    Debug.LogError($"[M10 FAIL] Missing or broken m_Script on {assetPath}!");
                    EditorApplication.Exit(3);
                    return;
                }
            }

            string shotDir = Environment.GetEnvironmentVariable("ASHFALL_SHOT_DIR");
            if (!string.IsNullOrEmpty(shotDir) && SystemInfo.graphicsDeviceType != UnityEngine.Rendering.GraphicsDeviceType.Null)
            {
                Directory.CreateDirectory(shotDir);
                CaptureShots(scene, shotDir);
            }

            Directory.CreateDirectory("Assets/Scenes");
            EditorSceneManager.SaveScene(scene, ScenePath);
            Debug.Log($"[M10] Saved scene: {ScenePath}");
            Debug.Log("[M10] ALL CHECKS PASSED!");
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
                $"[M10 WEBGL] Result={report.summary.result}, Errors={report.summary.totalErrors}, " +
                $"Warnings={report.summary.totalWarnings}, SizeBytes={report.summary.totalSize}, Output={buildDir}"
            );
            EditorApplication.Exit(report.summary.result == BuildResult.Succeeded ? 0 : 10);
        }

        private static Scene AssembleScene()
        {
            AshfallCharacterAssetPipeline.EnsureAssetsConfigured();
            AshfallBuildingAssetPipeline.EnsureAssetsConfigured();
            AshfallPropAssetPipeline.EnsureAssetsConfigured();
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
            OuterDistrictDetailBuilder.BuildOuterDetails();
            CityInfillBuilder.BuildCityInfill();
            StreetPropsBuilder.BuildStreetProps();
            TrafficBuilder.BuildTraffic();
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
            NoirAtmosphereBuilder.ApplyAtmosphere();
            WireMinimapHud(scene);
            return scene;
        }

        private static void WireMinimapHud(Scene scene)
        {
            GameObject playerRoot = scene.GetRootGameObjects().FirstOrDefault(g => g.name == "Ashfall_PlayerRig");
            if (playerRoot == null) return;

            MinimapHud minimap = playerRoot.GetComponent<MinimapHud>();
            if (minimap == null) minimap = playerRoot.AddComponent<MinimapHud>();

            var arjun = playerRoot.transform.Find("Arjun")?.GetComponent<ArjunMovementController>();
            var veh = playerRoot.GetComponent<PlayerVehicleInteraction>();
            var cam = playerRoot.transform.Find("FollowCamera")?.GetComponent<HighAngledFollowCamera>();
            var layout = AssetDatabase.LoadAssetAtPath<CityLayoutConfig>("Assets/_Ashfall/Data/DefaultCityLayoutConfig.asset");
            var map = AssetDatabase.LoadAssetAtPath<CityMapConfig>("Assets/_Ashfall/Data/DefaultCityMapConfig.asset");
            var roads = AssetDatabase.LoadAssetAtPath<DowntownRoadsConfig>("Assets/_Ashfall/Data/DefaultDowntownRoadsConfig.asset");
            var ch1 = UnityEngine.Object.FindFirstObjectByType<Chapter1Manager>();

            minimap.Configure(arjun, veh, cam, layout, map, roads, ch1);
        }

        private static void CaptureShots(Scene scene, string shotDir)
        {
            GameObject camGo = new GameObject("TempM10Cam");
            Camera cam = camGo.AddComponent<Camera>();
            cam.clearFlags = RenderSettings.skybox != null ? CameraClearFlags.Skybox : CameraClearFlags.SolidColor;
            cam.backgroundColor = new Color32(42, 58, 86, 255);
            cam.fieldOfView = 48f;
            cam.nearClipPlane = 0.5f;
            cam.farClipPlane = 4000f;

            // Warmup frame
            cam.transform.position = new Vector3(315f, 118f, -135f);
            cam.transform.LookAt(new Vector3(150f, 14f, 65f));
            RenderToPng(cam, 1280, 720, Path.Combine(shotDir, "m10_warmup.png"));

            // 1. Coastal dusk Downtown skyline (all 28 buildings, twilight fog & sky, warm sun)
            RenderToPng(cam, 1280, 720, Path.Combine(shotDir, "m10_dusk_skyline.png"));

            // 2. Roundabout street-level (fountain, traffic cars, benches, kiosks, lamp glow pools)
            cam.transform.position = new Vector3(135f, 9.5f, 12f);
            cam.transform.LookAt(new Vector3(162f, 8.5f, 82f));
            RenderToPng(cam, 1280, 720, Path.Combine(shotDir, "m10_roundabout_life.png"));

            // 3. Driving perspective behind parked Sedan with headlights & brake lights lit
            GameObject sedan = GameObject.Find("Vehicle_Sedan");
            Transform[] beams = sedan != null ? sedan.GetComponentsInChildren<Transform>(true).Where(t => t.name.StartsWith("Beam_")).ToArray() : Array.Empty<Transform>();
            foreach (var b in beams) b.gameObject.SetActive(true);
            cam.transform.position = new Vector3(158.6f, 6.4f, -11.5f);
            cam.transform.LookAt(new Vector3(158.6f, 2.2f, 18f));
            RenderToPng(cam, 1280, 720, Path.Combine(shotDir, "m10_driving_view.png"));
            foreach (var b in beams) b.gameObject.SetActive(false);

            // 4. Commercial Port & Beach detail pass (crane cabs, ship funnel, lifeguard tower, pier lights)
            cam.transform.position = new Vector3(1140f, 185f, 120f);
            cam.transform.LookAt(new Vector3(820f, 8f, 310f));
            RenderToPng(cam, 1280, 720, Path.Combine(shotDir, "m10_port_beach_detail.png"));

            // 5. Beach pier & lifeguard tower close-up
            cam.transform.position = new Vector3(955f, 48f, -195f);
            cam.transform.LookAt(new Vector3(845f, 6f, -55f));
            RenderToPng(cam, 1280, 720, Path.Combine(shotDir, "m10_beach_detail.png"));

            // 6. Old Ashfall historic square, awnings & obelisk monument
            cam.transform.position = new Vector3(-230f, 62f, 85f);
            cam.transform.LookAt(new Vector3(-355f, 8f, 175f));
            RenderToPng(cam, 1280, 720, Path.Combine(shotDir, "m10_old_ashfall.png"));

            // 7. Hospital & Airport architectural upgrade
            cam.transform.position = new Vector3(-420f, 145f, -660f);
            cam.transform.LookAt(new Vector3(-690f, 12f, -430f));
            RenderToPng(cam, 1280, 720, Path.Combine(shotDir, "m10_airport_detail.png"));

            // 8. Industrial factory clerestories, striped stacks & Estate
            cam.transform.position = new Vector3(315f, 92f, 470f);
            cam.transform.LookAt(new Vector3(120f, 18f, 675f));
            RenderToPng(cam, 1280, 720, Path.Combine(shotDir, "m10_industrial_detail.png"));

            // 9. Milestone 11 closeup: GlassTower + ArtDecoOffice (windows, fire escape, water tower, spire)
            cam.transform.position = new Vector3(155f, 24f, 96f);
            cam.transform.LookAt(new Vector3(236f, 22f, 138f));
            RenderToPng(cam, 1280, 720, Path.Combine(shotDir, "m11_tower_office_closeup.png"));

            // 10. Milestone 11 closeup: Cafe striped awning, sconces, menu board, south shutters & flowerbox
            cam.transform.position = new Vector3(163f, 8.2f, -6.5f);
            cam.transform.LookAt(new Vector3(183f, 2.8f, 8.5f));
            RenderToPng(cam, 1280, 720, Path.Combine(shotDir, "m11_cafe_closeup.png"));

            // 11. Milestone 11 closeup: CornerShop + LowTownhouse hipped roofs, chimneys, stoops & striped awnings
            cam.transform.position = new Vector3(152f, 18f, -58f);
            cam.transform.LookAt(new Vector3(95f, 6f, -24f));
            RenderToPng(cam, 1280, 720, Path.Combine(shotDir, "m11_townhouse_shops.png"));

            // 12. Milestone 13 closeup: Downtown tea stall, mini-shop, garage, trees & lamps filling lot gaps
            cam.transform.position = new Vector3(135f, 36f, 128f);
            cam.transform.LookAt(new Vector3(95f, 3f, 178f));
            RenderToPng(cam, 1280, 720, Path.Combine(shotDir, "m13_downtown_infill.png"));

            // 13. Milestone 13 overview: Filled inter-district highway corridors (groves, rest stops, lamps)
            cam.transform.position = new Vector3(540f, 165f, -310f);
            cam.transform.LookAt(new Vector3(340f, 10f, 65f));
            RenderToPng(cam, 1280, 720, Path.Combine(shotDir, "m13_highway_infill.png"));

            UnityEngine.Object.DestroyImmediate(camGo);
        }

        private static void EnsureUrpPipeline()
        {
            if (UnityEngine.Rendering.GraphicsSettings.currentRenderPipeline == null)
            {
                string[] guids = AssetDatabase.FindAssets("t:UniversalRenderPipelineAsset");
                if (guids.Length > 0)
                {
                    var rp = AssetDatabase.LoadAssetAtPath<UnityEngine.Rendering.RenderPipelineAsset>(
                        AssetDatabase.GUIDToAssetPath(guids[0]));
                    if (rp != null)
                    {
                        UnityEngine.Rendering.GraphicsSettings.defaultRenderPipeline = rp;
                        QualitySettings.renderPipeline = rp;
                    }
                }
            }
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
            Debug.Log($"[M10] Saved screenshot: {path}");
        }
    }
}
