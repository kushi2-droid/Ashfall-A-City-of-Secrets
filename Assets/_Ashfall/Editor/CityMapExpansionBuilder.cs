using System.Collections.Generic;
using Ashfall.Data;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.SceneManagement;

namespace Ashfall.Editor
{
    /// <summary>
    /// Expands Ashfall from Downtown greybox into the full 9-district coastal city map matching
    /// docs/ashfall_map.png and canon.md (no river, no ring highway).
    /// Keeps WebGL draw calls low by sharing materials and static flags across all outer districts.
    /// </summary>
    public static class CityMapExpansionBuilder
    {
        private const string RootObjectName = "Ashfall_CityMap";
        private const string DataFolder = "Assets/_Ashfall/Data";
        private const string ConfigPath = DataFolder + "/DefaultCityMapConfig.asset";
        private const string GeneratedFolder = "Assets/_Ashfall/Generated/CityMap";

        [MenuItem("Ashfall/Build Full City Map (All 9 Districts)")]
        public static void BuildFullCityMap()
        {
            EnsureFolder("Assets/_Ashfall");
            EnsureFolder(DataFolder);
            EnsureFolder("Assets/_Ashfall/Generated");

            Scene activeScene = SceneManager.GetActiveScene();
            if (!HasRoot(activeScene, "Ashfall_CityLayout")) CityLayoutBuilder.BuildCityLayout();
            if (!HasRoot(activeScene, "Ashfall_DowntownRoads")) DowntownRoadsBuilder.BuildDowntownRoads();
            if (!HasRoot(activeScene, "Ashfall_DowntownBuildings")) DowntownBuildingsBuilder.BuildDowntownBuildings();

            CityMapConfig config = LoadOrCreateConfig();
            ResetGeneratedFolder();
            RemoveExistingRoots(activeScene);

            GameObject root = new GameObject(RootObjectName);
            if (!Application.isBatchMode)
            {
                Undo.RegisterCreatedObjectUndo(root, "Build Ashfall Full City Map");
            }

            // Shared materials (kept tiny for WebGL!)
            Material asphaltMat = MakeMat("MapAsphalt", config.roadAsphalt, 0.12f);
            Material markMat = MakeUnlitMat("MapMarking", config.roadMarking);
            Material sidewalkMat = MakeMat("MapSidewalk", config.roadSidewalk, 0.10f);
            Material steelMat = MakeMat("IndustrialSteel", config.industrialSteel, 0.25f);
            Material rustMat = MakeMat("IndustrialRust", config.industrialRust, 0.15f);
            Material portMat = MakeMat("PortConcrete", config.portConcrete, 0.12f);
            Material contBlue = MakeMat("ContainerBlue", config.containerBlue, 0.22f);
            Material contRed = MakeMat("ContainerRed", config.containerRed, 0.22f);
            Material contYellow = MakeMat("ContainerYellow", config.containerYellow, 0.22f);
            Material woodMat = MakeMat("WoodPier", config.woodPier, 0.15f);
            Material hospWhite = MakeMat("HospitalWhite", config.hospitalWhite, 0.18f);
            Material hospTeal = MakeMat("HospitalTeal", config.hospitalTeal, 0.22f);
            Material houseCream = MakeMat("HouseCream", config.houseWallCream, 0.10f);
            Material roofTerra = MakeMat("RoofTerracotta", config.roofTerracotta, 0.12f);
            Material roofSlate = MakeMat("RoofSlate", config.roofSlate, 0.15f);
            Material brickMat = MakeMat("OldBrick", config.oldBrick, 0.10f);
            Material estateMat = MakeMat("EstateMansion", config.estateMansion, 0.18f);
            Material poolMat = MakeMat("EstatePool", config.estatePool, 0.72f);
            Material foliageMat = MakeMat("TreeFoliage", config.treeFoliage, 0.08f);
            Material trunkMat = MakeMat("TreeTrunk", config.treeTrunk, 0.08f);

            // 1. All 9 canon-locked connecting main roads
            Collider hillCol = FindHillCollider(activeScene);
            BuildAllRoads(root.transform, config, asphaltMat, markMat, sidewalkMat, hillCol);

            // 2. Signature landmarks for the 8 outer districts
            BuildIndustrialDistrict(root.transform, steelMat, rustMat, portMat);
            BuildCommercialPort(root.transform, portMat, steelMat, rustMat, contBlue, contRed, contYellow, markMat);
            BuildBeachDistrict(root.transform, woodMat, contRed, contYellow, hospWhite, contBlue);
            BuildHospitalDistrict(root.transform, hospWhite, hospTeal, markMat, foliageMat, trunkMat);
            BuildAirportDistrict(root.transform, asphaltMat, markMat, steelMat, hospWhite, hospTeal, contBlue);
            BuildResidentialDistrict(root.transform, houseCream, roofTerra, roofSlate, asphaltMat, foliageMat, trunkMat);
            BuildOldAshfallDistrict(root.transform, brickMat, houseCream, roofTerra, roofSlate, portMat);
            BuildKrishEstate(root.transform, estateMat, roofSlate, portMat, poolMat, foliageMat, trunkMat, hillCol);

            // 3. Lightweight roadside dressing & Downtown exit directional signposts
            BuildRoadsideDressing(root.transform, config, foliageMat, trunkMat, steelMat, markMat, hillCol);
            BuildDowntownExitSignposts(root.transform, steelMat, hospTeal, markMat);

            AssetDatabase.SaveAssets();
            AssetDatabase.Refresh();
            EditorSceneManager.MarkSceneDirty(activeScene);

            Debug.Log($"[Ashfall] Built '{RootObjectName}' with {config.roads.Length} connecting roads and landmarks across all 9 districts.");
        }

