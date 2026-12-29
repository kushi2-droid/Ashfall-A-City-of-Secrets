using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.SceneManagement;

namespace Ashfall.Editor
{
    /// <summary>
    /// Upgrades all 8 outer Ashfall districts (Industrial, Commercial Port, Beach, Hospital,
    /// Airport, Residential, Old Ashfall, Krish's Estate) to match Downtown's stylized low-poly
    /// architectural bar using static shared instanced materials (WebGL-friendly).
    /// </summary>
    public static class OuterDistrictDetailBuilder
    {
        private const string RootObjectName = "Ashfall_OuterDetails";
        private const string GeneratedFolder = "Assets/_Ashfall/Generated/OuterDetails";

        [MenuItem("Ashfall/Upgrade Outer District Buildings")]
        public static void BuildOuterDetails()
        {
            EnsureFolder("Assets/_Ashfall/Generated");
            ResetGeneratedFolder();

            Scene active = SceneManager.GetActiveScene();
            RemoveExistingRoots(active);

            GameObject root = new GameObject(RootObjectName);

            Material winDark = MakeLit("OutWinDark", new Color32(52, 76, 102, 255), 0.70f);
            Material winLit = MakeUnlit("OutWinLit", new Color32(248, 214, 148, 255));
            Material trimDark = MakeLit("OutTrimDark", new Color32(48, 54, 64, 255), 0.25f);
            Material trimCream = MakeLit("OutTrimCream", new Color32(226, 220, 206, 255), 0.14f);
            Material accentRed = MakeLit("OutRed", new Color32(174, 58, 50, 255), 0.18f);
            Material accentTeal = MakeLit("OutTeal", new Color32(46, 134, 128, 255), 0.20f);
            Material accentYellow = MakeLit("OutYellow", new Color32(218, 172, 58, 255), 0.22f);
            Material hedge = MakeLit("OutHedge", new Color32(56, 102, 52, 255), 0.08f);
            Material lampGlow = MakeUnlit("OutLamp", new Color32(255, 238, 192, 255));

            Collider hillCol = FindHillCollider(active);

            BuildIndustrialDetails(root.transform, winDark, winLit, trimDark, accentYellow, accentRed);
            BuildPortDetails(root.transform, winDark, winLit, trimDark, accentYellow, accentRed, lampGlow);
            BuildBeachDetails(root.transform, trimCream, accentRed, accentTeal, trimDark, lampGlow);
            BuildHospitalDetails(root.transform, winDark, winLit, trimCream, accentRed, accentTeal, lampGlow);
            BuildAirportDetails(root.transform, winDark, winLit, trimDark, trimCream, accentYellow, lampGlow);
            BuildResidentialDetails(root.transform, winLit, trimDark, hedge, lampGlow);
            BuildOldAshfallDetails(root.transform, winDark, winLit, trimCream, trimDark, accentRed, accentTeal, lampGlow);
            BuildEstateDetails(root.transform, winLit, trimCream, trimDark, hedge, lampGlow, hillCol);

            AssetDatabase.SaveAssets();
            EditorSceneManager.MarkSceneDirty(active);
            Debug.Log($"[Ashfall] Built '{RootObjectName}' with {root.GetComponentsInChildren<Renderer>(true).Length} outer district detail meshes.");
        }

