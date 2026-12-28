using System.Collections.Generic;
using Ashfall.Data;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.SceneManagement;

namespace Ashfall.Editor
{
    public static class DowntownRoadsBuilder
    {
        private const string RootObjectName = "Ashfall_DowntownRoads";
        private const string CityLayoutRootName = "Ashfall_CityLayout";
        private const string DataFolder = "Assets/_Ashfall/Data";
        private const string ConfigPath = DataFolder + "/DefaultDowntownRoadsConfig.asset";
        private const string GeneratedFolder = "Assets/_Ashfall/Generated/DowntownRoads";

        [MenuItem("Ashfall/Build Downtown Roads")]
        public static void BuildDowntownRoads()
        {
            EnsureFolder("Assets/_Ashfall");
            EnsureFolder(DataFolder);
            EnsureFolder("Assets/_Ashfall/Generated");

            Scene activeScene = SceneManager.GetActiveScene();
            if (!HasRoot(activeScene, CityLayoutRootName))
            {
                CityLayoutBuilder.BuildCityLayout();
            }

            DowntownRoadsConfig config = LoadOrCreateConfig();
            ResetGeneratedFolder();
            RemoveExistingRoots(activeScene);

            GameObject root = new GameObject(RootObjectName);
            root.transform.position = new Vector3(config.plazaCenterXZ.x, config.baseElevation, config.plazaCenterXZ.y);
            if (!Application.isBatchMode)
            {
                Undo.RegisterCreatedObjectUndo(root, "Build Ashfall Downtown Roads");
            }

            Material asphaltMat = CreateLitMaterial("Asphalt", config.asphaltColor, 0.08f);
            Material sidewalkMat = CreateLitMaterial("Sidewalk", config.sidewalkColor, 0.12f);
            Material markingMat = CreateLitMaterial("RoadMarking", config.markingColor, 0.05f);
            Material grassMat = CreateLitMaterial("PlazaGrass", config.islandGrassColor, 0.05f);
            Material plinthMat = CreateLitMaterial("PlazaPlinth", config.plinthColor, 0.22f);

            BuildPlazaRoundabout(root.transform, config, asphaltMat, sidewalkMat, markingMat, grassMat, plinthMat);
            BuildStreetsAndMarkings(root.transform, config, asphaltMat, markingMat);
            BuildSidewalkAprons(root.transform, config, sidewalkMat);

            AssetDatabase.SaveAssets();
            AssetDatabase.Refresh();
            EditorSceneManager.MarkSceneDirty(activeScene);

            Debug.Log(
                $"[Ashfall] Built '{RootObjectName}' at ({config.plazaCenterXZ.x}, {config.plazaCenterXZ.y}). " +
                $"Roundabout outer radius={config.roundaboutOuterRadius} m, main avenue={config.mainAvenueWidth} m, " +
                $"secondary street={config.secondaryStreetWidth} m."
            );
        }