        // -------------------------------------------------------------------
        // Road Ribbon Generator (terrain-conforming for hill road to Estate!)
        // -------------------------------------------------------------------
        private static void BuildAllRoads(
            Transform parent,
            CityMapConfig config,
            Material asphaltMat,
            Material markMat,
            Material sidewalkMat,
            Collider hillCol)
        {
            GameObject roadsRoot = new GameObject("ConnectingRoads");
            roadsRoot.transform.SetParent(parent, false);

            for (int i = 0; i < config.roads.Length; i++)
            {
                CityRoadDef r = config.roads[i];
                if (r.pointsXZ == null || r.pointsXZ.Length < 2) continue;

                // Subdivide smoothly (2m-12m steps on hill road so it hugs the curve cleanly)
                List<Vector3> pts = SampleRoadPoints(r, config.baseElevation, hillCol);
                Mesh roadMesh = BuildRibbonMesh(pts, r.width, r.roadName + "_Mesh");
                SaveMesh(roadMesh, r.roadName);

                GameObject go = new GameObject(r.roadName);
                go.transform.SetParent(roadsRoot.transform, false);
                go.AddComponent<MeshFilter>().sharedMesh = roadMesh;
                go.AddComponent<MeshRenderer>().sharedMaterial = asphaltMat;
                go.AddComponent<MeshCollider>().sharedMesh = roadMesh;
                go.isStatic = true;

                // Subtle dashed centerline markings
                Mesh dashMesh = BuildDashedLineMesh(pts, config.dashWidth, config.dashLength, config.dashGap, config.markingLift, r.roadName + "_Mark");
                if (dashMesh.vertexCount > 0)
                {
                    SaveMesh(dashMesh, r.roadName + "_Mark");
                    GameObject mg = new GameObject(r.roadName + "_Markings");
                    mg.transform.SetParent(go.transform, false);
                    mg.AddComponent<MeshFilter>().sharedMesh = dashMesh;
                    mg.AddComponent<MeshRenderer>().sharedMaterial = markMat;
                    mg.isStatic = true;
                }
            }
        }

        private static List<Vector3> SampleRoadPoints(CityRoadDef r, float baseY, Collider hillCol)
        {
            var result = new List<Vector3>();
            float stepDist = r.conformToTerrain ? 8f : 16f;

            for (int i = 0; i < r.pointsXZ.Length - 1; i++)
            {
                Vector2 a = r.pointsXZ[i];
                Vector2 b = r.pointsXZ[i + 1];
                float len = Vector2.Distance(a, b);
                int steps = Mathf.Max(1, Mathf.CeilToInt(len / stepDist));
                for (int s = 0; s < steps; s++)
                {
                    Vector2 p = Vector2.Lerp(a, b, s / (float)steps);
                    result.Add(new Vector3(p.x, SampleRoadY(p, baseY, r.conformToTerrain, hillCol), p.y));
                }
            }
            Vector2 last = r.pointsXZ[r.pointsXZ.Length - 1];
            result.Add(new Vector3(last.x, SampleRoadY(last, baseY, r.conformToTerrain, hillCol), last.y));
            return result;
        }

        private static float SampleRoadY(Vector2 xz, float baseY, bool conform, Collider hillCol)
        {
            if (conform && hillCol != null)
            {
                Ray ray = new Ray(new Vector3(xz.x, 120f, xz.y), Vector3.down);
                if (hillCol.Raycast(ray, out RaycastHit hit, 200f))
                {
                    return Mathf.Max(baseY, hit.point.y + 0.14f);
                }
            }
            return baseY;
        }