        private static void BuildIndustrialDetails(Transform parent, Material winDark, Material winLit, Material trimDark, Material yellow, Material red)
        {
            Transform g = Group(parent, "Details_Industrial", new Vector3(125f, 0.35f, 660f));
            // Factory clerestory window bands & roof monitors
            Box(g, "NW_Monitor", new Vector3(-135f, 20.5f, 55f), new Vector3(92f, 5f, 26f), trimDark);
            Box(g, "NW_Clerestory", new Vector3(-135f, 20.5f, 55f), new Vector3(92.4f, 2.2f, 26.4f), winLit);
            Box(g, "NW_BayA", new Vector3(-155f, 4.5f, 22.3f), new Vector3(18f, 9f, 0.6f), trimDark);
            Box(g, "NW_BayB", new Vector3(-115f, 4.5f, 22.3f), new Vector3(18f, 9f, 0.6f), trimDark);

            Box(g, "Ctr_Monitor", new Vector3(0f, 24.5f, 65f), new Vector3(88f, 5f, 28f), trimDark);
            Box(g, "Ctr_Clerestory", new Vector3(0f, 24.5f, 65f), new Vector3(88.4f, 2.2f, 28.4f), winDark);
            Box(g, "Ctr_Band", new Vector3(0f, 15f, 65f), new Vector3(105.6f, 2.0f, 70.6f), winLit);

            // Smokestack warning stripes & beacon caps
            Cyl(g, "Stack1_Stripe", new Vector3(-75f, 44f, 88f), 7.25f, 4.5f, red);
            Cyl(g, "Stack1_Rim", new Vector3(-75f, 52.3f, 88f), 7.6f, 1.4f, trimDark);
            Cyl(g, "Stack2_Stripe", new Vector3(-52f, 38f, 88f), 6.25f, 4.0f, yellow);
            Cyl(g, "Stack2_Rim", new Vector3(-52f, 44.3f, 88f), 6.6f, 1.2f, trimDark);

            // Silo interconnecting catwalk pipe
            Box(g, "SiloCatwalk", new Vector3(129f, 25f, 78f), new Vector3(92f, 1.6f, 4.5f), trimDark);

            // Foreground Warehouse_SE & Warehouse_SW roof trims, window strips & loading bays
            Box(g, "SE_Trim", new Vector3(125f, 14.3f, -45f), new Vector3(96f, 1.0f, 59f), trimDark);
            Box(g, "SE_Win", new Vector3(125f, 10.6f, -45f), new Vector3(95.5f, 1.8f, 58.5f), winLit);
            Box(g, "SE_BayA", new Vector3(105f, 4.0f, -74.3f), new Vector3(16f, 8f, 0.6f), trimDark);
            Box(g, "SE_BayB", new Vector3(145f, 4.0f, -74.3f), new Vector3(16f, 8f, 0.6f), trimDark);

            Box(g, "SW_Trim", new Vector3(-120f, 14.3f, -55f), new Vector3(91f, 1.0f, 57f), trimDark);
            Box(g, "SW_Win", new Vector3(-120f, 10.6f, -55f), new Vector3(90.5f, 1.8f, 56.5f), winDark);
            Box(g, "SW_BayA", new Vector3(-140f, 4.0f, -83.3f), new Vector3(16f, 8f, 0.6f), trimDark);
            Box(g, "SW_BayB", new Vector3(-100f, 4.0f, -83.3f), new Vector3(16f, 8f, 0.6f), trimDark);

            // Entry loading apron & twin gate pillars anchoring the Downtown road end cleanly
            Box(g, "EntryApron", new Vector3(0f, 0.09f, -68f), new Vector3(110f, 0.18f, 54f), trimDark);
            Box(g, "GatePost_L", new Vector3(-14f, 4.5f, -92f), new Vector3(3.2f, 9f, 3.2f), yellow);
            Box(g, "GatePost_R", new Vector3(14f, 4.5f, -92f), new Vector3(3.2f, 9f, 3.2f), yellow);
            Box(g, "GateCrossbar", new Vector3(0f, 8.2f, -92f), new Vector3(31f, 1.6f, 2.2f), trimDark);
        }

