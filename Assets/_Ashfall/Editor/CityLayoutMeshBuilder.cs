using System.Collections.Generic;
using Ashfall.Data;
using UnityEngine;

namespace Ashfall.Editor
{
    public static class CityLayoutMeshBuilder
    {
        /// <summary>
        /// Builds the eastern sea surface extending from the coastline to seaEastExtent
        /// and padded north/south so no empty void shows at the camera frame edges.
        /// Winding verified for Unity left-handed coords (+Y up): (NW, NE, SW) and (NE, SE, SW).
        /// </summary>
        public static Mesh BuildSeaMesh(CityLayoutConfig config)
        {
            var mesh = new Mesh { name = "Ashfall_SeaMesh" };
            Vector2[] coast = config.coastlinePoints;
            if (coast == null || coast.Length < 2)
            {
                return mesh;
            }

            var stripPoints = new List<Vector2>(coast.Length + 2);
            if (config.seaNorthExtent > coast[0].y)
            {
                stripPoints.Add(new Vector2(coast[0].x, config.seaNorthExtent));
            }

            for (int i = 0; i < coast.Length; i++)
            {
                float clampedY = Mathf.Clamp(coast[i].y, config.seaSouthExtent, config.seaNorthExtent);
                stripPoints.Add(new Vector2(coast[i].x, clampedY));
            }

            Vector2 last = coast[coast.Length - 1];
            if (config.seaSouthExtent < last.y)
            {
                stripPoints.Add(new Vector2(last.x, config.seaSouthExtent));
            }

            float minX = float.MaxValue;
            float maxCoastX = float.MinValue;
            for (int i = 0; i < stripPoints.Count; i++)
            {
                if (stripPoints[i].x < minX) minX = stripPoints[i].x;
                if (stripPoints[i].x > maxCoastX) maxCoastX = stripPoints[i].x;
            }

            float eastX = Mathf.Max(config.seaEastExtent, maxCoastX + 100f);
            float northZ = stripPoints[0].y;
            float southZ = stripPoints[stripPoints.Count - 1].y;
            float invSpanX = 1f / Mathf.Max(1f, eastX - minX);
            float invSpanZ = 1f / Mathf.Max(1f, northZ - southZ);

            int rowCount = stripPoints.Count;
            var vertices = new Vector3[rowCount * 2];
            var normals = new Vector3[rowCount * 2];
            var uvs = new Vector2[rowCount * 2];
            var triangles = new int[(rowCount - 1) * 6];

            for (int i = 0; i < rowCount; i++)
            {
                Vector2 p = stripPoints[i];
                int westIdx = i * 2;
                int eastIdx = westIdx + 1;

                vertices[westIdx] = new Vector3(p.x, 0f, p.y);
                vertices[eastIdx] = new Vector3(eastX, 0f, p.y);
                normals[westIdx] = Vector3.up;
                normals[eastIdx] = Vector3.up;

                float v = (p.y - southZ) * invSpanZ;
                uvs[westIdx] = new Vector2((p.x - minX) * invSpanX, v);
                uvs[eastIdx] = new Vector2(1f, v);
            }

            int tri = 0;
            for (int i = 0; i < rowCount - 1; i++)
            {
                int nw = i * 2;
                int ne = nw + 1;
                int sw = nw + 2;
                int se = nw + 3;

                // Cross(ne - nw, sw - nw) = Cross((+x, 0, 0), (0, 0, -z)) = (0, +1, 0)
                triangles[tri++] = nw;
                triangles[tri++] = ne;
                triangles[tri++] = sw;

                // Cross(se - ne, sw - ne) = Cross((0, 0, -z), (-x, 0, -z)) = (0, +1, 0)
                triangles[tri++] = ne;
                triangles[tri++] = se;
                triangles[tri++] = sw;
            }

            mesh.vertices = vertices;
            mesh.normals = normals;
            mesh.uv = uvs;
            mesh.triangles = triangles;
            mesh.RecalculateBounds();
            return mesh;
        }

