using System;
using UnityEngine;

namespace Ashfall.Data
{
    [Serializable]
    public struct InspectionClueDef
    {
        public string clueId;
        public string title;
        public string shortTag;
        [TextArea(2, 5)] public string observationText;
        [TextArea(1, 3)] public string notebookSummary;
        public Vector3 cafeLocalOffset; // relative to Cafe_Greybox origin (186, 0.48, 7)
        public float interactRadius;
    }

    [Serializable]
    public struct DeductionQuestionDef
    {
        public string prompt;
        public string[] options;
        public int correctOptionIndex;
        [TextArea(1, 3)] public string wrongFeedback;
    }

    /// <summary>
    /// All narrative, clue, and deduction data for Chapter 1 ("The Last Cup").
    /// Locked canon facts live here as ScriptableObject data rather than hardcoded UI strings.
    /// </summary>
    [CreateAssetMenu(fileName = "Chapter1Config", menuName = "Ashfall/Chapter 1 Config")]
    public class Chapter1Config : ScriptableObject
    {
        [Header("Chapter Identity")]
        public string chapterTitle = "Chapter 1: The Last Cup";
        [TextArea(2, 4)]
        public string introText =
            "A man collapsed quietly at Table 1 inside the Downtown Cafe.\n" +
            "Inspect all 7 areas, review your notebook [J], and solve the case.";

        [Header("Rules (Canon Locked)")]
        [Tooltip("Two wrong deductions are allowed; the next wrong attempt resets to the deduction checkpoint.")]
        public int maxWrongAllowedBeforeReset = 2;
        public string endingLine = "Gotcha.";
        [TextArea(2, 4)]
        public string endingEpilogue =
            "Token #14 matches the empty slot behind the counter. Caught with no way out, the " +
            "25-year-old girl who brought the drinks confirms she tampered with that cup before serving Table 1.";

        [Header("Seven Inspection Areas (local to Cafe_Greybox)")]
        public InspectionClueDef[] clues = Array.Empty<InspectionClueDef>();

        [Header("Deduction Checkpoint Questions")]
        public DeductionQuestionDef[] questions = Array.Empty<DeductionQuestionDef>();

