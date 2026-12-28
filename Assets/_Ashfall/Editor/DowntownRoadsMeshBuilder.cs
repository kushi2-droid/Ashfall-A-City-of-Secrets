using System.Collections.Generic;
using UnityEngine;

namespace Ashfall.Editor
{
    public static class DowntownRoadsMeshBuilder
    {
        /// <summary>
        /// Builds a flat ring/annulus mesh on the XZ plane with +Y normals (CW from above in Unity).
        /// </summary>
        public static Mesh BuildAnnulusMesh(string name, float innerRadius, float outerRadius, int segments)
        {
            var mesh = new Mesh { name = name };
            int segs = Mathf.Max(12, segments);
            var vertices = new Vector3[segs * 2];
            var normals = new Vector3[segs * 2];
            var uvs = new Vector2[segs * 2];
            var triangles = new int[segs * 6];

            for (int i = 0; i < segs; i++)
            {
                float angle = (i / (float)segs) * Mathf.PI * 2f;
                float cos = Mathf.Cos(angle);
                float sin = Mathf.Sin(angle);

                int innerIdx = i * 2;
                int outerIdx = innerIdx + 1;

                vertices[innerIdx] = new Vector3(cos * innerRadius, 0f, sin * innerRadius);
                vertices[outerIdx] = new Vector3(cos * outerRadius, 0f, sin * outerRadius);
                normals[innerIdx] = Vector3.up;
                normals[outerIdx] = Vector3.up;

                float u = i / (float)segs;
                uvs[innerIdx] = new Vector2(u, 0f);
                uvs[outerIdx] = new Vector2(u, 1f);
            }

            int tri = 0;
            for (int i = 0; i < segs; i++)
            {
                int next = (i + 1) % segs;
                int iCurr = i * 2;
                int oCurr = iCurr + 1;
                int iNext = next * 2;
                int oNext = iNext + 1;

                // Angle increases CCW from +Y, so (iCurr, iNext, oCurr) is CW from above (+Y normal).
                triangles[tri++] = iCurr;
                triangles[tri++] = iNext;
                triangles[tri++] = oCurr;

                triangles[tri++] = iNext;
                triangles[tri++] = oNext;
                triangles[tri++] = oCurr;
            }

            mesh.vertices = vertices;
            mesh.normals = normals;
            mesh.uv = uvs;
            mesh.triangles = triangles;
            mesh.RecalculateBounds();
            return mesh;
        }

        /// <summary>
        /// Builds 4 curved sidewalk promenade arcs around the roundabout, cleanly leaving
        /// openings for the 4 cardinal avenues (N, S, E, W). +Y normals.
        /// </summary>
        public static Mesh BuildPromenadeArcsMesh(
            string name,
            float innerRadius,
            float outerRadius,
            float avenueHalfWidth,
            int segmentsPerArc)
        {
            var mesh = new Mesh { name = name };
            int segs = Mathf.Max(6, segmentsPerArc);
            float gapHalfAngle = Mathf.Asin(Mathf.Clamp01(avenueHalfWidth / Mathf.Max(1f, innerRadius)));
            float[] quadStarts = { gapHalfAngle, Mathf.PI * 0.5f + gapHalfAngle, Mathf.PI + gapHalfAngle, Mathf.PI * 1.5f + gapHalfAngle };
            float arcLen = Mathf.PI * 0.5f - gapHalfAngle * 2f;
            if (arcLen <= 0.01f)
            {
                return mesh;
            }

            int vertsPerArc = (segs + 1) * 2;
            var vertices = new Vector3[4 * vertsPerArc];
            var normals = new Vector3[4 * vertsPerArc];
            var uvs = new Vector2[4 * vertsPerArc];
            var triangles = new int[4 * segs * 6];

            int tri = 0;
            for (int q = 0; q < 4; q++)
            {
                int vStart = q * vertsPerArc;
                for (int i = 0; i <= segs; i++)
                {
                    float t = i / (float)segs;
                    float angle = quadStarts[q] + t * arcLen;
                    float cos = Mathf.Cos(angle);
                    float sin = Mathf.Sin(angle);

                    int innerIdx = vStart + i * 2;
                    int outerIdx = innerIdx + 1;
                    vertices[innerIdx] = new Vector3(cos * innerRadius, 0f, sin * innerRadius);
                    vertices[outerIdx] = new Vector3(cos * outerRadius, 0f, sin * outerRadius);
                    normals[innerIdx] = Vector3.up;
                    normals[outerIdx] = Vector3.up;
                    uvs[innerIdx] = new Vector2(t, 0f);
                    uvs[outerIdx] = new Vector2(t, 1f);
                }

                for (int i = 0; i < segs; i++)
                {
                    int iCurr = vStart + i * 2;
                    int oCurr = iCurr + 1;
                    int iNext = iCurr + 2;
                    int oNext = iCurr + 3;

                    triangles[tri++] = iCurr;
                    triangles[tri++] = iNext;
                    triangles[tri++] = oCurr;

                    triangles[tri++] = iNext;
                    triangles[tri++] = oNext;
                    triangles[tri++] = oCurr;
                }
            }

            mesh.vertices = vertices;
            mesh.normals = normals;
            mesh.uv = uvs;
            mesh.triangles = triangles;
            mesh.RecalculateBounds();
            return mesh;
        }

