using Ashfall.CameraRig;
using Ashfall.Data;
using UnityEngine;
#if ENABLE_INPUT_SYSTEM
using UnityEngine.InputSystem;
#endif

namespace Ashfall.Vehicles
{
    /// <summary>
    /// Arcade-solid Rigidbody vehicle controller safe for WebGL (no unstable WheelColliders).
    /// Supports both cars and motorcycles (visual lean into turns + spinning wheel meshes).
    /// </summary>
    [RequireComponent(typeof(Rigidbody), typeof(BoxCollider))]
    public class VehicleController : MonoBehaviour
    {
        [SerializeField] private VehicleConfig config;
        [SerializeField] private Transform visualRoot;
        [SerializeField] private GameObject riderVisual;
        [SerializeField] private Transform[] wheelTransforms;
        [SerializeField] private float wheelRadius = 0.36f;
        [SerializeField] private Vector2 worldHalfExtentsXZ = new Vector2(1285f, 850f);
        [SerializeField] private GameObject[] headlightBeams;
        [SerializeField] private GameObject[] brakeGlowObjects;

        private Rigidbody _rb;
        private HighAngledFollowCamera _followCamera;
        private float _forwardSpeed;
        private float _currentLean;
        private float _currentPitch;
        private bool _isOccupied;
        private bool _isBraking;

        public VehicleConfig Config => config;
        public bool IsOccupied => _isOccupied;
        public float CurrentSpeed => _rb != null
            ? new Vector2(_rb.linearVelocity.x, _rb.linearVelocity.z).magnitude
            : Mathf.Abs(_forwardSpeed);
        public float SignedForwardSpeed => _forwardSpeed;

        public void Configure(
            VehicleConfig vehicleConfig,
            Transform visual,
            Transform[] wheels,
            float radius,
            GameObject rider = null,
            GameObject[] beams = null,
            GameObject[] brakeGlows = null)
        {
            config = vehicleConfig;
            visualRoot = visual;
            wheelTransforms = wheels;
            wheelRadius = Mathf.Max(0.1f, radius);
            riderVisual = rider;
            headlightBeams = beams;
            brakeGlowObjects = brakeGlows;
            if (riderVisual != null)
            {
                riderVisual.SetActive(false);
            }
            SetLightsActive(false, false);
            ApplyPhysicsSettings();
        }

        public void SetFollowCamera(HighAngledFollowCamera cam)
        {
            _followCamera = cam;
        }

        public void SetOccupied(bool occupied)
        {
            _isOccupied = occupied;
            if (riderVisual != null)
            {
                riderVisual.SetActive(occupied);
            }
            SetLightsActive(occupied, false);
            if (!occupied)
            {
                _forwardSpeed = 0f;
                _currentPitch = 0f;
                if (_rb != null)
                {
                    _rb.linearVelocity = new Vector3(0f, _rb.linearVelocity.y, 0f);
                    _rb.angularVelocity = Vector3.zero;
                }
            }
        }

        private void Awake()
        {
            _rb = GetComponent<Rigidbody>();
            ApplyPhysicsSettings();
        }

        private void FixedUpdate()
        {
            if (config == null || _rb == null)
            {
                return;
            }

            if (!_isOccupied)
            {
                _forwardSpeed = Mathf.MoveTowards(_forwardSpeed, 0f, config.braking * Time.fixedDeltaTime);
                _currentLean = Mathf.MoveTowards(_currentLean, 0f, 90f * Time.fixedDeltaTime);
                ApplyVisualTilt();
                return;
            }

            float throttle = ReadThrottle();
            float steer = ReadSteer();
            bool brake = ReadBrake();
            StepDrive(throttle, steer, brake, Time.fixedDeltaTime);
        }

