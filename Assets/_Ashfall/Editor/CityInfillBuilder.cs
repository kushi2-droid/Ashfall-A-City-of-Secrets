using Ashfall.Data;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.SceneManagement;

namespace Ashfall.Editor
{
    /// <summary>
    /// Fills wide empty gaps between Downtown buildings, inside Residential & Old Ashfall,
    /// and across the open green stretches between Downtown and all 8 outer districts using
    /// the 5 instanced single-material Blender infill props (tea stalls, garages, mini-shops,
    /// multi-puff coastal tree clusters, and vintage curved streetlamps).
    /// Strictly keeps roads, crosswalks, Cafe forecourt, spawn, and parked cars clear.
    /// </summary>
    public static class CityInfillBuilder
    {
        private const string RootObjectName = "Ashfall_CityInfill";

        [MenuItem("Ashfall/Fill City Gaps (Lights, Stalls, Garages, Shops, Trees)")]
        public static void BuildCityInfill()
        {
            AshfallPropAssetPipeline.EnsureAssetsConfigured();
            Material propMat = AshfallPropAssetPipeline.LoadMaterial();
            GameObject tea = AshfallPropAssetPipeline.LoadProp("Prop_TeaStall");
            GameObject garage = AshfallPropAssetPipeline.LoadProp("Prop_Garage");
            GameObject shop = AshfallPropAssetPipeline.LoadProp("Prop_MiniShop");
            GameObject tree = AshfallPropAssetPipeline.LoadProp("Prop_TreeCluster");
            GameObject lamp = AshfallPropAssetPipeline.LoadProp("Prop_StreetLamp");

            if (propMat == null || tea == null || garage == null || shop == null || tree == null || lamp == null)
            {
                Debug.LogWarning("[Ashfall] Missing Blender infill props; run Import & Setup Blender Infill Props.");
                return;
            }

            Scene active = SceneManager.GetActiveScene();
            RemoveExistingRoots(active);
            Physics.SyncTransforms();

            GameObject root = new GameObject(RootObjectName);
            int placed = 0;

            // 1. Downtown lot gaps & sidewalk pockets (strictly clear of Cafe forecourt, spawn & roads!)
            Transform dt = NewGroup(root.transform, "Infill_Downtown");
            placed += PopulateDowntownGaps(dt, tea, garage, shop, tree, lamp, propMat);

            // 2. Old Ashfall square & avenue flanks
            Transform oa = NewGroup(root.transform, "Infill_OldAshfall");
            placed += PopulateOldAshfall(oa, tea, garage, shop, tree, lamp, propMat);

            // 3. Residential yard/corner gaps
            Transform res = NewGroup(root.transform, "Infill_Residential");
            placed += PopulateResidential(res, tea, garage, shop, tree, lamp, propMat);

            // 4. Open green corridors between Downtown and all outer districts
            Transform hw = NewGroup(root.transform, "Infill_InterDistrict");
            placed += PopulateInterDistrict(hw, tea, garage, shop, tree, lamp, propMat, active);

            AssetDatabase.SaveAssets();
            EditorSceneManager.MarkSceneDirty(active);
            Debug.Log($"[Ashfall] Built '{RootObjectName}' with {placed} instanced Blender infill props (1 shared material).");
        }

