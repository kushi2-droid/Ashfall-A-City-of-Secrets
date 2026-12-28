using Ashfall.CameraRig;
using Ashfall.Player;
using UnityEngine;

namespace Ashfall.World
{
    /// <summary>
    /// Hides the cafe roof renderers while Arjun is inside and gently tightens the follow camera
    /// for an unobstructed view of all tables, drinks, counter, entrance, and witnesses.
    /// </summary>
    [RequireComponent(typeof(Collider))]
    public class InteriorRoofToggle : MonoBehaviour
    {
        [SerializeField] private Renderer[] roofRenderers;
        private HighAngledFollowCamera _followCamera;

        public bool IsPlayerInside { get; private set; }

        public void Configure(Renderer[] targets)
        {
            roofRenderers = targets;
            SetInside(false);
        }

        private void OnTriggerEnter(Collider other)
        {
            if (IsPlayer(other))
            {
                SetInside(true);
            }
        }

        private void OnTriggerExit(Collider other)
        {
            if (IsPlayer(other))
            {
                SetInside(false);
            }
        }

        public void SetInside(bool inside)
        {
            IsPlayerInside = inside;
            if (roofRenderers != null)
            {
                bool showRoof = !inside;
                for (int i = 0; i < roofRenderers.Length; i++)
                {
                    if (roofRenderers[i] != null)
                    {
                        roofRenderers[i].enabled = showRoof;
                    }
                }
            }

            if (_followCamera == null)
            {
                _followCamera = Object.FindFirstObjectByType<HighAngledFollowCamera>();
            }
            if (_followCamera != null)
            {
                _followCamera.SetInteriorZoom(inside);
            }
        }

        private static bool IsPlayer(Collider other)
        {
            return other != null && other.GetComponent<ArjunMovementController>() != null;
        }
    }
}
