using UnityEngine;

namespace Ashfall.Data
{
    [CreateAssetMenu(fileName = "NoirAtmosphereConfig", menuName = "Ashfall/Noir Atmosphere Config")]
    public class NoirAtmosphereConfig : ScriptableObject
    {
        [Header("Twilight Coastal Dusk Sky & Fog")]
        public Color skyZenithColor = new Color32(72, 92, 126, 255);
        public Color skyHorizonColor = new Color32(196, 168, 146, 255);
        public Color groundBounceColor = new Color32(138, 134, 148, 255);
        public Color fogColor = new Color32(138, 134, 148, 255);
        public float fogStartDistance = 240f;
        public float fogEndDistance = 1550f;

        [Header("Warm Dusk Key Sun")]
        public Vector3 sunEulerAngles = new Vector3(24f, -42f, 0f);
        public Color sunColor = new Color32(255, 214, 166, 255);
        public float sunIntensity = 1.28f;

        [Header("Trilight Ambient Fill (keeps clues readable!)")]
        public Color ambientSkyColor = new Color32(124, 146, 178, 255);
        public Color ambientEquatorColor = new Color32(154, 138, 128, 255);
        public Color ambientGroundColor = new Color32(68, 66, 70, 255);

        [Header("Ground Glow Accents")]
        public Color lampPoolColor = new Color(1f, 0.84f, 0.52f, 0.18f);
        public Color headlightBeamColor = new Color(1f, 0.94f, 0.72f, 0.22f);
    }
}
