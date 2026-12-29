using Ashfall.Data;
using Ashfall.Player;
using UnityEngine;
#if ENABLE_INPUT_SYSTEM
using UnityEngine.InputSystem;
#endif

namespace Ashfall.CameraRig
{
    [RequireComponent(typeof(Camera))]
    public class HighAngledFollowCamera : MonoBehaviour
    {
        [SerializeField] private Transform target;
        [SerializeField] private PlayerMovementConfig config;
        [SerializeField] private Camera mapCamera;

        private Camera _followCamera;
        private ArjunMovementController _targetMovement;
        private float _currentDistance;
        private float _targetDistance;
        private float _savedOutdoorDistance;
        private bool _isInteriorZoom;
        private float _distanceVelocity;
        private Vector3 _smoothedFocus;
        private Vector3 _focusVelocity;
        private bool _showingMap;

        // Driving camera & collision avoidance polish
        private bool _vehicleMode;
        private float _currentPitch;
        private float _pitchVelocity;
        private float _currentYaw;
        private float _yawVelocity;
        private float _currentFov;
        private float _shakeAmount;
        private Rigidbody _targetRigidbody;
        private static readonly RaycastHit[] CamHitBuffer = new RaycastHit[12];

        public bool ShowingMap => _showingMap;
        public bool IsVehicleMode => _vehicleMode;
        public Camera MapCamera => mapCamera;
        public float CurrentDistance => _currentDistance;

        public void AddShake(float intensity)
        {
            _shakeAmount = Mathf.Clamp(_shakeAmount + intensity, 0f, 0.85f);
        }

        public void SetVehicleMode(bool driving, Transform newTarget, float? distanceOverride = null)
        {
            _vehicleMode = driving;
            target = newTarget;
            _targetMovement = target != null ? target.GetComponent<ArjunMovementController>() : null;
            _targetRigidbody = target != null ? target.GetComponent<Rigidbody>() : null;
            if (config != null)
            {
                float desired = distanceOverride ?? (driving ? 22f : config.cameraDistance);
                _targetDistance = Mathf.Clamp(desired, config.cameraMinDistance, config.cameraMaxDistance);
                if (!driving)
                {
                    _savedOutdoorDistance = _targetDistance;
                }
                _isInteriorZoom = false;
            }
            if (driving && target != null)
            {
                _currentYaw = target.eulerAngles.y;
            }
            _yawVelocity = 0f;
            _pitchVelocity = 0f;
            _focusVelocity = Vector3.zero;
        }

        public void Configure(Transform followTarget, PlayerMovementConfig movementConfig, Camera topDownMapCamera)
        {
            target = followTarget;
            config = movementConfig;
            mapCamera = topDownMapCamera;
            Initialize();
            SnapToTarget();
        }

        public void SetFollowTarget(Transform newTarget, float? distanceOverride)
        {
            target = newTarget;
            _targetMovement = target != null ? target.GetComponent<ArjunMovementController>() : null;
            if (config != null)
            {
                float desired = distanceOverride ?? config.cameraDistance;
                _currentDistance = Mathf.Clamp(desired, config.cameraMinDistance, config.cameraMaxDistance);
                _targetDistance = _currentDistance;
                _savedOutdoorDistance = _targetDistance;
                _isInteriorZoom = false;
            }
            _focusVelocity = Vector3.zero;
            _distanceVelocity = 0f;
        }

        public void SetInteriorZoom(bool inside)
        {
            if (config == null || _isInteriorZoom == inside)
            {
                return;
            }

            _isInteriorZoom = inside;
            if (inside)
            {
                _savedOutdoorDistance = _targetDistance;
                _targetDistance = Mathf.Clamp(
                    config.cafeInteriorCameraDistance,
                    config.cameraMinDistance,
                    config.cameraMaxDistance
                );
            }
            else
            {
                _targetDistance = Mathf.Clamp(
                    _savedOutdoorDistance > 0.1f ? _savedOutdoorDistance : config.cameraDistance,
                    config.cameraMinDistance,
                    config.cameraMaxDistance
                );
            }
        }

        private void Awake()
        {
            Initialize();
        }

        private void Start()
        {
            SnapToTarget();
            ApplyActiveCamera();
        }

        private void Update()
        {
            if (ReadMapTogglePressed() && mapCamera != null)
            {
                _showingMap = !_showingMap;
                ApplyActiveCamera();
            }

            if (!_showingMap && config != null)
            {
                float scroll = ReadScrollDelta();
                if (Mathf.Abs(scroll) > 0.01f)
                {
                    _targetDistance = Mathf.Clamp(
                        _targetDistance - Mathf.Sign(scroll) * config.cameraZoomStep,
                        config.cameraMinDistance,
                        config.cameraMaxDistance
                    );
                    if (!_isInteriorZoom)
                    {
                        _savedOutdoorDistance = _targetDistance;
                    }
                }
            }
        }