        private static void BuildPortDetails(Transform parent, Material winDark, Material winLit, Material trimDark, Material yellow, Material red, Material lamp)
        {
            Transform g = Group(parent, "Details_CommercialPort", new Vector3(780f, 0.35f, 540f));
            g.localRotation = Quaternion.Euler(0f, -18f, 0f);

            // Warehouse loading doors & roof trim
            Box(g, "PW1_RoofTrim", new Vector3(-70f, 14.3f, 108f), new Vector3(93f, 1.0f, 45f), trimDark);
            Box(g, "PW1_WinBand", new Vector3(-70f, 11.2f, 108f), new Vector3(92.4f, 1.8f, 44.4f), winLit);
            for (int i = -1; i <= 1; i++)
                Box(g, $"PW1_Bay_{i}", new Vector3(-70f + i * 26f, 4.0f, 85.7f), new Vector3(14f, 8f, 0.8f), trimDark);

            Box(g, "PW2_RoofTrim", new Vector3(-135f, 14.3f, 12f), new Vector3(59f, 1.0f, 45f), trimDark);
            Box(g, "PW2_WinBand", new Vector3(-135f, 11.2f, 12f), new Vector3(58.4f, 1.8f, 44.4f), winDark);

            // Crane operator cabs & cross-braces
            for (int i = 0; i < 3; i++)
            {
                float cz = -85f + i * 95f;
                Box(g, $"CraneCab_{i}", new Vector3(145f, 34.5f, cz + 4.0f), new Vector3(6.5f, 5.0f, 5.0f), winLit);
                Box(g, $"CraneBrace_{i}", new Vector3(145f, 20f, cz), new Vector3(16f, 2.2f, 2.8f), yellow);
                Cyl(g, $"CraneBeacon_{i}", new Vector3(177f, 40.5f, cz), 1.4f, 1.4f, red);
            }

            // Cargo ship bridge windows & smokestack
            Box(g, "ShipBridgeWin", new Vector3(156f, 16.5f, 148f), new Vector3(18.6f, 2.6f, 18.6f), winDark);
            Cyl(g, "ShipFunnel", new Vector3(152f, 22f, 148f), 3.4f, 7.0f, red);

            // Pier floodlight towers
            for (int i = 0; i < 2; i++)
            {
                Vector3 lp = new Vector3(65f + i * 110f, 0f, -72f);
                Cyl(g, $"PortLightPole_{i}", lp + new Vector3(0f, 13f, 0f), 0.7f, 26f, trimDark);
                Box(g, $"PortLightHead_{i}", lp + new Vector3(0f, 26.2f, 0f), new Vector3(5.5f, 1.6f, 2.5f), lamp);
            }
        }

        private static void BuildBeachDetails(Transform parent, Material cream, Material red, Material teal, Material woodDark, Material lamp)
        {
            Transform g = Group(parent, "Details_Beach", new Vector3(835f, 0.35f, -95f));
            // Kiosk awnings & counters
            Box(g, "Kiosk1_Awning", new Vector3(-9.5f, 4.3f, 120f), new Vector3(4.5f, 0.45f, 17f), red);
            Box(g, "Kiosk1_Roof", new Vector3(-16f, 4.8f, 120f), new Vector3(10.8f, 0.6f, 16.8f), teal);
            Box(g, "Kiosk2_Awning", new Vector3(-9.5f, 4.3f, -110f), new Vector3(4.5f, 0.45f, 17f), teal);
            Box(g, "Kiosk2_Roof", new Vector3(-16f, 4.8f, -110f), new Vector3(10.8f, 0.6f, 16.8f), red);

            // Coastal Lifeguard Tower overlooking the ocean
            Box(g, "LifeguardStilts", new Vector3(16f, 3.2f, 4f), new Vector3(6.5f, 6.4f, 6.5f), woodDark);
            Box(g, "LifeguardCabin", new Vector3(16f, 8.2f, 4f), new Vector3(7.6f, 4.2f, 7.6f), cream);
            Box(g, "LifeguardRoof", new Vector3(16f, 10.6f, 4f), new Vector3(9.4f, 0.8f, 9.4f), red);

            // Beach umbrella wooden poles beneath the colorful canopies
            for (int i = 0; i < 10; i++)
            {
                float z = -220f + i * 48f;
                float x = 18f + (i % 2) * 14f;
                Cyl(g, $"UmbrellaPole_{i}", new Vector3(x, 1.6f, z), 0.32f, 3.2f, woodDark);
            }

            // Thin pale shoreline foam strip along the sandy water edge
            Box(g, "ShoreFoam", new Vector3(64f, 0.08f, 0f), new Vector3(5.5f, 0.14f, 635f), cream);

            // Warm pier lamp posts running out into the ocean
            for (int i = 0; i < 4; i++)
            {
                float px = 58f + i * 32f;
                Cyl(g, $"PierLampPost_{i}", new Vector3(px, 4.4f, 41.2f), 0.32f, 6.4f, woodDark);
                Box(g, $"PierLampGlow_{i}", new Vector3(px, 7.8f, 41.2f), new Vector3(1.4f, 1.0f, 1.4f), lamp);
            }
        }

