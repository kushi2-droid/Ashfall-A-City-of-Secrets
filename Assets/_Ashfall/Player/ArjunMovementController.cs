using Ashfall.Data;
using UnityEngine;
#if ENABLE_INPUT_SYSTEM
using UnityEngine.InputSystem;
#endif

namespace Ashfall.Player
{
    [RequireComponent(typeof(CharacterController))]
    public class ArjunMovementController : MonoBehaviour
    {
        [SerializeField] private PlayerMovementConfig config;
        [SerializeField] private Transform cameraTransform;

        private CharacterController _controller;
        private Vector3 _planarVelocity;
        private float _verticalVelocity;
        private bool _inputBlocked;

        public float CurrentSpeed
        {
            get
            {
                if (_controller == null)
                {
                    return 0f;
                }

                Vector3 v = _controller.velocity;
                return new Vector2(v.x, v.z).magnitude;
            }
        }

        public PlayerMovementConfig Config => config;

        public void SetInputBlocked(bool blocked)
        {
            _inputBlocked = blocked;
            if (blocked)
            {
                _planarVelocity = Vector3.zero;
            }
        }

        public void Configure(PlayerMovementConfig movementConfig, Transform followCamera)
        {
            config = movementConfig;
            cameraTransform = followCamera;
            ApplyControllerSettings();
        }

        private void Awake()
        {
            _controller = GetComponent<CharacterController>();
            ApplyControllerSettings();
        }

        private void Update()
        {
            if (config == null)
            {
                return;
            }

            Vector2 moveInput = _inputBlocked ? Vector2.zero : ReadMoveInput();
            bool sprint = !_inputBlocked && ReadSprintInput();

            Vector3 desiredDir = GetCameraRelativeDirection(moveInput);
            float targetSpeed = sprint ? config.sprintSpeed : config.walkSpeed;
            Vector3 targetVelocity = desiredDir * targetSpeed;

            float accel = targetVelocity.sqrMagnitude > 0.001f ? config.acceleration : config.deceleration;
            _planarVelocity = Vector3.MoveTowards(_planarVelocity, targetVelocity, accel * Time.deltaTime);

            if (desiredDir.sqrMagnitude > 0.001f)
            {
                Quaternion targetRotation = Quaternion.LookRotation(desiredDir, Vector3.up);
                transform.rotation = Quaternion.RotateTowards(
                    transform.rotation,
                    targetRotation,
                    config.turnSpeedDegrees * Time.deltaTime
                );
            }

            if (_controller.isGrounded && _verticalVelocity < 0f)
            {
                _verticalVelocity = config.groundedStickVelocity;
            }
            else
            {
                _verticalVelocity += config.gravity * Time.deltaTime;
            }

            Vector3 motion = (_planarVelocity + Vector3.up * _verticalVelocity) * Time.deltaTime;
            _controller.Move(motion);
            ClampToWorldBounds();
        }

        private void ApplyControllerSettings()
        {
            if (_controller == null)
            {
                _controller = GetComponent<CharacterController>();
            }

            if (config == null || _controller == null)
            {
                return;
            }

            _controller.height = config.capsuleHeight;
            _controller.radius = config.capsuleRadius;
            _controller.center = new Vector3(0f, config.capsuleHeight * 0.5f, 0f);
            _controller.stepOffset = Mathf.Min(config.stepOffset, config.capsuleHeight * 0.45f);
            _controller.slopeLimit = config.slopeLimit;
            _controller.minMoveDistance = 0f;
        }

        private Vector3 GetCameraRelativeDirection(Vector2 input)
        {
            if (input.sqrMagnitude < 0.0001f)
            {
                return Vector3.zero;
            }

            Vector3 forward = Vector3.forward;
            Vector3 right = Vector3.right;

            if (cameraTransform != null)
            {
                forward = cameraTransform.forward;
                forward.y = 0f;
                if (forward.sqrMagnitude < 0.0001f)
                {
                    forward = cameraTransform.up;
                    forward.y = 0f;
                }
                forward.Normalize();

                right = cameraTransform.right;
                right.y = 0f;
                right.Normalize();
            }

            Vector3 dir = forward * input.y + right * input.x;
            return dir.sqrMagnitude > 1f ? dir.normalized : dir;
        }

        private void ClampToWorldBounds()
        {
            Vector2 half = config.worldHalfExtentsXZ;
            Vector3 pos = transform.position;
            float clampedX = Mathf.Clamp(pos.x, -half.x, half.x);
            float clampedZ = Mathf.Clamp(pos.z, -half.y, half.y);

            if (!Mathf.Approximately(clampedX, pos.x) || !Mathf.Approximately(clampedZ, pos.z))
            {
                bool wasEnabled = _controller.enabled;
                _controller.enabled = false;
                transform.position = new Vector3(clampedX, pos.y, clampedZ);
                _controller.enabled = wasEnabled;
            }
        }

        private static Vector2 ReadMoveInput()
        {
            float x = 0f;
            float y = 0f;

#if ENABLE_INPUT_SYSTEM
            Keyboard kb = Keyboard.current;
            if (kb != null)
            {
                if (kb.aKey.isPressed || kb.leftArrowKey.isPressed) x -= 1f;
                if (kb.dKey.isPressed || kb.rightArrowKey.isPressed) x += 1f;
                if (kb.sKey.isPressed || kb.downArrowKey.isPressed) y -= 1f;
                if (kb.wKey.isPressed || kb.upArrowKey.isPressed) y += 1f;
            }
#else
            x = Input.GetAxisRaw("Horizontal");
            y = Input.GetAxisRaw("Vertical");
#endif

            Vector2 v = new Vector2(x, y);
            return v.sqrMagnitude > 1f ? v.normalized : v;
        }

        private static bool ReadSprintInput()
        {
#if ENABLE_INPUT_SYSTEM
            Keyboard kb = Keyboard.current;
            return kb != null && (kb.leftShiftKey.isPressed || kb.rightShiftKey.isPressed);
#else
            return Input.GetKey(KeyCode.LeftShift) || Input.GetKey(KeyCode.RightShift);
#endif
        }
    }
}
