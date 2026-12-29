using System.Collections.Generic;
using UnityEditor;
using UnityEngine;

namespace Ashfall.Editor
{
    /// <summary>
    /// Collects sculpted architectural parts per building (individual window bays, sills, frames,
    /// awnings with stripes, AC units, balconies, fire escapes, water towers on stilts, hipped
    /// roofs, chimneys, doors & signage) and merges them by Material into clean WebGL-fast static
    /// meshes — high architectural detail with minimal GameObjects and draw calls.
    /// </summary>
    public sealed class BuildingMeshFactory
    {
        private readonly Dictionary<Material, List<CombineInstance>> _buckets =
            new Dictionary<Material, List<CombineInstance>>();

        private static Mesh _cubeMesh;
        private static Mesh _cylMesh;

        private static Mesh CubeMesh
        {
            get
            {
                if (_cubeMesh == null)
                {
                    var go = GameObject.CreatePrimitive(PrimitiveType.Cube);
                    _cubeMesh = go.GetComponent<MeshFilter>().sharedMesh;
                    Object.DestroyImmediate(go);
                }
                return _cubeMesh;
            }
        }

        private static Mesh CylMesh
        {
            get
            {
                if (_cylMesh == null)
                {
                    var go = GameObject.CreatePrimitive(PrimitiveType.Cylinder);
                    _cylMesh = go.GetComponent<MeshFilter>().sharedMesh;
                    Object.DestroyImmediate(go);
                }
                return _cylMesh;
            }
        }

        public void AddBox(Vector3 localPos, Vector3 size, Material mat)
        {
            AddPart(CubeMesh, Matrix4x4.TRS(localPos, Quaternion.identity, size), mat);
        }

        public void AddBoxRot(Vector3 localPos, Quaternion rot, Vector3 size, Material mat)
        {
            AddPart(CubeMesh, Matrix4x4.TRS(localPos, rot, size), mat);
        }

        public void AddCyl(Vector3 localPos, float radius, float height, Material mat)
        {
            AddPart(CylMesh, Matrix4x4.TRS(localPos, Quaternion.identity, new Vector3(radius * 2f, height * 0.5f, radius * 2f)), mat);
        }

        public void AddCylRot(Vector3 localPos, Quaternion rot, float radius, float height, Material mat)
        {
            AddPart(CylMesh, Matrix4x4.TRS(localPos, rot, new Vector3(radius * 2f, height * 0.5f, radius * 2f)), mat);
        }

        public void AddHippedRoof(Vector3 baseCenter, float width, float depth, float height, float ridgeRatio, Material mat)
        {
            float hw = width * 0.5f;
            float hd = depth * 0.5f;
            bool alongX = width >= depth;
            float ridgeHalf = (alongX ? hw : hd) * Mathf.Clamp01(ridgeRatio);

            Vector3 bl = new Vector3(-hw, 0f, -hd);
            Vector3 br = new Vector3(hw, 0f, -hd);
            Vector3 fr = new Vector3(hw, 0f, hd);
            Vector3 fl = new Vector3(-hw, 0f, hd);
            Vector3 r0 = alongX ? new Vector3(-ridgeHalf, height, 0f) : new Vector3(0f, height, -ridgeHalf);
            Vector3 r1 = alongX ? new Vector3(ridgeHalf, height, 0f) : new Vector3(0f, height, ridgeHalf);

            var verts = new List<Vector3>();
            void Tri(Vector3 a, Vector3 b, Vector3 c)
            {
                verts.Add(a); verts.Add(b); verts.Add(c);
            }

            if (alongX)
            {
                // Front & back trapezoids
                Tri(bl, r0, br); Tri(br, r0, r1);
                Tri(fr, r1, fl); Tri(fl, r1, r0);
                // Side triangles
                Tri(fl, r0, bl);
                Tri(br, r1, fr);
            }
            else
            {
                // Left & right trapezoids
                Tri(fl, r1, bl); Tri(bl, r1, r0);
                Tri(br, r0, fr); Tri(fr, r0, r1);
                // Front & back triangles
                Tri(bl, r0, br);
                Tri(fr, r1, fl);
            }

            Mesh m = new Mesh { name = "HippedRoof" };
            int[] tris = new int[verts.Count];
            for (int i = 0; i < tris.Length; i++) tris[i] = i;
            m.SetVertices(verts);
            m.SetTriangles(tris, 0);
            m.RecalculateNormals();
            m.RecalculateBounds();
            AddPart(m, Matrix4x4.TRS(baseCenter, Quaternion.identity, Vector3.one), mat);
        }

        public void AddPart(Mesh mesh, Matrix4x4 trs, Material mat)
        {
            if (mesh == null || mat == null) return;
            if (!_buckets.TryGetValue(mat, out List<CombineInstance> list))
            {
                list = new List<CombineInstance>(32);
                _buckets[mat] = list;
            }
            list.Add(new CombineInstance { mesh = mesh, transform = trs });
        }

        /// <summary>
        /// Emits one merged static MeshFilter+MeshRenderer per distinct Material inside host.
        /// Saves meshes under assetFolder so scenes stay clean and WebGL-bundled.
        /// </summary>
        public int CommitTo(Transform host, string buildingName, string assetFolder)
        {
            int idx = 0;
            foreach (var kvp in _buckets)
            {
                Material mat = kvp.Key;
                List<CombineInstance> items = kvp.Value;
                if (items.Count == 0) continue;

                Mesh merged = new Mesh { name = $"{buildingName}_{mat.name}_{idx}" };
                int totalVerts = 0;
                for (int i = 0; i < items.Count; i++) totalVerts += items[i].mesh.vertexCount;
                if (totalVerts > 65000) merged.indexFormat = UnityEngine.Rendering.IndexFormat.UInt32;

                merged.CombineMeshes(items.ToArray(), true, true);
                merged.RecalculateBounds();
                merged.Optimize();

                string safeMat = mat.name.Replace(" ", "_");
                AssetDatabase.CreateAsset(merged, $"{assetFolder}/{buildingName}_{safeMat}_{idx}.asset");

                GameObject partGo = new GameObject($"Detail_{safeMat}");
                partGo.transform.SetParent(host, false);
                partGo.AddComponent<MeshFilter>().sharedMesh = merged;
                partGo.AddComponent<MeshRenderer>().sharedMaterial = mat;
                partGo.isStatic = true;
                idx++;
            }
            _buckets.Clear();
            return idx;
        }
    }
}