        private static Mesh BuildRibbonMesh(List<Vector3> pts, float width, string name)
        {
            int n = pts.Count;
            var verts = new Vector3[n * 2];
            var uvs = new Vector2[n * 2];
            var tris = new int[(n - 1) * 6];
            float hw = width * 0.5f;
            float dist = 0f;

            for (int i = 0; i < n; i++)
            {
                if (i > 0) dist += Vector3.Distance(pts[i - 1], pts[i]);
                Vector3 fwd = i == 0 ? pts[1] - pts[0]
                    : (i == n - 1 ? pts[n - 1] - pts[n - 2] : pts[i + 1] - pts[i - 1]);
                fwd.y = 0f;
                if (fwd.sqrMagnitude < 0.001f) fwd = Vector3.forward;
                fwd.Normalize();
                Vector3 right = new Vector3(fwd.z, 0f, -fwd.x);

                verts[i * 2] = pts[i] - right * hw;
                verts[i * 2 + 1] = pts[i] + right * hw;
                uvs[i * 2] = new Vector2(0f, dist / 20f);
                uvs[i * 2 + 1] = new Vector2(1f, dist / 20f);

                if (i < n - 1)
                {
                    int ti = i * 6;
                    int vi = i * 2;
                    tris[ti] = vi;
                    tris[ti + 1] = vi + 2;
                    tris[ti + 2] = vi + 1;
                    tris[ti + 3] = vi + 1;
                    tris[ti + 4] = vi + 2;
                    tris[ti + 5] = vi + 3;
                }
            }

            Mesh m = new Mesh { name = name, vertices = verts, uv = uvs, triangles = tris };
            m.RecalculateNormals();
            m.RecalculateBounds();
            return m;
        }

        private static Mesh BuildDashedLineMesh(List<Vector3> pts, float lineW, float dashLen, float gapLen, float lift, string name)
        {
            var verts = new List<Vector3>();
            var tris = new List<int>();
            float hw = lineW * 0.5f;
            float period = dashLen + gapLen;
            float accum = 0f;

            for (int i = 0; i < pts.Count - 1; i++)
            {
                Vector3 a = pts[i];
                Vector3 b = pts[i + 1];
                Vector3 seg = b - a;
                float segLen = seg.magnitude;
                if (segLen < 0.1f) continue;
                Vector3 dir = seg / segLen;
                Vector3 right = new Vector3(dir.z, 0f, -dir.x);
                right.Normalize();

                float cursor = 0f;
                while (cursor < segLen)
                {
                    float mod = (accum + cursor) % period;
                    if (mod < dashLen)
                    {
                        float d0 = cursor;
                        float d1 = Mathf.Min(segLen, cursor + (dashLen - mod));
                        Vector3 p0 = a + dir * d0 + Vector3.up * lift;
                        Vector3 p1 = a + dir * d1 + Vector3.up * lift;
                        int vi = verts.Count;
                        verts.Add(p0 - right * hw);
                        verts.Add(p0 + right * hw);
                        verts.Add(p1 - right * hw);
                        verts.Add(p1 + right * hw);
                        tris.Add(vi); tris.Add(vi + 2); tris.Add(vi + 1);
                        tris.Add(vi + 1); tris.Add(vi + 2); tris.Add(vi + 3);
                        cursor = d1;
                    }
                    else
                    {
                        cursor += period - mod;
                    }
                }
                accum += segLen;
            }

            Mesh m = new Mesh { name = name };
            m.SetVertices(verts);
            m.SetTriangles(tris, 0);
            m.RecalculateNormals();
            m.RecalculateBounds();
            return m;
        }

        // -------------------------------------------------------------------
        // District Landmark Builders (all scaled to 1/3 map metres)
        // -------------------------------------------------------------------
        private static void BuildIndustrialDistrict(Transform parent, Material steel, Material rust, Material concrete)
        {
            Transform g = NewGroup(parent, "Landmarks_Industrial", new Vector3(125f, 0.35f, 660f));
            // Large factory halls
            Box(g, "Factory_NW", new Vector3(-135f, 9f, 55f), new Vector3(110f, 18f, 65f), steel);
            Box(g, "Factory_Center", new Vector3(0f, 11f, 65f), new Vector3(105f, 22f, 70f), concrete);
            Box(g, "Warehouse_SE", new Vector3(125f, 7f, -45f), new Vector3(95f, 14f, 58f), steel);
            Box(g, "Warehouse_SW", new Vector3(-120f, 7f, -55f), new Vector3(90f, 14f, 56f), concrete);
            // Iconic smokestacks & storage silos
            Cyl(g, "Smokestack_1", new Vector3(-75f, 26f, 88f), 7f, 52f, rust);
            Cyl(g, "Smokestack_2", new Vector3(-52f, 22f, 88f), 6f, 44f, rust);
            for (int i = 0; i < 3; i++)
            {
                Cyl(g, $"Silo_{i + 1}", new Vector3(95f + i * 34f, 12f, 78f), 14f, 24f, concrete);
            }
        }

