using Ashfall.CameraRig;
using Ashfall.Data;
using Ashfall.Player;
using Ashfall.Vehicles;
using UnityEngine;
#if ENABLE_INPUT_SYSTEM
using UnityEngine.InputSystem;
#endif

namespace Ashfall.UI
{
    /// <summary>
    /// Minimal zero-asset readout for Milestone 2 scale and traversal checks.
    /// Draws a player marker dot when the M top-down map is active.
    /// Toggle visibility with H, reset distance timer with R.
    /// </summary>
    public class ScaleCheckHud : MonoBehaviour
    {
        [SerializeField] private ArjunMovementController player;
        [SerializeField] private CityLayoutConfig cityConfig;
        [SerializeField] private HighAngledFollowCamera followCamera;
        [SerializeField] private PlayerVehicleInteraction vehicleInteraction;

        public void SetVehicleInteraction(PlayerVehicleInteraction interaction)
        {
            vehicleInteraction = interaction;
        }

        private Vector3 _originPosition;
        private float _elapsedSeconds;
        private bool _visible = true;
        private GUIStyle _boxStyle;
        private GUIStyle _labelStyle;
        private GUIStyle _markerLabelStyle;
        private Texture2D _markerOuterTex;
        private Texture2D _markerInnerTex;

        public void Configure(
            ArjunMovementController controller,
            CityLayoutConfig layoutConfig,
            HighAngledFollowCamera cameraRig)
        {
            player = controller;
            cityConfig = layoutConfig;
            followCamera = cameraRig;
            ResetMarker();
        }

        private void Start()
        {
            ResetMarker();
        }

        private void Update()
        {
            _elapsedSeconds += Time.deltaTime;

            if (WasKeyPressed(KeyCode.H))
            {
                _visible = !_visible;
            }

            if (WasKeyPressed(KeyCode.R))
            {
                ResetMarker();
            }
        }

        private void OnGUI()
        {
            if (player == null)
            {
                return;
            }

            EnsureStyles();

            Transform focus = vehicleInteraction != null ? vehicleInteraction.ActiveFocusTransform : player.transform;
            if (followCamera != null && followCamera.ShowingMap && followCamera.MapCamera != null)
            {
                DrawMapPlayerMarker(followCamera.MapCamera, focus.position);
            }

            if (!_visible)
            {
                return;
            }

            Vector3 pos = focus.position;
            float distFromOrigin = Vector2.Distance(
                new Vector2(pos.x, pos.z),
                new Vector2(_originPosition.x, _originPosition.z)
            );
            string district = GetDistrictLabel(pos);
            string viewTag = (followCamera != null && followCamera.ShowingMap) ? "MAP (M to resume)" : "FOLLOW (M for map)";
            VehicleController activeVeh = vehicleInteraction != null ? vehicleInteraction.ActiveVehicle : null;
            VehicleController nearbyVeh = vehicleInteraction != null ? vehicleInteraction.NearbyVehicle : null;

            string text;
            float boxH = 136f;
            if (activeVeh != null)
            {
                float spd = activeVeh.CurrentSpeed;
                string vName = activeVeh.Config != null ? activeVeh.Config.displayName : "Vehicle";
                text =
                    $"ASHFALL - DRIVING ({viewTag})\n" +
                    $"Vehicle: {vName}\n" +
                    $"Area: {district}\n" +
                    $"Pos: ({pos.x:F0}, {pos.z:F0})  Elev: {pos.y:F1} m\n" +
                    $"Speed: {spd:F1} m/s ({spd * 3.6f:F0} km/h)\n" +
                    $"WASD/Arrows: Drive  Space: Brake\n" +
                    $"E: Exit  Scroll: Zoom  M: Map  H: Hide";
            }
            else
            {
                string interactLine = nearbyVeh != null && nearbyVeh.Config != null
                    ? $"\n[E] Drive {nearbyVeh.Config.displayName}"
                    : "";
                if (!string.IsNullOrEmpty(interactLine)) boxH = 152f;

                text =
                    $"ASHFALL - SCALE CHECK ({viewTag})\n" +
                    $"Area: {district}\n" +
                    $"Pos: ({pos.x:F0}, {pos.z:F0})  Elev: {pos.y:F1} m\n" +
                    $"Speed: {player.CurrentSpeed:F1} m/s\n" +
                    $"From marker: {distFromOrigin:F0} m ({_elapsedSeconds:F1} s)\n" +
                    $"WASD/Arrows: Walk  Shift: Sprint\n" +
                    $"Scroll: Zoom  M: Map  R: Reset  H: Hide" +
                    interactLine;
            }

            GUI.Box(new Rect(14f, 14f, 325f, boxH), GUIContent.none, _boxStyle);
            GUI.Label(new Rect(24f, 22f, 305f, boxH - 16f), text, _labelStyle);
        }

