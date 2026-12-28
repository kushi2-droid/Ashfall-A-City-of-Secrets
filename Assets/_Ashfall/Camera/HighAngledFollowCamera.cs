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

        public bool ShowingMap => _showingMap;
        public Camera MapCamera => mapCamera;
        public float CurrentDistance => _currentDistance;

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

            _currentDistance = Mathf.SmoothDamp(_currentDistance, _targetDistance, ref _distanceVelocity, 0.22f);
            Vector3 targetFocus = target.position + config.lookTargetOffset;
            _smoothedFocus = Vector3.SmoothDamp(
                _smoothedFocus,
                targetFocus,
                ref _focusVelocity,
                config.cameraFollowSmoothTime
            );

            transform.position = ComputeDesiredPosition(_smoothedFocus);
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
            transform.position = ComputeDesiredPosition(_smoothedFocus);
            transform.LookAt(_smoothedFocus, Vector3.up);
        }

        private void Initialize()
        {
            _followCamera = GetComponent<Camera>();
            _targetMovement = target != null ? target.GetComponent<ArjunMovementController>() : null;
            if (config != null)
            {
                _currentDistance = Mathf.Clamp(
                    config.cameraDistance,
                    config.cameraMinDistance,
                    config.cameraMaxDistance
                );
                _targetDistance = _currentDistance;
                _savedOutdoorDistance = _targetDistance;
                _followCamera.orthographic = false;
                _followCamera.fieldOfView = config.cameraFieldOfView;
                _followCamera.nearClipPlane = 0.5f;
                _followCamera.farClipPlane = config.cameraFarClip;
            }
        }

        private Vector3 ComputeDesiredPosition(Vector3 focusPoint)
        {
            Quaternion orbit = Quaternion.Euler(config.cameraPitchDegrees, config.cameraYawDegrees, 0f);
            Vector3 offset = orbit * new Vector3(0f, 0f, -_currentDistance);
            return focusPoint + offset;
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