        private static int PopulateDowntownGaps(
            Transform parent, GameObject tea, GameObject garage, GameObject shop,
            GameObject tree, GameObject lamp, Material mat)
        {
            Vector2 p = new Vector2(155f, 60f);
            float y = 0.48f;
            int count = 0;

            // Curated cozy pockets BETWEEN Downtown buildings (never blocking avenues, roundabout, or Cafe!)
            var items = new (GameObject prefab, float lx, float lz, float yaw, float scale, bool col)[]
            {
                // North-inner lot gaps flanking avenues
                (tea,    -60f,  104f,   0f, 1.0f, true),
                (shop,   -62f,  125f, 180f, 1.0f, true),
                (tea,     60f,  104f,   0f, 1.0f, true),
                (shop,    62f,  125f, 180f, 1.0f, true),
                (garage, -142f, 122f, 180f, 1.0f, true),
                (garage,  142f, 122f, 180f, 1.0f, true),
                (shop,   -14f,  125f, 180f, 0.95f, true),
                (tea,     14f,  125f, 180f, 0.95f, true),

                // Mid-west & mid-east strips between outer buildings and secondary streets
                (shop,   -140f,  55f,  90f, 1.0f, true),
                (tea,    -140f,  18f,  90f, 1.0f, true),
                (garage, -140f, -18f,  90f, 1.0f, true),
                (shop,    140f,  55f, -90f, 1.0f, true),
                (tea,     140f,  18f, -90f, 1.0f, true),
                (garage,  140f, -18f, -90f, 1.0f, true),

                // South-inner pockets (well clear of Cafe (31,-53), Arjun spawn (13.5,-54) & z=-112 road!)
                (tea,    -60f,  -44f, 180f, 1.0f, true),
                (shop,   -60f,  -95f,   0f, 1.0f, true),
                (garage,  62f,  -44f, 180f, 1.0f, true),
                (shop,    62f,  -95f,   0f, 1.0f, true),
                (tea,    -18f, -129f,   0f, 0.95f, true),
                (garage,  18f, -129f,   0f, 0.95f, true),
                (garage, -148f,-128f,   0f, 1.0f, true),
                (tea,     148f,-128f,   0f, 1.0f, true),

                // Outer edge buffer mini-shops flanking corners (clear of x=±126 secondary streets!)
                (shop,   -108f, 152f, 180f, 0.90f, true),
                (garage,  108f, 152f, 180f, 0.90f, true),
                (shop,   -108f,-152f,   0f, 0.90f, true),
                (garage,  108f,-152f,   0f, 0.90f, true),

                // Lush Downtown courtyard tree clusters tucked cleanly into open corners
                (tree, -108f,  98f,  15f, 1.35f, false),
                (tree,  -16f,  98f,  85f, 1.25f, false),
                (tree,   16f,  98f, 140f, 1.30f, false),
                (tree,  108f,  98f, 210f, 1.35f, false),
                (tree, -108f,  52f,  45f, 1.20f, false),
                (tree,  108f,  52f, 125f, 1.25f, false),
                (tree, -108f, -18f, 190f, 1.35f, false),
                (tree,  108f, -18f, 260f, 1.30f, false),
                (tree, -108f, -96f,  30f, 1.25f, false),
                (tree,  108f, -96f, 110f, 1.25f, false),
                (tree, -142f,  98f,  60f, 1.35f, false),
                (tree,  142f,  98f, 170f, 1.35f, false),
                (tree, -142f, -98f, 220f, 1.30f, false),
                (tree,  142f, -98f, 300f, 1.30f, false),
                (tree,  -62f,  18f,  95f, 1.15f, false),
                (tree,   62f,  18f, 200f, 1.15f, false),
                (tree,  -62f, -18f, 145f, 1.15f, false),
                (tree,   62f, -18f,  50f, 1.15f, false),
                (tree,   64f, -72f, 165f, 1.10f, false),

                // Extra vintage curved streetlamps along Downtown avenues & secondary intersections
                (lamp, -11.5f,  96f,  90f, 1.0f, false),
                (lamp,  11.5f,  96f, -90f, 1.0f, false),
                (lamp, -11.5f, 142f,  90f, 1.0f, false),
                (lamp,  11.5f, 142f, -90f, 1.0f, false),
                (lamp, -11.5f,-102f,  90f, 1.0f, false),
                (lamp,  11.5f,-102f, -90f, 1.0f, false),
                (lamp, -96f,   11.5f, 180f, 1.0f, false),
                (lamp, -96f,  -11.5f,   0f, 1.0f, false),
                (lamp,  96f,   11.5f, 180f, 1.0f, false),
                (lamp,  96f,  -11.5f,   0f, 1.0f, false),
                (lamp, -138f,  11.5f, 180f, 1.0f, false),
                (lamp,  138f, -11.5f,   0f, 1.0f, false),
            };

            for (int i = 0; i < items.Length; i++)
            {
                var it = items[i];
                // Hard mathematical clearance from Downtown roundabout, main avenues & secondary grid!
                if (IsNearDowntownRoad(it.lx, it.lz, it.prefab == lamp ? 8.5f : 10.5f)) continue;
                Vector3 wp = new Vector3(p.x + it.lx, y, p.y + it.lz);
                if (IsInsideCafeOrSpawnClearance(wp)) continue;
                Spawn(parent, it.prefab, $"{it.prefab.name}_DT_{i}", wp, it.yaw, it.scale, mat, it.col);
                count++;
            }
            return count;
        }

