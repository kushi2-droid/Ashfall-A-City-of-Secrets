using System;
using UnityEngine;

namespace Ashfall.Data
{
    [Serializable]
    public struct CityRoadDef
    {
        public string roadName;
        public float width;
        public bool isMajor;
        public bool conformToTerrain;
        public Vector2[] pointsXZ;
    }

    /// <summary>
    /// Canon-locked connecting road network & palette for all 9 districts of Ashfall.
    /// No river, no ring highway — follows docs/ashfall_map.png at one-third scale (2.6km x 1.7km).
    /// </summary>
    [CreateAssetMenu(fileName = "CityMapConfig", menuName = "Ashfall/City Map Config")]
    public class CityMapConfig : ScriptableObject
    {
        [Header("Road Surface")]
        public float baseElevation = 0.36f;
        public float markingLift = 0.04f;
        public float dashLength = 6.5f;
        public float dashGap = 5.5f;
        public float dashWidth = 0.38f;

        [Header("Shared District Palette")]
        public Color roadAsphalt = new Color32(46, 51, 59, 255);
        public Color roadSidewalk = new Color32(182, 178, 166, 255);
        public Color roadMarking = new Color32(228, 232, 236, 255);
        public Color industrialSteel = new Color32(96, 108, 120, 255);
        public Color industrialRust = new Color32(148, 86, 62, 255);
        public Color portConcrete = new Color32(156, 160, 164, 255);
        public Color containerBlue = new Color32(44, 108, 164, 255);
        public Color containerRed = new Color32(174, 62, 52, 255);
        public Color containerYellow = new Color32(214, 168, 52, 255);
        public Color woodPier = new Color32(124, 90, 62, 255);
        public Color hospitalWhite = new Color32(236, 238, 240, 255);
        public Color hospitalTeal = new Color32(52, 152, 146, 255);
        public Color houseWallCream = new Color32(224, 214, 196, 255);
        public Color roofTerracotta = new Color32(176, 86, 58, 255);
        public Color roofSlate = new Color32(72, 82, 94, 255);
        public Color oldBrick = new Color32(156, 98, 74, 255);
        public Color estateMansion = new Color32(236, 224, 198, 255);
        public Color estatePool = new Color32(68, 164, 192, 255);
        public Color treeFoliage = new Color32(48, 98, 48, 255);
        public Color treeTrunk = new Color32(96, 70, 48, 255);

        [Header("9 Canon Connecting Roads")]
        public CityRoadDef[] roads = Array.Empty<CityRoadDef>();

        public void ApplyDefaults()
        {
            roads = new[]
            {
                // 1. Industrial - Downtown (stops cleanly at Industrial south yard gate)
                new CityRoadDef
                {
                    roadName = "Road_Industrial_Downtown",
                    width = 14f,
                    isMajor = true,
                    pointsXZ = new[]
                    {
                        new Vector2(155f, 245f),
                        new Vector2(148f, 360f),
                        new Vector2(135f, 470f),
                        new Vector2(125f, 565f),
                    }
                },
                // 2. Downtown - Hospital (south avenue)
                new CityRoadDef
                {
                    roadName = "Road_Downtown_Hospital",
                    width = 14f,
                    isMajor = true,
                    pointsXZ = new[]
                    {
                        new Vector2(155f, -125f),
                        new Vector2(155f, -265f),
                        new Vector2(185f, -405f),
                        new Vector2(205f, -550f),
                    }
                },
                // 3. Downtown - Beach (east avenue reaching flush coastal boardwalk)
                new CityRoadDef
                {
                    roadName = "Road_Downtown_Beach",
                    width = 13f,
                    isMajor = true,
                    pointsXZ = new[]
                    {
                        new Vector2(360f, 60f),
                        new Vector2(520f, 40f),
                        new Vector2(670f, 0f),
                        new Vector2(785f, -35f),
                    }
                },
                // 4. Beach - Commercial Port (coastal road curving into clean Port T-junction)
                new CityRoadDef
                {
                    roadName = "Road_Beach_Port_Coast",
                    width = 12f,
                    isMajor = true,
                    pointsXZ = new[]
                    {
                        new Vector2(770f, -355f),
                        new Vector2(780f, -180f),
                        new Vector2(785f, -35f),
                        new Vector2(785f, 145f),
                        new Vector2(780f, 315f),
                        new Vector2(760f, 455f),
                    }
                },
                // 5. Commercial Port - Downtown (meets Beach-Port at a clean T-junction at (760, 455)!)
                new CityRoadDef
                {
                    roadName = "Road_Port_Downtown",
                    width = 13f,
                    isMajor = true,
                    pointsXZ = new[]
                    {
                        new Vector2(360f, 175f),
                        new Vector2(495f, 255f),
                        new Vector2(625f, 360f),
                        new Vector2(760f, 455f),
                    }
                },
                // 6. Airport - Hospital (reaches cleanly to the grey terminal apron!)
                new CityRoadDef
                {
                    roadName = "Road_Airport_Hospital",
                    width = 12f,
                    isMajor = true,
                    pointsXZ = new[]
                    {
                        new Vector2(-565f, -355f),
                        new Vector2(-395f, -430f),
                        new Vector2(-150f, -520f),
                        new Vector2(140f, -550f),
                    }
                },
                // 7. Old Ashfall - Downtown (west-central corridor)
                new CityRoadDef
                {
                    roadName = "Road_OldAshfall_Downtown",
                    width = 12f,
                    isMajor = true,
                    pointsXZ = new[]
                    {
                        new Vector2(-50f, 60f),
                        new Vector2(-165f, 108f),
                        new Vector2(-275f, 150f),
                        new Vector2(-355f, 165f),
                    }
                },
                // 8. Residential - Old Ashfall (aligns cleanly with Residential's main E-W street!)
                new CityRoadDef
                {
                    roadName = "Road_Residential_OldAshfall",
                    width = 11f,
                    isMajor = false,
                    pointsXZ = new[]
                    {
                        new Vector2(-355f, 165f),
                        new Vector2(-465f, 85f),
                        new Vector2(-525f, -5f),
                        new Vector2(-745f, -5f),
                    }
                },
                // 9. Downtown - Krish's Estate (winding hillside road conforming to hill terrain)
                new CityRoadDef
                {
                    roadName = "Road_Downtown_Estate",
                    width = 10f,
                    isMajor = false,
                    conformToTerrain = true,
                    pointsXZ = new[]
                    {
                        new Vector2(-50f, 175f),
                        new Vector2(-150f, 225f),
                        new Vector2(-240f, 275f),
                        new Vector2(-325f, 330f),
                        new Vector2(-395f, 390f),
                        new Vector2(-445f, 450f),
                        new Vector2(-495f, 500f),
                    }
                },
            };
        }
    }
}
