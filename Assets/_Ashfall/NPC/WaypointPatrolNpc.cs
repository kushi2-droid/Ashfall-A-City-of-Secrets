using UnityEngine;

namespace Ashfall.NPC
{
    /// <summary>
    /// Lightweight, zero-allocation waypoint patrol controller using CharacterController.
    /// Includes a simple pause timer and anti-stuck sidestep/skip fallback so NPCs never freeze.
    /// </summary>
    [RequireComponent(typeof(CharacterController))]
    public class WaypointPatrolNpc : MonoBehaviour
    {
        [SerializeField] private Vector3[] waypoints;
        [SerializeField] private float walkSpeed = 2f;
        [SerializeField] private float pauseSeconds = 0.5f;
        [SerializeField] private bool pingPong;
        [SerializeField] private float turnSpeedDegrees = 360f;
        [SerializeField] private float reachDistance = 0.6f;
        [SerializeField] private float gravity = -20f;
        [SerializeField] private float groundedStickVelocity = -3f;

        private CharacterController _controller;
        private int _currentIndex;
        private int _direction = 1;
        private float _pauseTimer;
        private float _verticalVelocity;
        private float _stallTimer;
        private int _sidestepSign = 1;

        public int WaypointsReached { get; private set; }
        public float DistanceTraveled { get; private set; }
        public int StuckSkipCount { get; private set; }
        public bool IsStuck => _stallTimer > 0.8f;
        public int CurrentWaypointIndex => _currentIndex;

        public void Configure(
            Vector3[] route,
            float speed,
            float pause,
            bool usePingPong,
            float turnSpeed,
            float reachDist)
        {
            waypoints = route;
            walkSpeed = speed;
            pauseSeconds = pause;
            pingPong = usePingPong;
            turnSpeedDegrees = turnSpeed;
            reachDistance = reachDist;
            _currentIndex = route != null && route.Length > 1 ? 1 : 0;
            _direction = 1;
            _pauseTimer = 0f;
            _stallTimer = 0f;
        }

        private void Awake()
        {
            _controller = GetComponent<CharacterController>();
        }

        private void Update()
        {
            Step(Time.deltaTime);
        }

        /// <summary>
        /// Advances patrol movement by deltaTime. Exposed for deterministic EditMode/batch tests.
        /// </summary>
        public void Step(float dt)
        {
            if (waypoints == null || waypoints.Length < 2 || dt <= 0f)
            {
                return;
            }

            if (_controller == null)
            {
                _controller = GetComponent<CharacterController>();
            }

            if (_controller.isGrounded && _verticalVelocity < 0f)
            {
                _verticalVelocity = groundedStickVelocity;
            }
            else
            {
                _verticalVelocity += gravity * dt;
            }

            if (_pauseTimer > 0f)
            {
                _pauseTimer -= dt;
                _controller.Move(Vector3.up * (_verticalVelocity * dt));
                return;
            }

            Vector3 target = waypoints[_currentIndex];
            Vector3 toTarget = target - transform.position;
            toTarget.y = 0f;
            float dist = toTarget.magnitude;

            if (dist <= reachDistance)
            {
                WaypointsReached++;
                AdvanceWaypoint();
                _pauseTimer = pauseSeconds;
                _stallTimer = 0f;
                return;
            }

            Vector3 moveDir = toTarget / dist;

            // Gentle sidestep if temporarily blocked (e.g. player standing in the way).
            if (_stallTimer > 0.8f)
            {
                Vector3 right = new Vector3(moveDir.z, 0f, -moveDir.x) * _sidestepSign;
                moveDir = (moveDir * 0.4f + right * 0.9f).normalized;
            }

            Quaternion targetRot = Quaternion.LookRotation(moveDir, Vector3.up);
            transform.rotation = Quaternion.RotateTowards(transform.rotation, targetRot, turnSpeedDegrees * dt);

            Vector3 before = transform.position;
            _controller.Move((moveDir * walkSpeed + Vector3.up * _verticalVelocity) * dt);
            Vector3 moved = transform.position - before;
            float horizMoved = new Vector2(moved.x, moved.z).magnitude;
            DistanceTraveled += horizMoved;

            if (horizMoved < walkSpeed * dt * 0.15f)
            {
                _stallTimer += dt;
                if (_stallTimer > 2.5f)
                {
                    StuckSkipCount++;
                    _sidestepSign = -_sidestepSign;
                    AdvanceWaypoint();
                    _stallTimer = 0f;
                }
            }
            else
            {
                _stallTimer = 0f;
            }
        }

        private void AdvanceWaypoint()
        {
            if (pingPong)
            {
                int next = _currentIndex + _direction;
                if (next >= waypoints.Length || next < 0)
                {
                    _direction = -_direction;
                    next = _currentIndex + _direction;
                }
                _currentIndex = Mathf.Clamp(next, 0, waypoints.Length - 1);
            }
            else
            {
                _currentIndex = (_currentIndex + 1) % waypoints.Length;
            }
        }
    }
}