        private static void BuildPlazaRoundabout(
            Transform parent,
            DowntownRoadsConfig config,
            Material asphaltMat,
            Material sidewalkMat,
            Material markingMat,
            Material grassMat,
            Material plinthMat)
        {
            GameObject plaza = new GameObject("PlazaRoundabout");
            plaza.transform.SetParent(parent, false);

            // Roundabout asphalt ring (tucked slightly under island apron so zero yellow seam shows)
            Mesh ringMesh = DowntownRoadsMeshBuilder.BuildAnnulusMesh(
                "Mesh_RoundaboutAsphalt",
                config.islandApronRadius - 1.5f,
                config.roundaboutOuterRadius,
                64
            );
            CreateMeshChild(plaza.transform, "RoundaboutAsphalt", ringMesh, asphaltMat, config.asphaltOffset, false);

            // 4 curved outer sidewalk promenade arcs connecting all cardinal sidewalks around the roundabout
            float outerWalkInner = config.roundaboutOuterRadius - 0.25f;
            float outerWalkOuter = config.roundaboutOuterRadius + config.mainSidewalkWidth + 1.4f;
            Mesh outerWalkMesh = DowntownRoadsMeshBuilder.BuildPromenadeArcsMesh(
                "Mesh_RoundaboutOuterSidewalk",
                outerWalkInner,
                outerWalkOuter,
                config.mainAvenueWidth * 0.5f,
                16
            );
            CreateMeshChild(plaza.transform, "RoundaboutOuterSidewalk", outerWalkMesh, sidewalkMat, config.sidewalkOffset, true);

            // Dashed lane circle mid-way around the roundabout
            float midRadius = (config.islandApronRadius + config.roundaboutOuterRadius) * 0.5f;
            Mesh dashRingMesh = DowntownRoadsMeshBuilder.BuildDashedRingMesh(
                "Mesh_RoundaboutDashRing",
                midRadius,
                config.centerDashWidth,
                24
            );
            CreateMeshChild(plaza.transform, "RoundaboutLaneDashes", dashRingMesh, markingMat, config.markingOffset, false);

            // Raised outer stone sidewalk ring around the island (solid curb cylinder down to asphalt)
            GameObject apron = GameObject.CreatePrimitive(PrimitiveType.Cylinder);
            apron.name = "IslandStoneApron";
            apron.transform.SetParent(plaza.transform, false);
            float apronHeight = config.sidewalkOffset - config.asphaltOffset;
            apron.transform.localPosition = new Vector3(0f, config.asphaltOffset + apronHeight * 0.5f, 0f);
            apron.transform.localScale = new Vector3(config.islandApronRadius * 2f, apronHeight * 0.5f, config.islandApronRadius * 2f);
            apron.GetComponent<MeshRenderer>().sharedMaterial = sidewalkMat;
            // Replace default CapsuleCollider (turns into a giant sphere when flattened!) with exact MeshCollider.
            ReplaceWithMeshCollider(apron);
            apron.isStatic = true;

            // Inner grass disc
            Mesh grassMesh = DowntownRoadsMeshBuilder.BuildDiscMesh("Mesh_PlazaIslandGrass", config.islandGrassRadius, 48);
            CreateMeshChild(plaza.transform, "IslandGrass", grassMesh, grassMat, config.grassOffset, false);

            // Central stone plinth landmark (keeps plaza readable without adding buildings)
            GameObject plinth = GameObject.CreatePrimitive(PrimitiveType.Cylinder);
            plinth.name = "CentralPlazaPlinth";
            plinth.transform.SetParent(plaza.transform, false);
            plinth.transform.localPosition = new Vector3(0f, config.grassOffset + config.plinthHeight * 0.5f, 0f);
            plinth.transform.localScale = new Vector3(config.plinthRadius * 2f, config.plinthHeight * 0.5f, config.plinthRadius * 2f);
            plinth.GetComponent<MeshRenderer>().sharedMaterial = plinthMat;
            ReplaceWithMeshCollider(plinth);
            plinth.isStatic = true;

            GameObject upperTier = GameObject.CreatePrimitive(PrimitiveType.Cylinder);
            upperTier.name = "CentralPlazaPlinthCap";
            upperTier.transform.SetParent(plaza.transform, false);
            float capY = config.grassOffset + config.plinthHeight;
            upperTier.transform.localPosition = new Vector3(0f, capY + 0.35f, 0f);
            upperTier.transform.localScale = new Vector3(config.plinthRadius * 1.1f, 0.35f, config.plinthRadius * 1.1f);
            upperTier.GetComponent<MeshRenderer>().sharedMaterial = sidewalkMat;
            ReplaceWithMeshCollider(upperTier);
            upperTier.isStatic = true;
        }

        private static void ReplaceWithMeshCollider(GameObject go)
        {
            Collider oldCol = go.GetComponent<Collider>();
            if (oldCol != null)
            {
                Object.DestroyImmediate(oldCol);
            }

            MeshFilter mf = go.GetComponent<MeshFilter>();
            if (mf != null && mf.sharedMesh != null)
            {
                MeshCollider mc = go.AddComponent<MeshCollider>();
                mc.sharedMesh = mf.sharedMesh;
            }
        }

