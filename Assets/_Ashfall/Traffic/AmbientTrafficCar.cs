using UnityEngine;

namespace Ashfall.Traffic
{
    /// <summary>
    /// Lightweight zero-GC kinematic AI traffic car for WebGL.
    /// Loops smoothly along closed Downtown waypoints, spins wheels, and yields cleanly
    /// if the player, a driven vehicle, or another car blocks the lane ahead.
    /// </summary>
    public class AmbientTrafficCar : MonoBehaviour
    {
        [SerializeField] private Vector3[] waypoints;
        [SerializeField] private float cruiseSpeed = 8.5f;
        [SerializeField] private float accelRate = 7f;
        [SerializeField] private float brakeRate = 16f;
        [SerializeField] private float turnSpeedDegPerSec = 240f;
        [SerializeField] private float yieldCheckDistance = 7.5f;
        [SerializeField] private float yieldCheckRadius = 1.6f;
        [SerializeField] private Transform[] wheelTransforms;
        [SerializeField] private float wheelRadius = 0.34f;
        [SerializeField] private GameObject[] brakeGlowObjects;

        private int _targetIndex;
        private float _currentSpeed;
        private float _yieldTimer;
        private static readonly RaycastHit[] HitBuffer = new RaycastHit[8];

        public float CurrentSpeed => _currentSpeed;
        public int WaypointCount => waypoints != null ? waypoints.Length : 0;

        public void Configure(
            Vector3[] loopWaypoints,
            int startIndex,
            float speed,
            float accel,
            float brake,
            float turnDegPerSec,
            float checkDist,
            float checkRad,
            Transform[] wheels,
            float wRadius,
            GameObject[] brakeGlows)
        {
            waypoints = loopWaypoints;
            _targetIndex = waypoints != null && waypoints.Length > 0 ? startIndex % waypoints.Length : 0;
            cruiseSpeed = speed;
            accelRate = accel;
            brakeRate = brake;
            turnSpeedDegPerSec = turnDegPerSec;
            yieldCheckDistance = checkDist;
            yieldCheckRadius = checkRad;
            wheelTransforms = wheels;
            wheelRadius = Mathf.Max(0.1f, wRadius);
            brakeGlowObjects = brakeGlows;
            _currentSpeed = speed * 0.5f;
            SetBrakeGlow(false);
        }

        private void Update()
        {
            if (waypoints == null || waypoints.Length < 2)
            {
                return;
            }

            float dt = Time.deltaTime;
            if (dt <= 0f || dt > 0.1f)
            {
                dt = Mathf.Min(dt, 0.05f);
            }

            // Throttle yield spherecast checks slightly to stay ultra-lightweight in WebGL
            _yieldTimer -= dt;
            bool blocked = false;
            if (_yieldTimer <= 0f)
            {
                _yieldTimer = 0.08f;
                blocked = CheckObstacleAhead();
            }

            Vector3 target = waypoints[_targetIndex];
            Vector3 toTarget = target - transform.position;
            toTarget.y = 0f;
            float dist = toTarget.magnitude;

            if (dist < 2.2f)
            {
                _targetIndex = (_targetIndex + 1) % waypoints.Length;
                target = waypoints[_targetIndex];
                toTarget = target - transform.position;
                toTarget.y = 0f;
            }

            float targetSpeed = blocked ? 0f : cruiseSpeed;
            float rate = targetSpeed < _currentSpeed ? brakeRate : accelRate;
            _currentSpeed = Mathf.MoveTowards(_currentSpeed, targetSpeed, rate * dt);
            SetBrakeGlow(blocked && _currentSpeed < cruiseSpeed * 0.85f);

            if (toTarget.sqrMagnitude > 0.001f && _currentSpeed > 0.1f)
            {
                Quaternion look = Quaternion.LookRotation(toTarget.normalized, Vector3.up);
                transform.rotation = Quaternion.RotateTowards(transform.rotation, look, turnSpeedDegPerSec * dt);
            }

            transform.position += transform.forward * (_currentSpeed * dt);
            SpinWheels(dt);
        }

        private bool CheckObstacleAhead()
        {
            Vector3 origin = transform.position + Vector3.up * 0.9f + transform.forward * 2.4f;
            int count = Physics.SphereCastNonAlloc(
                origin,
                yieldCheckRadius,
                transform.forward,
                HitBuffer,
                yieldCheckDistance,
                ~0,
                QueryTriggerInteraction.Ignore);

            for (int i = 0; i < count; i++)
            {
                Collider col = HitBuffer[i].collider;
                if (col == null) continue;
                Transform tr = col.transform;
                if (tr == transform || tr.IsChildOf(transform)) continue;
                // Only yield to dynamic actors (player, vehicles, traffic, NPCs) — ignore roads/curbs/buildings
                if (col.GetComponentInParent<CharacterController>() != null ||
                    col.GetComponentInParent<Rigidbody>() != null ||
                    col.GetComponentInParent<AmbientTrafficCar>() != null)
                {
                    return true;
                }
            }
            return false;
        }

        private void SpinWheels(float dt)
        {
            if (wheelTransforms == null || wheelTransforms.Length == 0)
            {
                return;
            }

            float deg = (_currentSpeed / wheelRadius) * Mathf.Rad2Deg * dt;
            for (int i = 0; i < wheelTransforms.Length; i++)
            {
                if (wheelTransforms[i] != null)
                {
                    wheelTransforms[i].Rotate(deg, 0f, 0f, Space.Self);
                }
            }
        }

        private void SetBrakeGlow(bool on)
        {
            if (brakeGlowObjects == null) return;
            for (int i = 0; i < brakeGlowObjects.Length; i++)
            {
                if (brakeGlowObjects[i] != null && brakeGlowObjects[i].activeSelf != on)
                {
                    brakeGlowObjects[i].SetActive(on);
                }
            }
        }
    }
}