        /// <summary>
        /// Builds a miter-clamped shoreline ribbon centered on coastlinePoints with +Y normals.
        /// Miter factor is clamped so sharp coastal bends never fold over or spike.
        /// </summary>
        public static Mesh BuildCoastlineMesh(CityLayoutConfig config)
        {
            var mesh = new Mesh { name = "Ashfall_CoastlineMesh" };
            Vector2[] pts = config.coastlinePoints;
            if (pts == null || pts.Length < 2)
            {
                return mesh;
            }

            int count = pts.Length;
            int segCount = count - 1;
            var segNormals = new Vector2[segCount];

            for (int i = 0; i < segCount; i++)
            {
                Vector2 dir = pts[i + 1] - pts[i];
                if (dir.sqrMagnitude > 1e-6f)
                {
                    dir.Normalize();
                }
                else
                {
                    dir = Vector2.down;
                }

                // For a north-to-south segment (0, -1), (-dir.y, dir.x) points east (+1, 0).
                segNormals[i] = new Vector2(-dir.y, dir.x);
            }

            float halfWidth = Mathf.Max(1f, config.coastlineWidth * 0.5f);
            var vertices = new Vector3[count * 2];
            var normals = new Vector3[count * 2];
            var uvs = new Vector2[count * 2];
            var triangles = new int[segCount * 6];

            float cumulativeLen = 0f;
            float invWidth = 1f / Mathf.Max(1f, config.coastlineWidth);

            for (int i = 0; i < count; i++)
            {
                if (i > 0)
                {
                    cumulativeLen += Vector2.Distance(pts[i - 1], pts[i]);
                }

                Vector2 offset;
                if (i == 0)
                {
                    offset = segNormals[0] * halfWidth;
                }
                else if (i == count - 1)
                {
                    offset = segNormals[segCount - 1] * halfWidth;
                }
                else
                {
                    Vector2 nPrev = segNormals[i - 1];
                    Vector2 nNext = segNormals[i];
                    Vector2 bisector = nPrev + nNext;
                    if (bisector.sqrMagnitude < 1e-4f)
                    {
                        bisector = nNext;
                    }
                    else
                    {
                        bisector.Normalize();
                    }

                    // Clamp miter length to <= 2x halfWidth on sharp bends (e.g. port breakwater).
                    float cosHalfAngle = Mathf.Max(Vector2.Dot(bisector, nNext), 0.5f);
                    offset = bisector * (halfWidth / cosHalfAngle);
                }

                Vector2 west = pts[i] - offset;
                Vector2 east = pts[i] + offset;

                float halfW = config.groundWidth * 0.5f;
                float halfD = config.groundDepth * 0.5f;
                west.x = Mathf.Clamp(west.x, -halfW, halfW);
                west.y = Mathf.Clamp(west.y, -halfD, halfD);
                east.x = Mathf.Clamp(east.x, -halfW, halfW);
                east.y = Mathf.Clamp(east.y, -halfD, halfD);

                int westIdx = i * 2;
                int eastIdx = westIdx + 1;

                vertices[westIdx] = new Vector3(west.x, 0f, west.y);
                vertices[eastIdx] = new Vector3(east.x, 0f, east.y);
                normals[westIdx] = Vector3.up;
                normals[eastIdx] = Vector3.up;

                float v = cumulativeLen * invWidth;
                uvs[westIdx] = new Vector2(0f, v);
                uvs[eastIdx] = new Vector2(1f, v);
            }

            int tri = 0;
            for (int i = 0; i < segCount; i++)
            {
                int nw = i * 2;
                int ne = nw + 1;
                int sw = nw + 2;
                int se = nw + 3;

                // Winding verified for +Y normals going north-to-south.
                triangles[tri++] = nw;
                triangles[tri++] = ne;
                triangles[tri++] = sw;

                triangles[tri++] = ne;
                triangles[tri++] = se;
                triangles[tri++] = sw;
            }

            mesh.vertices = vertices;
            mesh.normals = normals;
            mesh.uv = uvs;
            mesh.triangles = triangles;
            mesh.RecalculateBounds();
            return mesh;
        }

