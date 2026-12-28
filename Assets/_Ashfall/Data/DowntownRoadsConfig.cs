using UnityEngine;

namespace Ashfall.Data
{
    [CreateAssetMenu(fileName = "DowntownRoadsConfig", menuName = "Ashfall/Downtown Roads Config")]
    public class DowntownRoadsConfig : ScriptableObject
    {
        [Header("Downtown Anchor (matches CityLayoutConfig Downtown slab)")]
        public Vector2 plazaCenterXZ = new Vector2(155f, 60f);
        public Vector2 downtownHalfExtentsXZ = new Vector2(210f, 190f);
        public float baseElevation = 0.35f;

        [Header("Surface Heights (above baseElevation)")]
        public float asphaltOffset = 0.03f;
        public float markingOffset = 0.055f;
        public float sidewalkOffset = 0.13f;
        public float grassOffset = 0.17f;

        [Header("Roundabout Plaza (metres)")]
        public float islandGrassRadius = 15f;
        public float islandApronRadius = 21f;
        public float roundaboutOuterRadius = 37f;
        public float plinthRadius = 5f;
        public float plinthHeight = 1.3f;

        [Header("Avenues & Secondary Grid (metres)")]
        public float mainAvenueWidth = 14f;
        public float mainSidewalkWidth = 2.6f;
        public float secondaryStreetWidth = 9f;
        public float secondarySidewalkWidth = 2.0f;
        public float northSouthCrossOffsetZ = 112f;
        public float eastWestCrossOffsetX = 126f;

        [Header("Road Markings")]
        public float centerDashLength = 5.5f;
        public float centerDashGap = 4.5f;
        public float centerDashWidth = 0.32f;
        public float crosswalkDepth = 4.2f;
        public float crosswalkStripeWidth = 0.75f;
        public float crosswalkStripeGap = 0.75f;

        [Header("Palette")]
        public Color asphaltColor = new Color32(46, 51, 59, 255);
        public Color sidewalkColor = new Color32(190, 186, 174, 255);
        public Color markingColor = new Color32(226, 230, 235, 255);
        public Color islandGrassColor = new Color32(76, 134, 72, 255);
        public Color plinthColor = new Color32(168, 162, 150, 255);
    }
}
