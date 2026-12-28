using UnityEngine;

namespace Ashfall.Characters
{
    /// <summary>
    /// Zero-allocation procedural idle, walk, and sprint animation controller for
    /// Ashfall's articulated low-poly humanoid rigs. Reads CharacterController velocity
    /// directly so it works identically for Arjun and patrolling NPCs in WebGL.
    /// </summary>
    public class ProceduralCharacterAnimator : MonoBehaviour
    {
        [Header("Joints")]
        [SerializeField] private Transform torsoPivot;
        [SerializeField] private Transform headPivot;
        [SerializeField] private Transform leftArmPivot;
        [SerializeField] private Transform rightArmPivot;
        [SerializeField] private Transform leftLegPivot;
        [SerializeField] private Transform rightLegPivot;
        [SerializeField] private Transform leftKneePivot;
        [SerializeField] private Transform rightKneePivot;

        [Header("Tuning")]
        [SerializeField] private float walkReferenceSpeed = 4.5f;
        [SerializeField] private float sprintReferenceSpeed = 12f;
        [SerializeField] private float walkCycleFreq = 7.5f;
        [SerializeField] private float sprintCycleFreq = 12.0f;
        [SerializeField] private float maxLegSwingWalk = 34f;
        [SerializeField] private float maxLegSwingSprint = 54f;
        [SerializeField] private float maxArmSwingWalk = 26f;
        [SerializeField] private float maxArmSwingSprint = 48f;
        [SerializeField] private float bobAmplitudeWalk = 0.045f;
        [SerializeField] private float bobAmplitudeSprint = 0.095f;

        private CharacterController _controller;
        private Vector3 _baseTorsoLocalPos;
        private float _phase;
        private float _smoothedSpeed;
        private Vector3 _prevWorldPos;
        private bool _hasPrevPos;

        public float CurrentNormalizedSpeed => Mathf.Clamp01(_smoothedSpeed / Mathf.Max(0.1f, walkReferenceSpeed));

        public void BindJoints(
            Transform torso,
            Transform head,
            Transform leftArm,
            Transform rightArm,
            Transform leftLeg,
            Transform rightLeg,
            Transform leftKnee,
            Transform rightKnee)
        {
            torsoPivot = torso;
            headPivot = head;
            leftArmPivot = leftArm;
            rightArmPivot = rightArm;
            leftLegPivot = leftLeg;
            rightLegPivot = rightLeg;
            leftKneePivot = leftKnee;
            rightKneePivot = rightKnee;
            if (torsoPivot != null)
            {
                _baseTorsoLocalPos = torsoPivot.localPosition;
            }
        }

        private void Awake()
        {
            _controller = GetComponentInParent<CharacterController>();
            if (torsoPivot != null)
            {
                _baseTorsoLocalPos = torsoPivot.localPosition;
            }
            _prevWorldPos = transform.position;
            _hasPrevPos = true;
        }

        private void Update()
        {
            float dt = Time.deltaTime;
            if (dt <= 0f)
            {
                return;
            }

            float rawSpeed = MeasureHorizontalSpeed(dt);
            _smoothedSpeed = Mathf.MoveTowards(_smoothedSpeed, rawSpeed, 22f * dt);

            float moveFactor = Mathf.Clamp01(_smoothedSpeed / 0.35f);
            float sprintBlend = Mathf.InverseLerp(walkReferenceSpeed, sprintReferenceSpeed, _smoothedSpeed);
            float freq = Mathf.Lerp(walkCycleFreq, sprintCycleFreq, sprintBlend);

            if (moveFactor > 0.02f)
            {
                _phase += dt * freq;
            }
            else
            {
                _phase += dt * 2.1f;
            }

            ApplyPose(moveFactor, sprintBlend, _phase);
        }

        /// <summary>
        /// Sets a deterministic pose for batch verification and screenshot checks.
        /// </summary>
        public void ApplyPose(float moveFactor, float sprintBlend, float phase)
        {
            if (torsoPivot == null)
            {
                return;
            }

            if (_baseTorsoLocalPos.sqrMagnitude < 0.0001f)
            {
                _baseTorsoLocalPos = torsoPivot.localPosition;
            }

            float sinP = Mathf.Sin(phase);
            float cosP = Mathf.Cos(phase);
            float bobAmp = Mathf.Lerp(bobAmplitudeWalk, bobAmplitudeSprint, sprintBlend);

            // Idle gentle breathing vs. crisp two-beat stride bounce
            float idleBreath = Mathf.Sin(phase) * 0.014f;
            float strideBob = Mathf.Abs(sinP) * bobAmp;
            float yOffset = Mathf.Lerp(idleBreath, strideBob, moveFactor);
            float forwardLean = Mathf.Lerp(0f, Mathf.Lerp(6f, 16f, sprintBlend), moveFactor);
            float torsoTwist = Mathf.Lerp(0f, -sinP * Mathf.Lerp(5f, 9f, sprintBlend), moveFactor);

            torsoPivot.localPosition = _baseTorsoLocalPos + new Vector3(0f, yOffset, 0f);
            torsoPivot.localRotation = Quaternion.Euler(forwardLean, torsoTwist, 0f);

            if (headPivot != null)
            {
                float headCounter = -forwardLean * 0.55f;
                float headYaw = Mathf.Lerp(Mathf.Sin(phase * 0.45f) * 3f, -torsoTwist * 0.6f, moveFactor);
                headPivot.localRotation = Quaternion.Euler(headCounter, headYaw, 0f);
            }

            float legAmp = Mathf.Lerp(maxLegSwingWalk, maxLegSwingSprint, sprintBlend) * moveFactor;
            float armAmp = Mathf.Lerp(maxArmSwingWalk, maxArmSwingSprint, sprintBlend) * moveFactor;
            float idleArmSway = (1f - moveFactor) * Mathf.Sin(phase * 0.8f) * 2.5f;

            float leftLegX = sinP * legAmp;
            float rightLegX = -sinP * legAmp;

            if (leftLegPivot != null) leftLegPivot.localRotation = Quaternion.Euler(leftLegX, 0f, 0f);
            if (rightLegPivot != null) rightLegPivot.localRotation = Quaternion.Euler(rightLegX, 0f, 0f);

            // Bend knees softly backward (+X rotates downward shin toward -Z) on recovery swing.
            if (leftKneePivot != null) leftKneePivot.localRotation = Quaternion.Euler(Mathf.Max(0f, sinP) * 28f * moveFactor, 0f, 0f);
            if (rightKneePivot != null) rightKneePivot.localRotation = Quaternion.Euler(Mathf.Max(0f, -sinP) * 28f * moveFactor, 0f, 0f);

            // Arms swing opposite legs.
            if (leftArmPivot != null) leftArmPivot.localRotation = Quaternion.Euler(-sinP * armAmp + idleArmSway, 0f, -4f);
            if (rightArmPivot != null) rightArmPivot.localRotation = Quaternion.Euler(sinP * armAmp - idleArmSway, 0f, 4f);
        }

        private float MeasureHorizontalSpeed(float dt)
        {
            if (_controller != null && _controller.enabled)
            {
                Vector3 v = _controller.velocity;
                return new Vector2(v.x, v.z).magnitude;
            }

            Vector3 curr = transform.position;
            if (!_hasPrevPos)
            {
                _prevWorldPos = curr;
                _hasPrevPos = true;
                return 0f;
            }

            Vector3 delta = curr - _prevWorldPos;
            _prevWorldPos = curr;
            return new Vector2(delta.x, delta.z).magnitude / dt;
        }
    }
}
