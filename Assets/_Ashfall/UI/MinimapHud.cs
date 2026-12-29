using Ashfall.CameraRig;
using Ashfall.Chapter1;
using Ashfall.Data;
using Ashfall.Player;
using Ashfall.Traffic;
using Ashfall.Vehicles;
using UnityEngine;
#if ENABLE_INPUT_SYSTEM
using UnityEngine.InputSystem;
#endif

namespace Ashfall.UI
{
    /// <summary>
    /// Compact original bottom-left corner radar minimap drawn entirely in IMGUI with zero
    /// extra GPU camera pass (ideal for WebGL). Shows districts, roads, coastline, Downtown
    /// roundabout, live player heading arrow, vehicles, traffic blips, and active Ch1 route pin.
    /// </summary>
    public class MinimapHud : MonoBehaviour
    {
        [SerializeField] private ArjunMovementController player;
        [SerializeField] private PlayerVehicleInteraction vehicleInteraction;
        [SerializeField] private HighAngledFollowCamera followCamera;
        [SerializeField] private CityLayoutConfig cityConfig;
        [SerializeField] private CityMapConfig mapConfig;
        [SerializeField] private DowntownRoadsConfig roadsConfig;
        [SerializeField] private Chapter1Manager chapter1;
        [SerializeField] private Vector3 objectiveWorldPos = new Vector3(174.5f, 0.5f, 10.2f);
        [SerializeField] private string objectiveLabel = "Cafe (Ch 1)";

        [Header("Radar Layout")]
        [SerializeField] private float radarSize = 164f;
        [SerializeField] private float radarMargin = 14f;
        [SerializeField] private float footViewRadiusMeters = 195f;
        [SerializeField] private float driveViewRadiusMeters = 330f;

        private bool _visible = true;
        private VehicleController[] _vehicles;
        private AmbientTrafficCar[] _trafficCars;
        private Texture2D _whiteTex;
        private Texture2D _bgTex;
        private Texture2D _borderTex;
        private Texture2D _roadTex;
        private Texture2D _seaTex;
        private Texture2D _sandTex;
        private Texture2D _routeTex;
        private Texture2D _playerTex;
        private Texture2D _objTex;
        private Texture2D _trafficTex;
        private GUIStyle _headerStyle;
        private GUIStyle _footStyle;

        public void Configure(
            ArjunMovementController arjun,
            PlayerVehicleInteraction vehInteraction,
            HighAngledFollowCamera cam,
            CityLayoutConfig layout,
            CityMapConfig cityMap,
            DowntownRoadsConfig roads,
            Chapter1Manager ch1)
        {
            player = arjun;
            vehicleInteraction = vehInteraction;
            followCamera = cam;
            cityConfig = layout;
            mapConfig = cityMap;
            roadsConfig = roads;
            chapter1 = ch1;
        }

        private void Start()
        {
            _vehicles = FindObjectsByType<VehicleController>(FindObjectsSortMode.None);
            _trafficCars = FindObjectsByType<AmbientTrafficCar>(FindObjectsSortMode.None);
        }

        private void Update()
        {
            if (WasHidePressed())
            {
                _visible = !_visible;
            }
        }