        /// <summary>
        /// Evaluates the northwest forested hill height at world (x, z), including a flat
        /// plateau across the entire Krish's Estate footprint with a smooth falloff.
        /// </summary>
        public static float EvaluateHillHeight(CityLayoutConfig config, float x, float z)
        {
            float dx0 = x - config.hillCenterXZ.x;
            float dz0 = z - config.hillCenterXZ.y;

            float rad = config.hillRotationY * Mathf.Deg2Rad;
            float cos = Mathf.Cos(rad);
            float sin = Mathf.Sin(rad);

            // Inverse Y-rotation into hill local XZ.
            float lx = dx0 * cos - dz0 * sin;
            float lz = dx0 * sin + dz0 * cos;

            float rx = Mathf.Max(1f, config.hillRadiusXZ.x);
            float rz = Mathf.Max(1f, config.hillRadiusXZ.y);
            float rOuter = Mathf.Sqrt((lx / rx) * (lx / rx) + (lz / rz) * (lz / rz));

            float baseHeight = 0f;
            if (rOuter < 1f)
            {
                float t = 1f - rOuter;
                baseHeight = config.hillHeight * (t * t * (3f - 2f * t));
            }

            // Rounded-box plateau test guarantees all four corners of Krish's Estate sit flat.
            float prx = Mathf.Max(1f, config.hillPlateauRadiusXZ.x);
            float prz = Mathf.Max(1f, config.hillPlateauRadiusXZ.y);
            float px = Mathf.Abs(x - config.hillPlateauCenterXZ.x) / prx;
            float pz = Mathf.Abs(z - config.hillPlateauCenterXZ.y) / prz;
            float rPlateau = Mathf.Max(px, pz);

            float plateauHeight = 0f;
            if (rPlateau <= 1f)
            {
                plateauHeight = config.hillHeight;
            }
            else if (rPlateau < 1.65f)
            {
                float u = Mathf.InverseLerp(1.65f, 1f, rPlateau);
                plateauHeight = config.hillHeight * (u * u * (3f - 2f * u));
            }

            return Mathf.Max(baseHeight, plateauHeight);
        }