        private static void BuildCommercialPort(
            Transform parent, Material concrete, Material steel, Material rust,
            Material cBlue, Material cRed, Material cYellow, Material white)
        {
            Transform g = NewGroup(parent, "Landmarks_CommercialPort", new Vector3(780f, 0.35f, 540f));
            g.localRotation = Quaternion.Euler(0f, -18f, 0f);

            // Concrete cargo piers extending east/north over sea
            Box(g, "Pier_North", new Vector3(135f, 0.8f, 105f), new Vector3(240f, 1.8f, 48f), concrete);
            Box(g, "Pier_South", new Vector3(125f, 0.8f, -95f), new Vector3(220f, 1.8f, 48f), concrete);

            // Cargo warehouses tucked neatly north/west of the Port road T-junction
            Box(g, "PortWarehouse_1", new Vector3(-70f, 7f, 108f), new Vector3(92f, 14f, 44f), steel);
            Box(g, "PortWarehouse_2", new Vector3(-135f, 7f, 12f), new Vector3(58f, 14f, 44f), concrete);
            // Simple concrete junction pad at the T-junction so both roads tie together smoothly
            Box(g, "PortTJunctionPad", new Vector3(-24f, 0.12f, -72f), new Vector3(44f, 0.24f, 44f), concrete);

            // Stacked colorful shipping containers
            Material[] mats = { cBlue, cRed, cYellow };
            for (int row = 0; row < 4; row++)
            {
                for (int col = 0; col < 5; col++)
                {
                    int stack = (row + col) % 2 == 0 ? 2 : 1;
                    float y = stack * 3.0f;
                    Box(g, $"Container_{row}_{col}", new Vector3(-10f + col * 24f, y * 0.5f, -32f + row * 18f),
                        new Vector3(18f, y, 7.5f), mats[(row + col) % mats.Length]);
                }
            }

            // 3 Tall gantry cranes along the piers
            for (int i = 0; i < 3; i++)
            {
                float cz = -85f + i * 95f;
                Vector3 baseP = new Vector3(145f, 0f, cz);
                Box(g, $"CraneLegA_{i}", baseP + new Vector3(-8f, 19f, 0f), new Vector3(3.5f, 38f, 3.5f), rust);
                Box(g, $"CraneLegB_{i}", baseP + new Vector3(8f, 19f, 0f), new Vector3(3.5f, 38f, 3.5f), rust);
                Box(g, $"CraneBoom_{i}", baseP + new Vector3(22f, 38f, 0f), new Vector3(68f, 3.5f, 4.5f), cYellow);
            }

            // Stylized moored cargo ship hull on the water
            Box(g, "CargoShip_Hull", new Vector3(205f, 3.5f, 148f), new Vector3(120f, 7f, 24f), cRed);
            Box(g, "CargoShip_Bridge", new Vector3(156f, 12f, 148f), new Vector3(18f, 14f, 18f), white);
            Box(g, "CargoShip_CargoA", new Vector3(205f, 10f, 148f), new Vector3(58f, 6f, 18f), cBlue);
        }

        private static void BuildBeachDistrict(Transform parent, Material wood, Material red, Material yellow, Material white, Material blue)
        {
            Transform g = NewGroup(parent, "Landmarks_Beach", new Vector3(835f, 0.35f, -95f));
            // Coastal boardwalk flush along west edge of sandy beach & pier directly into sea
            Box(g, "Boardwalk", new Vector3(-42f, 0.4f, 0f), new Vector3(10f, 0.8f, 560f), wood);
            Box(g, "OceanPier", new Vector3(108f, 1.0f, 35f), new Vector3(135f, 1.2f, 14f), wood);

            // Beach kiosks & colorful sun umbrellas
            Box(g, "BeachKiosk_1", new Vector3(-16f, 2.2f, 120f), new Vector3(10f, 4.4f, 16f), white);
            Box(g, "BeachKiosk_2", new Vector3(-16f, 2.2f, -110f), new Vector3(10f, 4.4f, 16f), white);
            Material[] umb = { red, yellow, blue };
            Mesh coneMesh = BuildConeMesh(4.6f, 2.2f, 8);
            SaveMesh(coneMesh, "BeachUmbrellaCone");
            for (int i = 0; i < 10; i++)
            {
                float z = -220f + i * 48f;
                GameObject canopy = new GameObject($"Umbrella_{i}");
                canopy.transform.SetParent(g, false);
                canopy.transform.localPosition = new Vector3(18f + (i % 2) * 14f, 2.8f, z);
                canopy.AddComponent<MeshFilter>().sharedMesh = coneMesh;
                canopy.AddComponent<MeshRenderer>().sharedMaterial = umb[i % umb.Length];
                canopy.isStatic = true;
            }

            // 2 Moored low-poly sailboats offshore
            Box(g, "Sailboat_1_Hull", new Vector3(210f, 1.4f, -100f), new Vector3(28f, 2.8f, 8f), white, false);
            Box(g, "Sailboat_1_Sail", new Vector3(210f, 11f, -100f), new Vector3(2f, 18f, 9f), white, false);
            Box(g, "Sailboat_2_Hull", new Vector3(235f, 1.4f, 130f), new Vector3(24f, 2.8f, 7f), blue, false);
            Box(g, "Sailboat_2_Sail", new Vector3(235f, 10f, 130f), new Vector3(2f, 16f, 8f), white, false);
        }

