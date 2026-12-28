using UnityEngine;

namespace Ashfall.Data
{
    [CreateAssetMenu(fileName = "PlayerMovementConfig", menuName = "Ashfall/Player Movement Config")]
    public class PlayerMovementConfig : ScriptableObject
    {
        [Header("Spawn (Downtown Plaza, Cafe Forecourt)")]
        public Vector3 spawnPosition = new Vector3(168.5f, 1.5f, 6.0f);

        [Header("Capsule Dimensions (metres)")]
        public float capsuleHeight = 1.8f;
        public float capsuleRadius = 0.4f;
        public float stepOffset = 0.55f;
        public float slopeLimit = 52f;
        public Color coatColor = new Color32(36, 52, 71, 255);
        public Color faceColor = new Color32(232, 184, 154, 255);

        [Header("Movement (m/s)")]
        public float walkSpeed = 4.5f;
        public float sprintSpeed = 12f;
        public float acceleration = 35f;
        public float deceleration = 40f;
        public float turnSpeedDegrees = 720f;
        public float gravity = -20f;
        public float groundedStickVelocity = -3f;

        [Header("Walkable Bounds (matches 1/3 scale city slab)")]
        public Vector2 worldHalfExtentsXZ = new Vector2(1290f, 856f);

        [Header("High-Angled Follow Camera")]
        [Range(20f, 75f)] public float cameraPitchDegrees = 30f;
        public float cameraYawDegrees = 0f;
        public float cameraDistance = 15.5f;
        public float cafeInteriorCameraDistance = 12.5f;
        public float cameraMinDistance = 8f;
        public float cameraMaxDistance = 75f;
        public float cameraZoomStep = 3.5f;
        public float cameraFollowSmoothTime = 0.12f;
        public float cameraFieldOfView = 45f;
        public Vector3 lookTargetOffset = new Vector3(0f, 1.2f, 0f);
        public float cameraFarClip = 1800f;
    }
}