        /// <summary>
        /// Builds a flat filled disc mesh on the XZ plane with +Y normals.
        /// </summary>
        public static Mesh BuildDiscMesh(string name, float radius, int segments)
        {
            var mesh = new Mesh { name = name };
            int segs = Mathf.Max(12, segments);
            var vertices = new Vector3[segs + 1];
            var normals = new Vector3[segs + 1];
            var uvs = new Vector2[segs + 1];
            var triangles = new int[segs * 3];

            vertices[0] = Vector3.zero;
            normals[0] = Vector3.up;
            uvs[0] = new Vector2(0.5f, 0.5f);

            for (int i = 0; i < segs; i++)
            {
                float angle = (i / (float)segs) * Mathf.PI * 2f;
                float cos = Mathf.Cos(angle);
                float sin = Mathf.Sin(angle);

                vertices[1 + i] = new Vector3(cos * radius, 0f, sin * radius);
                normals[1 + i] = Vector3.up;
                uvs[1 + i] = new Vector2(0.5f + cos * 0.5f, 0.5f + sin * 0.5f);
            }

            int tri = 0;
            for (int i = 0; i < segs; i++)
            {
                int curr = 1 + i;
                int next = 1 + (i + 1) % segs;
                triangles[tri++] = 0;
                triangles[tri++] = next;
                triangles[tri++] = curr;
            }

            mesh.vertices = vertices;
            mesh.normals = normals;
            mesh.uv = uvs;
            mesh.triangles = triangles;
            mesh.RecalculateBounds();
            return mesh;
        }

        /// <summary>
        /// Combines axis-aligned flat rectangular quads into a single mesh (1 draw call).
        /// </summary>
        public static Mesh BuildCombinedRectsMesh(string name, List<Rect> rectsXZ)
        {
            var mesh = new Mesh { name = name };
            int count = rectsXZ.Count;
            if (count == 0)
            {
                return mesh;
            }

            var vertices = new Vector3[count * 4];
            var normals = new Vector3[count * 4];
            var uvs = new Vector2[count * 4];
            var triangles = new int[count * 6];

            for (int i = 0; i < count; i++)
            {
                Rect r = rectsXZ[i];
                int vBase = i * 4;
                int tBase = i * 6;

                // NW, NE, SW, SE
                vertices[vBase + 0] = new Vector3(r.xMin, 0f, r.yMax);
                vertices[vBase + 1] = new Vector3(r.xMax, 0f, r.yMax);
                vertices[vBase + 2] = new Vector3(r.xMin, 0f, r.yMin);
                vertices[vBase + 3] = new Vector3(r.xMax, 0f, r.yMin);

                normals[vBase + 0] = Vector3.up;
                normals[vBase + 1] = Vector3.up;
                normals[vBase + 2] = Vector3.up;
                normals[vBase + 3] = Vector3.up;

                uvs[vBase + 0] = new Vector2(0f, 1f);
                uvs[vBase + 1] = new Vector2(1f, 1f);
                uvs[vBase + 2] = new Vector2(0f, 0f);
                uvs[vBase + 3] = new Vector2(1f, 0f);

                triangles[tBase + 0] = vBase + 0;
                triangles[tBase + 1] = vBase + 1;
                triangles[tBase + 2] = vBase + 2;

                triangles[tBase + 3] = vBase + 1;
                triangles[tBase + 4] = vBase + 3;
                triangles[tBase + 5] = vBase + 2;
            }

            mesh.vertices = vertices;
            mesh.normals = normals;
            mesh.uv = uvs;
            mesh.triangles = triangles;
            mesh.RecalculateBounds();
            return mesh;
        }

        /// <summary>
        /// Builds a single combined dashed lane ring mesh around the roundabout.
        /// </summary>
        public static Mesh BuildDashedRingMesh(string name, float radius, float width, int dashCount)
        {
            var mesh = new Mesh { name = name };
            int count = Mathf.Max(8, dashCount);
            float halfW = width * 0.5f;
            float inner = radius - halfW;
            float outer = radius + halfW;
            float step = (Mathf.PI * 2f) / count;
            float arcSpan = step * 0.52f;

            var vertices = new Vector3[count * 4];
            var normals = new Vector3[count * 4];
            var uvs = new Vector2[count * 4];
            var triangles = new int[count * 6];

            for (int i = 0; i < count; i++)
            {
                float a0 = i * step;
                float a1 = a0 + arcSpan;
                float c0 = Mathf.Cos(a0);
                float s0 = Mathf.Sin(a0);
                float c1 = Mathf.Cos(a1);
                float s1 = Mathf.Sin(a1);

                int vBase = i * 4;
                int tBase = i * 6;

                vertices[vBase + 0] = new Vector3(c0 * inner, 0f, s0 * inner);
                vertices[vBase + 1] = new Vector3(c1 * inner, 0f, s1 * inner);
                vertices[vBase + 2] = new Vector3(c0 * outer, 0f, s0 * outer);
                vertices[vBase + 3] = new Vector3(c1 * outer, 0f, s1 * outer);

                for (int k = 0; k < 4; k++) normals[vBase + k] = Vector3.up;
                uvs[vBase + 0] = new Vector2(0f, 0f);
                uvs[vBase + 1] = new Vector2(1f, 0f);
                uvs[vBase + 2] = new Vector2(0f, 1f);
                uvs[vBase + 3] = new Vector2(1f, 1f);

                triangles[tBase + 0] = vBase + 0;
                triangles[tBase + 1] = vBase + 1;
                triangles[tBase + 2] = vBase + 2;

                triangles[tBase + 3] = vBase + 1;
                triangles[tBase + 4] = vBase + 3;
                triangles[tBase + 5] = vBase + 2;
            }

            mesh.vertices = vertices;
            mesh.normals = normals;
            mesh.uv = uvs;
            mesh.triangles = triangles;
            mesh.RecalculateBounds();
            return mesh;
        }
    }
}
