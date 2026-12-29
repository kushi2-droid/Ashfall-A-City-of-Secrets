using Ashfall.Chapter1;
using Ashfall.Data;
using UnityEngine;

namespace Ashfall.UI
{
    /// <summary>
    /// Crisp zero-asset noir detective UI for Chapter 1 ("The Last Cup").
    /// Uses lightweight IMGUI styled panels so WebGL build stays tiny and crisp at 960x600+.
    /// </summary>
    public class Chapter1Hud : MonoBehaviour
    {
        [SerializeField] private Chapter1Manager manager;

        private GUIStyle _panelStyle;
        private GUIStyle _titleStyle;
        private GUIStyle _bodyStyle;
        private GUIStyle _mutedStyle;
        private GUIStyle _buttonStyle;
        private GUIStyle _accentButtonStyle;
        private GUIStyle _promptStyle;
        private GUIStyle _gotchaStyle;
        private GUIStyle _warnStyle;
        private GUIStyle _chipStyle;
        private Vector2 _notebookScroll;

        public void Configure(Chapter1Manager chapterManager)
        {
            manager = chapterManager;
        }

        private void OnGUI()
        {
            if (manager == null || manager.Config == null || manager.State == null)
            {
                return;
            }

            EnsureStyles();
            Chapter1State st = manager.State;
            Chapter1Config cfg = manager.Config;

            // Always show compact top-right Case Tracker card (clear of top-left ScaleCheckHud)
            DrawTrackerCard(cfg, st);

            // Toast message (placed below top cards so it never overlaps HUD on 960x600 canvases)
            if (!string.IsNullOrEmpty(manager.ToastText))
            {
                float tw = Mathf.Min(420f, Screen.width - 40f);
                Rect tr = new Rect((Screen.width - tw) * 0.5f, 128f, tw, 36f);
                GUI.Box(tr, manager.ToastText, _chipStyle);
            }

            // Priority modal overlays
            if (manager.ShowingIntro)
            {
                DrawIntroOverlay(cfg);
                return;
            }

            if (manager.ShowingEnding)
            {
                DrawEndingOverlay(cfg, st);
                return;
            }

            if (manager.ActiveClueCard.HasValue)
            {
                DrawClueCard(manager.ActiveClueCard.Value, st);
                return;
            }

            if (st.Phase == Chapter1Phase.DeductionActive)
            {
                DrawDeductionOverlay(cfg, st);
                return;
            }

            if (manager.NotebookOpen)
            {
                DrawNotebookOverlay(cfg, st);
                return;
            }

            // Bottom-center live interaction prompt
            InspectionHotspot near = manager.NearbyHotspot;
            if (near != null)
            {
                string tag = near.IsDiscovered ? "Re-inspect" : "Inspect";
                Rect pr = new Rect((Screen.width - 340f) * 0.5f, Screen.height - 68f, 340f, 40f);
                GUI.Box(pr, $"[E] {tag}: {near.Title}", _promptStyle);
            }
            else if (st.AllCluesFound && !st.IsSolved)
            {
                Rect pr = new Rect((Screen.width - 400f) * 0.5f, Screen.height - 68f, 400f, 40f);
                if (GUI.Button(pr, "[J] Open Deduction Checkpoint (7/7 Clues)", _accentButtonStyle))
                {
                    manager.OpenDeductionCheckpoint();
                }
            }
        }

