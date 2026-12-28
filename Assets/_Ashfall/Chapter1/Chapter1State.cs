using System;
using System.Collections.Generic;
using Ashfall.Data;
using UnityEngine;

namespace Ashfall.Chapter1
{
    public enum Chapter1Phase
    {
        Intro,
        Investigating,
        DeductionReady,
        DeductionActive,
        Solved
    }

    public enum DeductionSubmitOutcome
    {
        NotReady,
        CorrectNextQuestion,
        CorrectSolved,
        WrongStrike,
        WrongResetToCheckpoint
    }

    [Serializable]
    public class Chapter1SavePayload
    {
        public string phase;
        public string[] discoveredClues;
        public int wrongDeductions;
        public int currentQuestionIndex;
        public int checkpointResetCount;
    }

    /// <summary>
    /// Pure C# state machine for Chapter 1 ("The Last Cup") deduction rules & WebGL-safe saves.
    /// Zero scene/MonoBehaviour dependency so EditMode and batch unit tests run deterministically.
    /// </summary>
    public sealed class Chapter1State
    {
        private readonly Chapter1Config _config;
        private readonly HashSet<string> _discovered = new HashSet<string>();

        public Chapter1Phase Phase { get; private set; } = Chapter1Phase.Intro;
        public int WrongDeductions { get; private set; }
        public int CurrentQuestionIndex { get; private set; }
        public int CheckpointResetCount { get; private set; }
        public string LastFeedback { get; private set; } = "";

        public int TotalClues => _config != null && _config.clues != null ? _config.clues.Length : 0;
        public int DiscoveredCount => _discovered.Count;
        public int MaxWrongAllowed => _config != null ? Mathf.Max(0, _config.maxWrongAllowedBeforeReset) : 2;
        public int TotalQuestions => _config != null && _config.questions != null ? _config.questions.Length : 0;
        public bool AllCluesFound => TotalClues > 0 && _discovered.Count >= TotalClues;
        public bool IsSolved => Phase == Chapter1Phase.Solved;

        public Chapter1State(Chapter1Config config)
        {
            _config = config;
        }

        public void BeginInvestigation()
        {
            if (Phase == Chapter1Phase.Intro)
            {
                Phase = AllCluesFound ? Chapter1Phase.DeductionReady : Chapter1Phase.Investigating;
            }
        }

        public bool HasClue(string clueId)
        {
            return !string.IsNullOrEmpty(clueId) && _discovered.Contains(clueId);
        }

        public bool DiscoverClue(string clueId)
        {
            if (string.IsNullOrEmpty(clueId))
            {
                return false;
            }

            if (Phase == Chapter1Phase.Intro)
            {
                Phase = Chapter1Phase.Investigating;
            }

            bool isNew = _discovered.Add(clueId);
            if (AllCluesFound && Phase == Chapter1Phase.Investigating)
            {
                Phase = Chapter1Phase.DeductionReady;
            }
            return isNew;
        }

        public bool TryEnterDeduction()
        {
            if (!AllCluesFound || Phase == Chapter1Phase.Solved)
            {
                return false;
            }

            Phase = Chapter1Phase.DeductionActive;
            LastFeedback = "";
            return true;
        }

        public void LeaveDeduction()
        {
            if (Phase == Chapter1Phase.DeductionActive)
            {
                Phase = AllCluesFound ? Chapter1Phase.DeductionReady : Chapter1Phase.Investigating;
            }
        }

        public DeductionSubmitOutcome SubmitAnswer(int optionIndex)
        {
            if (Phase != Chapter1Phase.DeductionActive || _config == null || _config.questions == null)
            {
                return DeductionSubmitOutcome.NotReady;
            }

            if (CurrentQuestionIndex < 0 || CurrentQuestionIndex >= _config.questions.Length)
            {
                return DeductionSubmitOutcome.NotReady;
            }

            DeductionQuestionDef q = _config.questions[CurrentQuestionIndex];
            if (optionIndex == q.correctOptionIndex)
            {
                LastFeedback = "";
                if (CurrentQuestionIndex >= _config.questions.Length - 1)
                {
                    Phase = Chapter1Phase.Solved;
                    return DeductionSubmitOutcome.CorrectSolved;
                }

                CurrentQuestionIndex++;
                return DeductionSubmitOutcome.CorrectNextQuestion;
            }

            WrongDeductions++;
            // Canon rule: two wrong deductions allowed; the third resets to the deduction checkpoint!
            if (WrongDeductions > MaxWrongAllowed)
            {
                WrongDeductions = 0;
                CurrentQuestionIndex = 0;
                CheckpointResetCount++;
                LastFeedback = "Too many contradictions. Resetting to the deduction checkpoint—re-check your notes.";
                return DeductionSubmitOutcome.WrongResetToCheckpoint;
            }

            int remaining = (MaxWrongAllowed + 1) - WrongDeductions;
            LastFeedback = $"{q.wrongFeedback} ({WrongDeductions}/{MaxWrongAllowed} strikes used; {remaining} chance{(remaining == 1 ? "" : "s")} before reset.)";
            return DeductionSubmitOutcome.WrongStrike;
        }

        public void ResetChapter()
        {
            _discovered.Clear();
            WrongDeductions = 0;
            CurrentQuestionIndex = 0;
            CheckpointResetCount = 0;
            LastFeedback = "";
            Phase = Chapter1Phase.Intro;
        }

        public string ToJson()
        {
            var payload = new Chapter1SavePayload
            {
                phase = Phase.ToString(),
                discoveredClues = new string[_discovered.Count],
                wrongDeductions = WrongDeductions,
                currentQuestionIndex = CurrentQuestionIndex,
                checkpointResetCount = CheckpointResetCount
            };
            _discovered.CopyTo(payload.discoveredClues);
            return JsonUtility.ToJson(payload);
        }

        public void LoadFromJson(string json)
        {
            if (string.IsNullOrEmpty(json))
            {
                return;
            }

            Chapter1SavePayload payload = JsonUtility.FromJson<Chapter1SavePayload>(json);
            if (payload == null)
            {
                return;
            }

            _discovered.Clear();
            if (payload.discoveredClues != null)
            {
                for (int i = 0; i < payload.discoveredClues.Length; i++)
                {
                    if (!string.IsNullOrEmpty(payload.discoveredClues[i]))
                    {
                        _discovered.Add(payload.discoveredClues[i]);
                    }
                }
            }

            WrongDeductions = Mathf.Clamp(payload.wrongDeductions, 0, MaxWrongAllowed);
            CurrentQuestionIndex = Mathf.Clamp(payload.currentQuestionIndex, 0, Mathf.Max(0, TotalQuestions - 1));
            CheckpointResetCount = Mathf.Max(0, payload.checkpointResetCount);

            if (Enum.TryParse(payload.phase, out Chapter1Phase parsed))
            {
                Phase = parsed;
                // Don't load stuck inside modal deduction overlay—resume cleanly at DeductionReady.
                if (Phase == Chapter1Phase.DeductionActive)
                {
                    Phase = AllCluesFound ? Chapter1Phase.DeductionReady : Chapter1Phase.Investigating;
                }
            }
            else
            {
                Phase = AllCluesFound ? Chapter1Phase.DeductionReady : Chapter1Phase.Investigating;
            }
        }
    }
}