        private static void BuildHospitalDistrict(Transform parent, Material white, Material teal, Material mark, Material foliage, Material trunk)
        {
            Transform g = NewGroup(parent, "Landmarks_Hospital", new Vector3(205f, 0.35f, -550f));
            // Main multi-wing Ashfall Hospital campus
            Box(g, "MainWing", new Vector3(0f, 11f, 0f), new Vector3(120f, 22f, 68f), white);
            Box(g, "TealBand", new Vector3(0f, 22.8f, 0f), new Vector3(122f, 1.6f, 70f), teal);
            Box(g, "EastWing", new Vector3(72f, 8f, -22f), new Vector3(44f, 16f, 74f), white);
            Box(g, "WestWing", new Vector3(-72f, 8f, -22f), new Vector3(44f, 16f, 74f), white);
            Box(g, "AmbulanceCanopy", new Vector3(0f, 4.5f, 48f), new Vector3(34f, 1.2f, 18f), teal);

            // Rooftop Helipad with bold "H"
            Cyl(g, "HelipadCircle", new Vector3(0f, 23.8f, 0f), 19f, 0.4f, teal, false);
            Box(g, "H_Left", new Vector3(-6.5f, 24.1f, 0f), new Vector3(3.2f, 0.2f, 18f), mark, false);
            Box(g, "H_Right", new Vector3(6.5f, 24.1f, 0f), new Vector3(3.2f, 0.2f, 18f), mark, false);
            Box(g, "H_Bar", new Vector3(0f, 24.1f, 0f), new Vector3(13f, 0.2f, 3.2f), mark, false);

            // Courtyard trees
            for (int i = -2; i <= 2; i++)
            {
                if (i == 0) continue;
                AddTree(g, $"HospTree_{i + 3}", new Vector3(i * 42f, 0f, 78f), 12f, foliage, trunk);
            }
        }

        private static void BuildAirportDistrict(Transform parent, Material asphalt, Material mark, Material steel, Material white, Material teal, Material blue)
        {
            Transform g = NewGroup(parent, "Landmarks_Airport", new Vector3(-710f, 0.35f, -435f));
            g.localRotation = Quaternion.Euler(0f, 15f, 0f);

            // Long runway & parallel taxiway
            Box(g, "Runway", new Vector3(0f, 0.22f, -35f), new Vector3(540f, 0.4f, 44f), asphalt);
            for (int i = -8; i <= 8; i++)
            {
                Box(g, $"RunwayDash_{i}", new Vector3(i * 28f, 0.46f, -35f), new Vector3(14f, 0.1f, 1.8f), mark, false);
            }
            Box(g, "Apron", new Vector3(0f, 0.20f, 35f), new Vector3(300f, 0.38f, 65f), steel);

            // Terminal building & tall ATC control tower
            Box(g, "Terminal", new Vector3(-10f, 7f, 82f), new Vector3(190f, 14f, 36f), white);
            Box(g, "TerminalTrim", new Vector3(-10f, 14.6f, 82f), new Vector3(194f, 1.4f, 38f), teal);
            Box(g, "TowerShaft", new Vector3(115f, 18f, 82f), new Vector3(12f, 36f, 12f), white);
            Box(g, "TowerCab", new Vector3(115f, 38f, 82f), new Vector3(22f, 7f, 22f), teal);

            // 2 Parked stylized low-poly airliners
            AddPlane(g, "Airliner_1", new Vector3(-85f, 3.2f, 28f), white, blue);
            AddPlane(g, "Airliner_2", new Vector3(45f, 3.2f, 28f), white, teal);
        }

        private static void BuildResidentialDistrict(Transform parent, Material cream, Material terra, Material slate, Material asphalt, Material foliage, Material trunk)
        {
            Transform g = NewGroup(parent, "Landmarks_Residential", new Vector3(-745f, 0.35f, -5f));
            // Neat neighborhood grid streets
            Box(g, "ResStreet_EW", new Vector3(0f, 0.08f, 0f), new Vector3(440f, 0.16f, 9f), asphalt);
            Box(g, "ResStreet_NS1", new Vector3(-110f, 0.08f, 0f), new Vector3(9f, 0.16f, 320f), asphalt);
            Box(g, "ResStreet_NS2", new Vector3(95f, 0.08f, 0f), new Vector3(9f, 0.16f, 320f), asphalt);

            // Suburban houses (low-poly box + pitched roof cap)
            int idx = 0;
            float[] xs = { -185f, -148f, -68f, -26f, 26f, 62f, 145f, 188f };
            float[] zs = { -122f, -62f, 62f, 122f };
            for (int r = 0; r < zs.Length; r++)
            {
                for (int c = 0; c < xs.Length; c++)
                {
                    if (r == 1 && (c == 3 || c == 4)) continue; // pocket park clearing!
                    Vector3 pos = new Vector3(xs[c], 0f, zs[r]);
                    Box(g, $"House_{idx}", pos + new Vector3(0f, 4.2f, 0f), new Vector3(22f, 8.4f, 18f), cream);
                    Material roof = (r + c) % 2 == 0 ? terra : slate;
                    Box(g, $"Roof_{idx}", pos + new Vector3(0f, 9.4f, 0f), new Vector3(24.5f, 2.4f, 20.5f), roof);
                    idx++;
                }
            }
            AddTree(g, "ParkTree_1", new Vector3(-42f, 0f, -62f), 14f, foliage, trunk);
            AddTree(g, "ParkTree_2", new Vector3(38f, 0f, -62f), 12f, foliage, trunk);
        }