        private static void BuildHospitalDetails(Transform parent, Material winDark, Material winLit, Material cream, Material red, Material teal, Material lamp)
        {
            Transform g = Group(parent, "Details_Hospital", new Vector3(205f, 0.35f, -550f));
            // Multi-story glass window bands on main & side wings
            for (int f = 0; f < 3; f++)
            {
                float fy = 5.5f + f * 5.2f;
                Material wm = f == 1 ? winLit : winDark;
                Box(g, $"MainWin_{f}", new Vector3(0f, fy, 0f), new Vector3(120.6f, 2.2f, 68.6f), wm);
                if (f < 2)
                {
                    Box(g, $"EastWin_{f}", new Vector3(72f, fy, -22f), new Vector3(44.6f, 2.1f, 74.6f), wm);
                    Box(g, $"WestWin_{f}", new Vector3(-72f, fy, -22f), new Vector3(44.6f, 2.1f, 74.6f), wm);
                }
            }

            // Bold emergency cross emblem atop ambulance canopy
            Box(g, "CrossBg", new Vector3(0f, 6.2f, 56.5f), new Vector3(9.5f, 3.8f, 0.8f), cream);
            Box(g, "CrossV", new Vector3(0f, 6.2f, 57.0f), new Vector3(1.2f, 2.8f, 0.4f), red);
            Box(g, "CrossH", new Vector3(0f, 6.2f, 57.0f), new Vector3(2.8f, 1.2f, 0.4f), red);

            // Courtyard entrance lamp posts
            for (int s = -1; s <= 1; s += 2)
            {
                Cyl(g, $"HospLampPole_{s}", new Vector3(s * 24f, 5f, 62f), 0.38f, 10f, teal);
                Box(g, $"HospLampGlow_{s}", new Vector3(s * 24f, 10.2f, 62f), new Vector3(1.8f, 1.2f, 1.8f), lamp);
            }
        }

        private static void BuildAirportDetails(Transform parent, Material winDark, Material winLit, Material trimDark, Material cream, Material yellow, Material lamp)
        {
            Transform g = Group(parent, "Details_Airport", new Vector3(-710f, 0.35f, -435f));
            g.localRotation = Quaternion.Euler(0f, 15f, 0f);

            // Panoramic terminal curtain glass & jet bridges to both parked airliners
            Box(g, "TermGlass", new Vector3(-10f, 7.2f, 63.6f), new Vector3(174f, 7.5f, 0.8f), winDark);
            Box(g, "TermLitBand", new Vector3(-10f, 11.4f, 82f), new Vector3(190.6f, 2.2f, 36.6f), winLit);
            Box(g, "JetBridge_1", new Vector3(-68f, 5.2f, 50f), new Vector3(5.5f, 4.2f, 30f), cream);
            Box(g, "JetBridge_2", new Vector3(45f, 5.2f, 50f), new Vector3(5.5f, 4.2f, 30f), cream);

            // ATC glass observation cab ring
            Box(g, "TowerGlass", new Vector3(115f, 38.2f, 82f), new Vector3(22.6f, 3.6f, 22.6f), winLit);
            Box(g, "TowerAntenna", new Vector3(115f, 46.5f, 82f), new Vector3(0.9f, 10f, 0.9f), trimDark);

            // Runway edge approach lights
            for (int i = -6; i <= 6; i++)
            {
                Box(g, $"RwLightN_{i}", new Vector3(i * 40f, 0.7f, -12.5f), new Vector3(1.6f, 0.9f, 1.6f), lamp);
                Box(g, $"RwLightS_{i}", new Vector3(i * 40f, 0.7f, -57.5f), new Vector3(1.6f, 0.9f, 1.6f), yellow);
            }
        }

