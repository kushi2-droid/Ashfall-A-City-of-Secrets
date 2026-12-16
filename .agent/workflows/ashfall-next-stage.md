---
description: Build the next unfinished ASHFALL stage from docs/BUILD_PROMPTS.md, verify it, and update the status file
---

1. Read `docs/PROJECT_STATUS.md` and find the first stage that is not at least "Built". Tell me which stage and why.
2. Read that stage's prompt in `docs/BUILD_PROMPTS.md` and the shared header. Load the matching skills.
3. Make a short plan (files you will add or change, tests you will write) and wait for my approval.
4. Implement it with small changes. Add host tests for any logic.
5. Run `make test`, `make rom`, `python3 .agent/skills/ashfall-canon-guardian/scripts/canon_lint.py .` and show the real output.
6. Update `docs/PROJECT_STATUS.md` with an honest status word per stage.
7. End with a checklist of exactly what I should look at in mGBA. Do not claim "Tested in emulator" because I have not tested it yet.
