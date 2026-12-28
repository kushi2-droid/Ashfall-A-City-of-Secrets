using System;
using System.IO;
using System.Linq;
using Ashfall.CameraRig;
using Ashfall.Chapter1;
using Ashfall.Data;
using Ashfall.World;
using UnityEditor;
using UnityEditor.Build.Reporting;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.SceneManagement;

namespace Ashfall.Editor
{
    /// <summary>
    /// Deterministic rule tests, scene builder verification, and WebGL build runner for
    /// Milestone 8: Chapter 1 ("The Last Cup").
    /// </summary>
    public static class Chapter1RuleTests
    {
        private const string ScenePath = "Assets/Scenes/Ashfall_Milestone8.unity";

        [MenuItem("Ashfall/Run Chapter 1 Deduction Tests")]
        public static void RunTestsInteractive()
        {
            int fails = RunDeductionSuite();
            EditorUtility.DisplayDialog(
                "Ashfall Chapter 1 Tests",
                fails == 0 ? "All Chapter 1 deduction & save rules PASSED!" : $"{fails} test(s) FAILED — check Console.",
                "OK"
            );
        }

        public static void RunBatchVerify()
        {
            int fails = RunDeductionSuite();
            if (fails > 0)
            {
                EditorApplication.Exit(2);
                return;
            }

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
            Scene scene = EditorSceneManager.NewScene(NewSceneSetup.DefaultGameObjects, NewSceneMode.Single);
            CityLayoutBuilder.BuildCityLayout();
            DowntownRoadsBuilder.BuildDowntownRoads();
            DowntownBuildingsBuilder.BuildDowntownBuildings();
            NpcSpawnerBuilder.BuildDowntownNpcs();

            // Keep closer Milestone 7 camera tuning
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

            string shotDir = Environment.GetEnvironmentVariable("ASHFALL_SHOT_DIR");
            if (!string.IsNullOrEmpty(shotDir) && SystemInfo.graphicsDeviceType != UnityEngine.Rendering.GraphicsDeviceType.Null)
            {
                Directory.CreateDirectory(shotDir);
                CaptureShots(scene, shotDir);
            }

            // Rebuild clean initial scene before saving so Arjun spawns outside the Cafe doorway
            PlayerRigBuilder.SetupPlayerRig();
            VehicleBuilder.BuildVehicles();
            Chapter1Builder.BuildChapter1();

            // Assert DefaultChapter1Config.asset has a valid non-null MonoScript GUID (catches filename mismatches!)
            var savedCfg = AssetDatabase.LoadAssetAtPath<Chapter1Config>("Assets/_Ashfall/Data/DefaultChapter1Config.asset");
            var savedMgr = scene.GetRootGameObjects().First(g => g.name == "Ashfall_Chapter1").GetComponent<Chapter1Manager>();
            if (savedCfg == null || savedMgr == null || savedMgr.Config == null || savedCfg.clues.Length != 7)
            {
                Debug.LogError("[M8 FAIL] DefaultChapter1Config asset or Chapter1Manager.config is null after build!");
                EditorApplication.Exit(3);
                return;
            }
            Debug.Log($"[M8] Verified DefaultChapter1Config GUID valid, clues={savedCfg.clues.Length}, mgr.Config='{savedMgr.Config.name}'");

            Directory.CreateDirectory("Assets/Scenes");
            EditorSceneManager.SaveScene(scene, ScenePath);
            Debug.Log($"[M8] Saved scene: {ScenePath}");
            Debug.Log("[M8] ALL CHECKS PASSED!");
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
                $"[M8 WEBGL] Result={report.summary.result}, Errors={report.summary.totalErrors}, " +
                $"Warnings={report.summary.totalWarnings}, SizeBytes={report.summary.totalSize}, Output={buildDir}"
            );
            EditorApplication.Exit(report.summary.result == BuildResult.Succeeded ? 0 : 10);
        }