        /// <summary>
        /// Builds the raised low-poly radial hill mesh for Krish's Estate in the northwest.
        /// Clamped inside the 2600 x 1733 m ground plane with +Y outward-upward normals.
        /// </summary>
        public static Mesh BuildHillMesh(CityLayoutConfig config)
        {
            var mesh = new Mesh { name = "Ashfall_HillMesh" };
            int rings = Mathf.Max(2, config.hillRings);
            int segments = Mathf.Max(8, config.hillSegments);

            float halfW = config.groundWidth * 0.5f;
            float halfD = config.groundDepth * 0.5f;

            float rad = config.hillRotationY * Mathf.Deg2Rad;
            float cosRot = Mathf.Cos(rad);
            float sinRot = Mathf.Sin(rad);

            int vertCount = 1 + rings * segments;
            var vertices = new Vector3[vertCount];
            var uvs = new Vector2[vertCount];

            float cx = Mathf.Clamp(config.hillCenterXZ.x, -halfW, halfW);
            float cz = Mathf.Clamp(config.hillCenterXZ.y, -halfD, halfD);
            vertices[0] = new Vector3(cx, EvaluateHillHeight(config, cx, cz), cz);
            uvs[0] = new Vector2(0.5f, 0.5f);

            int idx = 1;
            for (int r = 1; r <= rings; r++)
            {
                float frac = (float)r / rings;
                for (int s = 0; s < segments; s++)
                {
                    float angle = (s / (float)segments) * Mathf.PI * 2f;
                    float cosA = Mathf.Cos(angle);
                    float sinA = Mathf.Sin(angle);

                    float lx = cosA * config.hillRadiusXZ.x * frac;
                    float lz = sinA * config.hillRadiusXZ.y * frac;

                    // Forward Y-rotation (CW from above in Unity left-handed coords).
                    float wx = Mathf.Clamp(config.hillCenterXZ.x + lx * cosRot + lz * sinRot, -halfW, halfW);
                    float wz = Mathf.Clamp(config.hillCenterXZ.y - lx * sinRot + lz * cosRot, -halfD, halfD);
                    float wy = (r == rings) ? 0f : EvaluateHillHeight(config, wx, wz);

                    vertices[idx] = new Vector3(wx, wy, wz);
                    uvs[idx] = new Vector2(0.5f + cosA * 0.5f * frac, 0.5f + sinA * 0.5f * frac);
                    idx++;
                }
            }

            int triCount = segments + (rings - 1) * segments * 2;
            var triangles = new int[triCount * 3];
            int tri = 0;

            // Center fan: angle increases CCW from +Y, so (0, next, curr) yields +Y normal.
            for (int s = 0; s < segments; s++)
            {
                int curr = 1 + s;
                int next = 1 + (s + 1) % segments;
                triangles[tri++] = 0;
                triangles[tri++] = next;
                triangles[tri++] = curr;
            }

            for (int r = 1; r < rings; r++)
            {
                int innerStart = 1 + (r - 1) * segments;
                int outerStart = 1 + r * segments;

                for (int s = 0; s < segments; s++)
                {
                    int sNext = (s + 1) % segments;
                    int iCurr = innerStart + s;
                    int iNext = innerStart + sNext;
                    int oCurr = outerStart + s;
                    int oNext = outerStart + sNext;

                    triangles[tri++] = iCurr;
                    triangles[tri++] = iNext;
                    triangles[tri++] = oCurr;

                    triangles[tri++] = iNext;
                    triangles[tri++] = oNext;
                    triangles[tri++] = oCurr;
                }
            }

            mesh.vertices = vertices;
            mesh.uv = uvs;
            mesh.triangles = triangles;
            mesh.RecalculateNormals();
            mesh.RecalculateBounds();
            return mesh;
        }