        private void OnGUI()
        {
            if (!_visible || player == null)
            {
                return;
            }

            if (followCamera != null && followCamera.ShowingMap)
            {
                return;
            }

            EnsureTextures();

            Transform focus = vehicleInteraction != null ? vehicleInteraction.ActiveFocusTransform : player.transform;
            bool driving = vehicleInteraction != null && vehicleInteraction.ActiveVehicle != null;
            float viewRadius = driving ? driveViewRadiusMeters : footViewRadiusMeters;

            Rect outer = new Rect(radarMargin, Screen.height - radarSize - radarMargin - 20f, radarSize, radarSize);
            Rect inner = new Rect(outer.x + 3f, outer.y + 3f, outer.width - 6f, outer.height - 6f);
            Vector2 center = new Vector2(inner.x + inner.width * 0.5f, inner.y + inner.height * 0.5f);
            float scale = (inner.width * 0.5f) / viewRadius;

            // Background frame
            GUI.DrawTexture(outer, _borderTex);
            GUI.DrawTexture(inner, _bgTex);

            GUI.BeginGroup(inner);
            Vector2 localCenter = new Vector2(inner.width * 0.5f, inner.height * 0.5f);
            Vector3 pPos = focus.position;

            // 1. District blocks
            if (cityConfig != null && cityConfig.districts != null)
            {
                Color prev = GUI.color;
                for (int i = 0; i < cityConfig.districts.Length; i++)
                {
                    DistrictSpec d = cityConfig.districts[i];
                    Vector2 mp = WorldToRadar(new Vector2(d.centerXZ.x, d.centerXZ.y), pPos, localCenter, scale);
                    float w = d.sizeXZ.x * scale;
                    float h = d.sizeXZ.y * scale;
                    if (mp.x + w < -20f || mp.x - w > inner.width + 20f || mp.y + h < -20f || mp.y - h > inner.height + 20f)
                    {
                        continue;
                    }

                    GUI.color = new Color(d.color.r, d.color.g, d.color.b, 0.42f);
                    GUI.DrawTexture(new Rect(mp.x - w * 0.5f, mp.y - h * 0.5f, w, h), _whiteTex);
                }
                GUI.color = prev;
            }

            // 2. Eastern coastline hint
            if (cityConfig != null && cityConfig.coastlinePoints != null && cityConfig.coastlinePoints.Length > 1)
            {
                for (int i = 0; i < cityConfig.coastlinePoints.Length - 1; i++)
                {
                    Vector2 a = WorldToRadar(cityConfig.coastlinePoints[i], pPos, localCenter, scale);
                    Vector2 b = WorldToRadar(cityConfig.coastlinePoints[i + 1], pPos, localCenter, scale);
                    DrawLine(a, b, 3.0f, _sandTex);
                    DrawLine(a + new Vector2(5f, 0f), b + new Vector2(5f, 0f), 8.0f, _seaTex);
                }
            }

            // 3. Connecting city roads
            if (mapConfig != null && mapConfig.roads != null)
            {
                for (int r = 0; r < mapConfig.roads.Length; r++)
                {
                    Vector2[] pts = mapConfig.roads[r].pointsXZ;
                    if (pts == null || pts.Length < 2) continue;
                    float lineW = Mathf.Max(2f, mapConfig.roads[r].width * scale * 0.85f);
                    for (int i = 0; i < pts.Length - 1; i++)
                    {
                        Vector2 a = WorldToRadar(pts[i], pPos, localCenter, scale);
                        Vector2 b = WorldToRadar(pts[i + 1], pPos, localCenter, scale);
                        DrawLine(a, b, lineW, _roadTex);
                    }
                }
            }

            // 4. Downtown avenues & roundabout
            if (roadsConfig != null)
            {
                Vector2 pc = roadsConfig.plazaCenterXZ;
                float hx = roadsConfig.downtownHalfExtentsXZ.x;
                float hy = roadsConfig.downtownHalfExtentsXZ.y;
                float aw = Mathf.Max(2.5f, roadsConfig.mainAvenueWidth * scale);
                float sw = Mathf.Max(1.8f, roadsConfig.secondaryStreetWidth * scale);

                DrawLine(WorldToRadar(pc + new Vector2(-hx, 0f), pPos, localCenter, scale),
                         WorldToRadar(pc + new Vector2(hx, 0f), pPos, localCenter, scale), aw, _roadTex);
                DrawLine(WorldToRadar(pc + new Vector2(0f, -hy), pPos, localCenter, scale),
                         WorldToRadar(pc + new Vector2(0f, hy), pPos, localCenter, scale), aw, _roadTex);

                float ox = roadsConfig.eastWestCrossOffsetX;
                float oz = roadsConfig.northSouthCrossOffsetZ;
                DrawLine(WorldToRadar(pc + new Vector2(-hx, oz), pPos, localCenter, scale),
                         WorldToRadar(pc + new Vector2(hx, oz), pPos, localCenter, scale), sw, _roadTex);
                DrawLine(WorldToRadar(pc + new Vector2(-hx, -oz), pPos, localCenter, scale),
                         WorldToRadar(pc + new Vector2(hx, -oz), pPos, localCenter, scale), sw, _roadTex);
                DrawLine(WorldToRadar(pc + new Vector2(ox, -hy), pPos, localCenter, scale),
                         WorldToRadar(pc + new Vector2(ox, hy), pPos, localCenter, scale), sw, _roadTex);
                DrawLine(WorldToRadar(pc + new Vector2(-ox, -hy), pPos, localCenter, scale),
                         WorldToRadar(pc + new Vector2(-ox, hy), pPos, localCenter, scale), sw, _roadTex);

                // Roundabout ring segments
                float rr = (roadsConfig.islandApronRadius + roadsConfig.roundaboutOuterRadius) * 0.5f;
                const int segs = 16;
                for (int i = 0; i < segs; i++)
                {
                    float a0 = (i / (float)segs) * Mathf.PI * 2f;
                    float a1 = ((i + 1) / (float)segs) * Mathf.PI * 2f;
                    Vector2 rp0 = pc + new Vector2(Mathf.Cos(a0), Mathf.Sin(a0)) * rr;
                    Vector2 rp1 = pc + new Vector2(Mathf.Cos(a1), Mathf.Sin(a1)) * rr;
                    DrawLine(WorldToRadar(rp0, pPos, localCenter, scale),
                             WorldToRadar(rp1, pPos, localCenter, scale), aw * 0.85f, _roadTex);
                }
            }

            // 5. Active objective route line + pulsing pin (when Chapter 1 unsolved)
            bool showObj = chapter1 == null || chapter1.State == null || !chapter1.State.IsSolved;
            float objDist = Vector2.Distance(new Vector2(pPos.x, pPos.z), new Vector2(objectiveWorldPos.x, objectiveWorldPos.z));
            if (showObj)
            {
                Vector2 objPt = WorldToRadar(new Vector2(objectiveWorldPos.x, objectiveWorldPos.z), pPos, localCenter, scale);
                // Simple L-shaped street-aligned routing line toward objective
                Vector2 elbow = new Vector2(localCenter.x, objPt.y);
                DrawLine(localCenter, elbow, 2.2f, _routeTex);
                DrawLine(elbow, objPt, 2.2f, _routeTex);

                // Clamp pin to radar rim so direction is always readable even from across the city
                Vector2 clamped = new Vector2(
                    Mathf.Clamp(objPt.x, 8f, inner.width - 8f),
                    Mathf.Clamp(objPt.y, 8f, inner.height - 8f));
                float pulse = 7f + Mathf.Sin(Time.unscaledTime * 5f) * 1.5f;
                GUI.DrawTexture(new Rect(clamped.x - pulse * 0.5f, clamped.y - pulse * 0.5f, pulse, pulse), _objTex);
            }

            // 6. Ambient traffic blips & parked vehicles
            if (_trafficCars != null)
            {
                for (int i = 0; i < _trafficCars.Length; i++)
                {
                    if (_trafficCars[i] == null) continue;
                    Vector3 tp = _trafficCars[i].transform.position;
                    Vector2 mp = WorldToRadar(new Vector2(tp.x, tp.z), pPos, localCenter, scale);
                    if (mp.x > 0 && mp.x < inner.width && mp.y > 0 && mp.y < inner.height)
                    {
                        GUI.DrawTexture(new Rect(mp.x - 2f, mp.y - 2f, 4f, 4f), _trafficTex);
                    }
                }
            }

            if (_vehicles != null)
            {
                for (int i = 0; i < _vehicles.Length; i++)
                {
                    if (_vehicles[i] == null || _vehicles[i].IsOccupied) continue;
                    Vector3 vp = _vehicles[i].transform.position;
                    Vector2 mp = WorldToRadar(new Vector2(vp.x, vp.z), pPos, localCenter, scale);
                    if (mp.x > 2 && mp.x < inner.width - 2 && mp.y > 2 && mp.y < inner.height - 2)
                    {
                        GUI.DrawTexture(new Rect(mp.x - 3f, mp.y - 3f, 6f, 6f), _whiteTex);
                    }
                }
            }

            // 7. Player directional chevron at center
            Matrix4x4 prevMat = GUI.matrix;
            float yaw = focus.eulerAngles.y;
            GUIUtility.RotateAroundPivot(yaw, localCenter);
            GUI.DrawTexture(new Rect(localCenter.x - 4.5f, localCenter.y - 6.5f, 9f, 11f), _playerTex);
            GUI.DrawTexture(new Rect(localCenter.x - 2f, localCenter.y - 9f, 4f, 4f), _whiteTex);
            GUI.matrix = prevMat;

            // North indicator
            GUI.Label(new Rect(inner.width * 0.5f - 8f, 2f, 16f, 14f), "N", _headerStyle);
            GUI.EndGroup();

            // Compact caption bar right under radar
            string foot = showObj ? $"{objectiveLabel} - {objDist:F0} m" : "Ashfall Radar  [M] Map";
            GUI.Box(new Rect(outer.x, outer.yMax + 2f, outer.width, 18f), foot, _footStyle);
        }