        private void DrawTrackerCard(Chapter1Config cfg, Chapter1State st)
        {
            float w = 268f;
            float h = st.AllCluesFound && !st.IsSolved ? 120f : 102f;
            Rect r = new Rect(Screen.width - w - 14f, 14f, w, h);
            GUI.Box(r, GUIContent.none, _panelStyle);

            GUILayout.BeginArea(new Rect(r.x + 12f, r.y + 8f, r.width - 24f, r.height - 16f));
            GUILayout.Label(cfg.chapterTitle, _titleStyle);
            string status = st.IsSolved
                ? "STATUS: Case Closed"
                : $"Clues: {st.DiscoveredCount} / {st.TotalClues}   Strikes: {st.WrongDeductions}/{st.MaxWrongAllowed}";
            GUILayout.Label(status, _bodyStyle);

            GUILayout.BeginHorizontal();
            if (GUILayout.Button("[J] Notebook", _buttonStyle, GUILayout.Height(24f)))
            {
                manager.ToggleNotebook();
            }
            if (st.AllCluesFound && !st.IsSolved)
            {
                if (GUILayout.Button("Deduce", _accentButtonStyle, GUILayout.Height(24f)))
                {
                    manager.OpenDeductionCheckpoint();
                }
            }
            GUILayout.EndHorizontal();

            if (st.AllCluesFound && !st.IsSolved)
            {
                GUILayout.Label("All 7 areas inspected - ready to solve.", _mutedStyle);
            }
            GUILayout.EndArea();
        }

        private void DrawIntroOverlay(Chapter1Config cfg)
        {
            DrawDimmer();
            Rect r = CenteredRect(520f, 224f);
            GUI.Box(r, GUIContent.none, _panelStyle);

            GUILayout.BeginArea(new Rect(r.x + 24f, r.y + 20f, r.width - 48f, r.height - 40f));
            GUILayout.Label($"ASHFALL - CASE FILE 01", _mutedStyle);
            GUILayout.Space(2f);
            GUILayout.Label(cfg.chapterTitle, _titleStyle);
            GUILayout.Space(10f);
            GUILayout.Label(cfg.introText, _bodyStyle);
            GUILayout.Space(16f);
            if (GUILayout.Button("Begin Investigation  [Enter / E]", _accentButtonStyle, GUILayout.Height(36f)))
            {
                manager.StartInvestigation();
            }
            GUILayout.EndArea();
        }

        private void DrawClueCard(InspectionClueDef clue, Chapter1State st)
        {
            DrawDimmer();
            Rect r = CenteredRect(560f, 240f);
            GUI.Box(r, GUIContent.none, _panelStyle);

            GUILayout.BeginArea(new Rect(r.x + 24f, r.y + 18f, r.width - 48f, r.height - 36f));
            GUILayout.Label($"INSPECTION - {st.DiscoveredCount}/{st.TotalClues} LOGGED", _mutedStyle);
            GUILayout.Space(2f);
            GUILayout.Label(clue.title, _titleStyle);
            GUILayout.Space(10f);
            GUILayout.Label(clue.observationText, _bodyStyle);
            GUILayout.Space(12f);
            GUILayout.Label($"Notebook: {clue.notebookSummary}", _mutedStyle);
            GUILayout.FlexibleSpace();
            if (GUILayout.Button("Close  [E / Enter]", _accentButtonStyle, GUILayout.Height(32f)))
            {
                manager.CloseClueCard();
            }
            GUILayout.EndArea();
        }

        private void DrawNotebookOverlay(Chapter1Config cfg, Chapter1State st)
        {
            DrawDimmer();
            Rect r = CenteredRect(640f, 430f);
            GUI.Box(r, GUIContent.none, _panelStyle);

            GUILayout.BeginArea(new Rect(r.x + 24f, r.y + 18f, r.width - 48f, r.height - 36f));
            GUILayout.Label($"CASE NOTEBOOK - {st.DiscoveredCount} / {st.TotalClues} AREAS INSPECTED", _mutedStyle);
            GUILayout.Label(cfg.chapterTitle, _titleStyle);
            GUILayout.Space(10f);

            _notebookScroll = GUILayout.BeginScrollView(_notebookScroll, false, false);
            if (cfg.clues != null)
            {
                for (int i = 0; i < cfg.clues.Length; i++)
                {
                    InspectionClueDef c = cfg.clues[i];
                    bool found = st.HasClue(c.clueId);
                    string line = found
                        ? $"[x]  {c.title} - {c.notebookSummary}"
                        : $"[ ]  {c.title} - Not yet inspected";
                    GUILayout.Label(line, found ? _bodyStyle : _mutedStyle);
                    GUILayout.Space(5f);
                }
            }
            GUILayout.EndScrollView();

            GUILayout.FlexibleSpace();
            GUILayout.BeginHorizontal();
            if (GUILayout.Button("Close  [J / Esc]", _buttonStyle, GUILayout.Height(34f)))
            {
                manager.CloseNotebookAndDeduction();
            }
            if (st.AllCluesFound && !st.IsSolved)
            {
                if (GUILayout.Button("Enter Deduction Checkpoint", _accentButtonStyle, GUILayout.Height(34f)))
                {
                    manager.OpenDeductionCheckpoint();
                }
            }
            GUILayout.EndHorizontal();
            GUILayout.EndArea();
        }

