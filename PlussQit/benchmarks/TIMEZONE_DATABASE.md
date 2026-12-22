# Time zones in Timeline: the IANA database

`pluss::Timeline` used to know four zones (UTC, America/Edmonton, America/New_York, Europe/London) and applied the 2007 daylight-saving rules to every year. It now reads the IANA time-zone database, compiled into the library by `PlussQit/tools/gen_tzdata.py` (tzdata 2025a: 596 names, 339 distinct zones, 305 KB), so the result does not depend on the host's zoneinfo and is the same on macOS, Linux and Windows. The full method-by-method comparison is in `TIMELINE_DURATION_CORRECTNESS.md`; this page covers the zone engine itself.

## What changed

- A zone is a list of transitions plus a POSIX rule for the time after the last one. Names match without regard to letter case and keep the database spelling. An unknown name raises a `pluss::Error`.
- Offsets are whole seconds, because local mean time before 1900 has seconds in its offset. The old minute-based call sites in `Timeline`, `Offsets` and `Access` moved to `offset_seconds_at_utc`; `offset_minutes_at_utc` stays for display.
- `local_to_utc(local, fold, nonexistent)` keeps its API. A local time in a spring-forward gap raises, or with `"shift_forward"` returns the instant the gap ends; one in a fall-back overlap takes the earlier instant for `fold = 0` and the later for `fold = 1`.

## Results

**Table 1. Accuracy: clock readings the old engine got wrong or refused**

| Instant | Zone | Reading now | Before |
|---|---|---|---|
| 1969-01-01 12:00 UTC | Europe/London | 13:00:00 (British Standard Time, UTC+1) | 12:00:00 |
| 1900-01-01 12:00 UTC | America/Edmonton | 04:26:08 (local mean time) | a 2007-rule offset |
| 2006-03-20 12:00 UTC | America/New_York | 07:00:00 (rules before 2007) | 08:00:00 |
| 2024-01-01 00:00 UTC | Asia/Kolkata | 05:30:00 | `Unknown timezone` |
| 2024-01-01 00:00 UTC | Asia/Kathmandu | 05:45:00 | `Unknown timezone` |
| 2024-01-01 00:00 UTC | Australia/Lord_Howe | 11:00:00 (summer time, +11) | `Unknown timezone` |

The first three rows and the Kolkata, Kathmandu and Lord_Howe rows are regression tests in `PlussQit/tests/CodeH/test_timeline_calendar_fields.cpp`.

**Table 2. Accuracy: the three rows that were open in the correctness report**

| Method | Open before | Now |
|---|---|---|
| `t.tz_convert` | 60 of 108 cases refused | pass |
| `t.hour_other_zones` | 30 of 30 cases | pass |
| `t.hour_before_2007` | 12 of 12 cases | pass |

The harness now covers 14 zones (half-hour and 45-minute offsets, southern-hemisphere summer time, a 30-minute step, a skipped calendar day, negative summer time) from 1700 to 2250: 10,043 cases over 88 methods, none differing from the reference (numpy and pandas for tensor behaviour, Python `zoneinfo` for offsets).

## Reproduce

```bash
python3 tools/docs_lint_types.py --check
./tool/pluss test plussqit_codeh_tests --build-dir <folder>
python3 PlussQit/benchmarks/diff/timeline_diff.py \
  './tool/pluss run --project . --build-dir <folder> PlussQit/benchmarks/diff/timeline_diff.cpp --' \
  --out=PlussQit/benchmarks/TIMELINE_DURATION_CORRECTNESS.md
```

## Not covered

- The Sphinx build and `apiref.py lint` were not run on the sixteen PlussMic pages edited here.
- Linux and Windows runs: the data is compiled in, so they should agree, but only macOS was run.
