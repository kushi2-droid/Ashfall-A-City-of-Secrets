using Ashfall.CameraRig;
using Ashfall.Data;
using Ashfall.Player;
using Ashfall.Vehicles;
using UnityEngine;
#if ENABLE_INPUT_SYSTEM
using UnityEngine.InputSystem;
#endif

namespace Ashfall.Chapter1
{
    /// <summary>
    /// Coordinates Chapter 1 ("The Last Cup"): 7 Cafe inspection hotspots, clue card display,
    /// notebook toggle [J], 3-step deduction checkpoint, and WebGL-safe PlayerPrefs persistence.
    /// </summary>
    public class Chapter1Manager : MonoBehaviour
    {
        private const string SaveKey = "Ashfall_Ch1_Save_v1";

        [SerializeField] private Chapter1Config config;
        [SerializeField] private ArjunMovementController player;
        [SerializeField] private HighAngledFollowCamera followCamera;
        [SerializeField] private PlayerVehicleInteraction vehicleInteraction;
        [SerializeField] private InspectionHotspot[] hotspots;
        [SerializeField] private GameObject outdoorEntryBeacon;
        [SerializeField] private bool enablePersistence = true;

        private Chapter1State _state;
        private InspectionHotspot _nearbyHotspot;
        private InspectionClueDef? _activeClueCard;
        private bool _notebookOpen;
        private bool _endingDismissed;
        private string _toastText = "";
        private float _toastTimer;

        public Chapter1Config Config => config;
        public Chapter1State State => _state;
        public InspectionHotspot NearbyHotspot => _nearbyHotspot;
        public InspectionClueDef? ActiveClueCard => _activeClueCard;
        public bool NotebookOpen => _notebookOpen;
        public bool ShowingEnding => _state != null && _state.IsSolved && !_endingDismissed;
        public bool ShowingIntro => _state != null && _state.Phase == Chapter1Phase.Intro;
        public string ToastText => _toastTimer > 0f ? _toastText : "";

        public bool IsModalBlocking =>
            ShowingIntro ||
            _activeClueCard.HasValue ||
            _notebookOpen ||
            (_state != null && _state.Phase == Chapter1Phase.DeductionActive) ||
            ShowingEnding;

        public void Configure(
            Chapter1Config chapterConfig,
            ArjunMovementController arjun,
            HighAngledFollowCamera cam,
            PlayerVehicleInteraction vehInteract,
            InspectionHotspot[] ch1Hotspots,
            GameObject entryBeacon)
        {
            config = chapterConfig;
            player = arjun;
            followCamera = cam;
            vehicleInteraction = vehInteract;
            hotspots = ch1Hotspots;
            outdoorEntryBeacon = entryBeacon;
            InitializeState(false);
        }

        private void Awake()
        {
            InitializeState(enablePersistence);
        }

        private void InitializeState(bool loadSave)
        {
            if (config == null)
            {
                return;
            }

            _state = new Chapter1State(config);
            if (loadSave && PlayerPrefs.HasKey(SaveKey))
            {
                _state.LoadFromJson(PlayerPrefs.GetString(SaveKey));
            }
            SyncHotspotVisuals();
            UpdateEntryBeacon();
        }