        private void DrawDeductionOverlay(Chapter1Config cfg, Chapter1State st)
        {
            DrawDimmer();
            Rect r = CenteredRect(660f, 380f);
            GUI.Box(r, GUIContent.none, _panelStyle);

            int qi = Mathf.Clamp(st.CurrentQuestionIndex, 0, cfg.questions.Length - 1);
            DeductionQuestionDef q = cfg.questions[qi];

            GUILayout.BeginArea(new Rect(r.x + 24f, r.y + 18f, r.width - 48f, r.height - 36f));
            string strikes = $"Strikes used: {st.WrongDeductions} / {st.MaxWrongAllowed}  (3rd resets to checkpoint)";
            GUILayout.Label($"DEDUCTION CHECKPOINT - {strikes}", _mutedStyle);
            GUILayout.Space(6f);
            GUILayout.Label(q.prompt, _titleStyle);
            GUILayout.Space(14f);

            if (q.options != null)
            {
                for (int i = 0; i < q.options.Length; i++)
                {
                    if (GUILayout.Button($"  [{i + 1}]  {q.options[i]}", _buttonStyle, GUILayout.Height(40f)))
                    {
                        manager.SubmitDeductionOption(i);
                    }
                    GUILayout.Space(8f);
                }
            }

            if (!string.IsNullOrEmpty(st.LastFeedback))
            {
                GUILayout.Space(8f);
                GUILayout.Label(st.LastFeedback, _warnStyle);
            }

            GUILayout.FlexibleSpace();
            if (GUILayout.Button("Back to Cafe  [Esc / J]", _buttonStyle, GUILayout.Height(30f)))
            {
                manager.CloseNotebookAndDeduction();
            }
            GUILayout.EndArea();
        }

        private void DrawEndingOverlay(Chapter1Config cfg, Chapter1State st)
        {
            DrawDimmer();
            Rect r = CenteredRect(560f, 290f);
            GUI.Box(r, GUIContent.none, _panelStyle);

            GUILayout.BeginArea(new Rect(r.x + 28f, r.y + 24f, r.width - 56f, r.height - 48f));
            GUILayout.Label("CASE CLOSED - CHAPTER 1", _mutedStyle);
            GUILayout.Space(4f);
            GUILayout.Label($"\"{cfg.endingLine}\"", _gotchaStyle);
            GUILayout.Space(12f);
            GUILayout.Label(cfg.endingEpilogue, _bodyStyle);
            GUILayout.Space(8f);
            GUILayout.Label($"Checkpoint resets: {st.CheckpointResetCount}", _mutedStyle);
            GUILayout.FlexibleSpace();

            GUILayout.BeginHorizontal();
            if (GUILayout.Button("Explore Downtown", _accentButtonStyle, GUILayout.Height(34f)))
            {
                manager.DismissEndingToExplore();
            }
            if (GUILayout.Button("Replay Chapter 1", _buttonStyle, GUILayout.Height(34f)))
            {
                manager.ReplayChapter();
            }
            GUILayout.EndHorizontal();
            GUILayout.EndArea();
        }

        private static Rect CenteredRect(float w, float h)
        {
            float cw = Mathf.Min(w, Screen.width - 36f);
            float ch = Mathf.Min(h, Screen.height - 36f);
            return new Rect((Screen.width - cw) * 0.5f, (Screen.height - ch) * 0.5f, cw, ch);
        }

