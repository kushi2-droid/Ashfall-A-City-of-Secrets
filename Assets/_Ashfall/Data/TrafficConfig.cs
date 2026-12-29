using UnityEngine;

namespace Ashfall.Data
{
    [CreateAssetMenu(fileName = "TrafficConfig", menuName = "Ashfall/Traffic Config")]
    public class TrafficConfig : ScriptableObject
    {
        [Header("Downtown Anchor (matches DowntownRoadsConfig)")]
        public Vector2 plazaCenterXZ = new Vector2(155f, 60f);
        public float roadElevation = 0.39f;

        [Header("Cruise & Yield Behavior")]
        public float roundaboutCruiseSpeed = 8.0f;
        public float avenueCruiseSpeed = 10.5f;
        public float yieldCheckDistance = 7.5f;
        public float yieldCheckRadius = 1.6f;
        public float accelRate = 7.0f;
        public float brakeRate = 16.0f;
        public float turnSpeedDegPerSec = 240f;

        [Header("Loop Geometry (clear of Cafe & parked vehicles)")]
        public float roundaboutLaneRadius = 31.8f;
        public float secondaryMinX = 26.8f;
        public float secondaryMaxX = 283.2f;
        public float secondaryMinZ = -54.2f;
        public float secondaryMaxZ = 174.2f;

        [Header("Body Palette")]
        public Color[] carColors =
        {
            new Color32(72, 92, 114, 255),
            new Color32(142, 62, 56, 255),
            new Color32(182, 174, 158, 255),
            new Color32(62, 108, 98, 255),
            new Color32(168, 128, 62, 255),
            new Color32(84, 78, 96, 255),
        };
    }
}