        private void Update()
        {
            if (_state == null || config == null)
            {
                return;
            }

            if (_toastTimer > 0f)
            {
                _toastTimer -= Time.deltaTime;
            }

            bool mapOpen = followCamera != null && followCamera.ShowingMap;
            if (mapOpen)
            {
                UpdatePlayerBlock();
                return;
            }

            // Dismiss Intro
            if (ShowingIntro)
            {
                UpdatePlayerBlock();
                if (WasConfirmPressed() || WasKeyPressed(KeyCode.E))
                {
                    StartInvestigation();
                }
                return;
            }

            // Close Ending card
            if (ShowingEnding)
            {
                UpdatePlayerBlock();
                if (WasKeyPressed(KeyCode.Escape))
                {
                    DismissEndingToExplore();
                }
                return;
            }

            // Close active clue card
            if (_activeClueCard.HasValue)
            {
                UpdatePlayerBlock();
                if (WasKeyPressed(KeyCode.E) || WasConfirmPressed() || WasKeyPressed(KeyCode.Escape))
                {
                    CloseClueCard();
                }
                return;
            }

            // Deduction checkpoint shortcuts
            if (_state.Phase == Chapter1Phase.DeductionActive)
            {
                UpdatePlayerBlock();
                if (WasKeyPressed(KeyCode.Escape) || WasKeyPressed(KeyCode.J))
                {
                    CloseNotebookAndDeduction();
                    return;
                }
                if (WasKeyPressed(KeyCode.Alpha1)) SubmitDeductionOption(0);
                else if (WasKeyPressed(KeyCode.Alpha2)) SubmitDeductionOption(1);
                else if (WasKeyPressed(KeyCode.Alpha3)) SubmitDeductionOption(2);
                return;
            }

            // Toggle Notebook / Deduction Ready [J]
            if (WasKeyPressed(KeyCode.J))
            {
                if (_notebookOpen)
                {
                    _notebookOpen = false;
                }
                else if (_state.AllCluesFound && !_state.IsSolved)
                {
                    _state.TryEnterDeduction();
                }
                else
                {
                    _notebookOpen = true;
                }
                UpdatePlayerBlock();
                return;
            }

            if (_notebookOpen)
            {
                UpdatePlayerBlock();
                if (WasKeyPressed(KeyCode.Escape))
                {
                    _notebookOpen = false;
                }
                return;
            }

            UpdatePlayerBlock();
            UpdateEntryBeacon();

            // Disable clue inspection while driving a vehicle.
            if (vehicleInteraction != null && vehicleInteraction.ActiveVehicle != null)
            {
                _nearbyHotspot = null;
                return;
            }

            _nearbyHotspot = FindNearestHotspot();
            if (_nearbyHotspot != null && WasKeyPressed(KeyCode.E))
            {
                InspectHotspot(_nearbyHotspot);
            }
        }

        public void StartInvestigation()
        {
            if (_state == null) return;
            _state.BeginInvestigation();
            SaveProgress();
            UpdatePlayerBlock();
            ShowToast("Head inside the CAFE (east door) and inspect all 7 areas.");
        }

        public void InspectHotspot(InspectionHotspot hotspot)
        {
            if (hotspot == null || config == null || config.clues == null || _state == null)
            {
                return;
            }

            for (int i = 0; i < config.clues.Length; i++)
            {
                if (config.clues[i].clueId == hotspot.ClueId)
                {
                    bool isNew = _state.DiscoverClue(hotspot.ClueId);
                    hotspot.SetDiscovered(true);
                    _activeClueCard = config.clues[i];
                    SaveProgress();
                    UpdatePlayerBlock();
                    UpdateEntryBeacon();

                    if (isNew && _state.AllCluesFound && !_state.IsSolved)
                    {
                        ShowToast("All 7 clues gathered! Press [J] to make your deduction.");
                    }
                    else if (isNew)
                    {
                        ShowToast($"Clue logged ({_state.DiscoveredCount}/{_state.TotalClues}): {config.clues[i].title}");
                    }
                    return;
                }
            }
        }

        public void CloseClueCard()
        {
            _activeClueCard = null;
            UpdatePlayerBlock();
        }

        public void ToggleNotebook()
        {
            if (_state == null || ShowingIntro || ShowingEnding) return;
            _activeClueCard = null;
            if (_state.Phase == Chapter1Phase.DeductionActive)
            {
                _state.LeaveDeduction();
                _notebookOpen = false;
            }
            else if (_notebookOpen)
            {
                _notebookOpen = false;
            }
            else
            {
                _notebookOpen = true;
            }
            UpdatePlayerBlock();
        }

        public void OpenDeductionCheckpoint()
        {
            if (_state == null) return;
            _activeClueCard = null;
            _notebookOpen = false;
            if (_state.TryEnterDeduction())
            {
                SaveProgress();
            }
            UpdatePlayerBlock();
        }

        public void CloseNotebookAndDeduction()
        {
            _notebookOpen = false;
            if (_state != null)
            {
                _state.LeaveDeduction();
            }
            UpdatePlayerBlock();
        }