        /// <summary>
        /// Advances vehicle physics deterministically. Exposed for batch-mode collision tests.
        /// </summary>
        public void StepDrive(float throttle, float steer, bool brake, float dt)
        {
            if (config == null || dt <= 0f)
            {
                return;
            }

            if (_rb == null)
            {
                _rb = GetComponent<Rigidbody>();
            }

            if (brake)
            {
                _forwardSpeed = Mathf.MoveTowards(_forwardSpeed, 0f, config.braking * dt);
            }
            else if (Mathf.Abs(throttle) > 0.01f)
            {
                float target = throttle > 0f ? config.maxForwardSpeed * throttle : config.maxReverseSpeed * throttle;
                float rate = (Mathf.Sign(throttle) != Mathf.Sign(_forwardSpeed) && Mathf.Abs(_forwardSpeed) > 0.5f)
                    ? config.braking
                    : config.acceleration;
                _forwardSpeed = Mathf.MoveTowards(_forwardSpeed, target, rate * dt);
            }
            else
            {
                _forwardSpeed = Mathf.MoveTowards(_forwardSpeed, 0f, config.coastDeceleration * dt);
            }

            // Steer proportionally to speed so vehicles never spin in place while parked.
            float speedFactor = Mathf.Clamp01(Mathf.Abs(_forwardSpeed) / 4.5f);
            float reverseSign = _forwardSpeed >= -0.05f ? 1f : -1f;
            float yawDelta = steer * config.turnSpeedDegPerSec * speedFactor * reverseSign * dt;

            Quaternion nextRot = _rb.rotation * Quaternion.Euler(0f, yawDelta, 0f);
            _rb.MoveRotation(nextRot);

            Vector3 forwardXZ = nextRot * Vector3.forward;
            forwardXZ.y = 0f;
            if (forwardXZ.sqrMagnitude > 0.001f) forwardXZ.Normalize();

            Vector3 desiredVel = forwardXZ * _forwardSpeed;
            // Prevent arcade curb bumps from launching vehicles airborne at high speed.
            float vy = Mathf.Clamp(_rb.linearVelocity.y, -25f, 0.5f);
            _rb.linearVelocity = new Vector3(desiredVel.x, vy, desiredVel.z);
            _rb.angularVelocity = Vector3.zero;

            // Clamp inside playable world slab
            Vector3 p = _rb.position;
            float cx = Mathf.Clamp(p.x, -worldHalfExtentsXZ.x, worldHalfExtentsXZ.x);
            float cz = Mathf.Clamp(p.z, -worldHalfExtentsXZ.y, worldHalfExtentsXZ.y);
            if (!Mathf.Approximately(cx, p.x) || !Mathf.Approximately(cz, p.z))
            {
                _rb.position = new Vector3(cx, p.y, cz);
                _forwardSpeed = 0f;
            }

            // Lean visual body into turns + subtle accel/brake pitch feel, and spin wheels.
            _isBraking = brake || (throttle < -0.05f && _forwardSpeed > 0.4f);
            SetLightsActive(_isOccupied, _isOccupied && (_isBraking || throttle < -0.05f));

            float targetLean = config.isMotorcycle
                ? -steer * config.maxLeanAngleDeg * speedFactor
                : -steer * 3.2f * speedFactor;
            float targetPitch = brake ? 2.4f : (throttle > 0.1f ? -1.4f : (throttle < -0.1f ? 1.2f : 0f));
            _currentLean = Mathf.MoveTowards(_currentLean, targetLean, 140f * dt);
            _currentPitch = Mathf.MoveTowards(_currentPitch, targetPitch, 18f * dt);
            ApplyVisualTilt();
            SpinWheels(dt);
        }

        private void OnCollisionEnter(Collision collision)
        {
            // Dampen forward speed when bumping into solid walls/plinth/other vehicles so bounce stays crisp.
            if (collision.contactCount == 0)
            {
                return;
            }

            Vector3 n = collision.GetContact(0).normal;
            if (Mathf.Abs(n.y) < 0.5f)
            {
                float impactSpeed = Mathf.Abs(_forwardSpeed);
                float headOn = Vector3.Dot(transform.forward, -n);
                if (headOn > 0.35f)
                {
                    _forwardSpeed *= -0.12f;
                }
                else
                {
                    _forwardSpeed *= 0.65f;
                }
                if (_isOccupied && _followCamera != null && impactSpeed > 3.5f)
                {
                    _followCamera.AddShake(Mathf.Clamp01(impactSpeed / 18f) * 0.55f);
                }
            }
        }

        private void OnCollisionStay(Collision collision)
        {
            // Keep internal speed clamped to actual velocity when pushing against walls so no phantom speed builds.
            if (collision.contactCount == 0 || _rb == null)
            {
                return;
            }

            Vector3 n = collision.GetContact(0).normal;
            if (Mathf.Abs(n.y) < 0.5f)
            {
                Vector3 fwd = transform.forward;
                fwd.y = 0f;
                if (fwd.sqrMagnitude > 0.001f) fwd.Normalize();
                float actualAlongFwd = Vector3.Dot(new Vector3(_rb.linearVelocity.x, 0f, _rb.linearVelocity.z), fwd);
                if (Mathf.Abs(actualAlongFwd) < Mathf.Abs(_forwardSpeed))
                {
                    _forwardSpeed = actualAlongFwd;
                }
            }
        }