        private static void BuildResidentialDetails(Transform parent, Material winLit, Material trimDark, Material hedge, Material lamp)
        {
            Transform g = Group(parent, "Details_Residential", new Vector3(-745f, 0.35f, -5f));
            float[] xs = { -185f, -148f, -68f, -26f, 26f, 62f, 145f, 188f };
            float[] zs = { -122f, -62f, 62f, 122f };
            int idx = 0;
            for (int r = 0; r < zs.Length; r++)
            {
                for (int c = 0; c < xs.Length; c++)
                {
                    if (r == 1 && (c == 3 || c == 4)) continue;
                    Vector3 pos = new Vector3(xs[c], 0f, zs[r]);
                    // Warm lit window wrap & neat front garden hedge
                    Box(g, $"HWin_{idx}", pos + new Vector3(0f, 4.8f, 0f), new Vector3(22.5f, 2.0f, 14.5f), winLit);
                    Box(g, $"HHedge_{idx}", pos + new Vector3(0f, 0.9f, zs[r] > 0f ? -12.5f : 12.5f), new Vector3(18f, 1.8f, 2.4f), hedge);
                    idx++;
                }
            }
            // Neighborhood intersection streetlamps
            for (int s = -1; s <= 1; s += 2)
            {
                Cyl(g, $"ResPole_{s}", new Vector3(s * 110f, 4.5f, 10f), 0.32f, 9f, trimDark);
                Box(g, $"ResLamp_{s}", new Vector3(s * 110f, 9.2f, 10f), new Vector3(1.5f, 1.0f, 1.5f), lamp);
            }
        }

        private static void BuildOldAshfallDetails(Transform parent, Material winDark, Material winLit, Material cream, Material trimDark, Material red, Material teal, Material lamp)
        {
            Transform g = Group(parent, "Details_OldAshfall", new Vector3(-355f, 0.35f, 165f));
            Vector3[] offsets =
            {
                new Vector3(-84f, 0f,  74f), new Vector3(0f, 0f,  78f), new Vector3(84f, 0f,  74f),
                new Vector3(-84f, 0f, -74f), new Vector3(0f, 0f, -78f), new Vector3(84f, 0f, -74f),
            };
            for (int i = 0; i < offsets.Length; i++)
            {
                float h = 11f + (i % 3) * 3.5f;
                Box(g, $"OldCornice_{i}", offsets[i] + new Vector3(0f, h - 0.5f, 0f), new Vector3(45.2f, 1.1f, 39.2f), cream);
                Box(g, $"OldWin_{i}", offsets[i] + new Vector3(0f, h * 0.56f, 0f), new Vector3(44.5f, 2.2f, 38.5f), i % 2 == 0 ? winLit : winDark);
                Material aw = i % 2 == 0 ? red : teal;
                float side = offsets[i].z > 0f ? -1f : 1f;
                Box(g, $"OldAwning_{i}", offsets[i] + new Vector3(0f, 4.0f, side * 20.5f), new Vector3(28f, 0.7f, 4.0f), aw);
            }
            // Historic plaza monument obelisk on north edge of square (clear of central E-W road!)
            Box(g, "OldMonumentBase", new Vector3(0f, 1.4f, 21f), new Vector3(9.5f, 2.8f, 9.5f), cream);
            Box(g, "OldMonumentSpire", new Vector3(0f, 7.5f, 21f), new Vector3(3.2f, 10.5f, 3.2f), trimDark);
            Box(g, "OldMonumentCap", new Vector3(0f, 13.0f, 21f), new Vector3(1.8f, 1.2f, 1.8f), lamp);
        }