        public void SubmitDeductionOption(int optionIndex)
        {
            if (_state == null) return;
            DeductionSubmitOutcome outcome = _state.SubmitAnswer(optionIndex);
            SaveProgress();

            if (outcome == DeductionSubmitOutcome.WrongResetToCheckpoint)
            {
                ShowToast("3rd contradiction — reset to deduction checkpoint!");
            }
            else if (outcome == DeductionSubmitOutcome.CorrectSolved)
            {
                _endingDismissed = false;
                ShowToast("Case Closed!");
            }
            UpdatePlayerBlock();
        }

        public void DismissEndingToExplore()
        {
            _endingDismissed = true;
            UpdatePlayerBlock();
        }

        public void ReplayChapter()
        {
            if (_state == null) return;
            _state.ResetChapter();
            _activeClueCard = null;
            _notebookOpen = false;
            _endingDismissed = false;
            PlayerPrefs.DeleteKey(SaveKey);
            PlayerPrefs.Save();
            SyncHotspotVisuals();
            UpdateEntryBeacon();
            UpdatePlayerBlock();
        }

        private InspectionHotspot FindNearestHotspot()
        {
            if (hotspots == null || player == null)
            {
                return null;
            }

            Vector3 pPos = player.transform.position;
            InspectionHotspot best = null;
            float bestDist = float.MaxValue;

            for (int i = 0; i < hotspots.Length; i++)
            {
                InspectionHotspot h = hotspots[i];
                if (h == null) continue;
                Vector3 delta = h.transform.position - pPos;
                delta.y = 0f;
                float d = delta.magnitude;
                if (d <= h.InteractRadius && d < bestDist)
                {
                    bestDist = d;
                    best = h;
                }
            }
            return best;
        }

        private void SyncHotspotVisuals()
        {
            if (hotspots == null || _state == null) return;
            for (int i = 0; i < hotspots.Length; i++)
            {
                if (hotspots[i] != null)
                {
                    hotspots[i].SetDiscovered(_state.HasClue(hotspots[i].ClueId));
                }
            }
        }

        private void UpdateEntryBeacon()
        {
            if (outdoorEntryBeacon != null && _state != null)
            {
                outdoorEntryBeacon.SetActive(!_state.IsSolved && _state.DiscoveredCount == 0);
            }
        }

        private void UpdatePlayerBlock()
        {
            if (player == null) return;
            bool mapOpen = followCamera != null && followCamera.ShowingMap;
            player.SetInputBlocked(mapOpen || IsModalBlocking);
        }

        private void SaveProgress()
        {
            if (!enablePersistence || _state == null) return;
            PlayerPrefs.SetString(SaveKey, _state.ToJson());
            PlayerPrefs.Save();
        }

        private void ShowToast(string msg)
        {
            _toastText = msg;
            _toastTimer = 4.0f;
        }

        private static bool WasConfirmPressed()
        {
#if ENABLE_INPUT_SYSTEM
            Keyboard kb = Keyboard.current;
            return kb != null && (kb.enterKey.wasPressedThisFrame || kb.spaceKey.wasPressedThisFrame);
#else
            return Input.GetKeyDown(KeyCode.Return) || Input.GetKeyDown(KeyCode.Space);
#endif
        }

        private static bool WasKeyPressed(KeyCode key)
        {
#if ENABLE_INPUT_SYSTEM
            Keyboard kb = Keyboard.current;
            if (kb == null) return false;
            switch (key)
            {
                case KeyCode.E: return kb.eKey.wasPressedThisFrame;
                case KeyCode.J: return kb.jKey.wasPressedThisFrame;
                case KeyCode.Escape: return kb.escapeKey.wasPressedThisFrame;
                case KeyCode.Alpha1: return kb.digit1Key.wasPressedThisFrame;
                case KeyCode.Alpha2: return kb.digit2Key.wasPressedThisFrame;
                case KeyCode.Alpha3: return kb.digit3Key.wasPressedThisFrame;
                default: return false;
            }
#else
            return Input.GetKeyDown(key);
#endif
        }
    }
}