        private void DrawMapPlayerMarker(Camera mapCam, Vector3 worldPos)
        {
            Vector3 screen = mapCam.WorldToScreenPoint(worldPos);
            if (screen.z <= 0f)
            {
                return;
            }

            float guiX = screen.x;
            float guiY = Screen.height - screen.y;

            GUI.DrawTexture(new Rect(guiX - 9f, guiY - 9f, 18f, 18f), _markerOuterTex);
            GUI.DrawTexture(new Rect(guiX - 6f, guiY - 6f, 12f, 12f), _markerInnerTex);
            GUI.Label(new Rect(guiX - 28f, guiY - 26f, 56f, 18f), "ARJUN", _markerLabelStyle);
        }

        private void ResetMarker()
        {
            if (player != null)
            {
                _originPosition = player.transform.position;
            }

            _elapsedSeconds = 0f;
        }

        private string GetDistrictLabel(Vector3 pos)
        {
            if (cityConfig == null || cityConfig.districts == null || cityConfig.districts.Length == 0)
            {
                return "Unknown";
            }

            string nearestName = "Open Ground";
            float nearestDist = float.MaxValue;

            for (int i = 0; i < cityConfig.districts.Length; i++)
            {
                DistrictSpec spec = cityConfig.districts[i];
                Vector2 delta = new Vector2(pos.x - spec.centerXZ.x, pos.z - spec.centerXZ.y);

                float rad = spec.rotationY * Mathf.Deg2Rad;
                float cos = Mathf.Cos(rad);
                float sin = Mathf.Sin(rad);
                // Inverse Y-rotation into district local XZ.
                float lx = delta.x * cos - delta.y * sin;
                float lz = delta.x * sin + delta.y * cos;

                if (Mathf.Abs(lx) <= spec.sizeXZ.x * 0.5f && Mathf.Abs(lz) <= spec.sizeXZ.y * 0.5f)
                {
                    return spec.displayName;
                }

                float d = delta.magnitude;
                if (d < nearestDist)
                {
                    nearestDist = d;
                    nearestName = $"Between (near {spec.displayName})";
                }
            }

            return nearestName;
        }

        private void EnsureStyles()
        {
            if (_boxStyle != null)
            {
                return;
            }

            Texture2D bg = new Texture2D(1, 1);
            bg.SetPixel(0, 0, new Color(0.08f, 0.10f, 0.13f, 0.80f));
            bg.Apply();

            _boxStyle = new GUIStyle(GUI.skin.box);
            _boxStyle.normal.background = bg;

            _labelStyle = new GUIStyle(GUI.skin.label)
            {
                fontSize = 12,
                fontStyle = FontStyle.Normal
            };
            _labelStyle.normal.textColor = new Color(0.95f, 0.96f, 0.98f, 1f);

            _markerLabelStyle = new GUIStyle(GUI.skin.label)
            {
                fontSize = 11,
                fontStyle = FontStyle.Bold,
                alignment = TextAnchor.MiddleCenter
            };
            _markerLabelStyle.normal.textColor = Color.white;

            _markerOuterTex = MakeSolidTexture(Color.white);
            _markerInnerTex = MakeSolidTexture(new Color32(235, 76, 52, 255));
        }

        private static Texture2D MakeSolidTexture(Color color)
        {
            Texture2D tex = new Texture2D(1, 1);
            tex.SetPixel(0, 0, color);
            tex.Apply();
            return tex;
        }

        private static bool WasKeyPressed(KeyCode key)
        {
#if ENABLE_INPUT_SYSTEM
            Keyboard kb = Keyboard.current;
            if (kb == null)
            {
                return false;
            }

            if (key == KeyCode.H) return kb.hKey.wasPressedThisFrame;
            if (key == KeyCode.R) return kb.rKey.wasPressedThisFrame;
            return false;
#else
            return Input.GetKeyDown(key);
#endif
        }
    }
}