        private static void BuildStreetsAndMarkings(
            Transform parent,
            DowntownRoadsConfig config,
            Material asphaltMat,
            Material markingMat)
        {
            float halfX = config.downtownHalfExtentsXZ.x;
            float halfZ = config.downtownHalfExtentsXZ.y;
            float rOuter = config.roundaboutOuterRadius - 2f; // tuck slightly into roundabout ring so zero gap
            float mainW = config.mainAvenueWidth;
            float secW = config.secondaryStreetWidth;
            float crossX = config.eastWestCrossOffsetX;
            float crossZ = config.northSouthCrossOffsetZ;

            var roadRects = new List<Rect>();
            var markRects = new List<Rect>();

            // 4 cardinal main avenues radiating from roundabout out to Downtown perimeter
            AddRect(roadRects, -mainW * 0.5f, rOuter, mainW, halfZ - rOuter);          // North (toward Industrial)
            AddRect(roadRects, -mainW * 0.5f, -halfZ, mainW, halfZ - rOuter);          // South (toward Hospital)
            AddRect(roadRects, rOuter, -mainW * 0.5f, halfX - rOuter, mainW);          // East (toward Beach)
            AddRect(roadRects, -halfX, -mainW * 0.5f, halfX - rOuter, mainW);          // West (toward Old Ashfall)

            // 4 secondary grid cross streets (forming 8 walkable city blocks around the plaza)
            AddRect(roadRects, -halfX, crossZ - secW * 0.5f, halfX * 2f, secW);        // North cross street
            AddRect(roadRects, -halfX, -crossZ - secW * 0.5f, halfX * 2f, secW);       // South cross street
            AddRect(roadRects, crossX - secW * 0.5f, -halfZ, secW, halfZ * 2f);        // East cross street
            AddRect(roadRects, -crossX - secW * 0.5f, -halfZ, secW, halfZ * 2f);       // West cross street

            // Dashed centerlines on main avenues (outside roundabout & crosswalks)
            float dashStart = config.roundaboutOuterRadius + config.crosswalkDepth + 3f;
            float step = config.centerDashLength + config.centerDashGap;
            float dw = config.centerDashWidth;

            for (float z = dashStart; z + config.centerDashLength < halfZ - 2f; z += step)
            {
                if (!OverlapsBand(z, z + config.centerDashLength, crossZ, secW * 0.5f + 2f))
                {
                    AddRect(markRects, -dw * 0.5f, z, dw, config.centerDashLength);
                }
                if (!OverlapsBand(-z - config.centerDashLength, -z, -crossZ, secW * 0.5f + 2f))
                {
                    AddRect(markRects, -dw * 0.5f, -z - config.centerDashLength, dw, config.centerDashLength);
                }
            }

            for (float x = dashStart; x + config.centerDashLength < halfX - 2f; x += step)
            {
                if (!OverlapsBand(x, x + config.centerDashLength, crossX, secW * 0.5f + 2f))
                {
                    AddRect(markRects, x, -dw * 0.5f, config.centerDashLength, dw);
                }
                if (!OverlapsBand(-x - config.centerDashLength, -x, -crossX, secW * 0.5f + 2f))
                {
                    AddRect(markRects, -x - config.centerDashLength, -dw * 0.5f, config.centerDashLength, dw);
                }
            }

            // Zebra crosswalk bars at all 4 roundabout entries
            AddHorizontalCrosswalk(markRects, 0f, config.roundaboutOuterRadius + 1.5f, mainW - 1.6f, config);
            AddHorizontalCrosswalk(markRects, 0f, -config.roundaboutOuterRadius - 1.5f - config.crosswalkDepth, mainW - 1.6f, config);
            AddVerticalCrosswalk(markRects, config.roundaboutOuterRadius + 1.5f, 0f, mainW - 1.6f, config);
            AddVerticalCrosswalk(markRects, -config.roundaboutOuterRadius - 1.5f - config.crosswalkDepth, 0f, mainW - 1.6f, config);

            // Zebra crosswalk bars at the 8 outer Downtown grid intersections (same combined mesh = 0 extra draw calls)
            float secHalf = secW * 0.5f;
            float mainHalf = mainW * 0.5f;
            float[] crossCoordsX = { -crossX, 0f, crossX };
            float[] crossCoordsZ = { -crossZ, 0f, crossZ };
            for (int ix = 0; ix < crossCoordsX.Length; ix++)
            {
                for (int iz = 0; iz < crossCoordsZ.Length; iz++)
                {
                    if (ix == 1 && iz == 1) continue; // roundabout center handled above
                    float cx = crossCoordsX[ix];
                    float cz = crossCoordsZ[iz];
                    float ewSpan = (ix == 1 ? mainW : secW) - 1.2f;
                    float nsSpan = (iz == 1 ? mainW : secW) - 1.2f;
                    float halfZBand = iz == 1 ? mainHalf : secHalf;
                    float halfXBand = ix == 1 ? mainHalf : secHalf;

                    AddHorizontalCrosswalk(markRects, cx, cz + halfZBand + 1.0f, ewSpan, config);
                    AddHorizontalCrosswalk(markRects, cx, cz - halfZBand - 1.0f - config.crosswalkDepth, ewSpan, config);
                    AddVerticalCrosswalk(markRects, cx + halfXBand + 1.0f, cz, nsSpan, config);
                    AddVerticalCrosswalk(markRects, cx - halfXBand - 1.0f - config.crosswalkDepth, cz, nsSpan, config);
                }
            }

            Mesh roadsMesh = DowntownRoadsMeshBuilder.BuildCombinedRectsMesh("Mesh_DowntownAsphaltGrid", roadRects);
            CreateMeshChild(parent, "RoadNetworkAsphalt", roadsMesh, asphaltMat, config.asphaltOffset, false);

            Mesh marksMesh = DowntownRoadsMeshBuilder.BuildCombinedRectsMesh("Mesh_DowntownRoadMarkings", markRects);
            CreateMeshChild(parent, "RoadMarkings", marksMesh, markingMat, config.markingOffset, false);
        }