        public void ApplyDefaults()
        {
            chapterTitle = "Chapter 1: The Last Cup";
            introText =
                "A man collapsed quietly at Table 1 inside the Downtown Cafe.\n" +
                "Inspect all 7 areas, review your notebook [J], and solve the case.";
            maxWrongAllowedBeforeReset = 2;
            endingLine = "Gotcha.";
            endingEpilogue =
                "Token #14 matches the empty slot behind the counter. Caught with no way out, the " +
                "25-year-old girl who brought the drinks confirms she tampered with that cup before serving Table 1.";

            clues = new[]
            {
                new InspectionClueDef
                {
                    clueId = "victims_table",
                    title = "Victim's Table",
                    shortTag = "Table 1",
                    observationText =
                        "No knocked-over chairs, no sign of a struggle. His notebook mentions meeting two " +
                        "guests here at noon—he collapsed quietly right after the drinks arrived.",
                    notebookSummary = "Table 1: Waiting on two guests; collapsed quietly right after drinks arrived.",
                    cafeLocalOffset = new Vector3(-4.25f, 0.90f, 3.85f),
                    interactRadius = 1.95f
                },
                new InspectionClueDef
                {
                    clueId = "three_drinks",
                    title = "Three Drinks",
                    shortTag = "Drinks",
                    observationText =
                        "Three cups sit on Table 1 from the same tray. Two remain untouched. Only the third " +
                        "cup is half-drunk, leaving a faint bitter note at the rim.",
                    notebookSummary = "Three drinks: Two untouched; only the victim's cup was drunk (bitter rim).",
                    cafeLocalOffset = new Vector3(-2.00f, 0.95f, 2.25f),
                    interactRadius = 1.95f
                },
                new InspectionClueDef
                {
                    clueId = "counter",
                    title = "Cafe Counter",
                    shortTag = "Counter",
                    observationText =
                        "Behind the counter sits a rack of stamped brass order tokens—numbered 11 through 16. " +
                        "Slot #14 is empty. The barista says he poured all three cups fresh from the same pot.",
                    notebookSummary = "Counter: Brass order token #14 is missing from the rack; cups poured from one pot.",
                    cafeLocalOffset = new Vector3(6.2f, 1.0f, 1.85f),
                    interactRadius = 2.35f
                },
                new InspectionClueDef
                {
                    clueId = "entrance",
                    title = "Cafe Entrance",
                    shortTag = "Entrance",
                    observationText =
                        "The doorway bell carries clearly across the quiet room. The regulars agree it never " +
                        "rang between the order being poured and the collapse.",
                    notebookSummary = "Entrance: Door bell never rang; no outsider came inside.",
                    cafeLocalOffset = new Vector3(-9.0f, 1.0f, 3.2f),
                    interactRadius = 2.5f
                },
                new InspectionClueDef
                {
                    clueId = "window",
                    title = "Front Window",
                    shortTag = "Window",
                    observationText =
                        "Heavy glass panes seal the front and north walls shut. Traffic passes beyond the curb, " +
                        "and nothing could be handed in from the sidewalk.",
                    notebookSummary = "Window: Sealed glass; nothing could be passed from outside.",
                    cafeLocalOffset = new Vector3(-9.2f, 1.0f, -2.5f),
                    interactRadius = 2.5f
                },
                new InspectionClueDef
                {
                    clueId = "other_tables_watch",
                    title = "Other Tables & Wristwatch",
                    shortTag = "Watch",
                    observationText =
                        "A regular at the south table points out a glinting \"wristed coin\" found caught under " +
                        "the victim's watch clasp. Up close, it isn't ordinary currency—it's a small stamped brass " +
                        "disc marked \"#14\".",
                    notebookSummary = "Watch clasp: The \"wristed coin\" is a small brass disc stamped \"#14\".",
                    cafeLocalOffset = new Vector3(1.8f, 0.90f, -4.0f),
                    interactRadius = 2.5f
                },
                new InspectionClueDef
                {
                    clueId = "witnesses",
                    title = "Witnesses",
                    shortTag = "Witnesses",
                    observationText =
                        "The regular near the north table confirms the barista stayed behind the counter the " +
                        "entire time. He handed the tray of three drinks to the 25-year-old girl working the " +
                        "floor—she was the only person who carried them to Table 1.",
                    notebookSummary = "Witnesses: Barista stayed at counter; the 25-year-old server carried the tray.",
                    cafeLocalOffset = new Vector3(2.4f, 1.0f, 3.6f),
                    interactRadius = 2.5f
                }
            };

            questions = new[]
            {
                new DeductionQuestionDef
                {
                    prompt = "1/3 — What is the \"wristed coin\" caught on the victim's watch clasp?",
                    options = new[]
                    {
                        "A rare heirloom coin dropped by a stranger",
                        "A cafe counter token (#14) caught on the watch clasp",
                        "An unmarked subway token from another district"
                    },
                    correctOptionIndex = 1,
                    wrongFeedback = "Compare the stamped \"#14\" disc to the empty slot behind the counter."
                },
                new DeductionQuestionDef
                {
                    prompt = "2/3 — How did the tainted drink reach Table 1?",
                    options = new[]
                    {
                        "Passed through the open front window from the avenue",
                        "Brewed into every cup at the same time behind the counter",
                        "Delivered straight to Table 1 on the tray of three drinks"
                    },
                    correctOptionIndex = 2,
                    wrongFeedback = "Check the sealed glass, the same-pot pour, and the two untouched cups."
                },
                new DeductionQuestionDef
                {
                    prompt = "3/3 — Who is responsible?",
                    options = new[]
                    {
                        "The barista who never left behind the counter",
                        "The 25-year-old girl who brought the drinks",
                        "A stranger who slipped in through the front door"
                    },
                    correctOptionIndex = 1,
                    wrongFeedback = "Check who carried the tray to Table 1—and recall the silent door bell."
                }
            };
        }
    }
}