        private void DrawDimmer()
        {
            Color prev = GUI.color;
            GUI.color = new Color(0f, 0f, 0f, 0.52f);
            GUI.DrawTexture(new Rect(0f, 0f, Screen.width, Screen.height), Texture2D.whiteTexture);
            GUI.color = prev;
        }

        private void EnsureStyles()
        {
            if (_panelStyle != null)
            {
                return;
            }

            _panelStyle = new GUIStyle(GUI.skin.box);
            _panelStyle.normal.background = MakeTex(new Color(0.07f, 0.09f, 0.12f, 0.94f));

            _titleStyle = new GUIStyle(GUI.skin.label)
            {
                fontSize = 15,
                fontStyle = FontStyle.Bold,
                wordWrap = true
            };
            _titleStyle.normal.textColor = new Color(0.98f, 0.95f, 0.88f, 1f);

            _gotchaStyle = new GUIStyle(GUI.skin.label)
            {
                fontSize = 34,
                fontStyle = FontStyle.Bold,
                alignment = TextAnchor.MiddleLeft
            };
            _gotchaStyle.normal.textColor = new Color(0.98f, 0.78f, 0.28f, 1f);

            _bodyStyle = new GUIStyle(GUI.skin.label)
            {
                fontSize = 13,
                wordWrap = true
            };
            _bodyStyle.normal.textColor = new Color(0.90f, 0.92f, 0.95f, 1f);

            _mutedStyle = new GUIStyle(GUI.skin.label)
            {
                fontSize = 11,
                fontStyle = FontStyle.Bold,
                wordWrap = true
            };
            _mutedStyle.normal.textColor = new Color(0.62f, 0.70f, 0.78f, 1f);

            _warnStyle = new GUIStyle(GUI.skin.label)
            {
                fontSize = 12,
                fontStyle = FontStyle.Bold,
                wordWrap = true
            };
            _warnStyle.normal.textColor = new Color(0.96f, 0.56f, 0.36f, 1f);

            _buttonStyle = new GUIStyle(GUI.skin.button)
            {
                fontSize = 12,
                alignment = TextAnchor.MiddleLeft,
                wordWrap = true
            };
            _buttonStyle.normal.background = MakeTex(new Color(0.16f, 0.20f, 0.26f, 1f));
            _buttonStyle.hover.background = MakeTex(new Color(0.24f, 0.30f, 0.38f, 1f));
            _buttonStyle.normal.textColor = Color.white;
            _buttonStyle.hover.textColor = Color.white;

            _accentButtonStyle = new GUIStyle(GUI.skin.button)
            {
                fontSize = 13,
                fontStyle = FontStyle.Bold,
                alignment = TextAnchor.MiddleCenter
            };
            _accentButtonStyle.normal.background = MakeTex(new Color(0.76f, 0.54f, 0.16f, 1f));
            _accentButtonStyle.hover.background = MakeTex(new Color(0.88f, 0.64f, 0.22f, 1f));
            _accentButtonStyle.normal.textColor = new Color(0.08f, 0.09f, 0.11f, 1f);
            _accentButtonStyle.hover.textColor = new Color(0.08f, 0.09f, 0.11f, 1f);

            _promptStyle = new GUIStyle(GUI.skin.box)
            {
                fontSize = 13,
                fontStyle = FontStyle.Bold,
                alignment = TextAnchor.MiddleCenter
            };
            _promptStyle.normal.background = MakeTex(new Color(0.09f, 0.12f, 0.16f, 0.92f));
            _promptStyle.normal.textColor = new Color(0.98f, 0.82f, 0.36f, 1f);

            _chipStyle = new GUIStyle(GUI.skin.box)
            {
                fontSize = 12,
                fontStyle = FontStyle.Bold,
                alignment = TextAnchor.MiddleCenter
            };
            _chipStyle.normal.background = MakeTex(new Color(0.12f, 0.24f, 0.24f, 0.94f));
            _chipStyle.normal.textColor = new Color(0.90f, 0.98f, 0.96f, 1f);
        }

        private static Texture2D MakeTex(Color c)
        {
            Texture2D t = new Texture2D(1, 1);
            t.SetPixel(0, 0, c);
            t.Apply();
            return t;
        }
    }
}