        private static bool IsNearDowntownRoad(float lx, float lz, float halfClear)
        {
            float r = Mathf.Sqrt(lx * lx + lz * lz);
            if (r < 40f) return true; // inside roundabout ring
            if (Mathf.Abs(lx) < 7f + halfClear - 4.5f) return true;
            if (Mathf.Abs(lz) < 7f + halfClear - 4.5f) return true;
            if (Mathf.Abs(Mathf.Abs(lx) - 126f) < halfClear) return true;
            if (Mathf.Abs(Mathf.Abs(lz) - 112f) < halfClear) return true;
            return false;
        }

        private static int PopulateOldAshfall(
            Transform parent, GameObject tea, GameObject garage, GameObject shop,
            GameObject tree, GameObject lamp, Material mat)
        {
            Vector2 c = new Vector2(-355f, 165f);
            float y = 0.38f;
            var items = new (GameObject prefab, float lx, float lz, float yaw, float scale, bool col)[]
            {
                (tea,    -34f,  40f,   0f, 1.15f, true),
                (shop,    34f,  38f,   0f, 1.10f, true),
                (tea,    -30f, -34f, 180f, 1.15f, true),
                (garage,  36f, -34f, 180f, 1.10f, true),
                (shop,   -42f,  74f,   0f, 1.05f, true),
                (garage,  42f, -74f, 180f, 1.05f, true),
                (tree,   -48f,  46f,  20f, 1.6f, false),
                (tree,    48f,  46f, 130f, 1.7f, false),
                (tree,   -48f, -46f, 240f, 1.6f, false),
                (tree,    48f, -46f,  80f, 1.5f, false),
                (tree,   -95f,  24f, 160f, 1.8f, false),
                (tree,    95f, -24f, 300f, 1.7f, false),
                (lamp,   -26f,  15f, 180f, 1.15f, false),
                (lamp,    26f, -15f,   0f, 1.15f, false),
                (lamp,   -62f,  14f, 180f, 1.15f, false),
                (lamp,    62f, -14f,   0f, 1.15f, false),
            };
            for (int i = 0; i < items.Length; i++)
            {
                var it = items[i];
                Spawn(parent, it.prefab, $"{it.prefab.name}_OA_{i}", new Vector3(c.x + it.lx, y, c.y + it.lz), it.yaw, it.scale, mat, it.col);
            }
            return items.Length;
        }

        private static int PopulateResidential(
            Transform parent, GameObject tea, GameObject garage, GameObject shop,
            GameObject tree, GameObject lamp, Material mat)
        {
            Vector2 c = new Vector2(-745f, -5f);
            float y = 0.38f;
            int count = 0;

            float[] gx = { -166f, -48f, 44f, 166f };
            float[] gz = { -92f, -28f, 28f, 92f };
            for (int r = 0; r < gz.Length; r++)
            {
                for (int k = 0; k < gx.Length; k++)
                {
                    int idx = r * 4 + k;
                    GameObject pick = (idx % 5 == 0) ? tea : ((idx % 4 == 1) ? shop : ((idx % 2 == 0) ? garage : tree));
                    bool addCol = pick != tree;
                    float scl = pick == tree ? 1.8f : 1.08f;
                    Spawn(parent, pick, $"{pick.name}_Res_{idx}", new Vector3(c.x + gx[k], y, c.y + gz[r]), (idx * 90) % 360, scl, mat, addCol);
                    count++;
                }
            }

            // Extra neighborhood pocket park trees & corner lamps
            Vector2[] extras =
            {
                new Vector2(-20f, -58f), new Vector2(18f, -58f), new Vector2(-2f, -76f),
                new Vector2(-130f, -18f), new Vector2(120f, 18f), new Vector2(-130f, 88f),
                new Vector2(120f, -88f), new Vector2(-20f, 22f), new Vector2(20f, 22f),
            };
            for (int i = 0; i < extras.Length; i++)
            {
                GameObject pf = (i % 3 == 0) ? lamp : tree;
                Spawn(parent, pf, $"{pf.name}_ResEx_{i}", new Vector3(c.x + extras[i].x, y, c.y + extras[i].y), (i * 45) % 360, pf == tree ? 1.9f : 1.1f, mat, false);
                count++;
            }
            return count;
        }