        private void LateUpdate()
        {
            if (target == null || config == null || _showingMap)
            {
                return;
            }

            float dt = Time.deltaTime;
            _currentDistance = Mathf.SmoothDamp(_currentDistance, _targetDistance, ref _distanceVelocity, 0.24f);

            float targetPitch = _vehicleMode ? 19f : config.cameraPitchDegrees;
            _currentPitch = Mathf.SmoothDamp(_currentPitch, targetPitch, ref _pitchVelocity, 0.26f);

            float targetYaw = _vehicleMode ? target.eulerAngles.y : config.cameraYawDegrees;
            _currentYaw = Mathf.SmoothDampAngle(_currentYaw, targetYaw, ref _yawVelocity, _vehicleMode ? 0.30f : 0.24f);

            float speed = _targetRigidbody != null
                ? new Vector2(_targetRigidbody.linearVelocity.x, _targetRigidbody.linearVelocity.z).magnitude
                : 0f;
            float targetFov = _vehicleMode
                ? Mathf.Lerp(config.cameraFieldOfView + 2f, config.cameraFieldOfView + 11f, Mathf.Clamp01(speed / 24f))
                : config.cameraFieldOfView;
            _currentFov = Mathf.Lerp(_currentFov, targetFov, Mathf.Clamp01(dt * 6f));
            if (_followCamera != null) _followCamera.fieldOfView = _currentFov;

            Vector3 targetFocus = target.position + (_vehicleMode ? new Vector3(0f, 1.55f, 0f) : config.lookTargetOffset);
            _smoothedFocus = Vector3.SmoothDamp(
                _smoothedFocus,
                targetFocus,
                ref _focusVelocity,
                _vehicleMode ? 0.08f : config.cameraFollowSmoothTime
            );

            Vector3 desiredPos = ComputeDesiredPosition(_smoothedFocus);
            Vector3 safePos = ResolveCameraCollision(_smoothedFocus, desiredPos);

            if (_shakeAmount > 0.001f)
            {
                safePos += new Vector3(
                    Mathf.Sin(Time.unscaledTime * 57f),
                    Mathf.Cos(Time.unscaledTime * 63f),
                    0f) * (_shakeAmount * 0.45f);
                _shakeAmount = Mathf.MoveTowards(_shakeAmount, 0f, dt * 3.2f);
            }

            transform.position = safePos;
            transform.LookAt(_smoothedFocus, Vector3.up);
        }

        public void SnapToTarget()
        {
            if (target == null || config == null)
            {
                return;
            }

            _smoothedFocus = target.position + config.lookTargetOffset;
            _focusVelocity = Vector3.zero;
            _currentDistance = _targetDistance;
            _distanceVelocity = 0f;
            _currentPitch = _vehicleMode ? 19f : config.cameraPitchDegrees;
            _currentYaw = _vehicleMode ? target.eulerAngles.y : config.cameraYawDegrees;
            _currentFov = config.cameraFieldOfView;
            if (_followCamera != null) _followCamera.fieldOfView = _currentFov;
            transform.position = ComputeDesiredPosition(_smoothedFocus);
            transform.LookAt(_smoothedFocus, Vector3.up);
        }

        private void Initialize()
        {
            _followCamera = GetComponent<Camera>();
            _targetMovement = target != null ? target.GetComponent<ArjunMovementController>() : null;
            _targetRigidbody = target != null ? target.GetComponent<Rigidbody>() : null;
            if (config != null)
            {
                _currentDistance = Mathf.Clamp(
                    config.cameraDistance,
                    config.cameraMinDistance,
                    config.cameraMaxDistance
                );
                _targetDistance = _currentDistance;
                _savedOutdoorDistance = _targetDistance;
                _currentPitch = config.cameraPitchDegrees;
                _currentYaw = config.cameraYawDegrees;
                _currentFov = config.cameraFieldOfView;
                _followCamera.orthographic = false;
                _followCamera.fieldOfView = config.cameraFieldOfView;
                _followCamera.nearClipPlane = 0.5f;
                _followCamera.farClipPlane = config.cameraFarClip;
            }
        }

        private Vector3 ComputeDesiredPosition(Vector3 focusPoint)
        {
            Quaternion orbit = Quaternion.Euler(_currentPitch, _currentYaw, 0f);
            Vector3 offset = orbit * new Vector3(0f, 0f, -_currentDistance);
            return focusPoint + offset;
        }

        private Vector3 ResolveCameraCollision(Vector3 pivot, Vector3 desiredPos)
        {
            Vector3 toCam = desiredPos - pivot;
            float dist = toCam.magnitude;
            if (dist < 0.25f) return desiredPos;

            int count = Physics.SphereCastNonAlloc(
                pivot,
                0.35f,
                toCam / dist,
                CamHitBuffer,
                dist,
                ~0,
                QueryTriggerInteraction.Ignore);

            float closest = dist;
            for (int i = 0; i < count; i++)
            {
                RaycastHit h = CamHitBuffer[i];
                if (h.collider == null) continue;
                Transform tr = h.collider.transform;
                if (target != null && (tr == target || tr.IsChildOf(target))) continue;
                // Ignore roof slab cutaway or very thin ground/street decals
                if (h.collider.name == "CafeRoof" || h.collider.name == "CafeRoofHVAC") continue;
                if (h.distance < closest && h.distance > 1.2f)
                {
                    closest = h.distance - 0.35f;
                }
            }

            return closest < dist ? pivot + (toCam / dist) * Mathf.Max(2.8f, closest) : desiredPos;
        }

        private void ApplyActiveCamera()
        {
            if (_followCamera == null)
            {
                _followCamera = GetComponent<Camera>();
            }

            _followCamera.enabled = !_showingMap;
            if (mapCamera != null)
            {
                mapCamera.enabled = _showingMap;
            }

            if (_targetMovement != null)
            {
                _targetMovement.SetInputBlocked(_showingMap);
            }
        }

        private static bool ReadMapTogglePressed()
        {
#if ENABLE_INPUT_SYSTEM
            Keyboard kb = Keyboard.current;
            return kb != null && kb.mKey.wasPressedThisFrame;
#else
            return Input.GetKeyDown(KeyCode.M);
#endif
        }

        private static float ReadScrollDelta()
        {
#if ENABLE_INPUT_SYSTEM
            Mouse mouse = Mouse.current;
            return mouse != null ? mouse.scroll.ReadValue().y : 0f;
#else
            return Input.mouseScrollDelta.y;
#endif
        }
    }
}
