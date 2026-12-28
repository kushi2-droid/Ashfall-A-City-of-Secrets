using System;
using UnityEngine;

namespace Ashfall.Data
{
    [Serializable]
    public struct DistrictSpec
    {
        public string displayName;
        public Vector2 centerXZ;
        public Vector2 sizeXZ;
        public float rotationY;
        public float height;
        public float elevation;
        public Color color;
        public float labelHeightOffset;
        public Vector2 labelOffsetXZ;
    }

    [CreateAssetMenu(fileName = "CityLayoutConfig", menuName = "Ashfall/City Layout Config")]
    public class CityLayoutConfig : ScriptableObject
    {
        [Header("Ground (one-third map scale, metres)")]
        public float groundWidth = 2600f;
        public float groundDepth = 1733f;
        public Color groundColor = new Color32(92, 97, 87, 255);

        [Header("Sea & Coastline")]
        public Color seaColor = new Color32(27, 94, 130, 255);
        public Color shoreColor = new Color32(194, 173, 136, 255);
        public float seaElevation = 0.10f;
        public float coastlineElevation = 0.20f;
        public float coastlineWidth = 34f;
        public float seaEastExtent = 1300f;
        public float seaNorthExtent = 866.5f;
        public float seaSouthExtent = -866.5f;
        public Vector2[] coastlinePoints = Array.Empty<Vector2>();

        [Header("Northwest Forest Hill (Krish's Estate)")]
        public Vector2 hillCenterXZ = new Vector2(-680f, 560f);
        public Vector2 hillRadiusXZ = new Vector2(500f, 265f);
        public float hillRotationY = 8f;
        public float hillHeight = 52f;
        public Vector2 hillPlateauCenterXZ = new Vector2(-495f, 500f);
        public Vector2 hillPlateauRadiusXZ = new Vector2(175f, 125f);
        [Min(2)] public int hillRings = 10;
        [Min(8)] public int hillSegments = 36;
        public Color hillColor = new Color32(53, 92, 50, 255);
        public Color canopyColor = new Color32(43, 88, 40, 255);
        [Min(0)] public int forestTreeCount = 180;
        public int forestSeed = 42;
        public float forestMinElevation = 8f;
        public float forestMaxElevationOffset = 2f;
        public float forestEstateClearance = 18f;
        public Vector2 treeRadiusRange = new Vector2(14f, 26f);
        public Vector2 treeHeightRange = new Vector2(22f, 44f);
        [Min(3)] public int treeSides = 6;

        [Header("Districts")]
        public DistrictSpec[] districts = Array.Empty<DistrictSpec>();

        [Header("Labels")]
        public Color labelTextColor = new Color32(248, 250, 252, 255);
        public Color labelBackdropColor = new Color32(18, 23, 31, 255);
        public int labelFontSize = 64;
        public float labelCharacterSize = 4.5f;
        public float labelBackdropPaddingX = 18f;
        public float labelBackdropPaddingZ = 12f;
        public float labelBackdropVerticalOffset = 0.5f;
        [Range(0.5f, 1f)] public float labelMaxBlockWidthFraction = 0.88f;

        [Header("Top-Down Camera")]
        public float cameraHeight = 600f;
        public float cameraPaddingMultiplier = 1.07f;
        public Color cameraBackgroundColor = new Color32(34, 39, 46, 255);
        public float referenceAspect = 16f / 9f;