        public static int RunDeductionSuite()
        {
            int fails = 0;
            void Assert(bool cond, string msg)
            {
                if (!cond)
                {
                    fails++;
                    Debug.LogError($"[M8 TEST FAIL] {msg}");
                }
                else
                {
                    Debug.Log($"[M8 TEST PASS] {msg}");
                }
            }

            Chapter1Config cfg = ScriptableObject.CreateInstance<Chapter1Config>();
            cfg.ApplyDefaults();

            Assert(cfg.clues.Length == 7, "Exactly 7 Chapter 1 inspection areas exist");
            Assert(cfg.questions.Length == 3, "Exactly 3 deduction checkpoint questions exist");
            Assert(cfg.endingLine == "Gotcha.", "Ending line matches canon: 'Gotcha.'");
            Assert(cfg.maxWrongAllowedBeforeReset == 2, "Two wrong deductions allowed before 3rd resets");

            var state = new Chapter1State(cfg);
            Assert(state.Phase == Chapter1Phase.Intro, "Starts in Intro phase");
            state.BeginInvestigation();
            Assert(state.Phase == Chapter1Phase.Investigating, "Enters Investigating phase");

            Assert(!state.TryEnterDeduction(), "Cannot enter deduction before collecting all 7 clues");
            for (int i = 0; i < 6; i++)
            {
                Assert(state.DiscoverClue(cfg.clues[i].clueId), $"Discovered clue {i + 1}: {cfg.clues[i].clueId}");
            }
            Assert(!state.AllCluesFound && !state.TryEnterDeduction(), "Still locked at 6/7 clues");
            Assert(state.DiscoverClue(cfg.clues[6].clueId), "Discovered 7th clue");
            Assert(state.AllCluesFound && state.Phase == Chapter1Phase.DeductionReady, "Deduction unlocks at 7/7 clues");

            // Test save/load round-trip at 7/7
            string json = state.ToJson();
            var loaded = new Chapter1State(cfg);
            loaded.LoadFromJson(json);
            Assert(loaded.DiscoveredCount == 7 && loaded.Phase == Chapter1Phase.DeductionReady, "JSON save/load preserves 7 clues & DeductionReady");

            // Test canon rule: 2 wrong allowed, 3rd resets to deduction checkpoint (keeps all 7 clues!)
            Assert(state.TryEnterDeduction(), "Entered DeductionActive");
            Assert(state.SubmitAnswer(1) == DeductionSubmitOutcome.CorrectNextQuestion, "Q1 correct: cafe counter token caught on watch clasp");
            Assert(state.SubmitAnswer(0) == DeductionSubmitOutcome.WrongStrike && state.WrongDeductions == 1 && state.CheckpointResetCount == 0, "1st wrong strike allowed (no reset)");
            Assert(state.SubmitAnswer(1) == DeductionSubmitOutcome.WrongStrike && state.WrongDeductions == 2 && state.CheckpointResetCount == 0, "2nd wrong strike allowed (no reset)");
            Assert(state.SubmitAnswer(0) == DeductionSubmitOutcome.WrongResetToCheckpoint, "3rd wrong deduction resets to deduction checkpoint");
            Assert(state.WrongDeductions == 0 && state.CurrentQuestionIndex == 0 && state.CheckpointResetCount == 1, "Reset clears strikes & returns to Q1");
            Assert(state.AllCluesFound && state.DiscoveredCount == 7, "Reset preserves all 7 discovered clues");

            // Full clean solve -> "Gotcha."
            Assert(state.SubmitAnswer(1) == DeductionSubmitOutcome.CorrectNextQuestion, "Replay Q1 correct");
            Assert(state.SubmitAnswer(2) == DeductionSubmitOutcome.CorrectNextQuestion, "Replay Q2 correct: tray of three drinks");
            Assert(state.SubmitAnswer(1) == DeductionSubmitOutcome.CorrectSolved, "Replay Q3 correct: 25-year-old girl who brought the drinks");
            Assert(state.IsSolved && state.Phase == Chapter1Phase.Solved, "Chapter 1 reaches Solved phase");

            UnityEngine.Object.DestroyImmediate(cfg);
            Debug.Log($"[M8 TESTS] Summary: {(fails == 0 ? "ALL PASSED" : fails + " FAILED")}");
            return fails;
        }

        private static void CaptureShots(Scene scene, string shotDir)
        {
            GameObject rigRoot = scene.GetRootGameObjects().First(g => g.name == "Ashfall_PlayerRig");
            GameObject bldgRoot = scene.GetRootGameObjects().First(g => g.name == "Ashfall_DowntownBuildings");
            Camera followCam = rigRoot.transform.Find("FollowCamera").GetComponent<Camera>();
            HighAngledFollowCamera followScript = followCam.GetComponent<HighAngledFollowCamera>();
            Transform arjun = rigRoot.transform.Find("Arjun");
            CharacterController cc = arjun.GetComponent<CharacterController>();
            InteriorRoofToggle roof = bldgRoot.transform.Find("Cafe_Greybox/InteriorRoofTrigger").GetComponent<InteriorRoofToggle>();

            // Shot 1: Spawn outside Cafe showing golden Ch1 entry beacon pulling player toward doorway
            cc.enabled = false;
            arjun.position = new Vector3(168.5f, 0.48f, 6.0f);
            arjun.rotation = Quaternion.Euler(0f, 60f, 0f);
            cc.enabled = true;
            roof.SetInside(false);
            followScript.SnapToTarget();
            RenderToPng(followCam, 1280, 720, Path.Combine(shotDir, "m8_warmup.png"));
            RenderToPng(followCam, 1280, 720, Path.Combine(shotDir, "m8_cafe_outside_beacon.png"));

            // Shot 2: Inside Cafe cutaway showing all 7 pulsing amber clue beacons & Table 1 props
            cc.enabled = false;
            arjun.position = new Vector3(183.5f, 0.52f, 8.2f);
            arjun.rotation = Quaternion.Euler(0f, 45f, 0f);
            cc.enabled = true;
            roof.SetInside(true);
            followScript.SnapToTarget();
            RenderToPng(followCam, 1280, 720, Path.Combine(shotDir, "m8_cafe_hotspots.png"));

            // Shot 3: Wide interior shot showing all 7 hotspots simultaneously for spatial readability review
            GameObject wideGo = new GameObject("TempWideCam");
            Camera wideCam = wideGo.AddComponent<Camera>();
            wideCam.CopyFrom(followCam);
            wideCam.enabled = true;
            wideCam.fieldOfView = 46f;
            wideCam.transform.position = new Vector3(186.0f, 15.5f, -5.5f);
            wideCam.transform.LookAt(new Vector3(186.0f, 0.9f, 7.2f));
            RenderToPng(wideCam, 1280, 720, Path.Combine(shotDir, "m8_cafe_all7_overview.png"));
            UnityEngine.Object.DestroyImmediate(wideGo);
            roof.SetInside(false);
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
            Debug.Log($"[M8] Saved screenshot: {path}");
        }
    }
}