        private void ApplyPhysicsSettings()
        {
            if (_rb == null) _rb = GetComponent<Rigidbody>();
            BoxCollider box = GetComponent<BoxCollider>();
            if (config == null || _rb == null || box == null)
            {
                return;
            }

            _rb.mass = config.mass;
            _rb.linearDamping = 0.2f;
            _rb.angularDamping = 4f;
            _rb.useGravity = true;
            _rb.interpolation = RigidbodyInterpolation.Interpolate;
            _rb.collisionDetectionMode = CollisionDetectionMode.ContinuousDynamic;
            _rb.constraints = RigidbodyConstraints.FreezeRotationX | RigidbodyConstraints.FreezeRotationZ;

            box.size = config.colliderSize;
            box.center = config.colliderCenter;

            // Low-friction zero-bounce material prevents high-speed curb snags or bouncing off walls.
            PhysicsMaterial mat = new PhysicsMaterial("VehicleArcadePhys")
            {
                dynamicFriction = 0.02f,
                staticFriction = 0.02f,
                bounciness = 0f,
                frictionCombine = PhysicsMaterialCombine.Minimum,
                bounceCombine = PhysicsMaterialCombine.Minimum
            };
            Collider[] cols = GetComponents<Collider>();
            for (int i = 0; i < cols.Length; i++)
            {
                cols[i].material = mat;
            }
        }

        private void ApplyVisualTilt()
        {
            if (visualRoot != null)
            {
                visualRoot.localRotation = Quaternion.Euler(_currentPitch, 0f, _currentLean);
            }
        }

        private void SetLightsActive(bool beamsOn, bool brakesOn)
        {
            if (headlightBeams != null)
            {
                for (int i = 0; i < headlightBeams.Length; i++)
                {
                    if (headlightBeams[i] != null && headlightBeams[i].activeSelf != beamsOn)
                    {
                        headlightBeams[i].SetActive(beamsOn);
                    }
                }
            }
            if (brakeGlowObjects != null)
            {
                for (int i = 0; i < brakeGlowObjects.Length; i++)
                {
                    if (brakeGlowObjects[i] != null && brakeGlowObjects[i].activeSelf != brakesOn)
                    {
                        brakeGlowObjects[i].SetActive(brakesOn);
                    }
                }
            }
        }

        private void SpinWheels(float dt)
        {
            if (wheelTransforms == null || wheelTransforms.Length == 0 || wheelRadius <= 0.01f)
            {
                return;
            }

            float deg = (_forwardSpeed / wheelRadius) * Mathf.Rad2Deg * dt;
            for (int i = 0; i < wheelTransforms.Length; i++)
            {
                if (wheelTransforms[i] != null)
                {
                    wheelTransforms[i].Rotate(deg, 0f, 0f, Space.Self);
                }
            }
        }

        private static float ReadThrottle()
        {
#if ENABLE_INPUT_SYSTEM
            Keyboard kb = Keyboard.current;
            if (kb == null) return 0f;
            float t = 0f;
            if (kb.wKey.isPressed || kb.upArrowKey.isPressed) t += 1f;
            if (kb.sKey.isPressed || kb.downArrowKey.isPressed) t -= 1f;
            return t;
#else
            return Input.GetAxisRaw("Vertical");
#endif
        }

        private static float ReadSteer()
        {
#if ENABLE_INPUT_SYSTEM
            Keyboard kb = Keyboard.current;
            if (kb == null) return 0f;
            float s = 0f;
            if (kb.dKey.isPressed || kb.rightArrowKey.isPressed) s += 1f;
            if (kb.aKey.isPressed || kb.leftArrowKey.isPressed) s -= 1f;
            return s;
#else
            return Input.GetAxisRaw("Horizontal");
#endif
        }

        private static bool ReadBrake()
        {
#if ENABLE_INPUT_SYSTEM
            Keyboard kb = Keyboard.current;
            return kb != null && kb.spaceKey.isPressed;
#else
            return Input.GetKey(KeyCode.Space);
#endif
        }
    }
}