        public void ApplyDefaults()
        {
            groundWidth = 2600f;
            groundDepth = 1733f;
            groundColor = new Color32(84, 94, 82, 255);

            seaColor = new Color32(27, 94, 130, 255);
            shoreColor = new Color32(194, 173, 136, 255);
            seaElevation = 0.10f;
            coastlineElevation = 0.20f;
            coastlineWidth = 34f;
            seaEastExtent = 1300f;
            seaNorthExtent = 866.5f;
            seaSouthExtent = -866.5f;

            coastlinePoints = new[]
            {
                new Vector2(540f, 866.5f),
                new Vector2(515f, 760f),
                new Vector2(605f, 695f),
                new Vector2(835f, 620f),
                new Vector2(935f, 520f),
                new Vector2(1015f, 445f),
                new Vector2(1075f, 385f),
                new Vector2(1000f, 305f),
                new Vector2(940f, 210f),
                new Vector2(910f, 110f),
                new Vector2(895f, 10f),
                new Vector2(880f, -110f),
                new Vector2(860f, -220f),
                new Vector2(855f, -320f),
                new Vector2(855f, -430f),
                new Vector2(820f, -525f),
                new Vector2(780f, -610f),
                new Vector2(640f, -680f),
                new Vector2(535f, -760f),
                new Vector2(250f, -835f),
                new Vector2(120f, -866.5f),
            };

            hillCenterXZ = new Vector2(-680f, 560f);
            hillRadiusXZ = new Vector2(500f, 265f);
            hillRotationY = 8f;
            hillHeight = 52f;
            hillPlateauCenterXZ = new Vector2(-495f, 500f);
            hillPlateauRadiusXZ = new Vector2(175f, 125f);
            hillRings = 10;
            hillSegments = 36;
            hillColor = new Color32(53, 92, 50, 255);
            canopyColor = new Color32(43, 88, 40, 255);
            forestTreeCount = 180;
            forestSeed = 42;
            forestMinElevation = 8f;
            forestMaxElevationOffset = 2f;
            forestEstateClearance = 18f;
            treeRadiusRange = new Vector2(14f, 26f);
            treeHeightRange = new Vector2(22f, 44f);
            treeSides = 6;

            labelTextColor = new Color32(248, 250, 252, 255);
            labelBackdropColor = new Color32(18, 23, 31, 255);
            labelFontSize = 64;
            labelCharacterSize = 4.5f;
            labelBackdropPaddingX = 18f;
            labelBackdropPaddingZ = 12f;
            labelBackdropVerticalOffset = 0.5f;
            labelMaxBlockWidthFraction = 0.88f;

            cameraHeight = 600f;
            cameraPaddingMultiplier = 1.07f;
            cameraBackgroundColor = new Color32(34, 39, 46, 255);
            referenceAspect = 16f / 9f;

            districts = new[]
            {
                new DistrictSpec
                {
                    displayName = "Downtown",
                    centerXZ = new Vector2(155f, 60f),
                    sizeXZ = new Vector2(420f, 380f),
                    rotationY = 0f,
                    height = 0.30f,
                    elevation = 0.05f,
                    color = new Color32(168, 166, 158, 255),
                    labelHeightOffset = 45f,
                    labelOffsetXZ = new Vector2(0f, 148f)
                },
                new DistrictSpec
                {
                    displayName = "Old Ashfall",
                    centerXZ = new Vector2(-355f, 165f),
                    sizeXZ = new Vector2(280f, 260f),
                    rotationY = 0f,
                    height = 0.30f,
                    elevation = 0.05f,
                    color = new Color32(156, 118, 96, 255),
                    labelHeightOffset = 45f
                },
                new DistrictSpec
                {
                    displayName = "Residential",
                    centerXZ = new Vector2(-745f, -5f),
                    sizeXZ = new Vector2(480f, 360f),
                    rotationY = 0f,
                    height = 0.30f,
                    elevation = 0.05f,
                    color = new Color32(96, 134, 92, 255),
                    labelHeightOffset = 45f
                },
                new DistrictSpec
                {
                    displayName = "Krish's Estate",
                    centerXZ = new Vector2(-495f, 500f),
                    sizeXZ = new Vector2(260f, 180f),
                    rotationY = 0f,
                    height = 0.30f,
                    elevation = 52.05f,
                    color = new Color32(118, 108, 128, 255),
                    labelHeightOffset = 45f
                },
                new DistrictSpec
                {
                    displayName = "Industrial",
                    centerXZ = new Vector2(125f, 660f),
                    sizeXZ = new Vector2(480f, 280f),
                    rotationY = 0f,
                    height = 0.30f,
                    elevation = 0.05f,
                    color = new Color32(116, 122, 128, 255),
                    labelHeightOffset = 45f
                },
                new DistrictSpec
                {
                    displayName = "Commercial Port",
                    centerXZ = new Vector2(780f, 540f),
                    sizeXZ = new Vector2(390f, 280f),
                    rotationY = -18f,
                    height = 0.30f,
                    elevation = 0.05f,
                    color = new Color32(94, 112, 128, 255),
                    labelHeightOffset = 45f
                },
                new DistrictSpec
                {
                    displayName = "Beach",
                    centerXZ = new Vector2(835f, -95f),
                    sizeXZ = new Vector2(130f, 640f),
                    rotationY = 4f,
                    height = 0.30f,
                    elevation = 0.05f,
                    color = new Color32(220, 200, 154, 255),
                    labelHeightOffset = 45f
                },
                new DistrictSpec
                {
                    displayName = "Airport",
                    centerXZ = new Vector2(-710f, -435f),
                    sizeXZ = new Vector2(620f, 230f),
                    rotationY = 15f,
                    height = 0.30f,
                    elevation = 0.05f,
                    color = new Color32(122, 116, 118, 255),
                    labelHeightOffset = 45f
                },
                new DistrictSpec
                {
                    displayName = "Hospital",
                    centerXZ = new Vector2(205f, -550f),
                    sizeXZ = new Vector2(340f, 290f),
                    rotationY = 0f,
                    height = 0.30f,
                    elevation = 0.05f,
                    color = new Color32(96, 138, 132, 255),
                    labelHeightOffset = 45f
                }
            };
        }
    }
}
