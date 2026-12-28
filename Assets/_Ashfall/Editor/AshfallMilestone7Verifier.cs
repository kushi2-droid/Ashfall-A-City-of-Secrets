using System;
using System.IO;
using System.Linq;
using Ashfall.CameraRig;
using Ashfall.Characters;
using Ashfall.Vehicles;
using Ashfall.World;
using UnityEditor;
using UnityEditor.Build.Reporting;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.SceneManagement;

namespace Ashfall.Editor
{
    /// <summary>
    /// Verification & WebGL build helper for Milestone 7 Blender character rigs.
    /// Runnable from Unity menu (Ashfall/Verify Milestone 7 Characters) or batchmode.
    /// </summary>
    public static class AshfallMilestone7Verifier
    {
        private const string ScenePath = "Assets/Scenes/Ashfall_Milestone7.unity";

        [MenuItem("Ashfall/Verify Milestone 7 Characters")]
        public static void RunInteractive()
        {
            RunInternal(false);
        }

        public static void RunBatch()
        {
            int code = RunInternal(true);
            EditorApplication.Exit(code);
        }

        public static void BuildWebGLBatch()
        {
            string buildDir = Environment.GetEnvironmentVariable("ASHFALL_WEBGL_OUT");
            if (string.IsNullOrEmpty(buildDir))
            {
                buildDir = "Builds/WebGL";
            }

            if (Directory.Exists(buildDir))
            {
                Directory.Delete(buildDir, true);
            }
            Directory.CreateDirectory(buildDir);

            BuildReport report = BuildPipeline.BuildPlayer(new BuildPlayerOptions
            {
                scenes = new[] { ScenePath },
                locationPathName = buildDir,
                target = BuildTarget.WebGL,
                options = BuildOptions.None
            });

            Debug.Log(
                $"[M7 WEBGL] Result={report.summary.result}, Errors={report.summary.totalErrors}, " +
                $"Warnings={report.summary.totalWarnings}, SizeBytes={report.summary.totalSize}, Output={buildDir}"
            );
            EditorApplication.Exit(report.summary.result == BuildResult.Succeeded ? 0 : 10);
        }