        private static void BuildOldAshfallDistrict(Transform parent, Material brick, Material cream, Material terra, Material slate, Material stone)
        {
            Transform g = NewGroup(parent, "Landmarks_OldAshfall", new Vector3(-355f, 0.35f, 165f));
            // Historic stone courtyard square (east-west road runs straight through z=0!)
            Box(g, "OldSquare", new Vector3(0f, 0.10f, 0f), new Vector3(92f, 0.2f, 52f), stone);
            // Historic masonry blocks flanking the central avenue cleanly north and south
            Vector3[] offsets =
            {
                new Vector3(-84f, 0f,  74f), new Vector3(0f, 0f,  78f), new Vector3(84f, 0f,  74f),
                new Vector3(-84f, 0f, -74f), new Vector3(0f, 0f, -78f), new Vector3(84f, 0f, -74f),
            };
            for (int i = 0; i < offsets.Length; i++)
            {
                float h = 11f + (i % 3) * 3.5f;
                Box(g, $"HistoricBlock_{i}", offsets[i] + new Vector3(0f, h * 0.5f, 0f), new Vector3(44f, h, 38f), i % 2 == 0 ? brick : cream);
                Box(g, $"HistoricRoof_{i}", offsets[i] + new Vector3(0f, h + 1.0f, 0f), new Vector3(46f, 2.0f, 40f), i % 3 == 0 ? slate : terra);
            }
        }

        private static void BuildRoadsideDressing(
            Transform parent, CityMapConfig config, Material foliage, Material trunk,
            Material poleMat, Material lampMat, Collider hillCol)
        {
            Transform dress = NewGroup(parent, "RoadsideDressing", Vector3.zero);
            int placed = 0;
            for (int r = 0; r < config.roads.Length; r++)
            {
                CityRoadDef def = config.roads[r];
                if (def.pointsXZ == null || def.pointsXZ.Length < 2) continue;
                float sideOffset = def.width * 0.5f + 7.5f;

                for (int i = 0; i < def.pointsXZ.Length - 1; i++)
                {
                    Vector2 a = def.pointsXZ[i];
                    Vector2 b = def.pointsXZ[i + 1];
                    float len = Vector2.Distance(a, b);
                    int count = Mathf.Max(1, Mathf.FloorToInt(len / 85f));
                    Vector2 dir = (b - a).normalized;
                    Vector2 perp = new Vector2(-dir.y, dir.x);

                    for (int k = 1; k <= count; k++)
                    {
                        float t = k / (float)(count + 1);
                        Vector2 p = Vector2.Lerp(a, b, t);
                        float sign = ((r + i + k) % 2 == 0) ? 1f : -1f;
                        Vector2 tp = p + perp * (sideOffset * sign);
                        float y = SampleRoadY(tp, config.baseElevation, def.conformToTerrain, hillCol);
                        if (tp.x > 840f && tp.y < 320f) continue; // keep trees out of the sea

                        // Alternating tree pair & roadside streetlamp for crisp motion cues
                        AddTree(dress, $"RoadTree_{placed}", new Vector3(tp.x, y, tp.y), 11f + (placed % 3) * 2.5f, foliage, trunk);
                        Vector2 lp = p - perp * ((def.width * 0.5f + 2.5f) * sign);
                        float ly = SampleRoadY(lp, config.baseElevation, def.conformToTerrain, hillCol);
                        Cyl(dress, $"RoadPole_{placed}", new Vector3(lp.x, ly + 4.2f, lp.y), 0.35f, 8.4f, poleMat, false);
                        Box(dress, $"RoadLamp_{placed}", new Vector3(lp.x, ly + 8.5f, lp.y), new Vector3(1.6f, 0.5f, 1.0f), lampMat, false);
                        placed++;
                    }
                }
            }
        }

        private static void BuildDowntownExitSignposts(Transform parent, Material steel, Material signTeal, Material textWhite)
        {
            Transform g = NewGroup(parent, "DowntownExitSignposts", Vector3.zero);
            Font font = Resources.GetBuiltinResource<Font>("LegacyRuntime.ttf") ?? Resources.GetBuiltinResource<Font>("Arial.ttf");
            AddSignpost(g, "Sign_North", new Vector3(167f, 0.48f, 250f), 0f, "INDUSTRIAL ^", 11.2f, steel, signTeal, font);
            AddSignpost(g, "Sign_South", new Vector3(143f, 0.48f, -130f), 180f, "HOSPITAL ^", 10.6f, steel, signTeal, font);
            AddSignpost(g, "Sign_East", new Vector3(362f, 0.48f, 46f), 90f, "BEACH & PORT >", 12.2f, steel, signTeal, font);
            AddSignpost(g, "Sign_West", new Vector3(-52f, 0.48f, 74f), -90f, "< OLD ASHFALL", 11.6f, steel, signTeal, font);
        }

