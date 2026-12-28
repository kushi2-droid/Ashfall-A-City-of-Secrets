using UnityEngine;

namespace Ashfall.Data
{
    [CreateAssetMenu(fileName = "VehicleConfig", menuName = "Ashfall/Vehicle Config")]
    public class VehicleConfig : ScriptableObject
    {
        [Header("Identity")]
        public string displayName = "Vehicle";
        public bool isMotorcycle;

        [Header("Handling")]
        public float maxForwardSpeed = 22f;
        public float maxReverseSpeed = 7f;
        public float acceleration = 18f;
        public float braking = 28f;
        public float coastDeceleration = 10f;
        public float turnSpeedDegPerSec = 95f;
        public float maxLeanAngleDeg = 0f;
        public float mass = 1200f;

        [Header("Collision & Interaction")]
        public Vector3 colliderSize = new Vector3(2.0f, 1.45f, 4.4f);
        public Vector3 colliderCenter = new Vector3(0f, 0.90f, 0f);
        public float enterRadius = 4.6f;
        public Vector3 exitOffsetLocal = new Vector3(-2.3f, 0.15f, 0f);
        public float cameraDistance = 36f;

        [Header("Visual Palette")]
        public Color primaryColor = new Color32(54, 92, 118, 255);
        public Color secondaryColor = new Color32(32, 36, 42, 255);
        public Color glassColor = new Color32(138, 178, 206, 255);

        public void ApplySedanDefaults()
        {
            displayName = "Ashfall Sedan";
            isMotorcycle = false;
            maxForwardSpeed = 22f;
            maxReverseSpeed = 7f;
            acceleration = 18f;
            braking = 30f;
            coastDeceleration = 9f;
            turnSpeedDegPerSec = 95f;
            maxLeanAngleDeg = 0f;
            mass = 1350f;
            colliderSize = new Vector3(2.0f, 1.15f, 4.45f);
            colliderCenter = new Vector3(0f, 0.96f, 0f);
            enterRadius = 4.8f;
            exitOffsetLocal = new Vector3(-2.2f, 0.0f, 0f);
            cameraDistance = 30f;
            primaryColor = new Color32(56, 98, 126, 255);
            secondaryColor = new Color32(34, 38, 44, 255);
            glassColor = new Color32(136, 176, 204, 255);
        }

        public void ApplyMotorcycleDefaults()
        {
            displayName = "Street Motorcycle";
            isMotorcycle = true;
            maxForwardSpeed = 26f;
            maxReverseSpeed = 4.5f;
            acceleration = 24f;
            braking = 34f;
            coastDeceleration = 10f;
            turnSpeedDegPerSec = 135f;
            maxLeanAngleDeg = 22f;
            mass = 240f;
            colliderSize = new Vector3(0.95f, 0.95f, 2.30f);
            colliderCenter = new Vector3(0f, 0.86f, 0f);
            enterRadius = 4.2f;
            exitOffsetLocal = new Vector3(-1.5f, 0.0f, 0f);
            cameraDistance = 25f;
            primaryColor = new Color32(168, 52, 46, 255);
            secondaryColor = new Color32(34, 36, 40, 255);
            glassColor = new Color32(180, 210, 230, 255);
        }
    }
}