        private static int RunInternal(bool isBatch)
        {
            string outDir = Environment.GetEnvironmentVariable("ASHFALL_SHOT_DIR");
            if (string.IsNullOrEmpty(outDir))
            {
                outDir = "Logs/Milestone7";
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

            AnimationClip[] clips = new[] { "Idle", "Walk", "Sprint", "RideMoto" }
                .Select(AshfallCharacterAssetPipeline.LoadClip)
                .Where(c => c != null)
                .ToArray();
            Debug.Log($"[M7] Imported clips ({clips.Length}): {string.Join(", ", clips.Select(c => $"{c.name}({c.length:F2}s, loop={c.isLooping})"))}");

            Scene scene = EditorSceneManager.NewScene(NewSceneSetup.DefaultGameObjects, NewSceneMode.Single);
            CityLayoutBuilder.BuildCityLayout();
            DowntownRoadsBuilder.BuildDowntownRoads();
            DowntownBuildingsBuilder.BuildDowntownBuildings();
            NpcSpawnerBuilder.BuildDowntownNpcs();
            // Sync PlayerMovementConfig asset camera tuning if an older asset existed
            var pCfg = AssetDatabase.LoadAssetAtPath<Ashfall.Data.PlayerMovementConfig>("Assets/_Ashfall/Data/DefaultPlayerMovementConfig.asset");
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

            GameObject rigRoot = scene.GetRootGameObjects().First(g => g.name == "Ashfall_PlayerRig");
            GameObject npcRoot = scene.GetRootGameObjects().First(g => g.name == "Ashfall_NPCs");
            GameObject vehRoot = scene.GetRootGameObjects().First(g => g.name == "Ashfall_Vehicles");
            GameObject bldgRoot = scene.GetRootGameObjects().First(g => g.name == "Ashfall_DowntownBuildings");

            int capsuleCount = CountMeshName(rigRoot, "capsule")
                             + CountMeshName(npcRoot, "capsule")
                             + CountCharacterMeshName(vehRoot, "capsule");
            int charCubeCount = CountCharacterMeshName(rigRoot, "cube")
                              + CountCharacterMeshName(npcRoot, "cube")
                              + CountCharacterMeshName(vehRoot, "cube");
            int skinnedCount = rigRoot.GetComponentsInChildren<SkinnedMeshRenderer>(true).Length
                             + npcRoot.GetComponentsInChildren<SkinnedMeshRenderer>(true).Length
                             + vehRoot.GetComponentsInChildren<SkinnedMeshRenderer>(true).Length;
            int animCount = rigRoot.GetComponentsInChildren<AshfallCharacterAnimator>(true).Length
                          + npcRoot.GetComponentsInChildren<AshfallCharacterAnimator>(true).Length
                          + vehRoot.GetComponentsInChildren<AshfallCharacterAnimator>(true).Length;

            Debug.Log($"[M7] Capsules={capsuleCount}, CharCubes={charCubeCount}, SkinnedMeshes={skinnedCount}, AshfallAnimators={animCount}");
            if (capsuleCount != 0 || charCubeCount != 0 || skinnedCount < 8 || animCount < 8 || clips.Length < 4)
            {
                Debug.LogError(
                    $"[M7 FAIL] Expected 0 capsules, 0 char cubes, >=8 skinned meshes, >=8 animators, >=4 clips. " +
                    $"Got capsules={capsuleCount}, charCubes={charCubeCount}, skinned={skinnedCount}, anims={animCount}, clips={clips.Length}."
                );
                return 2;
            }

            foreach (SkinnedMeshRenderer smr in rigRoot.GetComponentsInChildren<SkinnedMeshRenderer>(true)
                .Concat(npcRoot.GetComponentsInChildren<SkinnedMeshRenderer>(true))
                .Concat(vehRoot.GetComponentsInChildren<SkinnedMeshRenderer>(true)))
            {
                int tris = smr.sharedMesh != null ? smr.sharedMesh.triangles.Length / 3 : 0;
                Debug.Log($"[M7] Rig '{smr.transform.parent.name}': mesh='{smr.sharedMesh?.name}', tris={tris}, bones={smr.bones.Length}, mat='{smr.sharedMaterial?.name}'");
            }

            // Capture verification renders when a graphics device is present
            if (SystemInfo.graphicsDeviceType != UnityEngine.Rendering.GraphicsDeviceType.Null)
            {
                Directory.CreateDirectory(outDir);
                CaptureVerificationShots(rigRoot, npcRoot, vehRoot, bldgRoot, outDir);
            }

            // Rebuild cleanly so saved scene starts in crisp idle pose & parked positions!
            CityLayoutBuilder.BuildCityLayout();
            DowntownRoadsBuilder.BuildDowntownRoads();
            DowntownBuildingsBuilder.BuildDowntownBuildings();
            NpcSpawnerBuilder.BuildDowntownNpcs();
            PlayerRigBuilder.SetupPlayerRig();
            VehicleBuilder.BuildVehicles();

            Directory.CreateDirectory("Assets/Scenes");
            EditorSceneManager.SaveScene(scene, ScenePath);
            Debug.Log($"[M7] Saved scene: {ScenePath}");
            Debug.Log("[M7] ALL CHECKS PASSED!");

            if (!isBatch)
            {
                EditorUtility.DisplayDialog("Ashfall Milestone 7", "Blender characters verified and scene saved!", "OK");
            }
            return 0;
        }

        private static void CaptureVerificationShots(
            GameObject rigRoot,
            GameObject npcRoot,
            GameObject vehRoot,
            GameObject bldgRoot,
            string outDir)
        {
            Camera followCam = rigRoot.transform.Find("FollowCamera").GetComponent<Camera>();
            HighAngledFollowCamera followScript = followCam.GetComponent<HighAngledFollowCamera>();
            Transform arjun = rigRoot.transform.Find("Arjun");
            AshfallCharacterAnimator arjunAnim = arjun.GetComponentInChildren<AshfallCharacterAnimator>();
            CharacterController arjunCC = arjun.GetComponent<CharacterController>();
            VehicleController moto = vehRoot.transform.Find("Vehicle_Motorcycle").GetComponent<VehicleController>();
            PlayerVehicleInteraction interact = rigRoot.GetComponent<PlayerVehicleInteraction>();
            InteriorRoofToggle roofToggle = bldgRoot.transform.Find("Cafe_Greybox/InteriorRoofTrigger").GetComponent<InteriorRoofToggle>();

            // Shot 1: Arjun close-up mid-stride Walk pose (facing 3/4 toward camera)
            arjunCC.enabled = false;
            arjun.position = new Vector3(168.5f, 0.48f, 6.0f);
            arjun.rotation = Quaternion.Euler(0f, 150f, 0f);
            arjunCC.enabled = true;
            Transform arjunRootBone = arjun.GetComponentsInChildren<Transform>(true).FirstOrDefault(t => t.name == "Root");
            Transform arjunArmNode = arjun.GetComponentsInChildren<Transform>(true).FirstOrDefault(t => t.name == "Ashfall_Rig");
            Transform arjunHipsBone = arjun.GetComponentsInChildren<Transform>(true).FirstOrDefault(t => t.name == "Hips");
            Debug.Log($"[M7] REST -> RigPos={arjunArmNode?.localPosition} RigRot={arjunArmNode?.localEulerAngles} | RootPos={arjunRootBone?.localPosition} RootRot={arjunRootBone?.localEulerAngles} | HipsPos={arjunHipsBone?.localPosition} HipsRot={arjunHipsBone?.localEulerAngles} | HipsWorld={arjunHipsBone?.position}");
            AnimationClip walkDbg = AshfallCharacterAssetPipeline.LoadClip("Walk");
            if (walkDbg != null)
            {
                var bindings = AnimationUtility.GetCurveBindings(walkDbg);
                Debug.Log($"[M7] Walk curve paths: {string.Join(", ", bindings.Select(b => $"{b.path}:{b.propertyName}").Distinct().Take(18))}");
            }
            arjunAnim.ApplyPose(2.4f, 0.25f, false);
            Debug.Log($"[M7] POSED -> RigPos={arjunArmNode?.localPosition} RigRot={arjunArmNode?.localEulerAngles} | RootPos={arjunRootBone?.localPosition} RootRot={arjunRootBone?.localEulerAngles} | HipsPos={arjunHipsBone?.localPosition} HipsRot={arjunHipsBone?.localEulerAngles} | HipsWorld={arjunHipsBone?.position}");

            GameObject cuGo = new GameObject("TempCloseupCam");
            Camera cuCam = cuGo.AddComponent<Camera>();
            cuCam.CopyFrom(followCam);
            cuCam.enabled = true;
            cuCam.orthographic = false;
            cuCam.fieldOfView = 38f;
            cuCam.transform.position = new Vector3(170.6f, 1.95f, 2.0f);
            cuCam.transform.LookAt(new Vector3(168.5f, 1.32f, 6.0f));
            RenderToPng(cuCam, 1280, 720, Path.Combine(outDir, "m7_warmup.png"));
            RenderToPng(cuCam, 1280, 720, Path.Combine(outDir, "m7_arjun_closeup.png"));

            // Shot 2: Arjun dynamic Sprint pose (side 3/4 so 24° forward lean & pumping elbows read clearly!)
            arjunAnim.ApplyPose(11.5f, 0.25f, false);
            Transform sChest = arjun.GetComponentsInChildren<Transform>(true).FirstOrDefault(t => t.name == "Chest");
            Transform sForearmL = arjun.GetComponentsInChildren<Transform>(true).FirstOrDefault(t => t.name == "Forearm.L");
            Debug.Log($"[M7] Sprint Check -> Chest={sChest?.localEulerAngles}, Forearm.L={sForearmL?.localEulerAngles}, SpeedParam={arjunAnim.GetComponent<Animator>().GetFloat("Speed")}");
            cuCam.transform.position = new Vector3(172.0f, 1.75f, 5.2f);
            cuCam.transform.LookAt(new Vector3(168.5f, 1.30f, 6.0f));
            RenderToPng(cuCam, 1280, 720, Path.Combine(outDir, "m7_arjun_sprint.png"));

            // Shot 3: Motorcycle rider leaning into a turn
            interact.EnterVehicle(moto);
            AshfallCharacterAnimator riderAnim = moto.GetComponentInChildren<AshfallCharacterAnimator>(true);
            if (riderAnim != null)
            {
                riderAnim.ApplyPose(0f, 0.1f, true);
            }
            moto.StepDrive(1f, 0.45f, false, 0.2f);
            cuCam.transform.position = moto.transform.position + new Vector3(-3.3f, 1.95f, -2.9f);
            cuCam.transform.LookAt(moto.transform.position + new Vector3(0f, 1.15f, 0.15f));
            RenderToPng(cuCam, 1280, 720, Path.Combine(outDir, "m7_moto_rider.png"));
            interact.ExitVehicle();

            // Shot 4: Side profile of motorcycle rider checking exact hand-to-handlebar alignment
            interact.EnterVehicle(moto);
            if (riderAnim != null)
            {
                riderAnim.ApplyPose(0f, 0.1f, true);
            }
            cuCam.transform.position = moto.transform.position + new Vector3(-2.9f, 1.45f, 0.15f);
            cuCam.transform.LookAt(moto.transform.position + new Vector3(0f, 1.05f, 0.05f));
            RenderToPng(cuCam, 1280, 720, Path.Combine(outDir, "m7_moto_side.png"));
            interact.ExitVehicle();
            UnityEngine.Object.DestroyImmediate(cuGo);

            // Shot 5: Cafe cutaway with barista (teal apron), floor server (burgundy apron), and Arjun at interior zoom
            arjunCC.enabled = false;
            arjun.position = new Vector3(183.5f, 0.52f, 8.2f);
            arjun.rotation = Quaternion.Euler(0f, 55f, 0f);
            arjunCC.enabled = true;
            arjunAnim.ApplyPose(0f, 0f, false);
            roofToggle.SetInside(true);
            followScript.SnapToTarget();
            RenderToPng(followCam, 1280, 720, Path.Combine(outDir, "m7_cafe_staff.png"));
            roofToggle.SetInside(false);

            // Shot 6: Real default follow camera (15.5 m!) showing Arjun + Blender NPCs + vehicles + Cafe!
            arjunCC.enabled = false;
            arjun.position = new Vector3(168.5f, 0.48f, 6.0f);
            arjun.rotation = Quaternion.identity;
            arjunCC.enabled = true;
            arjunAnim.ApplyPose(2.4f, 0.2f, false);
            followScript.SetFollowTarget(arjun, null);
            followScript.SnapToTarget();
            RenderToPng(followCam, 1280, 720, Path.Combine(outDir, "m7_plaza_walk.png"));
        }

        private static int CountMeshName(GameObject root, string token)
        {
            return root.GetComponentsInChildren<MeshFilter>(true)
                .Count(mf => mf.sharedMesh != null && mf.sharedMesh.name.ToLowerInvariant().Contains(token));
        }

        private static int CountCharacterMeshName(GameObject root, string token)
        {
            int count = 0;
            foreach (Transform t in root.GetComponentsInChildren<Transform>(true))
            {
                if (t.name == "RiderVisual" || t.name == "ArjunModel" || t.name.StartsWith("Model_"))
                {
                    count += CountMeshName(t.gameObject, token);
                }
            }
            return count;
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
            Debug.Log($"[M7] Saved screenshot: {path}");
        }
    }
}
