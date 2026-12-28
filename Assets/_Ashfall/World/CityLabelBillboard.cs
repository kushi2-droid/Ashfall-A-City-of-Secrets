using UnityEngine;
using UnityEngine.Rendering;

namespace Ashfall.World
{
    /// <summary>
    /// Keeps district label pills upright and facing the rendering camera in both Edit Mode and Play Mode.
    /// Zero per-frame Update overhead; hooks URP beginCameraRendering (and Built-in fallback via onPreCull).
    /// When orthographicOnly is true, hides child renderers from perspective gameplay cameras so
    /// oversized map labels don't float over street-level skylines.
    /// </summary>
    [ExecuteAlways]
    public class CityLabelBillboard : MonoBehaviour
    {
        [SerializeField] private bool orthographicOnly;

        private Renderer[] _childRenderers;

        public void Configure(bool showOnOrthographicOnly)
        {
            orthographicOnly = showOnOrthographicOnly;
        }

        private void Awake()
        {
            CacheRenderers();
        }

        private void OnEnable()
        {
            CacheRenderers();
            RenderPipelineManager.beginCameraRendering += OnBeginCameraRendering;
            Camera.onPreCull += FaceCamera;
        }

        private void OnDisable()
        {
            RenderPipelineManager.beginCameraRendering -= OnBeginCameraRendering;
            Camera.onPreCull -= FaceCamera;
        }

        private void OnBeginCameraRendering(ScriptableRenderContext context, Camera cam)
        {
            FaceCamera(cam);
        }

        private void FaceCamera(Camera cam)
        {
            if (cam == null)
            {
                return;
            }

            if (orthographicOnly)
            {
                bool show = cam.orthographic || cam.cameraType == CameraType.SceneView;
                SetRenderersVisible(show);
                if (!show)
                {
                    return;
                }
            }

            // Label front face (-Z) faces the camera when aligned to cam.transform.rotation.
            transform.rotation = cam.transform.rotation;
        }

        private void CacheRenderers()
        {
            if (_childRenderers == null || _childRenderers.Length == 0)
            {
                _childRenderers = GetComponentsInChildren<Renderer>(true);
            }
        }

        private void SetRenderersVisible(bool visible)
        {
            CacheRenderers();
            for (int i = 0; i < _childRenderers.Length; i++)
            {
                if (_childRenderers[i] != null && _childRenderers[i].enabled != visible)
                {
                    _childRenderers[i].enabled = visible;
                }
            }
        }
    }
}