        private static Vector2 WorldToRadar(Vector2 worldXZ, Vector3 playerPos, Vector2 radarCenter, float scale)
        {
            float dx = (worldXZ.x - playerPos.x) * scale;
            float dz = (worldXZ.y - playerPos.z) * scale;
            // +Z is north (up on screen -> negative GUI Y)
            return new Vector2(radarCenter.x + dx, radarCenter.y - dz);
        }

        private static void DrawLine(Vector2 a, Vector2 b, float width, Texture2D tex)
        {
            Vector2 d = b - a;
            float len = d.magnitude;
            if (len < 0.5f) return;
            float angle = Mathf.Atan2(d.y, d.x) * Mathf.Rad2Deg;
            Matrix4x4 prev = GUI.matrix;
            GUIUtility.RotateAroundPivot(angle, a);
            GUI.DrawTexture(new Rect(a.x, a.y - width * 0.5f, len, width), tex);
            GUI.matrix = prev;
        }

        private void EnsureTextures()
        {
            if (_whiteTex != null) return;
            _whiteTex = MakeTex(Color.white);
            _bgTex = MakeTex(new Color32(20, 26, 34, 224));
            _borderTex = MakeTex(new Color32(204, 168, 92, 230));
            _roadTex = MakeTex(new Color32(62, 68, 78, 255));
            _seaTex = MakeTex(new Color32(28, 90, 128, 210));
            _sandTex = MakeTex(new Color32(198, 178, 134, 230));
            _routeTex = MakeTex(new Color32(246, 194, 72, 235));
            _playerTex = MakeTex(new Color32(236, 74, 54, 255));
            _objTex = MakeTex(new Color32(252, 206, 74, 255));
            _trafficTex = MakeTex(new Color32(148, 172, 196, 220));

            _headerStyle = new GUIStyle(GUI.skin.label)
            {
                fontSize = 10,
                fontStyle = FontStyle.Bold,
                alignment = TextAnchor.MiddleCenter
            };
            _headerStyle.normal.textColor = new Color(0.95f, 0.90f, 0.72f, 0.95f);

            _footStyle = new GUIStyle(GUI.skin.box)
            {
                fontSize = 10,
                fontStyle = FontStyle.Bold,
                alignment = TextAnchor.MiddleCenter
            };
            _footStyle.normal.background = MakeTex(new Color32(16, 20, 28, 232));
            _footStyle.normal.textColor = new Color(0.94f, 0.88f, 0.70f, 1f);
        }

        private static Texture2D MakeTex(Color c)
        {
            Texture2D t = new Texture2D(1, 1);
            t.SetPixel(0, 0, c);
            t.Apply();
            return t;
        }

        private static bool WasHidePressed()
        {
#if ENABLE_INPUT_SYSTEM
            Keyboard kb = Keyboard.current;
            return kb != null && kb.hKey.wasPressedThisFrame;
#else
            return Input.GetKeyDown(KeyCode.H);
#endif
        }
    }
}