        private static void AddSignpost(Transform parent, string name, Vector3 pos, float yaw, string label, float boardWidth, Material steel, Material bg, Font font)
        {
            Transform s = NewGroup(parent, name, pos);
            s.localRotation = Quaternion.Euler(0f, yaw, 0f);
            float postX = boardWidth * 0.36f;
            Cyl(s, "PostL", new Vector3(-postX, 3.2f, 0f), 0.22f, 6.4f, steel, false);
            Cyl(s, "PostR", new Vector3(postX, 3.2f, 0f), 0.22f, 6.4f, steel, false);
            Box(s, "Frame", new Vector3(0f, 6.3f, 0.04f), new Vector3(boardWidth + 0.45f, 2.35f, 0.26f), steel, false);
            Box(s, "Board", new Vector3(0f, 6.3f, -0.02f), new Vector3(boardWidth, 1.95f, 0.22f), bg, false);

            GameObject tg = new GameObject("Text");
            tg.transform.SetParent(s, false);
            tg.transform.localPosition = new Vector3(0f, 6.3f, -0.18f);
            TextMesh tm = tg.AddComponent<TextMesh>();
            tm.text = label;
            tm.anchor = TextAnchor.MiddleCenter;
            tm.alignment = TextAlignment.Center;
            tm.fontStyle = FontStyle.Bold;
            tm.fontSize = 44;
            tm.characterSize = 0.23f;
            tm.color = Color.white;
            if (font != null)
            {
                tm.font = font;
                tg.GetComponent<MeshRenderer>().sharedMaterial = font.material;
            }
        }

        private static void BuildKrishEstate(
            Transform parent, Material mansion, Material slate, Material stone,
            Material pool, Material foliage, Material trunk, Collider hillCol)
        {
            float elev = 52.35f;
            if (hillCol != null && hillCol.Raycast(new Ray(new Vector3(-495f, 120f, 500f), Vector3.down), out RaycastHit hit, 180f))
            {
                elev = Mathf.Max(elev, hit.point.y);
            }

            Transform g = NewGroup(parent, "Landmarks_KrishEstate", new Vector3(-495f, elev, 500f));
            // Grand mansion + wings + slate roof
            Box(g, "MansionMain", new Vector3(0f, 9f, 22f), new Vector3(68f, 18f, 34f), mansion);
            Box(g, "MansionRoof", new Vector3(0f, 19.6f, 22f), new Vector3(72f, 3.2f, 38f), slate);
            Box(g, "MansionWestWing", new Vector3(-46f, 6.5f, 6f), new Vector3(26f, 13f, 28f), mansion);
            Box(g, "MansionEastWing", new Vector3(46f, 6.5f, 6f), new Vector3(26f, 13f, 28f), mansion);
            // Reflecting pool & perimeter walls
            Box(g, "ReflectingPool", new Vector3(0f, 0.3f, -24f), new Vector3(38f, 0.6f, 18f), pool, false);
            Box(g, "EstateWall_N", new Vector3(0f, 2.5f, 76f), new Vector3(220f, 5f, 3f), stone);
            Box(g, "EstateWall_W", new Vector3(-110f, 2.5f, 0f), new Vector3(3f, 5f, 152f), stone);
            Box(g, "EstateWall_E", new Vector3(110f, 2.5f, 0f), new Vector3(3f, 5f, 152f), stone);
            AddTree(g, "EstateTree_1", new Vector3(-76f, 0f, -38f), 14f, foliage, trunk);
            AddTree(g, "EstateTree_2", new Vector3(76f, 0f, -38f), 14f, foliage, trunk);
        }

        // -------------------------------------------------------------------
        // Primitive Helpers
        // -------------------------------------------------------------------
        private static Transform NewGroup(Transform parent, string name, Vector3 pos)
        {
            GameObject go = new GameObject(name);
            go.transform.SetParent(parent, false);
            go.transform.localPosition = pos;
            return go.transform;
        }

        private static GameObject Box(Transform parent, string name, Vector3 localPos, Vector3 scale, Material mat, bool collider = true)
        {
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Cube);
            go.name = name;
            go.transform.SetParent(parent, false);
            go.transform.localPosition = localPos;
            go.transform.localScale = scale;
            go.GetComponent<MeshRenderer>().sharedMaterial = mat;
            if (!collider) Object.DestroyImmediate(go.GetComponent<Collider>());
            go.isStatic = true;
            return go;
        }