        private static int PopulateInterDistrict(
            Transform parent, GameObject tea, GameObject garage, GameObject shop,
            GameObject tree, GameObject lamp, Material mat, Scene scene)
        {
            CityMapConfig mapCfg = AssetDatabase.LoadAssetAtPath<CityMapConfig>("Assets/_Ashfall/Data/DefaultCityMapConfig.asset");
            CityLayoutConfig layoutCfg = AssetDatabase.LoadAssetAtPath<CityLayoutConfig>("Assets/_Ashfall/Data/DefaultCityLayoutConfig.asset");
            if (mapCfg == null || mapCfg.roads == null) return 0;

            Collider hillCol = FindHillCollider(scene);
            int count = 0;

            for (int r = 0; r < mapCfg.roads.Length; r++)
            {
                CityRoadDef def = mapCfg.roads[r];
                if (def.pointsXZ == null || def.pointsXZ.Length < 2) continue;
                for (int i = 0; i < def.pointsXZ.Length - 1; i++)
                {
                    Vector2 a = def.pointsXZ[i];
                    Vector2 b = def.pointsXZ[i + 1];
                    float len = Vector2.Distance(a, b);
                    int steps = Mathf.Max(2, Mathf.FloorToInt(len / 55f));
                    Vector2 dir = (b - a).normalized;
                    Vector2 perp = new Vector2(-dir.y, dir.x);

                    for (int s = 1; s <= steps; s++)
                    {
                        float t = s / (float)(steps + 1);
                        Vector2 p = Vector2.Lerp(a, b, t);
                        float side = ((r + i + s) % 2 == 0) ? 1f : -1f;
                        float distOut = def.width * 0.5f + 16f + ((s % 3) * 8f);
                        Vector2 wpXZ = p + perp * (distOut * side);

                        // Stay inland of the eastern sea & clear of district slabs!
                        if (wpXZ.x > 820f && wpXZ.y < 340f) continue;
                        if (IsInsideAnyDistrict(wpXZ, layoutCfg, 8f)) continue;

                        float y = SampleY(wpXZ, 0.05f, def.conformToTerrain, hillCol);
                        float roadYaw = Mathf.Atan2(dir.x, dir.y) * Mathf.Rad2Deg + (side > 0 ? -90f : 90f);

                        // Periodic roadside tea stall, service garage, or mini-shop + tree clusters & lamps
                        int pickIdx = (r * 7 + i * 3 + s) % 10;
                        if (!def.conformToTerrain && pickIdx == 0)
                        {
                            Spawn(parent, tea, $"TeaStop_{count}", new Vector3(wpXZ.x, y, wpXZ.y), roadYaw, 1.35f, mat, true);
                        }
                        else if (!def.conformToTerrain && pickIdx == 4)
                        {
                            Spawn(parent, garage, $"RoadGarage_{count}", new Vector3(wpXZ.x, y, wpXZ.y), roadYaw, 1.3f, mat, true);
                        }
                        else if (!def.conformToTerrain && pickIdx == 7)
                        {
                            Spawn(parent, shop, $"RoadShop_{count}", new Vector3(wpXZ.x, y, wpXZ.y), roadYaw, 1.3f, mat, true);
                        }
                        else
                        {
                            Spawn(parent, tree, $"RoadGrove_{count}", new Vector3(wpXZ.x, y, wpXZ.y), (count * 53) % 360, 2.2f + (count % 3) * 0.6f, mat, false);
                        }
                        count++;

                        // Matching warm vintage lamp on opposite curb shoulder
                        Vector2 lpXZ = p - perp * ((def.width * 0.5f + 3.2f) * side);
                        if (!(lpXZ.x > 830f && lpXZ.y < 340f) && !IsInsideAnyDistrict(lpXZ, layoutCfg, 4f))
                        {
                            float ly = SampleY(lpXZ, 0.05f, def.conformToTerrain, hillCol);
                            Spawn(parent, lamp, $"RoadLampIn_{count}", new Vector3(lpXZ.x, ly, lpXZ.y), roadYaw + 180f, 1.25f, mat, false);
                            count++;
                        }
                    }
                }
            }

            // Fill wide open grassy quadrants between Downtown & Industrial / Beach / Hospital / Old Ashfall
            Vector2[] groveAnchors =
            {
                new Vector2(440f, 240f), new Vector2(520f, 180f), new Vector2(480f, -150f),
                new Vector2(540f, -240f), new Vector2(420f, -340f), new Vector2(-120f, -280f),
                new Vector2(-220f, -200f), new Vector2(-180f, 340f), new Vector2(-40f, 410f),
                new Vector2(360f, 430f), new Vector2(480f, 380f), new Vector2(-460f, -180f),
                new Vector2(-320f, -300f), new Vector2(610f, -40f), new Vector2(620f, 120f),
                new Vector2(380f, 10f), new Vector2(-80f, -190f), new Vector2(-240f, 40f),
            };
            for (int i = 0; i < groveAnchors.Length; i++)
            {
                Vector2 g = groveAnchors[i];
                if (IsInsideAnyDistrict(g, layoutCfg, 16f)) continue;
                Spawn(parent, i % 5 == 0 ? garage : (i % 4 == 0 ? tea : tree), $"MidGrove_{i}", new Vector3(g.x, 0.05f, g.y), (i * 75) % 360, i % 4 == 0 || i % 5 == 0 ? 1.45f : 2.6f, mat, i % 4 == 0 || i % 5 == 0);
                Spawn(parent, tree, $"MidGroveB_{i}", new Vector3(g.x + 16f, 0.05f, g.y + 12f), (i * 40) % 360, 2.1f, mat, false);
                count += 2;
            }
            return count;
        }

