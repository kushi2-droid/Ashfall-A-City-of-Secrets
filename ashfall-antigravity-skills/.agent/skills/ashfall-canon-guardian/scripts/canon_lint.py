#!/usr/bin/env python3
"""ASHFALL canon linter.

Heuristic checks for canon drift in text files. It cannot prove canon is correct;
it catches the regressions the bible calls out. Exit code 1 if any ERROR is found.

Usage: canon_lint.py [paths...]   (default: current directory)
"""
import os
import re
import sys

EXTS = {".md", ".txt", ".c", ".h", ".json", ".yaml", ".yml", ".csv", ".lua", ".py"}
SKIP_DIRS = {".git", "build", "node_modules", "__pycache__", ".venv"}
# Files allowed to mention removed/rejected canon (they document it).
DOC_ALLOW = {"CANON_DECISION_LOG.md", "STORY_BIBLE.md", "known-bible-conflicts.md",
             "canon-lock-register.md", "SKILL.md", "ashfall-canon.md", "canon_lint.py"}

TITLES = {
    1: "The Last Cup", 2: "The Recorder", 3: "The Crash", 4: "Justice? Part 1",
    5: "Hero (Krish)", 6: "Case of Bill", 7: "Missing Children",
    8: "The Orphanage Killings", 9: "The Pregnant Lady",
    10: "Justice Part 2 (Arjun's Past)", 11: "Date",
    12: "The Parents and Return of a Detective", 13: "The Beginning", 14: "Files",
    15: "Attack Part 1", 16: "Attack Part 2", 17: "Hospital", 18: "Messenger",
    19: "Who", 20: "The Destined Meeting",
}

def norm(s):
    return re.sub(r"[^a-z0-9?()' ]+", "", s.lower().replace("’", "'")).strip()

def chapter_of(path):
    m = re.search(r"(?:^|[^a-z])(?:ch|chapter)[_\- ]?0?(\d{1,2})(?!\d)", os.path.basename(path).lower())
    return int(m.group(1)) if m else None

def lint_file(path, findings):
    try:
        with open(path, encoding="utf-8", errors="replace") as f:
            lines = f.read().splitlines()
    except OSError:
        return
    base = os.path.basename(path)
    is_doc = base in DOC_ALLOW
    ch_file = chapter_of(path)

    def add(level, n, msg):
        findings.append((level, path, n, msg))

    for n, line in enumerate(lines, 1):
        low = line.lower()
        # Inspector Dev must not exist (docs that record the removal are exempt)
        if not is_doc and re.search(r"inspector\s+dev\b|\binsp\.?\s+dev\b", line, re.I):
            add("ERROR", n, "Inspector Dev does not exist in ASHFALL")
        # Stale statistics
        if re.search(r"13,?000", line) and re.search(r"missing|child|case", low) and not is_doc:
            add("ERROR", n, "Stale missing-children stat (DEC-02: 420 cases / 18 charged)")
        # Krish arrival age
        if re.search(r"krish.{0,60}arriv.{0,40}\b20\b", line, re.I) and not is_doc:
            add("ERROR", n, "Krish arrived at 25, not 20 (DEC-01)")
        # Aarav's age
        m = re.search(r"aarav\W{1,4}(?:age[d]?\s*)?(\d{1,2})\b", line, re.I)
        if m and m.group(1) != "8":
            add("ERROR", n, "Aarav is 8 years old (DEC-06)")
        # Chapter 7 location regression
        if (re.search(r"\b(chapter|ch\.?)\s*7\b", low) or ch_file == 7) and \
           re.search(r"warehouse|shoulder", low) and \
           not re.search(r"proposal|not canon|rejected|superseded|instead of", low) and not is_doc:
            add("WARN", n, "Ch. 7 is Port chase into Hospital standoff with a HAND injury (DEC-05)")
        # Rani's role
        if re.search(r"\brani\b.{0,40}\b(nurse|paramedic|general practitioner)\b", line, re.I) and not is_doc:
            add("WARN", n, "Rani is a Surgeon at Ashfall Hospital (DEC-07)")
        # Recorder must stay a playback device
        if re.search(r"recorder.{0,40}(records|recording of|tape of)", line, re.I) and not is_doc:
            add("WARN", n, "The Ch. 2 recorder is a music playback device, never an audio recorder")
        # Operational poison detail guard
        if re.search(r"\b\d+\s?(mg|milligram|ml|grams?)\b.{0,60}(cyanide|sedative|poison|toxin)|"
                     r"(cyanide|sedative|poison|toxin).{0,60}\b\d+\s?(mg|milligram|ml|grams?)\b", line, re.I):
            add("ERROR", n, "Poison/sedative detail must stay abstract and non-operational (no doses)")
        # Chapter 12 police reinstatement
        if (ch_file == 12 or re.search(r"\b(chapter|ch\.?)\s*12\b", low)) and \
           re.search(r"reinstat|rejoin|returns? to (the )?(police|force)|badge (back|returned)", low) and \
           not re.search(r"refus|not |no |without|never", low) and not is_doc:
            add("WARN", n, "Ch. 12: Arjun does NOT return to his police job")
        # Leona / Krish reveal timing in chapters 3-13
        if ch_file and 3 <= ch_file <= 13 and not is_doc:
            if re.search(r"leona", low) and re.search(r"stepdaughter|john'?s ex-?wife|krish'?s (step)?daughter|manifest", low):
                add("ERROR", n, "Leona's identity/link is withheld until Ch. 14")
            if re.search(r"krish", low) and \
               re.search(r"mastermind|poisoned john|villain|traffick(s|ed|ing) boss", low):
                add("WARN", n, "Do not name Krish as culprit before the Ch. 14-19 proof chain")
        # Chapter titles
        m = re.search(r"\bchapter\s+(\d{1,2})\s*[—–\-:]+\s*([^\[\n|]+)", line, re.I)
        if m and not is_doc:
            num = int(m.group(1))
            if num in TITLES and not norm(m.group(2)).startswith(norm(TITLES[num])):
                add("WARN", n, "Chapter %d title should be '%s'" % (num, TITLES[num]))

def main(argv):
    roots = argv[1:] or ["."]
    findings = []
    for root in roots:
        if os.path.isfile(root):
            lint_file(root, findings)
            continue
        for dp, dns, fns in os.walk(root):
            dns[:] = [d for d in dns if d not in SKIP_DIRS]
            for fn in fns:
                if os.path.splitext(fn)[1].lower() in EXTS:
                    lint_file(os.path.join(dp, fn), findings)
    errors = 0
    for level, path, n, msg in findings:
        print("%s %s:%d  %s" % (level, path, n, msg))
        errors += level == "ERROR"
    warns = len(findings) - errors
    print("canon_lint: %d error(s), %d warning(s)" % (errors, warns))
    print("Note: heuristic scan. A clean run does not prove canon compliance.")
    return 1 if errors else 0

if __name__ == "__main__":
    sys.exit(main(sys.argv))
