using UnityEngine;

namespace Ashfall.Chapter1
{
    /// <summary>
    /// World marker for one of Chapter 1's seven Cafe inspection areas.
    /// Pulses softly when uninspected and switches to a calm teal tint once recorded.
    /// </summary>
    public class InspectionHotspot : MonoBehaviour
    {
        [SerializeField] private string clueId;
        [SerializeField] private string title;
        [SerializeField] private float interactRadius = 2.6f;
        [SerializeField] private Transform markerVisual;
        [SerializeField] private Renderer markerRenderer;

        private static readonly Color UninspectedColor = new Color32(248, 198, 68, 255);
        private static readonly Color InspectedColor = new Color32(62, 196, 174, 255);
        private Vector3 _baseLocalPos;
        private bool _isDiscovered;
        private MaterialPropertyBlock _mpb;

        public string ClueId => clueId;
        public string Title => title;
        public float InteractRadius => interactRadius;
        public bool IsDiscovered => _isDiscovered;

        public void Configure(
            string id,
            string displayTitle,
            float radius,
            Transform visual,
            Renderer rend)
        {
            clueId = id;
            title = displayTitle;
            interactRadius = Mathf.Max(1.2f, radius);
            markerVisual = visual;
            markerRenderer = rend;
            if (markerVisual != null)
            {
                _baseLocalPos = markerVisual.localPosition;
            }
            ApplyColor(false);
        }

        public void SetDiscovered(bool discovered)
        {
            _isDiscovered = discovered;
            ApplyColor(discovered);
        }

        private void Awake()
        {
            if (markerVisual != null)
            {
                _baseLocalPos = markerVisual.localPosition;
            }
            ApplyColor(_isDiscovered);
        }

        private void Update()
        {
            if (markerVisual == null)
            {
                return;
            }

            float bob = Mathf.Sin(Time.time * 3.2f) * (_isDiscovered ? 0.03f : 0.08f);
            markerVisual.localPosition = _baseLocalPos + new Vector3(0f, bob, 0f);
            markerVisual.Rotate(0f, (_isDiscovered ? 24f : 72f) * Time.deltaTime, 0f, Space.Self);
        }

        private void ApplyColor(bool discovered)
        {
            if (markerRenderer == null)
            {
                return;
            }

            if (_mpb == null)
            {
                _mpb = new MaterialPropertyBlock();
            }

            Color c = discovered ? InspectedColor : UninspectedColor;
            _mpb.SetColor("_BaseColor", c);
            _mpb.SetColor("_Color", c);
            markerRenderer.SetPropertyBlock(_mpb);
        }
    }
}
