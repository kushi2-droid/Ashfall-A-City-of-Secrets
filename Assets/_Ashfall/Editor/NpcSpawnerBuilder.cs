using Ashfall.Data;
using Ashfall.NPC;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.SceneManagement;

namespace Ashfall.Editor
{
    public static class NpcSpawnerBuilder
    {
        private const string RootObjectName = "Ashfall_NPCs";
        private const string CityLayoutRootName = "Ashfall_CityLayout";
        private const string RoadsRootName = "Ashfall_DowntownRoads";
        private const string BuildingsRootName = "Ashfall_DowntownBuildings";
        private const string DataFolder = "Assets/_Ashfall/Data";
        private const string ConfigPath = DataFolder + "/DefaultNpcRouteConfig.asset";
        private const string GeneratedFolder = "Assets/_Ashfall/Generated/NPCs";

        [MenuItem("Ashfall/Build Downtown NPCs")]
        public static void BuildDowntownNpcs()
        {
            EnsureFolder("Assets/_Ashfall");
            EnsureFolder(DataFolder);
            EnsureFolder("Assets/_Ashfall/Generated");

            Scene activeScene = SceneManager.GetActiveScene();
            if (!HasRoot(activeScene, CityLayoutRootName)) CityLayoutBuilder.BuildCityLayout();
            if (!HasRoot(activeScene, RoadsRootName)) DowntownRoadsBuilder.BuildDowntownRoads();
            if (!HasRoot(activeScene, BuildingsRootName)) DowntownBuildingsBuilder.BuildDowntownBuildings();

            NpcRouteConfig config = LoadOrCreateConfig();
            ResetGeneratedFolder();
            RemoveExistingRoots(activeScene);

            GameObject root = new GameObject(RootObjectName);
            if (!Application.isBatchMode)
            {
                Undo.RegisterCreatedObjectUndo(root, "Build Ashfall Downtown NPCs");
            }

            Material faceMat = CreateLitMaterial("NpcFace", new Color32(226, 182, 152, 255), 0.25f);
            int count = config.npcs != null ? config.npcs.Length : 0;

            for (int i = 0; i < count; i++)
            {
                NpcSpec spec = config.npcs[i];
                if (spec.waypoints == null || spec.waypoints.Length < 2)
                {
                    continue;
                }

                BuildNpc(root.transform, spec, config, faceMat);
            }

            AssetDatabase.SaveAssets();
            AssetDatabase.Refresh();
            EditorSceneManager.MarkSceneDirty(activeScene);

            Debug.Log($"[Ashfall] Built '{RootObjectName}' with {count} patrolling Blender character NPCs.");
        }

        private static void BuildNpc(Transform parent, NpcSpec spec, NpcRouteConfig config, Material faceMat)
        {
            GameObject npcGo = new GameObject($"NPC_{spec.npcName}");
            npcGo.transform.SetParent(parent, false);
            npcGo.transform.position = spec.waypoints[0];

            Vector3 dir = spec.waypoints[1] - spec.waypoints[0];
            dir.y = 0f;
            if (dir.sqrMagnitude > 0.001f)
            {
                npcGo.transform.rotation = Quaternion.LookRotation(dir.normalized, Vector3.up);
            }

            CharacterController cc = npcGo.AddComponent<CharacterController>();
            cc.height = config.capsuleHeight;
            cc.radius = config.capsuleRadius;
            cc.center = new Vector3(0f, config.capsuleHeight * 0.5f, 0f);
            cc.stepOffset = Mathf.Min(config.stepOffset, config.capsuleHeight * 0.45f);
            cc.slopeLimit = 50f;
            cc.minMoveDistance = 0f;

            CharacterPalette palette = CharacterRigFactory.CreateNpcPalette(spec.npcName, spec.bodyColor, spec.faceColor);
            CharacterRigFactory.BuildCharacterRig(
                npcGo.transform,
                $"Model_{spec.npcName}",
                config.capsuleHeight,
                palette,
                CreateLitMaterial
            );

            WaypointPatrolNpc patrol = npcGo.AddComponent<WaypointPatrolNpc>();
            patrol.Configure(
                spec.waypoints,
                spec.walkSpeed,
                spec.pauseSeconds,
                spec.pingPong,
                config.turnSpeedDegrees,
                config.waypointReachDistance
            );
        }

        private static Material CreateLitMaterial(string name, Color color, float smoothness)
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

            AssetDatabase.CreateAsset(mat, $"{GeneratedFolder}/Mat_{name}.mat");
            return mat;
        }

        private static NpcRouteConfig LoadOrCreateConfig()
        {
            NpcRouteConfig config = AssetDatabase.LoadAssetAtPath<NpcRouteConfig>(ConfigPath);
            if (config == null)
            {
                config = ScriptableObject.CreateInstance<NpcRouteConfig>();
                config.ApplyDefaults();
                AssetDatabase.CreateAsset(config, ConfigPath);
                AssetDatabase.SaveAssets();
            }
            return config;
        }

        private static bool HasRoot(Scene scene, string rootName)
        {
            GameObject[] roots = scene.GetRootGameObjects();
            for (int i = 0; i < roots.Length; i++)
            {
                if (roots[i].name == rootName) return true;
            }
            return false;
        }

        private static void RemoveExistingRoots(Scene scene)
        {
            GameObject[] roots = scene.GetRootGameObjects();
            for (int i = roots.Length - 1; i >= 0; i--)
            {
                if (roots[i].name == RootObjectName)
                {
                    if (Application.isBatchMode) Object.DestroyImmediate(roots[i]);
                    else Undo.DestroyObjectImmediate(roots[i]);
                }
            }
        }

        private static void ResetGeneratedFolder()
        {
            if (AssetDatabase.IsValidFolder(GeneratedFolder))
            {
                AssetDatabase.DeleteAsset(GeneratedFolder);
            }
            EnsureFolder(GeneratedFolder);
        }

        private static void EnsureFolder(string folderPath)
        {
            if (AssetDatabase.IsValidFolder(folderPath)) return;
            int lastSlash = folderPath.LastIndexOf('/');
            EnsureFolder(folderPath.Substring(0, lastSlash));
            AssetDatabase.CreateFolder(folderPath.Substring(0, lastSlash), folderPath.Substring(lastSlash + 1));
        }
    }
}