        /// <summary>
        /// Builds 8 raised concrete block aprons (sidewalk borders around the 8 urban blocks)
        /// leaving every avenue and cross street crisp, open, and walkable.
        /// </summary>
        private static void BuildSidewalkAprons(Transform parent, DowntownRoadsConfig config, Material sidewalkMat)
        {
            float halfX = config.downtownHalfExtentsXZ.x;
            float halfZ = config.downtownHalfExtentsXZ.y;
            float mHalf = config.mainAvenueWidth * 0.5f;
            float sHalf = config.secondaryStreetWidth * 0.5f;
            float crossX = config.eastWestCrossOffsetX;
            float crossZ = config.northSouthCrossOffsetZ;

            // Define X bands: west outer, west inner, east inner, east outer
            float[] xMin = { -halfX + 1f, -crossX + sHalf, mHalf, crossX + sHalf };
            float[] xMax = { -crossX - sHalf, -mHalf, crossX - sHalf, halfX - 1f };

            // Define Z bands: south outer, south inner, north inner, north outer
            float[] zMin = { -halfZ + 1f, -crossZ + sHalf, mHalf, crossZ + sHalf };
            float[] zMax = { -crossZ - sHalf, -mHalf, crossZ - sHalf, halfZ - 1f };

            float sw = config.mainSidewalkWidth;
            var sidewalkRects = new List<Rect>();

            // Build thin perimeter sidewalk strips around each block so the yellow Downtown district
            // slab remains visible in the interior (keeping Milestone 1's colour identity readable!).
            for (int xi = 0; xi < 4; xi++)
            {
                for (int zi = 0; zi < 4; zi++)
                {
                    // Carve out the 4 inner corners adjacent to the central roundabout plaza
                    if ((xi == 1 || xi == 2) && (zi == 1 || zi == 2))
                    {
                        continue;
                    }

                    float x0 = xMin[xi];
                    float x1 = xMax[xi];
                    float z0 = zMin[zi];
                    float z1 = zMax[zi];
                    if (x1 - x0 < sw * 2.5f || z1 - z0 < sw * 2.5f)
                    {
                        continue;
                    }

                    AddRect(sidewalkRects, x0, z1 - sw, x1 - x0, sw);                    // North curb
                    AddRect(sidewalkRects, x0, z0, x1 - x0, sw);                         // South curb
                    AddRect(sidewalkRects, x0, z0 + sw, sw, (z1 - z0) - sw * 2f);        // West curb
                    AddRect(sidewalkRects, x1 - sw, z0 + sw, sw, (z1 - z0) - sw * 2f);   // East curb
                }
            }

            // Build outer ring sidewalk strips framing the 4 inner blocks right outside the roundabout
            float innerCorner = config.roundaboutOuterRadius + 0.5f;
            float[] innerX0 = { -crossX + sHalf, mHalf };
            float[] innerX1 = { -mHalf, crossX - sHalf };
            float[] innerZ0 = { -crossZ + sHalf, mHalf };
            float[] innerZ1 = { -mHalf, crossZ - sHalf };

            for (int xi = 0; xi < 2; xi++)
            {
                for (int zi = 0; zi < 2; zi++)
                {
                    float x0 = innerX0[xi];
                    float x1 = innerX1[xi];
                    float z0 = innerZ0[zi];
                    float z1 = innerZ1[zi];

                    // Trim curb segments cleanly at roundaboutOuterRadius so nothing pokes into the circle
                    bool isEast = xi == 1;
                    bool isNorth = zi == 1;
                    float horizX0 = isEast ? Mathf.Max(x0, innerCorner) : x0;
                    float horizX1 = isEast ? x1 : Mathf.Min(x1, -innerCorner);
                    float vertZ0 = isNorth ? Mathf.Max(z0, innerCorner) : z0;
                    float vertZ1 = isNorth ? z1 : Mathf.Min(z1, -innerCorner);

                    if (horizX1 > horizX0)
                    {
                        float outerEdgeZ = isNorth ? z1 - sw : z0;
                        AddRect(sidewalkRects, x0, outerEdgeZ, x1 - x0, sw);
                        float innerEdgeZ = isNorth ? z0 : z1 - sw;
                        AddRect(sidewalkRects, horizX0, innerEdgeZ, horizX1 - horizX0, sw);
                    }

                    if (vertZ1 > vertZ0)
                    {
                        float outerEdgeX = isEast ? x1 - sw : x0;
                        AddRect(sidewalkRects, outerEdgeX, z0 + sw, sw, (z1 - z0) - sw * 2f);
                        float innerEdgeX = isEast ? x0 : x1 - sw;
                        AddRect(sidewalkRects, innerEdgeX, vertZ0, sw, vertZ1 - vertZ0);
                    }
                }
            }

            Mesh sidewalksMesh = DowntownRoadsMeshBuilder.BuildCombinedRectsMesh("Mesh_DowntownSidewalks", sidewalkRects);
            CreateMeshChild(parent, "Sidewalks", sidewalksMesh, sidewalkMat, config.sidewalkOffset, true);
        }