        private static void BuildEstateDetails(Transform parent, Material winLit, Material cream, Material trimDark, Material hedge, Material lamp, Collider hillCol)
        {
            float elev = 52.35f;
            if (hillCol != null && hillCol.Raycast(new Ray(new Vector3(-495f, 120f, 500f), Vector3.down), out RaycastHit hit, 180f))
            {
                elev = Mathf.Max(elev, hit.point.y);
            }

            Transform g = Group(parent, "Details_KrishEstate", new Vector3(-495f, elev, 500f));
            // Mansion lit window strips + grand front portico columns
            Box(g, "MansionWinBand", new Vector3(0f, 10.5f, 22f), new Vector3(68.6f, 2.8f, 34.6f), winLit);
            for (int i = -2; i <= 2; i++)
            {
                Cyl(g, $"PorticoCol_{i}", new Vector3(i * 6.5f, 5.5f, 1.5f), 0.9f, 11f, cream);
            }
            Box(g, "PorticoRoof", new Vector3(0f, 11.4f, 1.5f), new Vector3(30f, 1.4f, 8.5f), trimDark);

            // Trimmed boxwood hedge rows flanking the reflecting pool & driveway lanterns
            Box(g, "Hedge_W", new Vector3(-28f, 1.8f, -24f), new Vector3(3.5f, 3.6f, 24f), hedge);
            Box(g, "Hedge_E", new Vector3(28f, 1.8f, -24f), new Vector3(3.5f, 3.6f, 24f), hedge);
            for (int s = -1; s <= 1; s += 2)
            {
                Cyl(g, $"EstateLantern_{s}", new Vector3(s * 24f, 3.5f, -44f), 0.4f, 7f, trimDark);
                Box(g, $"EstateGlow_{s}", new Vector3(s * 24f, 7.2f, -44f), new Vector3(1.6f, 1.2f, 1.6f), lamp);
            }
        }

        private static Transform Group(Transform parent, string name, Vector3 pos)
        {
            GameObject go = new GameObject(name);
            go.transform.SetParent(parent, false);
            go.transform.localPosition = pos;
            return go.transform;
        }

        private static GameObject Box(Transform parent, string name, Vector3 pos, Vector3 scale, Material mat)
        {
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Cube);
            go.name = name;
            go.transform.SetParent(parent, false);
            go.transform.localPosition = pos;
            go.transform.localScale = scale;
            go.GetComponent<MeshRenderer>().sharedMaterial = mat;
            Object.DestroyImmediate(go.GetComponent<Collider>());
            go.isStatic = true;
            return go;
        }

        private static GameObject Cyl(Transform parent, string name, Vector3 pos, float r, float h, Material mat)
        {
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Cylinder);
            go.name = name;
            go.transform.SetParent(parent, false);
            go.transform.localPosition = pos;
            go.transform.localScale = new Vector3(r * 2f, h * 0.5f, r * 2f);
            go.GetComponent<MeshRenderer>().sharedMaterial = mat;
            Object.DestroyImmediate(go.GetComponent<Collider>());
            go.isStatic = true;
            return go;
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

        private static Material MakeLit(string name, Color c, float smooth)
        {
            Shader s = GraphicsSettings.currentRenderPipeline != null
                ? Shader.Find("Universal Render Pipeline/Lit") ?? Shader.Find("Standard")
                : Shader.Find("Standard");
            Material m = new Material(s) { name = $"Mat_{name}", enableInstancing = true };
            if (m.HasProperty("_BaseColor")) m.SetColor("_BaseColor", c);
            if (m.HasProperty("_Color")) m.SetColor("_Color", c);
            if (m.HasProperty("_Smoothness")) m.SetFloat("_Smoothness", smooth);
            AssetDatabase.CreateAsset(m, $"{GeneratedFolder}/Mat_{name}.mat");
            return m;
        }

        private static Material MakeUnlit(string name, Color c)
        {
            Shader s = GraphicsSettings.currentRenderPipeline != null
                ? Shader.Find("Universal Render Pipeline/Unlit") ?? Shader.Find("Unlit/Color")
                : Shader.Find("Unlit/Color");
            Material m = new Material(s) { name = $"Mat_{name}" };
            if (m.HasProperty("_BaseColor")) m.SetColor("_BaseColor", c);
            if (m.HasProperty("_Color")) m.SetColor("_Color", c);
            AssetDatabase.CreateAsset(m, $"{GeneratedFolder}/Mat_{name}.mat");
            return m;
        }

        private static void RemoveExistingRoots(Scene scene)
        {
            GameObject[] roots = scene.GetRootGameObjects();
            for (int i = roots.Length - 1; i >= 0; i--)
            {
                if (roots[i].name == RootObjectName) Object.DestroyImmediate(roots[i]);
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
