using UnityEngine;

namespace Ashfall.Data
{
    [CreateAssetMenu(fileName = "DowntownBuildingsConfig", menuName = "Ashfall/Downtown Buildings Config")]
    public class DowntownBuildingsConfig : ScriptableObject
    {
        [Header("Anchor (matches DowntownRoadsConfig)")]
        public Vector2 plazaCenterXZ = new Vector2(155f, 60f);
        public float groundElevation = 0.48f; // flush with Downtown sidewalks

        [Header("Enterable Cafe (local XZ relative to plazaCenterXZ)")]
        public Vector2 cafeCenterXZ = new Vector2(31f, -53f);
        public Vector2 cafeSizeXZ = new Vector2(22f, 16f);
        public float cafeWallHeight = 4.6f;
        public float cafeWallThickness = 0.45f;
        public float cafeDoorWidth = 4.4f;
        public float cafeDoorHeight = 3.2f;
        public float cafeWindowSillHeight = 1.0f;
        public float cafeWindowHeight = 2.3f;

        [Header("Building Palette (shared materials for low WebGL draw calls)")]
        public Color concreteLight = new Color32(198, 196, 189, 255);
        public Color concreteWarm = new Color32(186, 174, 156, 255);
        public Color slateTower = new Color32(114, 126, 140, 255);
        public Color roofCap = new Color32(138, 140, 144, 255);
        public Color glassTint = new Color32(126, 172, 200, 140);

        [Header("Cafe Palette")]
        public Color cafeWallColor = new Color32(222, 210, 190, 255);
        public Color cafeFloorColor = new Color32(217, 206, 190, 255);
        public Color cafeAwningColor = new Color32(168, 66, 52, 255);
        public Color cafeWoodColor = new Color32(102, 70, 48, 255);
        public Color cafeCupColor = new Color32(242, 240, 234, 255);
        public Color cafeRoofColor = new Color32(116, 110, 104, 255);
        public Color cafeSignBgColor = new Color32(34, 24, 22, 255);
    }
}
