---
description: Run the ASHFALL canon lint and host C99 tests, then report with honest status labels
---

1. Run the canon linter over the repo: `python3 .agent/skills/ashfall-canon-guardian/scripts/canon_lint.py .`
2. Run the host build and tests: `bash .agent/skills/gba-systems-engineer/scripts/verify_host.sh`
3. Cross-check the ending matrix with the independent model: `python3 .agent/skills/qa-testing-engineer/scripts/ending_matrix.py`
4. Check the memory budget: `python3 .agent/skills/gba-systems-engineer/scripts/budget_check.py`
5. Check the audio budget: `python3 .agent/skills/ashfall-audio-composer/scripts/audio_budget.py`
6. Write the result using `.agent/skills/qa-testing-engineer/references/report-template.md`. Only claim a status level whose command you actually ran.
