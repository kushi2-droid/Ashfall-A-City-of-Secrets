using System;
using UnityEngine;

namespace Ashfall.Data
{
    [Serializable]
    public struct NpcSpec
    {
        public string npcName;
        public Color bodyColor;
        public Color faceColor;
        public float walkSpeed;
        public float pauseSeconds;
        public bool pingPong;
        public Vector3[] waypoints;
    }

    [CreateAssetMenu(fileName = "NpcRouteConfig", menuName = "Ashfall/NPC Route Config")]
    public class NpcRouteConfig : ScriptableObject
    {
        [Header("NPC Capsule Dimensions")]
        public float capsuleHeight = 1.75f;
        public float capsuleRadius = 0.36f;
        public float stepOffset = 0.45f;
        public float turnSpeedDegrees = 360f;
        public float waypointReachDistance = 0.6f;

        [Header("Downtown & Cafe Patrols (world XYZ)")]
        public NpcSpec[] npcs = Array.Empty<NpcSpec>();

        public void ApplyDefaults()
        {
            // Plaza center is (155, 60), sidewalk elevation ~0.48 m, Cafe center is (186, 7), floor ~0.52 m.
            Vector3 plaza = new Vector3(155f, 0.55f, 60f);
            Color skin = new Color32(226, 182, 152, 255);

            npcs = new[]
            {
                // 1. Pedestrian walking continuously around the central plaza island stone apron (radius 18.2 m, CW)
                new NpcSpec
                {
                    npcName = "PlazaIslandWalker",
                    bodyColor = new Color32(102, 128, 92, 255),
                    faceColor = skin,
                    walkSpeed = 1.9f,
                    pauseSeconds = 0f,
                    pingPong = false,
                    waypoints = BuildCircleWaypoints(new Vector3(155f, 0.60f, 60f), 18.2f, 12, true)
                },
                // 2. Pedestrian patrolling South Avenue east sidewalk and Cafe forecourt
                new NpcSpec
                {
                    npcName = "SouthAveWalker",
                    bodyColor = new Color32(138, 108, 86, 255),
                    faceColor = skin,
                    walkSpeed = 2.2f,
                    pauseSeconds = 0.8f,
                    pingPong = true,
                    waypoints = new[]
                    {
                        new Vector3(163.3f, 0.55f, -35f),
                        new Vector3(163.3f, 0.55f, 14f),
                        new Vector3(171.0f, 0.55f, 14f),
                        new Vector3(171.0f, 0.55f, -2f),
                    }
                },
                // 3. Pedestrian crossing ONLY on the painted south crosswalk (z=19.5) and walking east sidewalk
                new NpcSpec
                {
                    npcName = "CrosswalkWalker",
                    bodyColor = new Color32(118, 96, 134, 255),
                    faceColor = skin,
                    walkSpeed = 2.1f,
                    pauseSeconds = 0.6f,
                    pingPong = true,
                    waypoints = new[]
                    {
                        new Vector3(146.7f, 0.55f, 19.5f),
                        new Vector3(163.3f, 0.55f, 19.5f),
                        new Vector3(163.3f, 0.55f, 4f),
                    }
                },
                // 4. Pedestrian walking strictly on the outer promenade ring & painted crosswalks (stays clear of road lanes)
                new NpcSpec
                {
                    npcName = "OuterPromenadeWalker",
                    bodyColor = new Color32(168, 142, 74, 255),
                    faceColor = skin,
                    walkSpeed = 2.3f,
                    pauseSeconds = 0f,
                    pingPong = false,
                    waypoints = new[]
                    {
                        plaza + new Vector3(-28.6f, 0f, 28.6f),
                        plaza + new Vector3(-8.3f,  0f, 40.5f), // north crosswalk
                        plaza + new Vector3( 8.3f,  0f, 40.5f),
                        plaza + new Vector3(28.6f,  0f, 28.6f),
                        plaza + new Vector3(40.5f,  0f,  8.3f), // east crosswalk
                        plaza + new Vector3(40.5f,  0f, -8.3f),
                        plaza + new Vector3(28.6f,  0f, -28.6f),
                        plaza + new Vector3( 8.3f,  0f, -40.5f), // south crosswalk
                        plaza + new Vector3(-8.3f,  0f, -40.5f),
                        plaza + new Vector3(-28.6f, 0f, -28.6f),
                        plaza + new Vector3(-40.5f, 0f, -8.3f), // west crosswalk
                        plaza + new Vector3(-40.5f, 0f,  8.3f),
                    }
                },
                // 5. Cafe counter staff (walks cleanly behind the east counter inside Cafe: local x=+9.3)
                new NpcSpec
                {
                    npcName = "CafeStaff_Counter",
                    bodyColor = new Color32(46, 118, 112, 255),
                    faceColor = skin,
                    walkSpeed = 1.6f,
                    pauseSeconds = 1.2f,
                    pingPong = true,
                    waypoints = new[]
                    {
                        new Vector3(195.2f, 0.60f, 4.0f),
                        new Vector3(195.2f, 0.60f, 10.6f),
                    }
                },
                // 6. Cafe floor server (walks clear aisle between counter front and tables inside Cafe)
                new NpcSpec
                {
                    npcName = "CafeStaff_Floor",
                    bodyColor = new Color32(158, 72, 62, 255),
                    faceColor = skin,
                    walkSpeed = 1.8f,
                    pauseSeconds = 1.0f,
                    pingPong = false,
                    waypoints = new[]
                    {
                        new Vector3(191.5f, 0.60f, 6.8f),
                        new Vector3(191.5f, 0.60f, 13.0f),
                        new Vector3(185.6f, 0.60f, 13.0f),
                        new Vector3(185.6f, 0.60f, 6.8f),
                    }
                },
            };
        }

        private static Vector3[] BuildCircleWaypoints(Vector3 center, float radius, int count, bool clockwise)
        {
            var pts = new Vector3[count];
            for (int i = 0; i < count; i++)
            {
                float angle = (i / (float)count) * Mathf.PI * 2f;
                if (clockwise) angle = -angle;
                pts[i] = new Vector3(
                    center.x + Mathf.Cos(angle) * radius,
                    center.y,
                    center.z + Mathf.Sin(angle) * radius
                );
            }
            return pts;
        }
    }
}