        private static bool IsInsideCafeOrSpawnClearance(Vector3 wp)
        {
            // Keep Cafe building + forecourt + Arjun spawn + parked vehicles 100% open
            return wp.x > 152f && wp.x < 204f && wp.z > -12f && wp.z < 24f;
        }

        private static bool IsInsideAnyDistrict(Vector2 xz, CityLayoutConfig cfg, float pad)
        {
            if (cfg == null || cfg.districts == null) return false;
            for (int i = 0; i < cfg.districts.Length; i++)
            {
                DistrictSpec d = cfg.districts[i];
                Vector2 delta = xz - d.centerXZ;
                float rad = d.rotationY * Mathf.Deg2Rad;
                float cos = Mathf.Cos(rad), sin = Mathf.Sin(rad);
                float lx = delta.x * cos - delta.y * sin;
                float lz = delta.x * sin + delta.y * cos;
                if (Mathf.Abs(lx) <= d.sizeXZ.x * 0.5f + pad && Mathf.Abs(lz) <= d.sizeXZ.y * 0.5f + pad)
                    return true;
            }
            return false;
        }

        private static float SampleY(Vector2 xz, float baseY, bool conform, Collider hillCol)
        {
            if (conform && hillCol != null && hillCol.Raycast(new Ray(new Vector3(xz.x, 120f, xz.y), Vector3.down), out RaycastHit hit, 200f))
            {
                return Mathf.Max(baseY, hit.point.y);
            }
            return baseY;
        }

        private static void Spawn(
            Transform parent, GameObject prefab, string name, Vector3 pos,
            float yaw, float scale, Material mat, bool addBoxCol)
        {
            GameObject inst = Object.Instantiate(prefab, parent, false);
            inst.name = name;
            inst.transform.position = pos;
            inst.transform.rotation = Quaternion.Euler(0f, yaw, 0f);
            inst.transform.localScale = Vector3.one * scale;
            inst.isStatic = true;

            Bounds total = new Bounds(pos, Vector3.zero);
            bool hasBounds = false;
            foreach (MeshRenderer mr in inst.GetComponentsInChildren<MeshRenderer>(true))
            {
                mr.sharedMaterial = mat;
                mr.gameObject.isStatic = true;
                if (!hasBounds) { total = mr.bounds; hasBounds = true; }
                else total.Encapsulate(mr.bounds);
            }

            if (addBoxCol && hasBounds)
            {
                BoxCollider bc = inst.AddComponent<BoxCollider>();
                bc.center = inst.transform.InverseTransformPoint(total.center);
                bc.size = new Vector3(
                    total.size.x / Mathf.Max(0.01f, scale) * 0.85f,
                    total.size.y / Mathf.Max(0.01f, scale),
                    total.size.z / Mathf.Max(0.01f, scale) * 0.85f);
            }
        }

        private static Collider FindHillCollider(Scene scene)
        {
            foreach (GameObject r in scene.GetRootGameObjects())
            {
                if (r.name == "Ashfall_CityLayout")
                {
                    Transform ht = r.transform.Find("NorthwestForestHill/HillTerrain");
                    return ht != null ? ht.GetComponent<Collider>() : null;
                }
            }
            return null;
        }

        private static void RemoveExistingRoots(Scene scene)
        {
            GameObject[] roots = scene.GetRootGameObjects();
            for (int i = roots.Length - 1; i >= 0; i--)
            {
                if (roots[i].name == RootObjectName) Object.DestroyImmediate(roots[i]);
            }
        }

        private static Transform NewGroup(Transform parent, string name)
        {
            GameObject g = new GameObject(name);
            g.transform.SetParent(parent, false);
            return g.transform;
        }
    }
}
