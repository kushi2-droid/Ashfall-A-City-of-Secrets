using UnityEngine;

namespace Ashfall.Characters
{
    /// <summary>
    /// Lightweight, zero-allocation Animator driver for Ashfall's shared Blender humanoid rig.
    /// Feeds CharacterController velocity (or world-position delta) into the shared
    /// Idle/Walk/Sprint BlendTree and handles the seated RideMoto state.
    /// </summary>
    [RequireComponent(typeof(Animator))]
    public class AshfallCharacterAnimator : MonoBehaviour
    {
        private static readonly int SpeedHash = Animator.StringToHash("Speed");
        private static readonly int IsRidingHash = Animator.StringToHash("IsRiding");
        private static readonly int LocomotionStateHash = Animator.StringToHash("Locomotion");
        private static readonly int RideMotoStateHash = Animator.StringToHash("RideMoto");

        [Header("Tuning")]
        [SerializeField] private float walkReferenceSpeed = 4.5f;
        [SerializeField] private float speedSmoothing = 14f;
        [SerializeField] private float animPlaybackMultiplier = 1.0f;
        [SerializeField] private bool isRiding;

        private Animator _animator;
        private CharacterController _controller;
        private Vector3 _prevWorldPos;
        private bool _hasPrevPos;
        private float _smoothedSpeed;

        public float CurrentNormalizedSpeed =>
            Mathf.Clamp01(_smoothedSpeed / Mathf.Max(0.1f, walkReferenceSpeed));

        public bool IsRiding => isRiding;

        public void Configure(bool startRiding, float playbackMultiplier = 1.0f)
        {
            isRiding = startRiding;
            animPlaybackMultiplier = Mathf.Max(0.1f, playbackMultiplier);
            EnsureRefs();
            if (_animator != null && _animator.isActiveAndEnabled && _animator.runtimeAnimatorController != null)
            {
                _animator.SetBool(IsRidingHash, isRiding);
                _animator.speed = animPlaybackMultiplier;
            }
        }

        public void SetRiding(bool riding)
        {
            isRiding = riding;
            EnsureRefs();
            if (_animator != null && _animator.isActiveAndEnabled && _animator.runtimeAnimatorController != null)
            {
                _animator.SetBool(IsRidingHash, isRiding);
                if (isRiding)
                {
                    _animator.Play(RideMotoStateHash, 0, 0f);
                    _animator.Update(0f);
                }
            }
        }

        private void Awake()
        {
            EnsureRefs();
            _prevWorldPos = transform.position;
            _hasPrevPos = true;
            if (_animator != null)
            {
                _animator.applyRootMotion = false;
                _animator.cullingMode = AnimatorCullingMode.AlwaysAnimate;
                _animator.speed = animPlaybackMultiplier;
                if (_animator.runtimeAnimatorController != null)
                {
                    _animator.SetBool(IsRidingHash, isRiding);
                }
            }
        }

        private void OnEnable()
        {
            EnsureRefs();
            _prevWorldPos = transform.position;
            _hasPrevPos = true;
            if (_animator != null && _animator.runtimeAnimatorController != null)
            {
                _animator.SetBool(IsRidingHash, isRiding);
                if (isRiding)
                {
                    _animator.Play(RideMotoStateHash, 0, 0f);
                    _animator.Update(0f);
                }
            }
        }

        private void Update()
        {
            if (_animator == null || _animator.runtimeAnimatorController == null)
            {
                return;
            }

            if (isRiding)
            {
                _smoothedSpeed = 0f;
                _animator.SetBool(IsRidingHash, true);
                _animator.SetFloat(SpeedHash, 0f);
                return;
            }

            float dt = Time.deltaTime;
            if (dt <= 0f)
            {
                return;
            }

            float rawSpeed = MeasureHorizontalSpeed(dt);
            _smoothedSpeed = Mathf.MoveTowards(_smoothedSpeed, rawSpeed, speedSmoothing * dt);

            _animator.SetBool(IsRidingHash, false);
            _animator.SetFloat(SpeedHash, _smoothedSpeed);
        }

        /// <summary>
        /// Sets a deterministic pose immediately for batch verification and screenshots.
        /// </summary>
        public void ApplyPose(float speedMetersPerSec, float normalizedTime, bool riding = false)
        {
            EnsureRefs();
            if (_animator == null || _animator.runtimeAnimatorController == null)
            {
                return;
            }

            isRiding = riding;
            _smoothedSpeed = speedMetersPerSec;
            AnimatorCullingMode prevCull = _animator.cullingMode;
            _animator.cullingMode = AnimatorCullingMode.AlwaysAnimate;
            _animator.SetBool(IsRidingHash, riding);
            _animator.SetFloat(SpeedHash, speedMetersPerSec);
            _animator.Play(riding ? RideMotoStateHash : LocomotionStateHash, 0, Mathf.Clamp01(normalizedTime));
            _animator.Update(0f);
            _animator.Play(riding ? RideMotoStateHash : LocomotionStateHash, 0, Mathf.Clamp01(normalizedTime));
            _animator.Update(0f);
            _animator.cullingMode = prevCull;
        }

        private void EnsureRefs()
        {
            if (_animator == null)
            {
                _animator = GetComponent<Animator>();
            }
            if (_controller == null)
            {
                _controller = GetComponentInParent<CharacterController>();
            }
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
