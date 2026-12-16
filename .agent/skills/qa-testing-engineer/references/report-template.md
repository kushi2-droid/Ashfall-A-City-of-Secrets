# QA Report — <area> — <date>

**Build / commit:** <id>  **Tester:** <agent or person>

## Failures (first)
| # | Area | Steps to reproduce | Expected | Actual | Status level reached |
|---|------|--------------------|----------|--------|----------------------|

## Verified
| Check | Command | Result | Status level |
|-------|---------|--------|--------------|
| Host unit tests | `make test` | | Built |
| Ending matrix (C) | `build/test_ending_logic` | | Built |
| Ending matrix (independent) | `python3 scripts/ending_matrix.py` | | Cross-check |
| Canon lint | `python3 .../canon_lint.py .` | | n/a |
| Memory budget | `python3 .../budget_check.py` | | n/a |
| ROM build | `make rom` | | Built / not attempted (why) |
| mGBA inspection | | | Tested in emulator / not done |
| Hardware | | | Tested on hardware / not done |

## Not verified
List everything not run and why (missing devkitARM, no mGBA, no hardware).

## Canon notes
Any item escalated to `docs/CANON_DECISION_LOG.md`.