        /// <summary>
        /// Builds a single combined low-poly faceted cone canopy mesh for draw-call efficiency.
        /// Trees are deterministically placed on hill slopes, outside Krish's Estate and inside ground bounds.
        /// </summary>
        public static Mesh BuildForestCanopyMesh(CityLayoutConfig config)
        {
            var mesh = new Mesh { name = "Ashfall_ForestCanopyMesh" };
            int targetCount = Mathf.Max(0, config.forestTreeCount);
            if (targetCount == 0)
            {
                return mesh;
            }

            int sides = Mathf.Max(3, config.treeSides);
            var rng = new System.Random(config.forestSeed);

            DistrictSpec estate = FindEstateDistrict(config);
            float halfEstateX = estate.sizeXZ.x * 0.5f + config.forestEstateClearance;
            float halfEstateZ = estate.sizeXZ.y * 0.5f + config.forestEstateClearance;
            float estateRad = estate.rotationY * Mathf.Deg2Rad;
            float estateCos = Mathf.Cos(estateRad);
            float estateSin = Mathf.Sin(estateRad);

            float halfW = config.groundWidth * 0.5f - 15f;
            float halfD = config.groundDepth * 0.5f - 15f;
            float maxElevation = config.hillHeight - config.forestMaxElevationOffset;

            float hillRad = config.hillRotationY * Mathf.Deg2Rad;
            float hillCos = Mathf.Cos(hillRad);
            float hillSin = Mathf.Sin(hillRad);

            var vertices = new List<Vector3>(targetCount * sides * 3);
            var uvs = new List<Vector2>(targetCount * sides * 3);
            var triangles = new List<int>(targetCount * sides * 3);

            int placed = 0;
            int maxAttempts = targetCount * 40;

            for (int attempt = 0; attempt < maxAttempts && placed < targetCount; attempt++)
            {
                float angle = (float)rng.NextDouble() * Mathf.PI * 2f;
                float dist = Mathf.Sqrt((float)rng.NextDouble()) * 0.96f;

                float lx = Mathf.Cos(angle) * config.hillRadiusXZ.x * dist;
                float lz = Mathf.Sin(angle) * config.hillRadiusXZ.y * dist;

                float wx = config.hillCenterXZ.x + lx * hillCos + lz * hillSin;
                float wz = config.hillCenterXZ.y - lx * hillSin + lz * hillCos;

                if (wx < -halfW || wx > halfW || wz < -halfD || wz > halfD)
                {
                    continue;
                }

                // Reject trees inside Krish's Estate block footprint + clearance.
                float edx0 = wx - estate.centerXZ.x;
                float edz0 = wz - estate.centerXZ.y;
                float elx = edx0 * estateCos - edz0 * estateSin;
                float elz = edx0 * estateSin + edz0 * estateCos;
                if (Mathf.Abs(elx) <= halfEstateX && Mathf.Abs(elz) <= halfEstateZ)
                {
                    continue;
                }

                float wy = EvaluateHillHeight(config, wx, wz);
                if (wy < config.forestMinElevation || wy > maxElevation)
                {
                    continue;
                }

                float radius = Mathf.Lerp(config.treeRadiusRange.x, config.treeRadiusRange.y, (float)rng.NextDouble());
                float height = Mathf.Lerp(config.treeHeightRange.x, config.treeHeightRange.y, (float)rng.NextDouble());
                float yaw = (float)rng.NextDouble() * Mathf.PI * 2f;

                // Sink base slightly into the slope so crowns never float on steep edges.
                Vector3 baseCenter = new Vector3(wx, wy - 1.5f, wz);
                Vector3 apex = baseCenter + new Vector3(0f, height, 0f);

                for (int s = 0; s < sides; s++)
                {
                    float a0 = yaw + (s / (float)sides) * Mathf.PI * 2f;
                    float a1 = yaw + ((s + 1) / (float)sides) * Mathf.PI * 2f;

                    Vector3 b0 = baseCenter + new Vector3(Mathf.Cos(a0) * radius, 0f, Mathf.Sin(a0) * radius);
                    Vector3 b1 = baseCenter + new Vector3(Mathf.Cos(a1) * radius, 0f, Mathf.Sin(a1) * radius);

                    int baseIdx = vertices.Count;
                    // Outward-upward normal: Cross(b1 - apex, b0 - apex).
                    vertices.Add(apex);
                    vertices.Add(b1);
                    vertices.Add(b0);

                    uvs.Add(new Vector2(0.5f, 1f));
                    uvs.Add(new Vector2(1f, 0f));
                    uvs.Add(new Vector2(0f, 0f));

                    triangles.Add(baseIdx);
                    triangles.Add(baseIdx + 1);
                    triangles.Add(baseIdx + 2);
                }

                placed++;
            }

            mesh.SetVertices(vertices);
            mesh.SetUVs(0, uvs);
            mesh.SetTriangles(triangles, 0);
            mesh.RecalculateNormals();
            mesh.RecalculateBounds();
            return mesh;
        }

        private static DistrictSpec FindEstateDistrict(CityLayoutConfig config)
        {
            if (config.districts != null)
            {
                for (int i = 0; i < config.districts.Length; i++)
                {
                    if (config.districts[i].displayName == "Krish's Estate")
                    {
                        return config.districts[i];
                    }
                }
            }

            return new DistrictSpec
            {
                displayName = "Krish's Estate",
                centerXZ = config.hillPlateauCenterXZ,
                sizeXZ = new Vector2(260f, 180f),
                rotationY = 0f
            };
        }
    }
}
