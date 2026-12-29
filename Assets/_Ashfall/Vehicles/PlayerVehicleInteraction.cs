using Ashfall.CameraRig;
using Ashfall.Player;
using UnityEngine;
#if ENABLE_INPUT_SYSTEM
using UnityEngine.InputSystem;
#endif

namespace Ashfall.Vehicles
{
    /// <summary>
    /// Lets Arjun enter/exit nearby vehicles with E and transfers the follow camera cleanly.
    /// </summary>
    public class PlayerVehicleInteraction : MonoBehaviour
    {
        [SerializeField] private ArjunMovementController player;
        [SerializeField] private HighAngledFollowCamera followCamera;
        [SerializeField] private VehicleController[] vehicles;

        private VehicleController _activeVehicle;
        private VehicleController _nearbyVehicle;

        public VehicleController ActiveVehicle => _activeVehicle;
        public VehicleController NearbyVehicle => _nearbyVehicle;
        public Transform ActiveFocusTransform => _activeVehicle != null
            ? _activeVehicle.transform
            : (player != null ? player.transform : transform);

        public void Configure(
            ArjunMovementController arjun,
            HighAngledFollowCamera cam,
            VehicleController[] allVehicles)
        {
            player = arjun;
            followCamera = cam;
            vehicles = allVehicles;
        }

        private void Update()
        {
            if (player == null)
            {
                return;
            }

            if (followCamera != null && followCamera.ShowingMap)
            {
                return;
            }

            if (_activeVehicle != null)
            {
                if (WasInteractPressed())
                {
                    ExitVehicle();
                }
                return;
            }

            _nearbyVehicle = FindNearestEnterableVehicle();
            if (_nearbyVehicle != null && WasInteractPressed())
            {
                EnterVehicle(_nearbyVehicle);
            }
        }

        public void EnterVehicle(VehicleController vehicle)
        {
            if (vehicle == null || player == null || _activeVehicle != null)
            {
                return;
            }

            _activeVehicle = vehicle;
            _nearbyVehicle = null;
            player.gameObject.SetActive(false);
            vehicle.SetOccupied(true);

            if (followCamera != null)
            {
                vehicle.SetFollowCamera(followCamera);
                float dist = vehicle.Config != null ? Mathf.Min(vehicle.Config.cameraDistance, 22f) : 20f;
                followCamera.SetVehicleMode(true, vehicle.transform, dist);
            }
        }

        public void ExitVehicle()
        {
            if (_activeVehicle == null || player == null)
            {
                return;
            }

            VehicleController exiting = _activeVehicle;
            Vector3 exitPos = ComputeSafeExitPosition(exiting);

            exiting.SetOccupied(false);
            _activeVehicle = null;

            CharacterController cc = player.GetComponent<CharacterController>();
            if (cc != null) cc.enabled = false;
            player.transform.position = exitPos;
            player.transform.rotation = Quaternion.Euler(0f, exiting.transform.eulerAngles.y, 0f);
            player.gameObject.SetActive(true);
            if (cc != null) cc.enabled = true;

            if (followCamera != null)
            {
                followCamera.SetVehicleMode(false, player.transform, null);
            }
        }

        private VehicleController FindNearestEnterableVehicle()
        {
            if (vehicles == null)
            {
                return null;
            }

            VehicleController best = null;
            float bestDist = float.MaxValue;
            Vector3 pPos = player.transform.position;

            for (int i = 0; i < vehicles.Length; i++)
            {
                VehicleController v = vehicles[i];
                if (v == null || v.Config == null)
                {
                    continue;
                }

                float d = Vector3.Distance(pPos, v.transform.position);
                if (d <= v.Config.enterRadius && d < bestDist)
                {
                    bestDist = d;
                    best = v;
                }
            }

            return best;
        }

        private Vector3 ComputeSafeExitPosition(VehicleController vehicle)
        {
            Vector3 localOffset = vehicle.Config != null ? vehicle.Config.exitOffsetLocal : new Vector3(-2.2f, 0f, 0f);
            Vector3 leftPos = SnapToGround(vehicle.transform.TransformPoint(localOffset));
            if (!Physics.CheckSphere(leftPos + Vector3.up * 0.9f, 0.45f, ~0, QueryTriggerInteraction.Ignore))
            {
                return leftPos;
            }

            Vector3 rightPos = SnapToGround(vehicle.transform.TransformPoint(new Vector3(-localOffset.x, localOffset.y, localOffset.z)));
            if (!Physics.CheckSphere(rightPos + Vector3.up * 0.9f, 0.45f, ~0, QueryTriggerInteraction.Ignore))
            {
                return rightPos;
            }

            return vehicle.transform.position + Vector3.up * 1.8f;
        }

        private static Vector3 SnapToGround(Vector3 pos)
        {
            if (Physics.Raycast(pos + Vector3.up * 2.5f, Vector3.down, out RaycastHit hit, 6f, ~0, QueryTriggerInteraction.Ignore))
            {
                return new Vector3(pos.x, hit.point.y + 0.02f, pos.z);
            }
            return pos;
        }

        private static bool WasInteractPressed()
        {
#if ENABLE_INPUT_SYSTEM
            Keyboard kb = Keyboard.current;
            return kb != null && kb.eKey.wasPressedThisFrame;
#else
            return Input.GetKeyDown(KeyCode.E);
#endif
        }
    }
}