        private static void AddHorizontalCrosswalk(List<Rect> rects, float centerX, float zMin, float spanWidth, DowntownRoadsConfig config)
        {
            float stride = config.crosswalkStripeWidth + config.crosswalkStripeGap;
            int count = Mathf.FloorToInt((spanWidth + config.crosswalkStripeGap) / stride);
            float totalW = count * config.crosswalkStripeWidth + Mathf.Max(0, count - 1) * config.crosswalkStripeGap;
            float startX = centerX - totalW * 0.5f;

            for (int i = 0; i < count; i++)
            {
                AddRect(rects, startX + i * stride, zMin, config.crosswalkStripeWidth, config.crosswalkDepth);
            }
        }

        private static void AddVerticalCrosswalk(List<Rect> rects, float xMin, float centerZ, float spanHeight, DowntownRoadsConfig config)
        {
            float stride = config.crosswalkStripeWidth + config.crosswalkStripeGap;
            int count = Mathf.FloorToInt((spanHeight + config.crosswalkStripeGap) / stride);
            float totalH = count * config.crosswalkStripeWidth + Mathf.Max(0, count - 1) * config.crosswalkStripeGap;
            float startZ = centerZ - totalH * 0.5f;

            for (int i = 0; i < count; i++)
            {
                AddRect(rects, xMin, startZ + i * stride, config.crosswalkDepth, config.crosswalkStripeWidth);
            }
        }

        private static bool OverlapsBand(float aMin, float aMax, float bandCenter, float bandHalfWidth)
        {
            return aMax >= (bandCenter - bandHalfWidth) && aMin <= (bandCenter + bandHalfWidth);
        }

        private static void AddRect(List<Rect> list, float x, float z, float width, float height)
        {
            if (width > 0.01f && height > 0.01f)
            {
                list.Add(new Rect(x, z, width, height));
            }
        }

        private static void CreateMeshChild(
            Transform parent,
            string name,
            Mesh mesh,
            Material material,
            float localY,
            bool addCollider)
        {
            AssetDatabase.CreateAsset(mesh, $"{GeneratedFolder}/{mesh.name}.asset");

            GameObject go = new GameObject(name);
            go.transform.SetParent(parent, false);
            go.transform.localPosition = new Vector3(0f, localY, 0f);
            go.AddComponent<MeshFilter>().sharedMesh = mesh;
            go.AddComponent<MeshRenderer>().sharedMaterial = material;
            if (addCollider)
            {
                go.AddComponent<MeshCollider>().sharedMesh = mesh;
            }
            go.isStatic = true;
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

        private static DowntownRoadsConfig LoadOrCreateConfig()
        {
            DowntownRoadsConfig config = AssetDatabase.LoadAssetAtPath<DowntownRoadsConfig>(ConfigPath);
            if (config == null)
            {
                config = ScriptableObject.CreateInstance<DowntownRoadsConfig>();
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