        private static GameObject Cyl(Transform parent, string name, Vector3 localPos, float radius, float height, Material mat, bool collider = true)
        {
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Cylinder);
            go.name = name;
            go.transform.SetParent(parent, false);
            go.transform.localPosition = localPos;
            go.transform.localScale = new Vector3(radius * 2f, height * 0.5f, radius * 2f);
            go.GetComponent<MeshRenderer>().sharedMaterial = mat;
            if (!collider) Object.DestroyImmediate(go.GetComponent<Collider>());
            go.isStatic = true;
            return go;
        }

        private static void AddTree(Transform parent, string name, Vector3 localPos, float height, Material foliage, Material trunk)
        {
            Cyl(parent, name + "_Trunk", localPos + new Vector3(0f, height * 0.25f, 0f), 0.85f, height * 0.5f, trunk, false);
            float r = height * 0.30f;
            GameObject main = GameObject.CreatePrimitive(PrimitiveType.Sphere);
            main.name = name + "_Crown";
            main.transform.SetParent(parent, false);
            main.transform.localPosition = localPos + new Vector3(0f, height * 0.68f, 0f);
            main.transform.localScale = new Vector3(r * 2.2f, r * 1.9f, r * 2.2f);
            main.GetComponent<MeshRenderer>().sharedMaterial = foliage;
            Object.DestroyImmediate(main.GetComponent<Collider>());
            main.isStatic = true;
        }

        private static void AddPlane(Transform parent, string name, Vector3 localPos, Material body, Material accent)
        {
            GameObject p = new GameObject(name);
            p.transform.SetParent(parent, false);
            p.transform.localPosition = localPos;
            Box(p.transform, "Fuselage", Vector3.zero, new Vector3(44f, 5.2f, 6.2f), body, false);
            Box(p.transform, "Wings", new Vector3(2f, -0.6f, 0f), new Vector3(11f, 0.9f, 44f), body, false);
            Box(p.transform, "TailFin", new Vector3(-19f, 4.8f, 0f), new Vector3(7f, 7.5f, 1.2f), accent, false);
        }

        private static Collider FindHillCollider(Scene scene)
        {
            GameObject[] roots = scene.GetRootGameObjects();
            for (int i = 0; i < roots.Length; i++)
            {
                if (roots[i].name == "Ashfall_CityLayout")
                {
                    Transform ht = roots[i].transform.Find("NorthwestForestHill/HillTerrain");
                    return ht != null ? ht.GetComponent<Collider>() : null;
                }
            }
            return null;
        }

        private static CityMapConfig LoadOrCreateConfig()
        {
            CityMapConfig cfg = AssetDatabase.LoadAssetAtPath<CityMapConfig>(ConfigPath);
            if (cfg == null)
            {
                cfg = ScriptableObject.CreateInstance<CityMapConfig>();
                cfg.ApplyDefaults();
                AssetDatabase.CreateAsset(cfg, ConfigPath);
                AssetDatabase.SaveAssets();
            }
            else
            {
                cfg.ApplyDefaults();
                EditorUtility.SetDirty(cfg);
                AssetDatabase.SaveAssets();
            }
            return cfg;
        }

        private static Material MakeMat(string name, Color color, float smoothness)
        {
            Shader s = GraphicsSettings.currentRenderPipeline != null
                ? Shader.Find("Universal Render Pipeline/Lit") ?? Shader.Find("Standard")
                : Shader.Find("Standard");
            Material m = new Material(s) { name = $"Mat_{name}" };
            if (m.HasProperty("_BaseColor")) m.SetColor("_BaseColor", color);
            if (m.HasProperty("_Color")) m.SetColor("_Color", color);
            if (m.HasProperty("_Smoothness")) m.SetFloat("_Smoothness", smoothness);
            if (m.HasProperty("_Glossiness")) m.SetFloat("_Glossiness", smoothness);
            AssetDatabase.CreateAsset(m, $"{GeneratedFolder}/Mat_{name}.mat");
            return m;
        }

        private static Material MakeUnlitMat(string name, Color color)
        {
            Shader s = GraphicsSettings.currentRenderPipeline != null
                ? Shader.Find("Universal Render Pipeline/Unlit") ?? Shader.Find("Unlit/Color") ?? Shader.Find("Standard")
                : Shader.Find("Unlit/Color") ?? Shader.Find("Standard");
            Material m = new Material(s) { name = $"Mat_{name}" };
            if (m.HasProperty("_BaseColor")) m.SetColor("_BaseColor", color);
            if (m.HasProperty("_Color")) m.SetColor("_Color", color);
            AssetDatabase.CreateAsset(m, $"{GeneratedFolder}/Mat_{name}.mat");
            return m;
        }

        private static void SaveMesh(Mesh mesh, string name)
        {
            AssetDatabase.CreateAsset(mesh, $"{GeneratedFolder}/Mesh_{name}.asset");
        }

        private static Mesh BuildConeMesh(float radius, float height, int sides)
        {
            var verts = new Vector3[sides + 2];
            var tris = new int[sides * 3];
            verts[0] = new Vector3(0f, height, 0f); // apex
            for (int i = 0; i < sides; i++)
            {
                float a = (i / (float)sides) * Mathf.PI * 2f;
                verts[i + 1] = new Vector3(Mathf.Cos(a) * radius, 0f, Mathf.Sin(a) * radius);
            }
            verts[sides + 1] = Vector3.zero;
            for (int i = 0; i < sides; i++)
            {
                int next = (i + 1) % sides;
                tris[i * 3] = 0;
                tris[i * 3 + 1] = next + 1;
                tris[i * 3 + 2] = i + 1;
            }
            Mesh m = new Mesh { name = "ConeMesh", vertices = verts, triangles = tris };
            m.RecalculateNormals();
            m.RecalculateBounds();
            return m;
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
